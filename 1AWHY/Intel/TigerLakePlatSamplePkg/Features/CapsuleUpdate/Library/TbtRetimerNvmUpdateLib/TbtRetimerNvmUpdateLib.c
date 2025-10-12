/** @file
  TbtRetimerNvmUpdateLib instance to support TBT Retimer firmware update

@copyright
  INTEL CONFIDENTIAL
  Copyright 2019 - 2021 Intel Corporation.

  The source code contained or described herein and all documents related to the
  source code ("Material") are owned by Intel Corporation or its suppliers or
  licensors. Title to the Material remains with Intel Corporation or its suppliers
  and licensors. The Material may contain trade secrets and proprietary and
  confidential information of Intel Corporation and its suppliers and licensors,
  and is protected by worldwide copyright and trade secret laws and treaty
  provisions. No part of the Material may be used, copied, reproduced, modified,
  published, uploaded, posted, transmitted, distributed, or disclosed in any way
  without Intel's prior express written permission.

  No license under any patent, copyright, trade secret or other intellectual
  property right is granted to or conferred upon you by disclosure or delivery
  of the Materials, either expressly, by implication, inducement, estoppel or
  otherwise. Any license under such intellectual property rights must be
  express and approved by Intel in writing.

  Unless otherwise agreed by Intel in writing, you may not remove or alter
  this notice or any other notice embedded in Materials by Intel or
  Intel's suppliers or licensors in any way.

  This file contains a 'Sample Driver' and is licensed as such under the terms
  of your license agreement with Intel or your vendor. This file may be modified
  by the user, subject to the additional terms of the license agreement.

@par Specification Reference:
**/
#include <PiDxe.h>

#include <Library/DebugLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/TcssRetimerNvmUpdateLib.h>

#include "TbtNvmDrvRetimerThruHr.h"
#include "TbtNvmDrvUtils.h"
#include "TbtNvmDrvYflLib.h"

/* YFL Master lane */
CONST USB4_LANE TBT_YFL_MASTER_LANE = FIRST_MASTER_LANE; // To be selected when the adapter A is enabled for YFL
//CONST USB4_LANE TBT_YFL_MASTER_LANE = SECOND_MASTER_LANE; // To be selected when the adapter B is enabled for YFL

/* Target retimer's index on the path */
// To be selected when the adapater has only one retimer or for SOC facing retimer when the adapter has cascading retimers.
CONST RETIMER_INDEX TBT_RETIMER_INDEX = FIRST_RETIMER;
// To be selected when the adapater has cascading retimers and the retimer to be updated is the Connector facing retimer
//CONST RETIMER_INDEX TBT_RETIMER_INDEX = SECOND_RETIMER;

