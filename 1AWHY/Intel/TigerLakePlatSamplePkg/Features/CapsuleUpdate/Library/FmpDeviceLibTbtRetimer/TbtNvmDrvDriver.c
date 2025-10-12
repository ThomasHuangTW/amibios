/** @file
Implements the Driver.
It's responsibilities:
-- Implement UEFI interface to the program.
-- Execute common NVM update flow.
-- Release all the acquired resources

@copyright
INTEL CONFIDENTIAL
Copyright (C) 2016-2020 Intel Corp. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, is subject to the license provided with the code,
provided that the following conditions (in addition to any in the attendant license) are met:

- Redistributions must comply with all license terms from Intel and reproduce the above copyright notice,
this list of conditions and the following disclaimer within the code or in documentation
and/or other materials provided with the redistributed content.

- Neither the name of Intel Corp. nor the names of its
contributors may be used to endorse or promote products derived from this
software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS ``AS IS''
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL Intel Corp. OR THE CONTRIBUTORS
BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.

**/
#include "TbtNvmDrvDriver.h"
#include <Protocol/FirmwareManagement.h>
#include <Library/UefiBootServicesTableLib.h>
#ifdef DEBUG_MODE
  #include <Library/UefiRuntimeServicesTableLib.h>
#endif

#define IECS_CMD_ADDR       8
#define IECS_METADATA_ADDR  9
#define IECS_MSG_OUT_RDATA 18

/// The commands below are 4cc encoded
#define IECS_BOPS_CMD 0x53504f42 /* NVM_SET_OFFSET */
#define IECS_BLKW_CMD 0x574b4c42 /* NVM_BLOCK_WRITE */
#define IECS_AUTH_CMD 0x48545541 /* NVM_AUTH_WRITE */
#define IECS_PCYC_CMD 0x43594350 /* ? Not in CIO spec */
#define IECS_AFRR_CMD 0x52524641 /* NVM_READ */

// 4cc error indications
#define IECS_USB4_CMD_NOTSUPPORTED 0x444D4321
#define IECS_USB4_CMD_ERR          0x20525245

#define TBT_IECS_CMD_USUP             0x50555355 /* UNSET_INBOUND_LSTX */ /* WA to mitigate no response issue */ 

/// This is number of accesses to remote IECS CMD before declaring timeout
#define TBT_TOTAL_OF_ACCESSES_TO_IECS_CMD_UNTIL_TIMEOUT 300

#define TBT_NVM_MAX_DWS_TO_WRITE 16

#define TBT_TOTAL_NUM_OF_RECOVERIES_DURING_IMAGE_WRITE 1

/// Success status from LC
#define TBT_AUTH_SUCCCESS 1

#define TBT_NVM_VERSION_OFFSET_DW 2

#define TBT_TIME_TO_WAIT_FOR_AUTH_US 1000 * 1000 * 5              // 5s

#define TBT_NVM_VERSION_MASK MASK(23, 0)

/// These macros are used to find the driver context struct between calls to FMP functions, implemented in this driver
#define TBT_SIGNATURE SIGNATURE_32( 'i', 't', 'b', 't' )
#define TBT_DRV_CTXT_FROM_FMP(a) CR( a, DRIVER_CTXT, Fmp, TBT_SIGNATURE )

/// Offset in DROM to Model Revison fields
#define TBT_TBT3_DROM_MODEL_REVISION_OFFSET 0x14
#define TBT_SIMPLIFIED_DROM_MODEL_REVISION_OFFSET 0x4 // It is actually at offset 0x5 but we need to read from DWORD aligned address.

/// Structure to keep things between FMP functions calls
typedef struct _DRIVER_CTXT {
  UINTN                             Signature;
  EFI_FIRMWARE_MANAGEMENT_PROTOCOL  Fmp;
  TARGET_DEVICE                     *Device;        /// Device to update
  EFI_GUID                          Guid;           /// The driver guid
  EFI_HANDLE                        Handle;
  BOOLEAN                           SetImageIsDone; /// Indicates whether image update is already done
} DRIVER_CTXT;

typedef struct VENDOR_MODEL_NAME {
  CHAR16 *VendorName;
  CHAR16 *ModelName;
} VENDOR_MODEL_NAME;


STATIC
TBT_STATUS
TbtNvmDrvReadIECS_9 (
  IN TARGET_DEVICE *DevCom
  )
{
  ASSERT(DevCom != NULL);
  if (DevCom == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }
  TBT_STATUS  status;
  UINT32      rdata;
  UINT32      accessCnt = 0;
  // Wait for command to be completed
  do {
    status = DevCom->ReadIecsReg(DevCom, IECS_METADATA_ADDR, 1, &rdata);
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvReadIECS_9: Got an error while reading from IECS_9 register, status - %d, accessCnt = %d. Exiting...\n", status, accessCnt));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
    accessCnt++;
  } while (accessCnt < TBT_TOTAL_OF_ACCESSES_TO_IECS_CMD_UNTIL_TIMEOUT);
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"TbtNvmDrvReadIECS_9: accessCnt = %d, rdata = %x\n", accessCnt, rdata));
#endif
  return TBT_STATUS_SUCCESS;
}


