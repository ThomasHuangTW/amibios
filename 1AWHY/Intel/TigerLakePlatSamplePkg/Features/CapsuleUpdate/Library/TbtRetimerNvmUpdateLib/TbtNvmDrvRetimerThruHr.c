/** @file
  Implements the interface for TbtNvmDrvRetimerThruHr class.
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
#include <Library/UefiBootServicesTableLib.h>

#include "TbtNvmDrvCioProtocol.h"
#include "TbtNvmDrvRetimerThruHr.h"

#define TBT_TOTAL_ENUM_ACCESSES 4
#define TBT_TOTAL_LSUP_ACCESSES 3
#define TBT_WAIT_TIME_BETWEEN_ENUM_ACCESSES   10000   // time in us, 10ms
#define TBT_WAIT_TIME_BEFORE_NEXT_IECS_ACCESS 100     // time in us
#define TBT_WAIT_TIME_BEFORE_NEXT_MSG_OUT_ACCESS 100  // time in us
#define TBT_TOTAL_WAIT_TIME_UNTIL_TIMEOUT 200000      // 200ms in us

#define TBT_TOTAL_ACCESSES_WHILE_WAIT_FOR_IECS  \
 TBT_TOTAL_WAIT_TIME_UNTIL_TIMEOUT / TBT_WAIT_TIME_BEFORE_NEXT_IECS_ACCESS
#define TBT_TOTAL_ACCESSES_WHILE_WAIT_FOR_MSG_OUT \
 TBT_TOTAL_WAIT_TIME_UNTIL_TIMEOUT / TBT_WAIT_TIME_BEFORE_NEXT_MSG_OUT_ACCESS

#define TBT_TOTAL_RETRIES_ON_MSG_OUT 10

#define TBT_MSG_OUT_CMD_VALID       BIT(31)
#define TBT_MSG_OUT_ATCT1_LT0       BIT(30)
#define TBT_MSG_OUT_WR_RD_OFFSET    23
#define TBT_MSG_OUT_TIMEOUT         BIT(25)
#define TBT_MSG_OUT_INVALID         BIT(26)
#define TBT_MSG_OUT_LENGTH_OFFSET   16
#define TBT_MSG_OUT_REG_ADDR_OFFSET 8
#define TBT_MSG_OUT_START_CT        BIT(6)
#define TBT_MSG_OUT_RETIMER_INDEX_OFFSET 1
#define TBT_MSG_OUT_CMD             BIT(0)

#define TBT_USB4_PORT_CAPABILITY_OFFSET 0x7F
#define TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET          8
#define TBT_USB4_PORT_CAPABILITY_TARGET_OFFSET         16
#define TBT_USB4_PORT_CAPABILITY_RETIMER_INDEX_OFFSET  20
#define TBT_USB4_PORT_CAPABILITY_WnR_OFFSET            24
#define TBT_USB4_PORT_CAPABILITY_TIMEOUT_OFFSET        25
#define TBT_USB4_PORT_CAPABILITY_RC_OFFSET             26
#define TBT_USB4_PORT_CAPABILITY_PND_OFFSET            31

#define PORT_CS_1 1
#define PORT_CS_2 2

#define ROUTER_CS_26 26

#define TBT_MSG_OUT_DEFAULT_VALS TBT_MSG_OUT_CMD_VALID | \
                                 TBT_MSG_OUT_ATCT1_LT0 | \
                                 TBT_MSG_OUT_START_CT  | \
                                 TBT_MSG_OUT_CMD

#define TBT_MSG_OUT_PA_TAR_ADDR 0x176
#define TBT_MSG_OUT_PB_TAR_ADDR 0x276
#define TBT_MSG_OUT_PA_WRDATA_0_TAR_ADDR 0x177
#define TBT_MSG_OUT_PB_WRDATA_0_TAR_ADDR 0x277
#define TBT_MSG_OUT_PA_RDDATA_0_TAR_ADDR 0x187
#define TBT_MSG_OUT_PB_RDDATA_0_TAR_ADDR 0x287

#define TBT_MSG_OUT_RDATA_LENGTH 1    // in DWs

#define TBT_IECS_MAILBOX_LEGTH_IN_DW 16

/**
  Wait for command to be completed
  Operation:
    Poll on MSG_OUT_CMD register to see when local LC completes the sending of a command to retimer

  @param[in] Hr                Pointer to the HR structure
  @param[in] MsgOutCmdOffset   The MSG_OUT_CMD address in target space, different for each CIO port group

  @retval status:
    TBT_STATUS_NON_RECOVERABLE_ERROR - need to terminate the execution
    TBT_STATUS_RETRY - the caller might retry
    TBT_STATUS_SUCCESS - indicate operation success

**/
STATIC
TBT_STATUS
WaitForMsgOutTxDone (
  IN RETIMER_THRU_HR    *Retimer,
  IN UINT16              MsgOutCmdOffset,
  IN UINT8               DbgData
  )
{
  UINT32 data;
  TBT_STATUS status;
  UINT32 accessCnt = 0;
  do {
    // TODO improve it, using timer.
    gBS->Stall(TBT_WAIT_TIME_BEFORE_NEXT_MSG_OUT_ACCESS);
    status = Retimer->Hr->ReadCioDevReg (Retimer->Hr, ADAPTER_CONFIG_SPACE, Retimer->YflMasterLane, MsgOutCmdOffset, &data);
    DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: Read data = 0x%x\n", data));
    if (TBT_STATUS_ERR (status)) {
       DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: ERROR! Reading register MSG_OUT_CMD is failed. \
                             Status is %d. d=%dExiting...\n", status, DbgData));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
    DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: IECS transaction read data=%x\n", data));
    accessCnt++;
  } while ((data & TBT_MSG_OUT_CMD_VALID) != 0 && accessCnt < TBT_TOTAL_ACCESSES_WHILE_WAIT_FOR_MSG_OUT);
  if ((data & TBT_MSG_OUT_CMD_VALID) != 0) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: ERROR! Local LC seems to be stuck. \
                          d=%d, data=%x, m=%x accessCnt=%d Exiting...\n", DbgData, data, MsgOutCmdOffset, accessCnt));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  if ((data & TBT_MSG_OUT_TIMEOUT) != 0) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: IECS transaction was timeouted \
                          d=%d, data=%x, m=%x accessCnt=%d\n", DbgData, data, MsgOutCmdOffset, accessCnt));
  } else if ((data & TBT_MSG_OUT_INVALID) != 0) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: IECS transaction was invalid \
                          d=%d, data=%x, m=%x accessCnt=%d\n", DbgData, data, MsgOutCmdOffset, accessCnt));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  } else {
    return TBT_STATUS_SUCCESS;
  }

  DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: TBT_STATUS_RETRY, d=%d\n", DbgData));
  return TBT_STATUS_RETRY;
}