STATIC
TBT_STATUS
TbtNvmDrvReadIECS_9 (
  IN TARGET_DEVICE *DevCom
  )
{
  TBT_STATUS  Status;
  UINT32      ReadData;
  UINT32      AccessCount;

  ASSERT (DevCom != NULL);
  if (DevCom == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }

  AccessCount = 0;

  // Wait for command to be completed
  do {
    Status = DevCom->ReadIecsReg (DevCom, IECS_METADATA_ADDR, 1, &ReadData);
    if (TBT_STATUS_ERR (Status)) {
      DEBUG ((
        DEBUG_ERROR,
        "TbtNvmDrvReadIECS_9: Got an error while reading from IECS_9 register, Status - %d, AccessCount = %d. Exiting...\n",
        Status,
        AccessCount
        ));

      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
    AccessCount++;
  } while (AccessCount < TBT_TOTAL_OF_ACCESSES_TO_IECS_CMD_UNTIL_TIMEOUT);

  DEBUG ((DEBUG_INFO, "TbtNvmDrvReadIECS_9: AccessCount = %d, ReadData = %x\n", AccessCount, ReadData));
  return TBT_STATUS_SUCCESS;
}

/**
  Waits for completion of IECS command by polling the IECS CMD remote register

  @param[in] DevCom Pointer to the device interface
  @param[in] Cmd IECS CMD which was send

  @retval TBT_STATUS_SUCCESS Command was successfully sent
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR A device error has occured.
  @retval TBT_STATUS_RETRY LC reported error, the command might be retried
**/
STATIC
TBT_STATUS
TbtNvmDrvWaitForIecsCmdCpl (
  IN TARGET_DEVICE *DevCom,
  UINT32           Cmd
  )
{
  TBT_STATUS  Status;
  UINT32      ReadData;
  UINT32      AccessCount;

  ASSERT (DevCom != NULL);
  ASSERT (Cmd != 0);

  if (DevCom == NULL || Cmd == 0) {
    return TBT_STATUS_INVALID_PARAM;
  }
  AccessCount = 0;
  DEBUG ((DEBUG_INFO, "TbtNvmDrvWaitForIecsCmdCpl: Called.\n"));

  // Wait for command to be completed
  do {
    DEBUG ((DEBUG_INFO, "TbtNvmDrvWaitForIecsCmdCpl: Check reg for completion\n"));
    // Bypass the completion check for IECS_USUP_CMD,
    // because the operation kills the SBTx from the retimer side,
    // so it is most likely that we will not get response for this command
    // which still need to be considered as a success.
    if ((Cmd == IECS_USUP_CMD) && (AccessCount == 10)) {
      break;
    }
    Status = DevCom->ReadIecsReg (DevCom, IECS_CMD_ADDR, 1, &ReadData);
    if (TBT_STATUS_ERR (Status)) {
      DEBUG ((DEBUG_ERROR, "TbtNvmDrvWaitForIecsCmdCpl: Got an error while reading from IECS_CMD register, Status - %d, AccessCount = %d, Cmd = %x. Exiting...\n", Status, AccessCount, Cmd));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
    AccessCount++;
  } while ((ReadData == Cmd) && (AccessCount < TBT_TOTAL_OF_ACCESSES_TO_IECS_CMD_UNTIL_TIMEOUT));

  if (ReadData == Cmd) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvWaitForIecsCmdCpl: Remote IECS CMD is timeouted. AccessCount = %d, ReadData = %x Exiting...\n", AccessCount, ReadData));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  if (ReadData == IECS_USB4_CMD_NOTSUPPORTED) {  // !CMD (command not supported)
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvWaitForIecsCmdCpl: Command not supported. AccessCount = %d, ReadData = %x, Cmd = %x\n", AccessCount, ReadData, Cmd));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  if (ReadData == IECS_USB4_CMD_ERR) { // ERR
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvWaitForIecsCmdCpl: Got error from remote LC while performing command = %x, AccessCount = %d, ReadData = %x\n", Cmd, AccessCount, ReadData));

    TbtNvmDrvReadIECS_9(DevCom);
    return TBT_STATUS_RETRY;
  }

  return TBT_STATUS_SUCCESS;
}

/**
  Sends IECS command and waits for completion.

  @param[in] DevCom Pointer to the device interface
  @param[in] Cmd IECS CMD to send
  @param[in] ResponseRequired Is response required

  @retval TBT_STATUS_SUCCESS Command was successfully sent
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR A device error has occured.
  @retval TBT_STATUS_RETRY LC reported error, the command might be retried

**/
TBT_STATUS
TbtNvmDrvSendCmd (
  IN TARGET_DEVICE *DevCom,
  UINT32           Cmd,
  BOOLEAN          ResponseRequired
  )
{
  TBT_STATUS       Status;

  DEBUG ((DEBUG_VERBOSE, "Sending CMD 0x%x\n", Cmd));

  Status = DevCom->WriteIecsReg (DevCom, IECS_CMD_ADDR, &Cmd, 1);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvSendCmd: Fail to write to IECS CMD reg, Status = %d.\n", Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  if (!ResponseRequired) {
    return TBT_STATUS_SUCCESS;
  }

  // Wait for command to be completed
  Status = TbtNvmDrvWaitForIecsCmdCpl(DevCom, Cmd);
  return Status;
}