/** Waits for completion of IECS command by polling the IECS CMD remote register

  @param[in] DevCom Pointer to the device interface
  @param[in] Cmd IECS CMD which was send

  @retval TBT_STATUS_SUCCESS Command was successefully send
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR A device error has accured.
  @retval TBT_STATUS_RETRY LC reported error, the command might be retried
**/
STATIC
TBT_STATUS
TbtNvmDrvWaitForIecsCmdCpl (
  IN TARGET_DEVICE *DevCom,
  UINT32           Cmd
  )
{
  ASSERT(DevCom != NULL);
  ASSERT(Cmd != 0);
  if (DevCom == NULL || Cmd == 0) {
    return TBT_STATUS_INVALID_PARAM;
  }
  TBT_STATUS  status;
  UINT32      rdata;
  UINT32      accessCnt = 0;
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"TbtNvmDrvWaitForIecsCmdCpl: Called.\n"));
#endif
  // Wait for command to be completed
  do {
#ifdef DEBUG_MODE
	DEBUG((DEBUG_INFO,"TbtNvmDrvWaitForIecsCmdCpl: Check reg for completion\n"));
#endif
    if ((Cmd == TBT_IECS_CMD_USUP) && (accessCnt == 10)) {
      break;
    }

    status = DevCom->ReadIecsReg(DevCom, IECS_CMD_ADDR, 1, &rdata);
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvWaitForIecsCmdCpl: Got an error while reading from IECS_CMD register, status - %d, accessCnt = %d, Cmd = %x. Exiting...\n", status, accessCnt, Cmd));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }

    accessCnt++;
  } while (rdata == Cmd && accessCnt < TBT_TOTAL_OF_ACCESSES_TO_IECS_CMD_UNTIL_TIMEOUT);

  if (rdata == Cmd) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvWaitForIecsCmdCpl: Remote IECS CMD is timeouted. accessCnt = %d, rdata = %x Exiting...\n", accessCnt, rdata));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  if (rdata == IECS_USB4_CMD_NOTSUPPORTED) {  // !CMD (command not supported)
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvWaitForIecsCmdCpl: Command not supported. accessCnt = %d, rdata = %x, Cmd = %x\n", accessCnt, rdata, Cmd));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  if (rdata == IECS_USB4_CMD_ERR) {   // ERR
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvWaitForIecsCmdCpl: Got error from remote LC while writing the block. accessCnt = %d, rdata = %x, Cmd = %x\n", accessCnt, rdata, Cmd));
#endif
    TbtNvmDrvReadIECS_9(DevCom);
    return TBT_STATUS_RETRY;
  }
  return TBT_STATUS_SUCCESS;
}

/** Sends IECS command and waits for completion.

  @param[in] DevCom Pointer to the device interface
  @param[in] Cmd IECS CMD to send
  @param[in] ResponseRequired Is response required

  @retval TBT_STATUS_SUCCESS Command was successefully send
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR A device error has accured.
  @retval TBT_STATUS_RETRY LC reported error, the command might be retried

**/
TBT_STATUS
TbtNvmDrvSendCmd (
  IN TARGET_DEVICE *DevCom,
  UINT32           Cmd,
  BOOLEAN          ResponseRequired
  )
{
	TBT_STATUS status;
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"Sending CMD 0x%x\n", Cmd));
#endif
  // Write command
  status = DevCom->WriteIecsReg(DevCom, IECS_CMD_ADDR, &Cmd, 1);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvSendCmd: Fail to write to IECS CMD reg, Status = %d.\n", status));
    DEBUG((DEBUG_INFO,"                  Command was 0x%x. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  
  if (!ResponseRequired) {
    return TBT_STATUS_SUCCESS;
  }

  // Wait for command to be completed
  status = TbtNvmDrvWaitForIecsCmdCpl(DevCom, Cmd);
  return status;
}

/** Writes data block to the target device's NVM

  @param[in] DevCom Pointer to the device interface
  @param[in] Data to send
  @param[in] Length data length in DW

  @retval TBT_STATUS_SUCCESS Command was successefully send
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR A device error has accured.
  @retval TBT_STATUS_RETRY LC reported error, the command might be retried
**/
STATIC
TBT_STATUS
TbtNvmDrvDeviceWrBlk (
  IN TARGET_DEVICE  *DevCom,
  UINT32            *Data,
  UINT8             Length
  )
{
  ASSERT(DevCom != NULL);
  ASSERT(Length <= TBT_NVM_MAX_DWS_TO_WRITE);
  ASSERT(Length > 0);
  ASSERT(Data != NULL);
  TBT_STATUS status;
  if (DevCom == NULL || Length == 0 || Length > TBT_NVM_MAX_DWS_TO_WRITE || Data == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"Writing block with length - 0x%x\n", Length));
#endif
  // Write data
  status = DevCom->WriteIecsReg(DevCom, IECS_MSG_OUT_RDATA, Data, Length);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceWrBlk: ERROR! The data to REMOTE_WDATA register wasn't written. Status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  // Send the command
  status = TbtNvmDrvSendCmd(DevCom, IECS_BLKW_CMD, TRUE);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceWrBlk: ERROR! Sending IECS_BLKW_CMD command failed. Status - %d. Exiting...\n", status));
#endif
  }
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"Finished writing block with length - 0x%x\n", Length));
#endif
  return status;
}

