/** @file
Implements the interface for TbtNvmDrvHr class.
This class represents TBT HR abstraction.

@copyright
INTEL CONFIDENTIAL
Copyright(C) 2016 - 2020 Intel Corp.All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, is subject to the license provided with the code,
provided that the following conditions(in addition to any in the attendant license) are met :

-Redistributions must comply with all license terms from Intel and reproduce the above copyright notice,
this list of conditions and the following disclaimer within the code or in documentation
and/or other materials provided with the redistributed content.

- Neither the name of Intel Corp.nor the names of its
contributors may be used to endorse or promote products derived from this
software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS ``AS IS''
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED.IN NO EVENT SHALL Intel Corp.OR THE CONTRIBUTORS
BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
  CONTRACT, STRICT LIABILITY, OR TORT(INCLUDING NEGLIGENCE OR OTHERWISE)
  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
  POSSIBILITY OF SUCH DAMAGE.

**/


#include <Library/UefiBootServicesTableLib.h>
#include "TbtNvmDrvHr.h"
#include "Crc32c.h"
#include "TbtNvmDrvDma.h"


#define TBT_EE_ARC_EN_BIT_OFFSET 0
#define TBT_EE_ARC_EN_XOR_BIT_OFFSET 1

struct _TBT_HR_IMPL {
  EFI_PCI_IO_PROTOCOL    *pPciIoProto;
  TBT_DMA                *pDma;
  FORCE_PWR_HR           ForcePwrFunc;
};

typedef struct {
  UINT32 reqCode;
  UINT32 crc;
} DRV_RDY_CMD;

/*
* SW->FW commands, supported by this implementation
* CC = Command Code
*/
enum {
  CC_DRV_READY = 3
};

/*
* FW->SW responses, supported by this implementation
* RC = response code
*/
enum {
  RC_DRV_READY = 3
};

/**
  Send driver ready using DMA.
  @param Dma DMA instance to work with
**/
STATIC
TBT_STATUS
TbtNvmDrvHrSendDrvReady(
  TBT_DMA *Dma
  )
{
  DRV_RDY_CMD message = {0};
  UINT32 crc32;
  EFI_STATUS status;
  // Prepare the driver ready message to be send
  message.reqCode = SwapBytes32(CC_DRV_READY);
  status = CalCrc32c((UINT8 *)&message, OFFSET_OF(DRV_RDY_CMD, crc), &crc32);
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrSendDrvReady: Failed to generate CRC from the data. Status - %d. Exiting...\n", status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  
  message.crc = SwapBytes32(crc32);
  // Send the message
  status = Dma->TxCfgPkt(Dma, PDF_SW_TO_FW_COMMAND, sizeof(message), (UINT8 *)&message);
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrSendDrvReady: The driver ready command failed. Status - %d. Exiting...\n", status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  // Make sure response is received
  status = Dma->RxCfgPkt(Dma, PDF_FW_TO_SW_RESPONSE, NULL, NULL);
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrSendDrvReady: Didn't receive response for driver ready command. Status - %d. Exiting...\n", status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"TbtNvmDrvHrSendDrvReady: Sent successefully\n"));
#endif
  return TBT_STATUS_SUCCESS;
}

/* Write request pointer to reuse in TbtNvmDrvHrWriteCioReg only */
STATIC WRITE_CONFIGURATION_REGISTERS_REQUEST *mWriteDevReq = NULL;
/* Buffer to be used in TbtNvmDrvHrWriteCioReg. Predefined as optimization */
STATIC WRITE_CONFIGURATION_REGISTERS_REQUEST mWriteReqSwapped;