/**
  Write Retimer's IECS register
  Operation:
    Write the data to write to MSG_OUT_WDATA corresponding to the port.
    Write the command to the MSG_OUT_CMD corresponding to the port.
    Wait for command to complete, return the status.

  @param[in] This      Pointer to the generic device interface - TARGET_DEVICE
  @param[in] RegNum    Retimer's IECS register number to write to
  @param[in] Data      Data to write
  @param[in] Length    How many DWs to write

  @retval status:
    TBT_STATUS_NON_RECOVERABLE_ERROR - need to terminate the execution
    TBT_STATUS_SUCCESS - indicate operation succes
**/
STATIC
TBT_STATUS
WriteIecs (
  IN TARGET_DEVICE    *This,
  IN UINT8            RegNum,
  IN UINT32           *Data,
  IN UINT8            Length
  )
{
  UINT32 USB4CapRegWrite = 0;
  ASSERT (Length <= TBT_IECS_MAILBOX_LEGTH_IN_DW && Length > 0);
  ASSERT (This != NULL);
  if (Length > TBT_IECS_MAILBOX_LEGTH_IN_DW || Length == 0 || This == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }

  DEBUG ((DEBUG_VERBOSE, "RetimerThruHr::WriteIecs: IECS reg num - 0x%x, Length - 0x%x\n", RegNum, Length));

  RETIMER_THRU_HR *retimer = (RETIMER_THRU_HR *)This->Impl;
  TBT_STATUS status;

  status = retimer->Hr->WriteCioDevReg(retimer->Hr,
                                       ADAPTER_CONFIG_SPACE,
                                       retimer->YflMasterLane,
                                       TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2,
                                       Length,
                                       Data);

  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHrWriteIecs: ERROR when writing the data, status - %d. \
                          Exiting...\n", status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  for (UINTN retryCnt = 0; retryCnt < TBT_TOTAL_RETRIES_ON_MSG_OUT; retryCnt++) {
    USB4CapRegWrite = (1 << TBT_USB4_PORT_CAPABILITY_PND_OFFSET)
                    | (1 << TBT_USB4_PORT_CAPABILITY_WnR_OFFSET)
                    | (retimer->RetimerIndex << TBT_USB4_PORT_CAPABILITY_RETIMER_INDEX_OFFSET)
                    | (2 << TBT_USB4_PORT_CAPABILITY_TARGET_OFFSET)
                    | ((Length << 2) << TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET)
                    | RegNum;

    DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHrWriteIecs: Writing USB 4.0 reg, USB4CapRegWrite = 0x%08x\n",
                          USB4CapRegWrite));
    status = retimer->Hr->WriteCioDevReg (retimer->Hr,
                                          ADAPTER_CONFIG_SPACE,
                                          retimer->YflMasterLane,
                                          TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1,
                                          1,
                                          &USB4CapRegWrite);

    if (TBT_STATUS_ERR (status)) {
      DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHrWriteIecs: ERROR when writing the data, status - %d. \
                            Exiting...\n", status));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }

    status = WaitForMsgOutTxDone (retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 0);
    if (status == TBT_STATUS_NON_RECOVERABLE_ERROR || status == TBT_STATUS_SUCCESS) {
       if (status == TBT_STATUS_NON_RECOVERABLE_ERROR)
       DEBUG ((DEBUG_ERROR, "RetimerThruHr::WriteIecs WaitForMsgOutTxDone::failed: \
                             RegNum=%x, Data[0]=%x, Length=%d, Status - %d. \
                             Exiting...\n", RegNum, *Data, Length, status));
      return status;
    } else if (status == TBT_STATUS_RETRY) {
        DEBUG ((DEBUG_ERROR, "RetimerThruHr::WriteIecs TBT_STATUS_RETRY WaitForMsgOutTxDone::failed: \
                              RegNum=%x, Data[0]=%x, Length=%d, Status - %d. \
                              Exiting...\n", RegNum, *Data, Length, status));
    }
    DEBUG ((DEBUG_ERROR, "RetimerThruHr::WriteIecs: retryCnt=%d, Off=%x, Cmd=%x\n",
           retryCnt, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, RegNum));
  }

  return status;

}