/** Writes offset in the NVM, to start from it

  @param[in] DevCom Pointer to the device interface
  @param[in] Offset in NVM in DW resolution

  @retval TBT_STATUS_SUCCESS Command was successefully send
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR A device error has accured.
  @retval TBT_STATUS_RETRY LC reported error, the command might be retried
**/
STATIC
TBT_STATUS
TbtNvmDrvDeviceWrOffset (
  IN TARGET_DEVICE *DevCom,
  IN UINT32 offsetInDW
  )
{
  ASSERT(DevCom != NULL);
  TBT_STATUS status;
  if (DevCom == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"Write device offsetInDW - 0x%x\n", offsetInDW));
#endif
  UINT32 offsetInB = offsetInDW << 2;
  // Write data
  status = DevCom->WriteIecsReg(DevCom, IECS_METADATA_ADDR, &offsetInB, 1);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceWrBlk: ERROR! The data to IECS_DATA register wasn't written. Status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  // Send the command
  status = TbtNvmDrvSendCmd(DevCom, IECS_BOPS_CMD, TRUE);
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"Finished writing device offsetInDW - 0x%x\n", offsetInDW));
#endif
  return status;
}

/** Initiate Auth at the device, wait for it to complete and check the status

  @param[in] DevCom Pointer to the device interface

  @retval TBT_STATUS_SUCCESS If auth passed
  @retval TBT_STATUS_TIMEOUT If device is not responding
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR On any other communication error
  @retval TBT_STATUS_GENERIC_ERR If auth is failed
**/
STATIC
TBT_STATUS
TbtNvmDrvDeviceExecAuth (
  IN TARGET_DEVICE *DevCom
  )
{
  UINT32 rdata;
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"Sending Auth command\n"));
#endif
  TBT_STATUS status;
  RETIMER_THRU_HR *pRetimer = (RETIMER_THRU_HR *)DevCom->Impl;
  UINT32 wdata = 0x0;
  status = DevCom->WriteIecsReg(DevCom, IECS_METADATA_ADDR, &wdata, 1); // Turn Auth on
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceExecAuth: Got an error while writing to IECS_DATA register, status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  wdata = IECS_AUTH_CMD;
  status = DevCom->WriteIecsReg(DevCom, IECS_CMD_ADDR, &wdata, 1); // Send Auth command
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceExecAuth: Got an error while writing to IECS_CMD register, status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  DEBUG((DEBUG_INFO,"Waiting %d seconds for authentication to complete...\n", TBT_TIME_TO_WAIT_FOR_AUTH_US / 1000000));
  gBS->Stall(TBT_TIME_TO_WAIT_FOR_AUTH_US);


  DevCom->IndicateState(DevCom, AFTER_AUTH);
  
  // Enumerate retimers on a path to the target retimer
  status = SendEnumCmd(pRetimer);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceExecAuth: The retimer could not enumerate, status %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  status = TbtNvmDrvWaitForIecsCmdCpl(DevCom, IECS_AUTH_CMD);
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"Updated NVM Authentication failed!!!\n"));
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceExecAuth: Authentication failed!!! status from LC - %d. Exiting...\n", status));
#endif

    status = DevCom->ReadIecsReg(DevCom, IECS_METADATA_ADDR, 1, &rdata);
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceExecAuth: Got an error while reading from IECS_DATA register, status - %d. Exiting...\n", status));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceExecAuth: Auth has failed with metadata = %x. Exiting...\n", rdata));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"TbtNvmDrvDeviceExecAuth: Auth is succeeded!\n"));
#endif
  return TBT_STATUS_SUCCESS;
}

STATIC
TBT_STATUS
TbtDrvReadDwFromNvm (
  IN TARGET_DEVICE  *DevCom,
  IN UINT32         Offset,
  IN UINT32         DataLength,
  OUT UINT32        *RdData
  )
{
  if (DevCom == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }
  TBT_STATUS status;
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"Reading DW from NVM, offset 0x%x\n", Offset));
#endif
  // Write Offset to IECS_DATA register
  status = DevCom->WriteIecsReg(DevCom, IECS_METADATA_ADDR, &Offset, 1);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtDrvReadDwFromNvm: ERROR! The data to IECS_DATA register wasn't written. Status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  // Send the command
  status = TbtNvmDrvSendCmd(DevCom, IECS_AFRR_CMD, TRUE);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtDrvReadDwFromNvm: ERROR! The command wasn't send. Status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  // Read data from MSG_OUT
  status = DevCom->ReadIecsReg(DevCom, IECS_MSG_OUT_RDATA, (DataLength<16?DataLength:16), RdData);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtDrvReadDwFromNvm: ERROR! The read from RDATA has failed. Status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"Finished reading DW from NVM offset - 0x%x\n", Offset));
#endif
  return TBT_STATUS_SUCCESS;
}