/**
  Write register to TBT CIO config space
**/
STATIC
TBT_STATUS
TbtNvmDrvHrWriteCioReg (
  IN TBT_HR   *This,
  IN UINT8    ConfigurationSpace,
  IN UINT8    Adapter,
  IN UINT16   RegNum,
  IN UINT8    Length,
  IN UINT32*  Data
  )
{
  UINT32 len;
  UINT32 crc32;
  EFI_STATUS status;
  UINT16 dataPointer;
  UINT16 expectedLength;

#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"HrWriteCioReg: ConfigurationSpace - %d, Adapter - %d, RegNum - 0x%x\n", ConfigurationSpace, Adapter, RegNum));
  DEBUG((DEBUG_INFO,"HrWriteCioReg: Length - 0x%x, Data - ", Length));
  for (UINTN i = 0; i < Length; i++) {
    DEBUG((DEBUG_INFO,"%x ", *(Data + i)));
  }
  DEBUG((DEBUG_INFO,"\n"));
#endif

// APTIOV_OVERRIDE_RC_START : Avoid the tbtretimer update debug mode will get assert
// EIP#568092
  ASSERT(Length > 0 && Length <= 16);
// APTIOV_OVERRIDE_RC_END

  if (mWriteDevReq == NULL) {  // If not allocated yet
    mWriteDevReq = TbtNvmDrvAllocateMem(sizeof(WRITE_CONFIGURATION_REGISTERS_REQUEST));
    if (mWriteDevReq == NULL) {
      DEBUG((DEBUG_INFO,"TbtNvmDrvHrWriteCioReg: Couldn't allocate memory for write request struct. Exiting...\n"));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
    // Initialize constant values for read request
    mWriteDevReq->RouteString = 0x0;    // HR
    mWriteDevReq->SequenceNumber = 0;   // Always use the same one, no two outstanding requests anyway;
  }
  mWriteDevReq->ConfigurationSpace = ConfigurationSpace;
  mWriteDevReq->Adapter = Adapter;
  mWriteDevReq->DwIndex = RegNum;
  mWriteDevReq->Length = Length;
  for (dataPointer = 0; dataPointer < Length; dataPointer++) {
    mWriteDevReq->WrData[dataPointer] = *(Data + dataPointer);
  }
  // dataPointer - points after the data

  // Swap the data
  len = OFFSET_OF(WRITE_CONFIGURATION_REGISTERS_REQUEST, WrData) + dataPointer * 4; // Length in Byte without CRC
  TbtNvmDrvSwapEndianess((UINT32 *)mWriteDevReq, len / 4, (UINT32 *)&mWriteReqSwapped);
  // Calculate CRC
  status = CalCrc32c((UINT8 *)&mWriteReqSwapped, len, &crc32);
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrWriteCioReg: Failed to generate CRC from the data. Status - %d. Exiting...\n", status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  
  mWriteReqSwapped.WrData[dataPointer] = SwapBytes32(crc32);    // Insert CRC
  // Transmit the request
  status = This->Impl->pDma->TxCfgPkt(
    This->Impl->pDma,
    PDF_WRITE_CONFIGURATION_REGISTERS,
    OFFSET_OF(WRITE_CONFIGURATION_REGISTERS_REQUEST, WrData) + Length * 4 + 4,    // RS + CMD + WRDATA + CRC
    (UINT8 *)&mWriteReqSwapped
  );
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrWriteCioReg: Couldn't transmit DMA frame to write to reg - 0x%x, length - 0x%x. Exiting...\n", RegNum, Length));
    goto error_while_writing;
  }
  expectedLength = (UINT16)sizeof(WRITE_CONFIGURATION_REGISTERS_RESPONSE);
  // Receive the response
  status = This->Impl->pDma->RxCfgPkt(
    This->Impl->pDma,
    PDF_WRITE_CONFIGURATION_REGISTERS,
    &expectedLength,
    NULL                                              // No data in the response
  );
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrReadCioDevReg: TbtNvmDrvHrWriteCioReg: Couldn't receive response while writing to reg - 0x%x, length - 0x%x. Exiting...\n", RegNum, Length));
    goto error_while_writing;
  }

  return TBT_STATUS_SUCCESS;

error_while_writing:
  This->Impl->pDma->DbgPrint(This->Impl->pDma);
  return TBT_STATUS_NON_RECOVERABLE_ERROR;
}

/* Read request pointer to reuse in TbtNvmDrvHrReadCioDevReg only */
STATIC READ_CONFIGURATION_REGISTERS_REQUEST *mReadDevReq = NULL;

/* Buffer to be used in TbtNvmDrvHrReadCioDevReg. Predefined as optimization */
STATIC READ_CONFIGURATION_REGISTERS_REQUEST mReadReqSwapped;

/* Buffer to be used in TbtNvmDrvHrReadCioDevReg. Predefined as optimization */
STATIC READ_CONFIGURATION_REGISTERS_RESPONSE mReadReqResponse;