/**
  Writes data block to the target device's NVM

  @param[in] DevCom Pointer to the device interface
  @param[in] Data to send
  @param[in] Length data length in DW

  @retval TBT_STATUS_SUCCESS Command was successfully sent
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR A device error has occured.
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
  TBT_STATUS Status;

  ASSERT(DevCom != NULL);
  ASSERT(Length <= TBT_NVM_MAX_DWS_TO_WRITE);
  ASSERT(Length > 0);
  ASSERT(Data != NULL);
  if ((DevCom == NULL) || (Length == 0) || (Length > TBT_NVM_MAX_DWS_TO_WRITE) || (Data == NULL)) {
    return TBT_STATUS_INVALID_PARAM;
  }

  DEBUG ((DEBUG_VERBOSE, "Writing block with length - 0x%x\n", Length));

  // Write data
  Status = DevCom->WriteIecsReg (DevCom, IECS_MSG_OUT_RDATA, Data, Length);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvDeviceWrBlk: ERROR! The data to REMOTE_WDATA register wasn't written. Status - %d. Exiting...\n", Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  // Send the command
  Status = TbtNvmDrvSendCmd (DevCom, IECS_BLKW_CMD, TRUE);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvDeviceWrBlk: ERROR! Sending IECS_BLKW_CMD command failed. Status - %d. Exiting...\n", Status));
  }
  DEBUG ((DEBUG_VERBOSE, "Finished writing block with length - 0x%x. Status - %d\n", Length, Status));
  return Status;
}

/**
  Writes offset in the NVM, to start from it

  @param[in] DevCom Pointer to the device interface
  @param[in] OffsetInDW in NVM in DW resolution

  @retval TBT_STATUS_SUCCESS Command was successfully sent
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR A device error has occured.
  @retval TBT_STATUS_RETRY LC reported error, the command might be retried
**/
STATIC
TBT_STATUS
TbtNvmDrvDeviceWrOffset (
  IN TARGET_DEVICE *DevCom,
  IN UINT32 OffsetInDW
  )
{
  TBT_STATUS         Status;
  UINT32             OffsetInB;

  ASSERT(DevCom != NULL);
  if (DevCom == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }

  DEBUG ((DEBUG_VERBOSE, "Write device OffsetInDW - 0x%x\n", OffsetInDW));

  OffsetInB = OffsetInDW << 2;

  // Write data
  Status = DevCom->WriteIecsReg (DevCom, IECS_METADATA_ADDR, &OffsetInB, 1);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvDeviceWrOffset: ERROR! Writing data to IECS_METADATA_ADDR register failed. Status - %d. Exiting...\n", Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  // Send the command
  Status = TbtNvmDrvSendCmd (DevCom, IECS_BOPS_CMD, TRUE);
  DEBUG ((DEBUG_VERBOSE, "Finished writing device OffsetInDW - 0x%x (%d)\n", OffsetInDW, Status));
  return Status;
}