STATIC
EFI_STATUS
TbtDrvReadDromRevisionFields (
   IN TARGET_DEVICE *DevCom
)
{
	
   if (DevCom == NULL) {
      return EFI_INVALID_PARAMETER;
   }
   TBT_STATUS status;
   UINT32 dromOffset, DWData = 0;
  
   // Read the DROM section address.
   status = TbtDrvReadDwFromNvm(DevCom,0x10c, 1 /* in DWs */, &dromOffset); // We read from 0x10c and not from 0x10e becasue the address needs to be DWORD aligned
   if (TBT_STATUS_ERR(status)) {
      DEBUG((DEBUG_INFO,"TbtDrvReadVendorModelName: ERROR! Couldn't read from NVM. Status %d\n", status));
      return EFI_DEVICE_ERROR;
   }
   dromOffset = dromOffset>>16; //Remove the first 2 unneeded bytes

   status = TbtDrvReadDwFromNvm(DevCom, dromOffset, 1 /* in DWs */, &DWData);
   if (TBT_STATUS_ERR(status)) {
      DEBUG((DEBUG_INFO,"TbtDrvReadVendorModelName: ERROR! Couldn't read from NVM. Status %d\n", status));
      return EFI_DEVICE_ERROR;
   }
   if ((DWData&0xFF) == 0x01) {// 0x01 marks a simplefied DROM layout, otherwise it's CRC8 value of TBT3 DROM Identification section
 	  dromOffset += TBT_SIMPLIFIED_DROM_MODEL_REVISION_OFFSET; // Ajusting offset to ModelRevision & NVMRevision

      status = TbtDrvReadDwFromNvm(DevCom, dromOffset, 1 /* in DWs */, &DWData);
      if (TBT_STATUS_ERR(status)) {
         DEBUG((DEBUG_INFO,"TbtDrvReadVendorModelName: ERROR! Couldn't read from NVM. Status %d\n", status));
         return EFI_DEVICE_ERROR;
      }

      DWData = DWData>>8;
   }
   else {
	  dromOffset += TBT_TBT3_DROM_MODEL_REVISION_OFFSET; // Ajusting offset to ModelRevision & NVMRevision

      status = TbtDrvReadDwFromNvm(DevCom, dromOffset, 1 /* in DWs */, &DWData);
      if (TBT_STATUS_ERR(status)) {
         DEBUG((DEBUG_INFO,"TbtDrvReadVendorModelName: ERROR! Couldn't read from NVM. Status %d\n", status));
         return EFI_DEVICE_ERROR;
      }

   }
  
   DEBUG((DEBUG_INFO,"Model revision : 0x%02x\n", DWData & 0xFF));
   DWData = DWData>>8;
   DEBUG((DEBUG_INFO,"NVM revision : 0x%02x\n", DWData & 0xFF));

   return EFI_SUCCESS;
}

/** Reads NVM version from the target device

  @param[in]  DevCom Pointer to the device interface
  @param[out] Pointer where to put the read version

  @retval EFI_INVALID_PARAMETER
  @retval EFI_DEVICE_ERROR
  @retval EFI_SUCCESS

**/
//STATIC  // AMI_OVERRIDE
EFI_STATUS
TbtDrvReadNvmVersion (
  IN TARGET_DEVICE *DevCom,
  OUT UINT32       *Version
  )
{
  if (DevCom == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  TBT_STATUS status;
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"Reading nvm version\n"));
#endif
  status = TbtDrvReadDwFromNvm(DevCom, TBT_NVM_VERSION_OFFSET_DW << 2, 1 /* in DWs */, Version);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtDrvReadNvmVersion: ERROR! Couldn't read from NVM. Status %d\n", status));
#endif
    return EFI_DEVICE_ERROR;
  }
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"Finished reading NVM version - 0x%x\n", *Version));
#endif
  return EFI_SUCCESS;
}

//--------------------------------------------------------------------------------
// FMP protocol implementations

/**
  Retrieves a copy of the current firmware image of the device.

  This function allows a copy of the current firmware image to be created and saved.
  The saved copy could later been used, for example, in firmware image recovery or rollback.

  @param[in]     This            A pointer to the EFI_FIRMWARE_MANAGEMENT_PROTOCOL instance.
  @param[in]     ImageIndex      A unique number identifying the firmware image(s) within the device.
                  The number is between 1 and DescriptorCount.
  @param[in,out] Image           Points to the buffer where the current image is copied to.
  @param[in,out] ImageSize       On entry, points to the size of the buffer pointed to by Image, in bytes.
                  On return, points to the length of the image, in bytes.

  @retval EFI_SUCCESS            The device was successfully updated with the new image.
  @retval EFI_BUFFER_TOO_SMALL   The buffer specified by ImageSize is too small to hold the
                  image. The current buffer size needed to hold the image is returned in ImageSize.
  @retval EFI_INVALID_PARAMETER  The Image was NULL.
  @retval EFI_NOT_FOUND          The current image is not copied to the buffer.
  @retval EFI_UNSUPPORTED        The operation is not supported.
  @retval EFI_SECURITY_VIOLATIO  The operation could not be performed due to an authentication failure.

**/
STATIC
EFI_STATUS
EFIAPI
TbtNvmDrvGetImage (
  IN  EFI_FIRMWARE_MANAGEMENT_PROTOCOL  *This,
  IN  UINT8                             ImageIndex,
  IN  OUT  VOID                         *Image,
  IN  OUT  UINTN                        *ImageSize
  )
{
  return EFI_UNSUPPORTED;
}