/**
  Reads the a register with a given address from TBT device config space.
  Operation:
    Prepare the read request
    Swap bytes
    Calculate CRC and swap it too
  @param This   Pointer to the TBT_HR structure on which the method is invoked
  @param RegNum Register offset in TBT device config space.
  @param Data   Read data, one DW.
**/
STATIC
TBT_STATUS
TbtNvmDrvHrReadCioDevReg (
  IN TBT_HR   *This,
  IN UINT8    ConfigurationSpace,
  IN UINT8    Adapter,
  IN UINT16   RegNum,
  OUT UINT32  *Data
  )
{
  UINT32 len;
  UINT32 crc32;
  EFI_STATUS status;
  UINT32 readData;
  UINT16 expectedLength;

#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"HrReadCioDevReg: ConfigurationSpace - %d, Adapter - %d, RegNum - 0x%x\n", ConfigurationSpace, Adapter, RegNum));
#endif

  if (mReadDevReq == NULL) {  // If not allocated yet
    mReadDevReq = TbtNvmDrvAllocateMem(sizeof(READ_CONFIGURATION_REGISTERS_REQUEST));
    if (mReadDevReq == NULL) {
      DEBUG((DEBUG_INFO,"Couldn't allocate memory for read request struct\n"));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
    // Initialize constant values for read request
    mReadDevReq->RouteString = 0x0;    // HR
    mReadDevReq->SequenceNumber = 0;   // Always use the same one, no two outstanding requests anyway;
    mReadDevReq->Length = 1;          // Always read only one register
  }
  mReadDevReq->ConfigurationSpace = ConfigurationSpace;
  mReadDevReq->Adapter = Adapter;
  mReadDevReq->DwIndex = RegNum;
  // Swap the data
  len = OFFSET_OF(READ_CONFIGURATION_REGISTERS_REQUEST, Crc); // Length in Byte
  TbtNvmDrvSwapEndianess((UINT32 *)mReadDevReq, len / 4, (UINT32 *)&mReadReqSwapped);
  // Calculate CRC
  status = CalCrc32c((UINT8 *)&mReadReqSwapped, len, &crc32);
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrWriteCioReg: Failed to generate CRC from the data. Status - %d. Exiting...\n", status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  mReadReqSwapped.Crc = SwapBytes32(crc32);
  // Transmit the request
  status = This->Impl->pDma->TxCfgPkt(
    This->Impl->pDma,
    PDF_READ_CONFIGURATION_REGISTERS,
    (UINT16)(len + 4),                                // Length + CRC
    (UINT8 *)&mReadReqSwapped
    );
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"Couldn't transmit DMA frame to read from reg - 0x%x. Exiting...\n", RegNum));
    goto error_while_reading;
  }
  expectedLength = (UINT16)OFFSET_OF(READ_CONFIGURATION_REGISTERS_RESPONSE, Crc) + 4;
  // Receive the response
  status = This->Impl->pDma->RxCfgPkt(
    This->Impl->pDma,
    PDF_READ_CONFIGURATION_REGISTERS,
    &expectedLength,
    (UINT8 *)&mReadReqResponse
    );
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"Couldn't receive response while reading from reg - 0x%x. Exiting...\n", RegNum));
    goto error_while_reading;
  }

  // Prepare the read data for return
  readData = mReadReqResponse.ReadData;
  readData = SwapBytes32(readData);
  *Data = readData;
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"Read data is - 0x%x\n", readData));
#endif
  return TBT_STATUS_SUCCESS;

error_while_reading:
  This->Impl->pDma->DbgPrint(This->Impl->pDma);
  return TBT_STATUS_NON_RECOVERABLE_ERROR;
}

STATIC
VOID
TbtNvmDrvHrDtor (
  TBT_HR *This
  )
{
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"TbtNvmDrvHrDtor was called.\n"));
#endif
  This->Impl->pDma->Dtor(This->Impl->pDma);
  if (This->Impl->ForcePwrFunc != NULL) {
    This->Impl->ForcePwrFunc(This->Impl->pPciIoProto, FALSE);   // Disable the force power to HR
  }
  TbtNvmDrvDeAllocateMem(This->Impl);
  TbtNvmDrvDeAllocateMem(This);
}