/**
  Read Retimer's IECS register
  Operation:
    Write the command to the MSG_OUT_CMD corresponding to the port.
    Wait for command to complete
    Read MSG_OUT_RDDATA and assign it to buffer pointed by Data
    Return status

  @param[in]  This        Pointer to the generic device interface - TARGET_DEVICE
  @param[in]  RegNum      Retimer's IECS register number to read from
  @param[in]  DataLength
  @param[out] Data        Pointer to a buffer where the read data will be assigned

  @retval status:
    TBT_STATUS_NON_RECOVERABLE_ERROR - need to terminate the execution
    TBT_STATUS_SUCCESS - indicate operation succes

  Limitation: read suppors only one DW
**/
STATIC
TBT_STATUS
ReadIecs (
  IN TARGET_DEVICE  *This,
  IN UINT8          RegNum,   // TODO: RegNum type should be enum
  IN UINT32         DataLength,
  OUT UINT32        *Data
  )
{
  UINT32 USB4CapRegWrite = 0;
  ASSERT (This != NULL);
  ASSERT (Data != NULL);

  if ((This == NULL) || (Data == NULL)) {
    return TBT_STATUS_INVALID_PARAM;
  }

  DEBUG ((DEBUG_VERBOSE, "RetimerThruHr::ReadIecs: IECS reg num - 0x%x\n", RegNum));
  RETIMER_THRU_HR *retimer = (RETIMER_THRU_HR *)This->Impl;
  TBT_STATUS status;

  for (UINTN retryCnt = 0; retryCnt < TBT_TOTAL_RETRIES_ON_MSG_OUT; retryCnt++) {
    USB4CapRegWrite = (1 << TBT_USB4_PORT_CAPABILITY_PND_OFFSET)
                    | (retimer->RetimerIndex << TBT_USB4_PORT_CAPABILITY_RETIMER_INDEX_OFFSET)
                    | (2 << TBT_USB4_PORT_CAPABILITY_TARGET_OFFSET)
                    | (DataLength << 2) << TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET
                    | RegNum;

    status = retimer->Hr->WriteCioDevReg (retimer->Hr,
                                          ADAPTER_CONFIG_SPACE,
                                          retimer->YflMasterLane,
                                          TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1,
                                          1,
                                          &USB4CapRegWrite);

    if (TBT_STATUS_ERR (status)) {
      DEBUG ((DEBUG_ERROR,
              "RetimerThruHr::ReadIecs: ERROR when reading from IECS rdata, status - %d. Exiting...\n",
              status));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }

    status = WaitForMsgOutTxDone (retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 1);
    if (status == TBT_STATUS_NON_RECOVERABLE_ERROR) {
      return status;
    } else if (status == TBT_STATUS_SUCCESS) {
      break;
    }
    DEBUG ((DEBUG_ERROR, "RetimerThruHr::ReadIecs: retryCnt=%d, Off=%x, RegNum=%x\n",
            retryCnt, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, RegNum));
  }

  if (status != TBT_STATUS_SUCCESS) {
    DEBUG ((DEBUG_ERROR,
            "RetimerThruHr::ReadIecs: Read IECS operation failed after several retries, status - %d. Exiting...\n",
            status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  status = retimer->Hr->ReadCioDevReg (retimer->Hr,
                                       ADAPTER_CONFIG_SPACE,
                                       retimer->YflMasterLane,
                                       TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2,
                                       Data);
  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR,
            "RetimerThruHr::ReadIecs: ERROR when reading from IECS rdata, status - %d. Exiting...\n",
            status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  return TBT_STATUS_SUCCESS;

}

/**
  Send command to the local LC
  Operation:
    If there is data to write it writes it to the LC_SW_FW_MAILBOX_DATA_IN1 register.
    Writes the command to the LC_SW_FW_MAILBOX_DATA_IN0
    Issues command indication to LC in TBT_LC_SW_FW_MAILBOX_IN
    Wait for command to be cleared in LC_SW_FW_MAILBOX_DATA_IN0
    Check the status and return


  @param Retimer pointer to the current implementation of TARGET_DEVICE interface
  @param Cmd The command to local LC
  @param Data pointer to a buffer where the write data

  @retval status:
    TBT_STATUS_NON_RECOVERABLE_ERROR - need to terminate the execution
    TBT_STATUS_SUCCESS - indicate operation succes

**/
STATIC
TBT_STATUS
SendCommandToLocalLc (
  RETIMER_THRU_HR *Retimer,
  UINT8    ConfigurationSpace,
  UINT32 Cmd,
  UINT32 *Data OPTIONAL
  )
{
  TBT_STATUS Status;
  UINT32 accessCnt = 0;
  UINT32 USB4CapRegWrite = 0, USB4CapRegRead = 0;
  DEBUG ((DEBUG_INFO, "\nSendCommandToLocalLc::Sending Cmd - 0x%x to adapter %s of the HR\n",
    Cmd, Retimer->YflMasterLane == FIRST_MASTER_LANE ? "A" : "B"));

  if (Data != NULL) {
    Status = Retimer->Hr->WriteCioDevReg (Retimer->Hr,
                                          ConfigurationSpace,
                                          Retimer->YflMasterLane,
                                          TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2,
                                          1,
                                          Data);
    if (TBT_STATUS_ERR (Status)) {
      DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                            ERROR when writing 0x%x data to local LC, status - %d. \
                            Exiting...\n", Data, Status));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }

    DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: Write USB4 port cap = %x\n", USB4CapRegWrite));
    USB4CapRegWrite = ((UINT32)1 << TBT_USB4_PORT_CAPABILITY_PND_OFFSET)
                    | ((UINT32)1 << TBT_USB4_PORT_CAPABILITY_WnR_OFFSET)
                    | ((UINT32)0 << TBT_USB4_PORT_CAPABILITY_TARGET_OFFSET)
                    | ((UINT32)4 << TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET)
                    | IECS_METADATA_ADDR;

    Status = Retimer->Hr->WriteCioDevReg (Retimer->Hr,
                                          ConfigurationSpace,
                                          Retimer->YflMasterLane,
                                          TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1,
                                          1,
                                          &USB4CapRegWrite);
    if (TBT_STATUS_ERR (Status)) {
      DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                           ERROR when writing 0x%x data to local LC, status - %d. \
                           Exiting...\n", Data, Status));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
    Status = WaitForMsgOutTxDone (Retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 2);
    if (TBT_STATUS_ERR (Status)) {
      DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                            ERROR when writing 0x%x data to local LC, status - %d. \
                            Exiting...\n", Data, Status));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
  }

  Status = Retimer->Hr->WriteCioDevReg (Retimer->Hr,
                                        ConfigurationSpace,
                                        Retimer->YflMasterLane,
                                        TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2,
                                        1,
                                        &Cmd);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                          ERROR when writing 0x%x cmd to local LC, status - %d.\
                          Exiting...\n", Cmd, Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  USB4CapRegWrite = ((UINT32)1 << TBT_USB4_PORT_CAPABILITY_PND_OFFSET)
                  | ((UINT32)1 << TBT_USB4_PORT_CAPABILITY_WnR_OFFSET)
                  | ((UINT32)4 << TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET)
                  | IECS_CMD_ADDR;

  Status = Retimer->Hr->WriteCioDevReg (Retimer->Hr,
                                        ConfigurationSpace,
                                        Retimer->YflMasterLane,
                                        TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1,
                                        1,
                                        &USB4CapRegWrite);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                          ERROR when writing 0x%x cmd to local LC, status - %d.\
                          Exiting...\n", Cmd, Status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  Status = WaitForMsgOutTxDone (Retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 2);
  if (TBT_STATUS_ERR (Status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                          ERROR when writing 0x%x data to local LC, status - %d. \
                          Exiting...\n", Data, Status  ));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  // TODO improve this with timer
  do {
    gBS->Stall(TBT_WAIT_TIME_BEFORE_NEXT_IECS_ACCESS);
    USB4CapRegWrite = ((UINT32)1 << TBT_USB4_PORT_CAPABILITY_PND_OFFSET)
                    | ((UINT32)4 << TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET)
                    | IECS_CMD_ADDR;

    Status = Retimer->Hr->WriteCioDevReg (Retimer->Hr,
                                          ConfigurationSpace,
                                          Retimer->YflMasterLane,
                                          TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1,
                                          1,
                                          &USB4CapRegWrite);
    if (TBT_STATUS_ERR (Status)) {
      DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                            ERROR when writing 0x%x data to local LC, status - %d. \
                            Exiting...\n", Data, Status));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }

    Status = WaitForMsgOutTxDone (Retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 2);
    if (TBT_STATUS_ERR (Status)) {
      DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                            ERROR when writing 0x%x data to local LC, status - %d. \
                            Exiting...\n", Data, Status));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }

    Status = Retimer->Hr->ReadCioDevReg (Retimer->Hr,
                                         ConfigurationSpace,
                                         Retimer->YflMasterLane,
                                         TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2,
                                         &USB4CapRegRead);
    if (TBT_STATUS_ERR(Status)) {
      DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                            ERROR when waiting for command 0x%x to complete, \
                            status - %d. Exiting...\n", Cmd, Status));

      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
    accessCnt++;
  } while (USB4CapRegRead == Cmd && accessCnt < TBT_TOTAL_ACCESSES_WHILE_WAIT_FOR_IECS);

  if (USB4CapRegRead == Cmd) {  // Timeouted
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                          Local LC Couldn't perform 0x%x command - timeouted. \
                          Exiting...\n", Cmd));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  } else if (USB4CapRegRead != TBT_LC_CMD_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: \
                          Local LC reported error while performing 0x%x command - got error: 0x%x. \
                          Exiting...\n", Cmd, USB4CapRegRead));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  return TBT_STATUS_SUCCESS;
}

/**
  Send enumeration command to local LC
  Need to repeat it for a number of times.
  Write to SW_FW_MAILBOX_IN0 corresponding to the port number the enum command.
  Then trigger cmd valid in SW_FW_MAILBOX_IN[0]

  Poll on the SW_FW_MAILBOX_IN0 register:
    if !ENUM -> Success
    if timeout exit
  Read SW_FW_MAILBOX_OUT0 reg
    if 0x1 error -> exit
    if 0x2 success
    else error -> exit

  @param Retimer pointer to the current implementation of TARGET_DEVICE interface

  @retval status:
    TBT_STATUS_NON_RECOVERABLE_ERROR - need to terminate the execution
    TBT_STATUS_SUCCESS - indicate operation succes

**/
TBT_STATUS
SendEnumCmd (
  RETIMER_THRU_HR *Retimer
  )
{
  TBT_STATUS status;
  UINTN i;

  DEBUG ((DEBUG_INFO, "\nTbtNvmDrvRetimerThruHr::Sending ENUM to adapter %s of the HR\n",
         Retimer->YflMasterLane == FIRST_MASTER_LANE ? "A" : "B"));

  for (i = 0; i < TBT_TOTAL_ENUM_ACCESSES; i++) {
    // Doing this 4 times because there is no indication whether the operation succeeded or not
    status = SendCommandToLocalLc (Retimer, ADAPTER_CONFIG_SPACE, IECS_ENUM_CMD, NULL);
    gBS->Stall(TBT_WAIT_TIME_BETWEEN_ENUM_ACCESSES);
  }
  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::Enum wasn't sent successfully, got error...\n"));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHr::Enum was sent successfully!\n"));

  return TBT_STATUS_SUCCESS;
}


/**
  Indicate to the device about the flow state

  @param[in] This The pointer to the interface, where this function is defined.
  @param[in] State Indicate to the device about flow state, as it might be required to perform some steps.

**/
STATIC
VOID
StateFromDriver (
  IN TARGET_DEVICE    *This,
  IN DRIVER_STATE     State
  )
{
  if (State == AFTER_AUTH) {
    // Need to send ENUM again
    SendEnumCmd((RETIMER_THRU_HR *)This->Impl);
  }
}

/**
  Send LSUP disable command (USUP) to the target retimer
  TODO: add description

**/
STATIC
TBT_STATUS
SendLsupCmdDis (
  IN RETIMER_THRU_HR *Retimer
  )
{
  TBT_STATUS status;

  DEBUG ((DEBUG_INFO, "\nTbtNvmDrvRetimerThruHr::Sending USUP to adapter %s of the HR, retimer index - %d.\
    The required operation is disable\n",
    Retimer->YflMasterLane == FIRST_MASTER_LANE ? "A" : "B", (UINT32)Retimer->RetimerIndex));

  status = TbtNvmDrvSendCmd (Retimer->Comm, IECS_USUP_CMD, FALSE);
  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::USUP send is failed!\n"));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHr::USUP was sent successfully!\n"));

  return TBT_STATUS_SUCCESS;
}

/**
  Send LSUP enable command to the target retimer
  TODO: add description

**/
STATIC
TBT_STATUS
SendLsupCmdEn (
  IN RETIMER_THRU_HR *Retimer
  )
{
  TBT_STATUS status;
  UINTN i;

  DEBUG ((DEBUG_INFO, "\nTbtNvmDrvRetimerThruHr::Sending LSUP to adapter %s of the HR, retimer index - %d. \
         The required operation is enable\n",
    Retimer->YflMasterLane == FIRST_MASTER_LANE ? "A" : "B", (UINT32)Retimer->RetimerIndex));

  for (i = 0; i < TBT_TOTAL_LSUP_ACCESSES; i++) {
    // Doing this 3 times because there might be no indication
    // whether the operation succeeded or not on the first or second executions
    status = TbtNvmDrvSendCmd (Retimer->Comm, IECS_LSUP_CMD, TRUE);
    if (status == TBT_STATUS_SUCCESS) {
      DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHr::LSUP command send had succeeded.\n"));
      return status;
    }
    gBS->Stall (TBT_WAIT_TIME_BEFORE_NEXT_IECS_ACCESS);
  }
  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::LSUP command send had failed\n"));
    return status;
  }

  DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHr::LSUP was send successfully!\n"));
  return TBT_STATUS_SUCCESS;
}

/**
  Destroy the given connection
  This module destructor.
**/
STATIC
VOID
Dtor (
  IN TARGET_DEVICE *This
  )
{
  RETIMER_THRU_HR *retimer = (RETIMER_THRU_HR *)This->Impl;
  TBT_STATUS status;
  UINT32 data;

  DEBUG ((DEBUG_INFO, "TbtNvmDrvRetimerThruHr::Dtor was called.\n"));

  status = SendLsupCmdDis (retimer);
  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::Dtor Failed to send LSUP to retimer.\n"));
  }
  data = 0x1;
  status = SendCommandToLocalLc (retimer, ADAPTER_CONFIG_SPACE, IECS_LSEN_CMD, &data);  // Enable LS back
  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHr::Dtor Failed to enable LS in HR.\n"));
  }

  // Destroy all resources
  retimer->Hr->Dtor (retimer->Hr);
  TbtNvmDrvDeAllocateMem (retimer);
  TbtNvmDrvDeAllocateMem (This);
}

/**
  Constructs the Retimer thru HR module.
  Initializes all the internal data structures and initialize the required HW.

  @param[in] PcieBdf        The BDF of the HR connected to the target retimer.
  @param[in] YflMasterLane  The USB4 lane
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
  )
{
  EFI_STATUS        status;
  RETIMER_THRU_HR   *pRetimer;
  TARGET_DEVICE     *pCommunication;
  TBT_HR            *pHr;
  UINT32            data;

  // Create all the resources
  pRetimer = TbtNvmDrvAllocateMem (sizeof (RETIMER_THRU_HR));
  if (pRetimer == NULL) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHrCtor: Failed to allocate memory for RETIMER_THRU_HR\n"));
    return NULL;
  }
  pCommunication = TbtNvmDrvAllocateMem (sizeof (TARGET_DEVICE));
  if (pCommunication == NULL) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHrCtor: Failed to allocate memory for DEVICE_COMMUNICATION_INTERFACE\n"));
    goto free_retimer;
  }
  pHr = TbtNvmDrvHrCtor (PcieBdf, ForcePwrFunc);
  if (pHr == NULL) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHrCtor: Failed to create DMA\n"));
    goto free_communication;
  }

  // Assign communication interface implementation
  pCommunication->Impl            = pRetimer;
  pCommunication->WriteIecsReg    = WriteIecs;
  pCommunication->ReadIecsReg     = ReadIecs;
  pCommunication->Destroy         = Dtor;
  pCommunication->IndicateState   = StateFromDriver;

  pRetimer->Comm = pCommunication;
  pRetimer->YflMasterLane = YflMasterLane;
  pRetimer->RetimerIndex = RetimerIndex;
  pRetimer->Hr = pHr;

  // Send LS disable, to prevent LC to bring up the link
  data = 0;
  status = SendCommandToLocalLc (pRetimer, ADAPTER_CONFIG_SPACE, IECS_LSEN_CMD, &data);
  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHrCtor: The retimer could not perform LS disable, \
                          status %d. Exiting...\n", status));
    goto free_hr;
  }
  // Enumerate retimers on a path to the target retimer
  status = SendEnumCmd (pRetimer);
  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHrCtor: The retimer could not enumerate, status %d. \
                          Exiting...\n", status));
    goto free_hr;
  }

  status = SendLsupCmdEn (pRetimer);
  if (TBT_STATUS_ERR (status)) {
    DEBUG ((DEBUG_ERROR, "TbtNvmDrvRetimerThruHrCtor: The retimer could not perform LSUP, status %d. \
                          Exiting...\n", status));
    goto free_hr;
  }

  return pCommunication;

free_hr:
  pHr->Dtor (pHr);
free_communication:
  TbtNvmDrvDeAllocateMem (pCommunication);
free_retimer:
  TbtNvmDrvDeAllocateMem (pRetimer);
  return NULL;
}