/**
  Checks if the firmware image is valid for the device.

  This function allows firmware update application to validate the firmware image without
  invoking the SetImage() first.

  @param[in]  This               A pointer to the EFI_FIRMWARE_MANAGEMENT_PROTOCOL instance.
  @param[in]  ImageIndex         A unique number identifying the firmware image(s) within the device.
  The number is between 1 and DescriptorCount.
  @param[in]  Image              Points to the new image.
  @param[in]  ImageSize          Size of the new image in bytes.
  @param[out] ImageUpdatable     Indicates if the new image is valid for update. It also provides,
                                  if available, additional information if the image is invalid.

  @retval EFI_SUCCESS            The image was successfully checked.
  @retval EFI_INVALID_PARAMETER  The Image was NULL.
  @retval EFI_UNSUPPORTED        The operation is not supported.
  @retval EFI_SECURITY_VIOLATIO  The operation could not be performed due to an authentication failure.

**/
STATIC
EFI_STATUS
EFIAPI
TbtNvmDrvCheckImage (
  IN  EFI_FIRMWARE_MANAGEMENT_PROTOCOL  *This,
  IN  UINT8                             ImageIndex,
  IN  CONST VOID                        *Image,
  IN  UINTN                             ImageSize,
  OUT UINT32                            *ImageUpdatable
  )
{
  return EFI_UNSUPPORTED;
}

/**
  Returns information about the firmware package.

  This function returns package information.

  @param[in]  This                     A pointer to the EFI_FIRMWARE_MANAGEMENT_PROTOCOL instance.
  @param[out] PackageVersion           A version number that represents all the firmware images in the device.
                                       The format is vendor specific and new version must have a greater value
                                       than the old version. If PackageVersion is not supported, the value is
                                       0xFFFFFFFF. A value of 0xFFFFFFFE indicates that package version
                                       comparison is to be performed using PackageVersionName. A value of
                                       0xFFFFFFFD indicates that package version update is in progress.
  @param[out] PackageVersionName       A pointer to a pointer to a null-terminated string representing
                                       the package version name. The buffer is allocated by this function with
                                       AllocatePool(), and it is the caller's responsibility to free it with a
                                       call to FreePool().
  @param[out] PackageVersionNameMaxLen The maximum length of package version name if device supports update of
                                       package version name. A value of 0 indicates the device does not support
                                       update of package version name. Length is the number of Unicode characters,
                                       including the terminating null character.
  @param[out] AttributesSupported      Package attributes that are supported by this device. See 'Package Attribute
                                       Definitions' for possible returned values of this parameter. A value of 1
                                       indicates the attribute is supported and the current setting value is
                                       indicated in AttributesSetting. A value of 0 indicates the attribute is not
                                       supported and the current setting value in AttributesSetting is meaningless.
  @param[out] AttributesSetting        Package attributes. See 'Package Attribute Definitions' for possible returned
                                       values of this parameter

  @retval EFI_SUCCESS                  The package information was successfully returned.
  @retval EFI_UNSUPPORTED              The operation is not supported.

**/
STATIC
EFI_STATUS
EFIAPI
TbtNvmDrvGetPackageInfo (
  IN  EFI_FIRMWARE_MANAGEMENT_PROTOCOL *This,
  OUT UINT32                           *PackageVersion,
  OUT CHAR16                           **PackageVersionName,
  OUT UINT32                           *PackageVersionNameMaxLen,
  OUT UINT64                           *AttributesSupported,
  OUT UINT64                           *AttributesSetting
  )
{
  return EFI_UNSUPPORTED;
}

/**
  Updates information about the firmware package.

  This function updates package information.
  This function returns EFI_UNSUPPORTED if the package information is not updatable.
  VendorCode enables vendor to implement vendor-specific package information update policy.
  Null if the caller did not specify this policy or use the default policy.

  @param[in]  This               A pointer to the EFI_FIRMWARE_MANAGEMENT_PROTOCOL instance.
  @param[in]  Image              Points to the authentication image.
                                 Null if authentication is not required.
  @param[in]  ImageSize          Size of the authentication image in bytes.
                                 0 if authentication is not required.
  @param[in]  VendorCode         This enables vendor to implement vendor-specific firmware
                                 image update policy.
                                 Null indicates the caller did not specify this policy or use
                                 the default policy.
  @param[in]  PackageVersion     The new package version.
  @param[in]  PackageVersionName A pointer to the new null-terminated Unicode string representing
                                 the package version name.
                                 The string length is equal to or less than the value returned in
                                 PackageVersionNameMaxLen.

  @retval EFI_SUCCESS            The device was successfully updated with the new package
                                 information.
  @retval EFI_INVALID_PARAMETER  The PackageVersionName length is longer than the value
                                 returned in PackageVersionNameMaxLen.
  @retval EFI_UNSUPPORTED        The operation is not supported.
  @retval EFI_SECURITY_VIOLATIO  The operation could not be performed due to an authentication failure.

**/
STATIC
EFI_STATUS
EFIAPI
TbtNvmDrvSetPackageInfo (
  IN  EFI_FIRMWARE_MANAGEMENT_PROTOCOL   *This,
  IN  CONST VOID                         *Image,
  IN  UINTN                              ImageSize,
  IN  CONST VOID                         *VendorCode,
  IN  UINT32                             PackageVersion,
  IN  CONST CHAR16                       *PackageVersionName
  )
{
  return EFI_UNSUPPORTED;
}


