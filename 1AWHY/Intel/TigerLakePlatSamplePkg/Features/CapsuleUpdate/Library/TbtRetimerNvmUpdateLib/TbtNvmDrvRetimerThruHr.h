/** @file
  Declares the interface for TbtNvmDrvRetimerThruHr class.
  This class is in charge of providing the way to access the retimer
  through TBT integrated HR.

@copyright
  INTEL CONFIDENTIAL
  Copyright 2019 - 2020 Intel Corporation.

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

#ifndef TBT_NVM_DRV_RETIMER_THRU_HR_
#define TBT_NVM_DRV_RETIMER_THRU_HR_

#include "TbtNvmDrvUtils.h"
#include "TbtNvmDrvDevice.h"
#include "TbtNvmDrvHr.h"

#define IECS_CMD_ADDR       8
#define IECS_METADATA_ADDR  9
#define IECS_MSG_OUT_RDATA 18

#define TBT_LC_CMD_SUCCESS 0x0

// The commands below are 4cc encoded
#define IECS_BOPS_CMD 0x53504f42 /* NVM_SET_OFFSET */
#define IECS_BLKW_CMD 0x574b4c42 /* NVM_BLOCK_WRITE */
#define IECS_AUTH_CMD 0x48545541 /* NVM_AUTH_WRITE */
#define IECS_AFRR_CMD 0x52524641 /* NVM_READ */
#define IECS_LSUP_CMD 0x5055534c /* SET_INBOUND_SBTX */
#define IECS_USUP_CMD 0x50555355 /* UNSET_INBOUND_SBTX */
#define IECS_ENUM_CMD 0x4d554e45 /* ENUMERATE_RE-TIMERS (defined in USB4 spec) */
#define IECS_LSEN_CMD 0x4e45534c /* ROUTER_OFFLINE_MODE (defined in USB4 spec) */

// 4cc error indications
#define IECS_USB4_CMD_NOTSUPPORTED 0x444D4321
#define IECS_USB4_CMD_ERR          0x20525245

/// This is number of accesses to remote IECS CMD before declaring timeout
#define TBT_TOTAL_OF_ACCESSES_TO_IECS_CMD_UNTIL_TIMEOUT 300
#define TBT_NVM_MAX_DWS_TO_WRITE                        16
#define TBT_TOTAL_NUM_OF_RECOVERIES_DURING_IMAGE_WRITE  1

/// Success status from LC
#define TBT_AUTH_SUCCCESS                               1
#define TBT_NVM_VERSION_OFFSET_DW                       2
#define TBT_TIME_TO_WAIT_FOR_AUTH_US                    1000 * 1000 * 5 // 5s
#define TBT_NVM_VERSION_MASK                            (MASK (23, 0))

// Offset in DROM to Model Revison fields
#define TBT_TBT3_DROM_MODEL_REVISION_OFFSET 0x14
#define TBT_SIMPLIFIED_DROM_MODEL_REVISION_OFFSET 0x4 // It is actually at offset 0x5 but we need to read from DWORD aligned address.

typedef enum {
  PORT_PA,
  PORT_PB
} DN_PORT;

//
// USB4 LANE is designated as lane in Thunderbolt, per adapter has the specific lane.
// BIOS should configure the YFL_MASTER_LANE number to 1 or 3 corresponding to the board specific configuration.
// If YFL_MASTER_LANE number mismatches the board configuration, BIOS would cause capsule to perform the wrong path then the function might be abnormal.
//

typedef enum {
  FIRST_MASTER_LANE=1,
  SECOND_MASTER_LANE=3
} USB4_LANE;

typedef enum {
  FIRST_RETIMER   = 1,
  SECOND_RETIMER = 2,
  THIRD_RETIMER = 3,
  FORTH_RETIMER = 4
} RETIMER_INDEX;

/// A struct to store the required fields during the operation
typedef struct {
  USB4_LANE         YflMasterLane;
  RETIMER_INDEX     RetimerIndex;
  TBT_HR            *Hr;
  TARGET_DEVICE     *Comm;
} RETIMER_THRU_HR;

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
  );

/**
  Sends enumeration command to local LC
  Need to repeate it for a number of times.
  Write to SW_FW_MAILBOX_IN0 corresponding to the port number the enum command.
  Then trigger cmd valid in SW_FW_MAILBOX_IN[0]

  Poll on the SW_FW_MAILBOX_IN0 register:
    if !ENUM -> Success
    if timeout exit
  Read SW_FW_MAILBOX_OUT0 reg
    if 0x1 error -> exit
    if 0x2 success
    else error -> exit

  @param[in] Retimer pointer to the current implementation of TARGET_DEVICE interface

  @retval status:
    TBT_STATUS_NON_RECOVERABLE_ERROR - need to terminate the execution
    TBT_STATUS_SUCCESS - indicate operation succes

**/
TBT_STATUS
SendEnumCmd (
  RETIMER_THRU_HR *Retimer
  );

/**
  Constructs the Retimer thru HR module.
  Initializes all the internal data structures and initialize the required HW.

  @param[in] PcieBdf        The BDF of the HR connected to the target retimer.
  @param[in] YflMasterLane The master lane of the YFL controller
  @param[in] RetimerIndex   The index of the retimer in the path from HR to the target retimer.
  @param[in] ForcePwrFunc   HR Force power function, applied if supplied.

  @retval A pointer to the device interface.

**/
TARGET_DEVICE*
TbtNvmDrvRetimerThruHrCtor (
  IN PCIE_BDF       PcieBdf,
  IN USB4_LANE      YflMasterLane,
  IN RETIMER_INDEX  RetimerIndex,
  IN FORCE_PWR_HR   ForcePwrFunc OPTIONAL
  );

#endif /* TBT_NVM_DRV_RETIMER_THRU_HR_ */