/**
  Initiate Auth at the device, wait for it to complete and check the status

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
  UINT32            ReadData;
  TBT_STATUS        Status;
  UINT32            WriteData;
  RETIMER_THRU_HR *pRetimer; // = (RETIMER_THRU_HR *)DevCom->Impl;

  DEBUG ((DEBUG_INFO, "Sending Auth command\n"));

  WriteData = 0;
  pRetimer = (RETIMER_THRU_HR *)DevCom->Impl;
  Status = DevCom->WriteIecsReg (DevCom, IECS_METADATA_ADDR, &WriteData, 1); // Turn Auth on
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvDeviceExecAuth: Got an error while writing to IECS_DATA register, status - %d. Exiting...\n", Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  WriteData = IECS_AUTH_CMD;
  Status = DevCom->WriteIecsReg (DevCom, IECS_CMD_ADDR, &WriteData, 1); // Send Auth command
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvDeviceExecAuth: Got an error while writing to IECS_CMD register, status - %d. Exiting...\n", Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  DEBUG ((DEBUG_INFO,
          "Waiting %d seconds for authentication to complete...\n",
          TBT_TIME_TO_WAIT_FOR_AUTH_US / 1000000));
  gBS->Stall (TBT_TIME_TO_WAIT_FOR_AUTH_US);

  DevCom->IndicateState (DevCom, AFTER_AUTH);

  // Enumerate retimers on a path to the target retimer
  Status = SendEnumCmd (pRetimer);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvDeviceExecAuth: The retimer could not enumerate, status %d. Exiting...\n", Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  Status = TbtNvmDrvWaitForIecsCmdCpl (DevCom, IECS_AUTH_CMD);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR,
            "TbtNvmDrvDeviceExecAuth: Authentication failed!!! status from LC - %d. Exiting...\n",
            Status));

  Status = DevCom->ReadIecsReg (DevCom, IECS_METADATA_ADDR, 1, &ReadData);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR,
            "TbtNvmDrvDeviceExecAuth: Got an error while reading from IECS_DATA register, status - %d. Exiting...\n",
            Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvDeviceExecAuth: Auth has failed with metadata = %x. Exiting...\n", ReadData));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  DEBUG ((DEBUG_INFO, "TbtNvmDrvDeviceExecAuth: Auth has succeeded!!!\n"));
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
  TBT_STATUS Status;

  ASSERT (DevCom != NULL);
  if (DevCom == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }

  DEBUG ((DEBUG_INFO, "Reading DW from NVM, offset 0x%x\n", Offset));

  // Write Offset to IECS_DATA register
  Status = DevCom->WriteIecsReg (DevCom, IECS_METADATA_ADDR, &Offset, 1);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtDrvReadDwFromNvm: ERROR! Writing data to IECS_METADATA_ADDR register failed. Status - %d. Exiting...\n", Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  // Send the command
  Status = TbtNvmDrvSendCmd (DevCom, IECS_AFRR_CMD, TRUE);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtDrvReadDwFromNvm: ERROR! Sending command IECS_AFRR_CMD failed. Status - %d. Exiting...\n", Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  // Read data from MSG_OUT
  Status = DevCom->ReadIecsReg (DevCom, IECS_MSG_OUT_RDATA, (DataLength<16?DataLength:16), RdData);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtDrvReadDwFromNvm: ERROR! Failed to read data from IECS_DATA register. Status - %d. Exiting...\n", Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  DEBUG ((DEBUG_INFO, "Finished reading DW from NVM offset - 0x%x\n", Offset));

  return TBT_STATUS_SUCCESS;
}

STATIC
EFI_STATUS
TbtDrvReadDromRevisionFields (
   IN TARGET_DEVICE *DevCom
)
{
  TBT_STATUS Status;
  UINT32 DromOffset, DWData;

  if (DevCom == NULL) {
     return EFI_INVALID_PARAMETER;
  }

  DWData = 0;

  // Read the DROM section address.
  Status = TbtDrvReadDwFromNvm (DevCom,0x10c, 1 /* in DWs */, &DromOffset); // We read from 0x10c and not from 0x10e because the address needs to be DWORD aligned
  if (TBT_STATUS_ERR (Status)) {
     DEBUG ((DEBUG_ERROR, "TbtDrvReadDromRevisionFields: ERROR! Couldn't read from NVM offset 0x10c. Status %d\n", Status));
     return EFI_DEVICE_ERROR;
  }
  DromOffset = DromOffset>>16; //Remove the first 2 unneeded bytes

  Status = TbtDrvReadDwFromNvm (DevCom, DromOffset, 1 /* in DWs */, &DWData);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtDrvReadDromRevisionFields: ERROR! Couldn't read from NVM offset 0x%0x. Status %d\n", DromOffset, Status));
    return EFI_DEVICE_ERROR;
  }
  if ((DWData&0xFF) == 0x01) {// 0x01 marks a simplified DROM layout, otherwise it's CRC8 value of TBT3 DROM Identification section
    DromOffset += TBT_SIMPLIFIED_DROM_MODEL_REVISION_OFFSET; // Ajusting offset to ModelRevision & NVMRevision

    Status = TbtDrvReadDwFromNvm (DevCom, DromOffset, 1 /* in DWs */, &DWData);
    if (TBT_STATUS_ERR (Status)) {
       DEBUG ((DEBUG_ERROR, "TbtDrvReadDromRevisionFields: ERROR! Couldn't read from NVM offset 0x%0x. Status %d\n", DromOffset, Status));
       return EFI_DEVICE_ERROR;
    }

    DWData = DWData>>8;
  } else {
    DromOffset += TBT_TBT3_DROM_MODEL_REVISION_OFFSET; // Ajusting offset to ModelRevision & NVMRevision

    Status = TbtDrvReadDwFromNvm (DevCom, DromOffset, 1 /* in DWs */, &DWData);
    if (TBT_STATUS_ERR (Status)) {
      DEBUG ((DEBUG_ERROR, "TbtDrvReadDromRevisionFields: ERROR! Couldn't read from NVM offset 0x%0x. Status %d\n", DromOffset, Status));
      return EFI_DEVICE_ERROR;
    }

  }

  DEBUG ((DEBUG_INFO, "Model revision : 0x%02x\n", DWData & 0xFF));
  DWData = DWData>>8;
  DEBUG ((DEBUG_INFO, "NVM revision : 0x%02x\n", DWData & 0xFF));

  return EFI_SUCCESS;
}