/**
  Returns information about the current firmware image(s) of the device.

  This function allows a copy of the current firmware image to be created and saved.
  The saved copy could later been used, for example, in firmware image recovery or rollback.

  @param[in]      This               A pointer to the EFI_FIRMWARE_MANAGEMENT_PROTOCOL instance.
  @param[in, out] ImageInfoSize      A pointer to the size, in bytes, of the ImageInfo buffer.
                                     On input, this is the size of the buffer allocated by the caller.
                                     On output, it is the size of the buffer returned by the firmware
                                     if the buffer was large enough, or the size of the buffer needed
                                     to contain the image(s) information if the buffer was too small.
  @param[in, out] ImageInfo          A pointer to the buffer in which firmware places the current image(s)
                                     information. The information is an array of EFI_FIRMWARE_IMAGE_DESCRIPTORs.
  @param[out]     DescriptorVersion  A pointer to the location in which firmware returns the version number
                                     associated with the EFI_FIRMWARE_IMAGE_DESCRIPTOR.
  @param[out]     DescriptorCount    A pointer to the location in which firmware returns the number of
                                     descriptors or firmware images within this device.
  @param[out]     DescriptorSize     A pointer to the location in which firmware returns the size, in bytes,
                                     of an individual EFI_FIRMWARE_IMAGE_DESCRIPTOR.
  @param[out]     PackageVersion     A version number that represents all the firmware images in the device.
                                     The format is vendor specific and new version must have a greater value
                                     than the old version. If PackageVersion is not supported, the value is
                                     0xFFFFFFFF. A value of 0xFFFFFFFE indicates that package version comparison
                                     is to be performed using PackageVersionName. A value of 0xFFFFFFFD indicates
                                     that package version update is in progress.
  @param[out]     PackageVersionName A pointer to a pointer to a null-terminated string representing the
                                     package version name. The buffer is allocated by this function with
                                     AllocatePool(), and it is the caller's responsibility to free it with a call
                                     to FreePool().

  @retval EFI_SUCCESS                The device was successfully updated with the new image.
  @retval EFI_BUFFER_TOO_SMALL       The ImageInfo buffer was too small. The current buffer size
                                     needed to hold the image(s) information is returned in ImageInfoSize.
  @retval EFI_INVALID_PARAMETER      ImageInfoSize is NULL.
  @retval EFI_DEVICE_ERROR           Valid information could not be returned. Possible corrupted image.

**/
STATIC
EFI_STATUS
EFIAPI
TbtNvmDrvGetImageInfo (
  IN EFI_FIRMWARE_MANAGEMENT_PROTOCOL       *This,
  IN OUT    UINTN                           *ImageInfoSize,
  IN OUT    EFI_FIRMWARE_IMAGE_DESCRIPTOR   *ImageInfo,
  OUT       UINT32                          *DescriptorVersion,
  OUT       UINT8                           *DescriptorCount,
  OUT       UINTN                           *DescriptorSize,
  OUT       UINT32                          *PackageVersion,
  OUT       CHAR16                          **PackageVersionName
  )
{
  DRIVER_CTXT *pCtxt;
  EFI_STATUS status;
  UINT32 version;
  TARGET_DEVICE *pDev;


  // Validate input
  if (ImageInfoSize == NULL || This == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  if (*ImageInfoSize < sizeof(EFI_FIRMWARE_IMAGE_DESCRIPTOR)) {
    *ImageInfoSize = sizeof(EFI_FIRMWARE_IMAGE_DESCRIPTOR);
    return EFI_BUFFER_TOO_SMALL;
  }

  if (ImageInfo == NULL ||
    DescriptorVersion == NULL ||
    DescriptorCount == NULL ||
    DescriptorSize == NULL ||
    PackageVersion == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  pCtxt = TBT_DRV_CTXT_FROM_FMP(This);

  *DescriptorCount = 1;              // Currently only one device supported
  *PackageVersion = 0xFFFFFFFF;
  *DescriptorVersion = 1;
  *ImageInfoSize = sizeof(EFI_FIRMWARE_IMAGE_DESCRIPTOR);
  *DescriptorSize = sizeof(EFI_FIRMWARE_IMAGE_DESCRIPTOR);
  ImageInfo->ImageIndex = 1;                      // TODO Change later to support multiple images per device
  pDev = pCtxt->Device;

#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"GetImageInfo is called pDev = %x, pCtxt = %x\n", pDev, pCtxt));
#endif
  ImageInfo->ImageTypeId = pCtxt->Guid;


  status = TbtDrvReadDromRevisionFields(pDev);
  if (EFI_ERROR(status)) {
    return status;
  }
  
  ImageInfo->ImageId = 0;
  status = TbtDrvReadNvmVersion(pDev, &version);
  if (EFI_ERROR(status)) {
    return status;
  }
  version = version & TBT_NVM_VERSION_MASK;
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"TbtNvmDrvGetImageInfo:: SetImageIsDone = %d, ImageInfo->Version=%x\n", pCtxt->SetImageIsDone, ImageInfo->Version));
#endif
  DEBUG((DEBUG_INFO,"Current NVM version is rev2.%02x\n", (version>>16)));
  ImageInfo->Version = version;
  ImageInfo->AttributesSetting = IMAGE_ATTRIBUTE_IMAGE_UPDATABLE | IMAGE_ATTRIBUTE_RESET_REQUIRED;
  /// NOTE: Assumption that GetImageInfo is called again after the SetImage is done.
  /// Therefore need to release resources at the end here
  if (pCtxt->SetImageIsDone == TRUE) {
#ifdef DEBUG_MODE
	DEBUG((DEBUG_INFO,"pDev = %x, pCtxt = %x\n", pDev, pCtxt));
#endif
    
    pDev->Destroy(pDev);
    pCtxt->Device = NULL;
    //TbtNvmDrvDeAllocateMem(pCtxt);
  }
  gBS->Stall(1000 * 1000 * 5);
  return EFI_SUCCESS;
}