/** TBT HR constructor.

  @param PcieBdf PCIe BDF identifier
  @param ForcePwrFunc Force power function, will be performed on a found TBT device. If NULL -> no force pwr.

  @retval The TBT_HR object pointer
**/
TBT_HR*
TbtNvmDrvHrCtor (
  IN PCIE_BDF     PcieBdf,
  IN FORCE_PWR_HR ForcePwrFunc OPTIONAL
  )
{
  EFI_STATUS  status;
  UINTN       handleCount;
  EFI_HANDLE  *handles;
  UINT32      i;
  TBT_HR_IMPL *pHrImpl;
  UINT32      curPciId = 0x0;
  UINTN       segmentNumber;
  UINTN       busNumber;
  UINTN       deviceNumber;
  UINTN       functionNumber;
  UINT64      attributes;
  TBT_HR      *pHr;
  UINT32      dataHolder;

  // Initialize UEFI PCI protocol
  status = gBS->LocateHandleBuffer(
             ByProtocol,
             &gEfiPciIoProtocolGuid,
             NULL,
             &handleCount,
             &handles
             );
  if (EFI_ERROR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: LocateHandleBuffer of gEfiPciIoProtocolGuid failed, status=%r\n", status));
    return NULL;
  }

  pHrImpl = TbtNvmDrvAllocateMem(sizeof(TBT_HR_IMPL));
  if (!pHrImpl) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: TbtNvmDrvAllocateMem failed, status=%r\n", EFI_OUT_OF_RESOURCES));
    return NULL;
  }
  // Search for the device with a given BDF
  for (i = 0; i < handleCount; i++) {
    status = gBS->HandleProtocol(handles[i], &gEfiPciIoProtocolGuid, &pHrImpl->pPciIoProto);
    if (EFI_ERROR(status)) {
      DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: HandleProtocol of gEfiPciIoProtocolGuid failed, status=%r\n", status));
      continue;
    }
    status = pHrImpl->pPciIoProto->GetLocation(
                            pHrImpl->pPciIoProto,
                            &segmentNumber,
                            &busNumber,
                            &deviceNumber,
                            &functionNumber
                            );
    if (EFI_ERROR(status)) {
      DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: GetLocation failed, status=%r\n", status));
      continue;
    }
    if (
      busNumber != PcieBdf.Bus ||
      deviceNumber != PcieBdf.Device ||
      functionNumber != PcieBdf.Function
      ) {
      status = EFI_NOT_FOUND;
      continue;
    }
    status = pHrImpl->pPciIoProto->Pci.Read(pHrImpl->pPciIoProto, EfiPciIoWidthUint32, 0, 1, &curPciId);
    if (EFI_ERROR(status)) {
      DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: Pci.Read failed, status=%r\n", status));
      continue;
    }

    status = EFI_SUCCESS;
    break;
  } // end of search for the HR

  if (EFI_ERROR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: PCI device with bdf = 0x%x,0x%x,0x%x is not found!, status=%r\n",
      PcieBdf.Bus,
      PcieBdf.Device,
      PcieBdf.Function,
      status
      ));
    goto free_hr_impl;
  }


  // Get the PCI Command options that are supported by this controller.
  status = pHrImpl->pPciIoProto->Attributes(
                                   pHrImpl->pPciIoProto,
                                   EfiPciIoAttributeOperationSupported,
                                   0,
                                   &attributes
                                   );
  if (EFI_ERROR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: Attributes get is failed, status=%r\n", status));
    goto free_hr_impl;
  }

  // Set the PCI Command options to enable device memory mapped IO,
  // port IO, and bus mastering.
  // AMI_OVERRIDE_START >>>      
  status = pHrImpl->pPciIoProto->Attributes(
                                   pHrImpl->pPciIoProto,
                                   EfiPciIoAttributeOperationEnable,
                                   attributes & (EFI_PCI_DEVICE_ENABLE | EFI_PCI_IO_ATTRIBUTE_DUAL_ADDRESS_CYCLE),
                                   NULL
                                   );
  // AMI_OVERRIDE_END <<<    
  if (EFI_ERROR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: Attributes set failed, status=%r\n", status));
    goto free_hr_impl;
  }

  // Force power the TBT
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: Force power the TBT\n"));
#endif
  if (ForcePwrFunc != NULL) {
    status = ForcePwrFunc(pHrImpl->pPciIoProto, TRUE);
    if (TBT_STATUS_ERR(status)) {
      DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: Could not perform device %x force pwr, status=%d\n", curPciId, status));
      goto free_hr_impl;
    }
  }
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: Force powered device %x\n", curPciId));
#endif
  pHrImpl->ForcePwrFunc = ForcePwrFunc;

  Crc32cInit();

  // Initiate DMA and config it
  pHrImpl->pDma = TbtNvmDrvDmaCtor(pHrImpl->pPciIoProto);
  if (!pHrImpl->pDma) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: Could not init DMA for device %x\n", curPciId));
#endif
    goto free_hr_impl;
  }

  // Send driver ready
  dataHolder = pHrImpl->pDma->ReadMmio(pHrImpl->pDma, TBT_ARC_DEBUG_REG_MMIO_OFFSET);
  if ((dataHolder & TBT_EE_ARC_EN_BIT_OFFSET) ^ (dataHolder & TBT_EE_ARC_EN_XOR_BIT_OFFSET)) {  // If ARC is enabled
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"Sending driver ready\n"));
#endif
    status = TbtNvmDrvHrSendDrvReady(pHrImpl->pDma);
    if (TBT_STATUS_ERR(status)) {
      DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: Failed to send driver ready, status=%d", status));
      pHrImpl->pDma->DbgPrint(pHrImpl->pDma);
      goto free_dma;
    }
  }

  // Allocate the interface and assign it
  pHr = TbtNvmDrvAllocateMem(sizeof(TBT_HR));
  if (!pHr) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvHrCtor: Could not allocate memory for TBT_HR\n"));
    goto free_dma;
  }
  pHr->Impl = pHrImpl;
  pHr->ReadCioDevReg  = TbtNvmDrvHrReadCioDevReg;
  pHr->WriteCioDevReg = TbtNvmDrvHrWriteCioReg;
  pHr->Dtor           = TbtNvmDrvHrDtor;

  return pHr;

free_dma:
  pHrImpl->pDma->Dtor(pHrImpl->pDma);
free_hr_impl:
  TbtNvmDrvDeAllocateMem(pHrImpl);
  return NULL;
}