/** Reads NVM version from the target device

  @param[in]  DevCom Pointer to the device interface
  @param[out] Pointer where to put the read version

  @retval EFI_INVALID_PARAMETER
  @retval EFI_DEVICE_ERROR
  @retval EFI_SUCCESS

**/
EFI_STATUS
TbtDrvReadNvmVersion (
  IN TARGET_DEVICE *DevCom,
  OUT UINT32       *Version
  )
{
  TBT_STATUS       Status;

  ASSERT (DevCom != NULL);
  if (DevCom == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  DEBUG ((DEBUG_INFO, "Reading nvm version\n"));

  Status = TbtDrvReadDwFromNvm (DevCom, TBT_NVM_VERSION_OFFSET_DW << 2, 1 /* in DWs */, Version);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtDrvReadNvmVersion: ERROR! Couldn't read from NVM. Status %d\n", Status));
    return EFI_DEVICE_ERROR;
  }

  DEBUG ((DEBUG_INFO, "Finished reading NVM version - 0x%x\n", *Version));

  return EFI_SUCCESS;
}

/**
  Create and initialize the required data structure to access a Retimer device.
  Besides, set up a communication with it if needed.

  @param[in]   DevAddress         The address info of target Retimer device.
  @param[out]  RetimerDevice      Pointer to a Retimer device instance corresponding to DevAddress.

  @retval EFI_SUCCESS             RetimerDevice is created successfully and is ready to accept commands.
  @retval Others                  An error occurred attempting to access the Retimer device.

**/
EFI_STATUS
EFIAPI
CreateRetimerDevInstance (
  IN   RETIMER_DEV_ADDRESS                            *DevAddress,
  OUT  RETIMER_DEV_INSTANCE                           *RetimerDevice
  )
{
  EFI_STATUS           Status;
  TARGET_DEVICE        *Device = NULL;
  PCIE_BDF             PciLocation;
  UINT8                CioLan;

  ASSERT (DevAddress != NULL);
  ASSERT (RetimerDevice != NULL);

  if ((DevAddress == NULL) || (RetimerDevice == NULL)) {
    return EFI_INVALID_PARAMETER;
  }

  DEBUG ((DEBUG_INFO, "Thunderbolt Capsule update for retimers rev 1.7\n"));

  //
  // Initialize device start
  //
  Device = NULL;
  Status = EFI_SUCCESS;

  if (DevAddress->Channel.Port == 0) {
    CioLan = FIRST_MASTER_LANE;
  } else if (DevAddress->Channel.Port == 1) {
    CioLan = SECOND_MASTER_LANE;
  } else {
    return EFI_INVALID_PARAMETER;
  }

  PciLocation.Bus      = DevAddress->Bus;
  PciLocation.Device   = DevAddress->Device;
  PciLocation.Function = DevAddress->Function;
  Device = TbtNvmDrvRetimerThruHrCtor (
             PciLocation,
             CioLan,
             DevAddress->RetimerIndex,
             TbtNvmDrvYflForcePwrFunc
             );

  if (Device == NULL) {
    DEBUG ((DEBUG_ERROR, "Failed to create a device context for the retimer.\n"));
    Status = EFI_DEVICE_ERROR;
  }

  *RetimerDevice = Device;
  return Status;
}