/**
  Updates the firmware image of the device.

  This function updates the hardware with the new firmware image.
  This function returns EFI_UNSUPPORTED if the firmware image is not updatable.
  If the firmware image is updatable, the function should perform the following minimal validations
  before proceeding to do the firmware image update.
  - Validate the image authentication if image has attribute
  IMAGE_ATTRIBUTE_AUTHENTICATION_REQUIRED. The function returns
  EFI_SECURITY_VIOLATION if the validation fails.
  - Validate the image is a supported image for this device. The function returns EFI_ABORTED if
  the image is unsupported. The function can optionally provide more detailed information on
  why the image is not a supported image.
  - Validate the data from VendorCode if not null. Image validation must be performed before
  VendorCode data validation. VendorCode data is ignored or considered invalid if image
  validation failed. The function returns EFI_ABORTED if the data is invalid.

  VendorCode enables vendor to implement vendor-specific firmware image update policy. Null if
  the caller did not specify the policy or use the default policy. As an example, vendor can implement
  a policy to allow an option to force a firmware image update when the abort reason is due to the new
  firmware image version is older than the current firmware image version or bad image checksum.
  Sensitive operations such as those wiping the entire firmware image and render the device to be
  non-functional should be encoded in the image itself rather than passed with the VendorCode.
  AbortReason enables vendor to have the option to provide a more detailed description of the abort
  reason to the caller.

  @param[in]  This               A pointer to the EFI_FIRMWARE_MANAGEMENT_PROTOCOL instance.
  @param[in]  ImageIndex         A unique number identifying the firmware image(s) within the device.
                                 The number is between 1 and DescriptorCount.
  @param[in]  Image              Points to the new image.
  @param[in]  ImageSize          Size of the new image in bytes.
  @param[in]  VendorCode         This enables vendor to implement vendor-specific firmware image update policy.
                                 Null indicates the caller did not specify the policy or use the default policy.
  @param[in]  Progress           A function used by the driver to report the progress of the firmware update.
  @param[out] AbortReason        A pointer to a pointer to a null-terminated string providing more
                                 details for the aborted operation. The buffer is allocated by this function
                                 with AllocatePool(), and it is the caller's responsibility to free it with a
                                 call to FreePool().

  @retval EFI_SUCCESS            The device was successfully updated with the new image.
  @retval EFI_ABORTED            The operation is aborted.
  @retval EFI_INVALID_PARAMETER  The Image was NULL.
  @retval EFI_UNSUPPORTED        The operation is not supported.
  @retval EFI_SECURITY_VIOLATIO  The operation could not be performed due to an authentication failure.

**/
STATIC
EFI_STATUS
EFIAPI
TbtNvmDrvSetImage (
  IN  EFI_FIRMWARE_MANAGEMENT_PROTOCOL                 *This,
  IN  UINT8                                            ImageIndex,
  IN  CONST VOID                                       *Image,
  IN  UINTN                                            ImageSize,
  IN  CONST VOID                                       *VendorCode,
  IN  EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS    Progress,
  OUT CHAR16                                           **AbortReason
  )
{
  ASSERT(sizeof(UINT32) == 4);
  ASSERT(ImageIndex == 1);
  DRIVER_CTXT          *pCtxt;
  UINT32               *pBuf = (UINT32 *)Image;
  UINT32               offset;
  TBT_STATUS           status;
  EFI_STATUS           returnStatus;
  UINT32               recovCnt;
  UINT8                writeLength;
  TARGET_DEVICE        *pDev;
  UINT32               digitalOffset;
  UINTN                StartPercentage = 10;

  gBS->Stall(1000 * 1000 * 5);


  if(NULL == pBuf || NULL == This) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvSetImage: Invalid arguments\n"));
    return EFI_INVALID_PARAMETER;
  }

  pCtxt = TBT_DRV_CTXT_FROM_FMP(This);
  pDev = pCtxt->Device;

  ImageSize = (UINT32)ImageSize;
  digitalOffset = pBuf[0] & MASK(23, 0);
  if(digitalOffset >= ImageSize) {
	DEBUG((DEBUG_INFO,"TbtNvmDrvSetImage: Invalid arguments\n"));
    return EFI_INVALID_PARAMETER;
  }
  ImageSize -= digitalOffset;
  pBuf += ((pBuf[0] & MASK(23, 0)) / 4); // Point to digital
  if(ImageSize & 3) {
	DEBUG((DEBUG_INFO,"TbtNvmDrvSetImage: Invalid arguments\n"));
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvSetImage: ImageSize & 3 != 0\n"));
#endif
    return EFI_INVALID_PARAMETER;
  }

  DEBUG((DEBUG_INFO,"\nImage write started (0x%06x bytes to write):\n", ImageSize));
  ImageSize /= 4;
  for (recovCnt = 0; recovCnt < TBT_TOTAL_NUM_OF_RECOVERIES_DURING_IMAGE_WRITE; recovCnt++) {
    // Write BOPS once at the start
    status = TbtNvmDrvDeviceWrOffset(pDev, 0x0);
    if (TBT_STATUS_ERR(status)) {
      if (TBT_STATUS_FATAL_ERR(status)) {
        DEBUG((DEBUG_INFO,"\nGot a FATAL error, exiting...\n"));
        returnStatus = EFI_ABORTED;
        goto finish_set_image;
      }
      continue;  // retry image write from the start
    }
#ifdef DEBUG_MODE
	DEBUG((DEBUG_INFO,"\n -- TbtNvmDrvSetImage: The total data to write is 0x%6x!!!\n", ImageSize));
#endif

    for (offset = 0; offset < ImageSize; offset += TBT_NVM_MAX_DWS_TO_WRITE) {
      if ((offset % 3200) == 0) {
        DEBUG((DEBUG_INFO,"Written so far : 0x%05x bytes\n", offset*4));
	    }
      if ((Progress != NULL) && ((offset & 0xFF) == 0)) {
        //
        // Display current progress
        //
        Progress (StartPercentage + ((offset * (80)) / ImageSize));
      }

	  writeLength = (ImageSize - offset) >= TBT_NVM_MAX_DWS_TO_WRITE ? TBT_NVM_MAX_DWS_TO_WRITE :
        (UINT8)(ImageSize - offset);
#ifdef DEBUG_MODE_FULL
      //DEBUG((DEBUG_INFO,"\n------------------------------------------------------------------------------\n"));
	  if ((offset % 64) == 0)
		DEBUG((DEBUG_INFO,"Writing at offset - 0x%x length of 0x%0x, first reg 0x%04x\n", offset, writeLength, (pBuf + offset)[0]));
#endif
      status = TbtNvmDrvDeviceWrBlk(pDev, pBuf + offset, writeLength);
      if (TBT_STATUS_ERR(status)) {
		    DEBUG((DEBUG_INFO,"\nGot a error at offset 0x%08x!!!!\n", offset));
		    gBS->Stall(5 * 1000 * 1000);
        if (TBT_STATUS_FATAL_ERR(status)) {
         DEBUG((DEBUG_INFO,"\nGot a FATAL error, exiting...\n"));
         returnStatus = EFI_ABORTED;
         goto finish_set_image;
       }
        break;  // retry image write from the start
                // TODO more fine tuned recovery is possible
      }
	  
    }
    if (Progress != NULL) {
      Progress (95);
    }
    if (!TBT_STATUS_ERR(status)) {  // If got here without errors => Success
      DEBUG((DEBUG_INFO,"\nImage write finished.\n"));
      returnStatus = EFI_SUCCESS;
      break;
    }
    else {
      DEBUG((DEBUG_INFO,"\nGot an error while writing the image. As a recovery, starting again\n"));
    }
  }
  if (recovCnt >= TBT_TOTAL_NUM_OF_RECOVERIES_DURING_IMAGE_WRITE) {
    DEBUG((DEBUG_INFO,"\nImage write wasn't successefull due to a device error\n"));
    returnStatus = EFI_ABORTED;
    goto finish_set_image;
  }

  status = TbtNvmDrvDeviceExecAuth(pDev);
  if (TBT_STATUS_ERR(status)) {
    returnStatus = EFI_ABORTED;
    goto finish_set_image;
  }
  DEBUG((DEBUG_INFO,"Image was updated successefully and passed the authentication\n"));

finish_set_image:
  // Destroy connection to the device
  pCtxt->SetImageIsDone = TRUE;

  if (Progress != NULL) {
    Progress (99);
  }

  return returnStatus;
}

// End of FMP protocol implementation
//-----------------------------------------------------------------------------------------------


/** Initializes the driver and install the FMP protocol

  @param[in] Device Pointer to the device interface
  @param[in] Guid

  @retval TBT_STATUS_SUCCESS If auth passed
  @retval TBT_STATUS_TIMEOUT If device is not responding
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR On any other communication error
  @retval TBT_STATUS_GENERIC_ERR If auth is failed
**/
EFI_STATUS TbtNvmDrvInit (
  IN TARGET_DEVICE   *Device,
  IN EFI_GUID        Guid
  )
{
  ASSERT(Device != NULL);
  DRIVER_CTXT *pCtxt = TbtNvmDrvAllocateMem(sizeof(DRIVER_CTXT));
  if (pCtxt == NULL) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvInit: Failed to allocate memory for DRIVER\n"));
    return EFI_OUT_OF_RESOURCES;
  }

  // Driver context fields assigment
  pCtxt->Device = Device;
  pCtxt->Signature = TBT_SIGNATURE;
  pCtxt->Guid = Guid;
  pCtxt->SetImageIsDone = FALSE;
  // FMP protocol assignment
  pCtxt->Fmp.GetImageInfo   = TbtNvmDrvGetImageInfo;
  pCtxt->Fmp.GetImage       = TbtNvmDrvGetImage;
  pCtxt->Fmp.SetImage       = TbtNvmDrvSetImage;
  pCtxt->Fmp.CheckImage     = TbtNvmDrvCheckImage;
  pCtxt->Fmp.GetPackageInfo = TbtNvmDrvGetPackageInfo;
  pCtxt->Fmp.SetPackageInfo = TbtNvmDrvSetPackageInfo;

  // Install the FMP protocol
  EFI_STATUS status = gBS->InstallProtocolInterface(
                             &pCtxt->Handle,
                             &Guid, // AMI_OVERRIDE
                             EFI_NATIVE_INTERFACE,
                             &pCtxt->Fmp
                             );
  if (EFI_ERROR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvInit: failed to install FMP, status=%r\n", status));
    TbtNvmDrvDeAllocateMem(pCtxt);
    return status;
  }
  Device->Handle = pCtxt->Handle; // AMI_OVERRIDE
  return EFI_SUCCESS;
}