/**
  Release the data structure corresponding to given RetimerDevice.
  Besides, close the communication with it if needed.

  @param[in]  RetimerDevice       Retimer device instance corresponding to DevAddress.

  @retval EFI_SUCCESS             RetimerDevice is released successfully.
  @retval Others                  An error occurred attempting to access the Retimer device.

**/
EFI_STATUS
EFIAPI
DestroyRetimerDevInstance (
  IN  RETIMER_DEV_INSTANCE                            RetimerDevice
  )
{
  TARGET_DEVICE        *Device;

  Device = (TARGET_DEVICE *) RetimerDevice;

  if (Device != NULL) {
    Device->Destroy (Device);
  }

  return EFI_SUCCESS;
}

/**
  Read Retimer NVM FW version on given RetimerDevice.

  Note: Caller is supposed to invoke CreateRetimerDevInstance() first to ensure the data structure
        of RetimerDevice is created properly and the communication to the target device is settled down.
        DestroyRetimerDevInstance() should be invoked after the caller is done with all Reimter accesses.

  @param[in]   RetimerDevice      Retimer device instance corresponding to DevAddress.
  @param[out]  Version            Retimer NVM FW version.

  @retval EFI_SUCCESS             Retimer FW version is successfully get.
  @retval Others                  An error occurred attempting to access the Retimer firmware

**/
EFI_STATUS
EFIAPI
ReadRetimerNvmVersion (
  IN   RETIMER_DEV_INSTANCE                           RetimerDevice,
  OUT  UINT32                                         *Version
  )
{
  EFI_STATUS           Status;
  TARGET_DEVICE        *Device;
  UINT32               RetimerVersion;

  if (Version == NULL) {
    ASSERT (FALSE);
    return EFI_INVALID_PARAMETER;
  }

  RetimerVersion = 0;
  Device = (TARGET_DEVICE *) RetimerDevice;

  Status = TbtDrvReadNvmVersion (Device, &RetimerVersion);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtDrvReadNvmVersion error %r.\n", Status));
    return EFI_DEVICE_ERROR;
  }

  DEBUG ((DEBUG_INFO, "Current NVM version (before mask) is 0x%x\n", RetimerVersion));
  RetimerVersion = RetimerVersion & TBT_NVM_VERSION_MASK;
  DEBUG ((DEBUG_INFO, "Current NVM version (after mask) is 0x%x\n", RetimerVersion));

  *Version = RetimerVersion;
  return EFI_SUCCESS;
}

/**
  Update Retimer NVM Firmware on given RetimerDevice.

  Note: Caller is supposed to invoke CreateRetimerDevInstance() first to ensure the data structure
        of RetimerDevice is created properly and the communication to the target device is settled down.
        DestroyRetimerDevInstance() should be invoked after the caller is done with all Reimter accesses.

  @param[in]  RetimerDevice       Retimer device instance corresponding to DevAddress.
  @param[in]  RetimerImage        Pointer to an image buffer contains Retimer FW to be updated with.
  @param[in]  ImageSize           The size of RetimerImage memory buffer.
  @param[in]  Progress            A function used to report the progress of updating the firmware
                                  device with the new firmware image.
  @param[in]  StartPercentage     The start completion percentage value that may be used to report progress
                                  during the flash write operation. The value is between 1 and 100.
  @param[in]  EndPercentage       The end completion percentage value that may be used to report progress
                                  during the flash write operation.

  @retval EFI_SUCCESS             Retimer Firmware is successfully updated.
  @retval Others                  An error occurred attempting to access the Retimer firmware

**/
EFI_STATUS
EFIAPI
UpdateRetimerNvmFirmware (
  IN  RETIMER_DEV_INSTANCE                           RetimerDevice,
  IN  UINT8                                          *RetimerImage,
  IN  UINTN                                          ImageSize,
  IN  EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS  Progress,          OPTIONAL
  IN  UINTN                                          StartPercentage,
  IN  UINTN                                          EndPercentage
  )
{
  EFI_STATUS           Status;
  UINT32               *BufferPointer;
  TARGET_DEVICE        *Device;
  UINT32               Offset;
  TBT_STATUS           TbtStatus;
  UINT32               RecoveryCount;
  UINT8                writeLength;
  UINTN                DisplayLength;

  ASSERT (RetimerDevice != NULL);
  ASSERT (RetimerImage != NULL);
  ASSERT (EndPercentage > StartPercentage);

  if ((RetimerDevice == NULL) || (RetimerImage == NULL) || (EndPercentage < StartPercentage)) {
    return EFI_INVALID_PARAMETER;
  }

  DisplayLength = EndPercentage - StartPercentage;

  Device = (TARGET_DEVICE *) RetimerDevice;

  BufferPointer = (UINT32 *) RetimerImage;
  ImageSize = (UINT32) ImageSize;
  ImageSize -= (BufferPointer[0] & TBT_NVM_VERSION_MASK);
  BufferPointer += ((BufferPointer[0] & TBT_NVM_VERSION_MASK) / 4); // Point to digital
  ImageSize /= 4;

  for (RecoveryCount = 0; RecoveryCount < TBT_TOTAL_NUM_OF_RECOVERIES_DURING_IMAGE_WRITE; RecoveryCount++) {
    // Write BOPS once at the start
    TbtStatus = TbtNvmDrvDeviceWrOffset (Device, 0x0);
    if (TBT_STATUS_ERR (TbtStatus)) {
      if (TBT_STATUS_FATAL_ERR (TbtStatus)) {
        DEBUG ((DEBUG_ERROR, "Got a FATAL error, exiting...\n"));
        Status = EFI_DEVICE_ERROR;
        goto finish_set_image;
      }
      continue;  // retry image write from the start
    }

    for (Offset = 0; Offset < ImageSize; Offset += TBT_NVM_MAX_DWS_TO_WRITE) {
      if ((Progress != NULL) & (DisplayLength > 0) && ((Offset & 0xFF) == 0)) {
        //
        // Display current progress
        //
        Progress (StartPercentage + ((Offset * (DisplayLength)) / ImageSize));
      }
      writeLength = (ImageSize - Offset) >= TBT_NVM_MAX_DWS_TO_WRITE ? TBT_NVM_MAX_DWS_TO_WRITE :
        (UINT8)(ImageSize - Offset);

      if ((Offset & 0xFF) == 0) {
        DEBUG ((DEBUG_INFO, "Writing offset - 0x%x\n", Offset));
      }

      TbtStatus = TbtNvmDrvDeviceWrBlk (Device, BufferPointer + Offset, writeLength);
      if (TBT_STATUS_ERR (TbtStatus)) {
        if (TBT_STATUS_FATAL_ERR (TbtStatus)) {
          DEBUG ((DEBUG_ERROR, "Got a FATAL error, exiting...\n"));
          Status = EFI_DEVICE_ERROR;
          goto finish_set_image;
        }
        break;  // retry image write from the start
                // TODO more fine tuned recovery is possible
      }
    }

    if (!TBT_STATUS_ERR (TbtStatus)) {  // If got here without errors => Success
      DEBUG ((DEBUG_INFO, "Image write is done!!!\n"));
      Status = EFI_SUCCESS;
      break;
    }
    else {
      DEBUG ((DEBUG_ERROR, "Got an error while writing the image. As a recovery, starting again\n"));
    }
  }
  if (RecoveryCount >= TBT_TOTAL_NUM_OF_RECOVERIES_DURING_IMAGE_WRITE) {
    DEBUG ((DEBUG_ERROR, "Image write wasn't successefull due to a device error\n"));
    Status = EFI_DEVICE_ERROR;
    goto finish_set_image;
  }

  TbtStatus = TbtNvmDrvDeviceExecAuth (Device);
  if (TBT_STATUS_ERR (TbtStatus)) {
    Status = EFI_DEVICE_ERROR;
    goto finish_set_image;
  }

  DEBUG ((DEBUG_INFO, "Image was updated successfully and passed the authentication.\n"));

  Status = EFI_SUCCESS;

finish_set_image:

  if (Progress != NULL) {
    Progress (EndPercentage);
  }

  return Status;
}
