/** @file
Implements the interface for TbtNvmDrvRetimerThruHr class.
This class is in charge of providing the way to access the retimer
through TBT integrated HR.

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
#include <Library/UefiBootServicesTableLib.h>

#include "TbtNvmDrvCioProtocol.h"
#include "TbtNvmDrvRetimerThruHr.h"
#include "TbtNvmDrvDriver.h"

#define IECS_CMD_ADDR       8
#define IECS_METADATA_ADDR  9
#define IECS_MSG_OUT_RDATA 18

#define TBT_LC_CMD_SUCCESS 0x0

#define TBT_IECS_CMD_LSUP             0x5055534c /* SET_INBOUND_LSTX */
#define TBT_IECS_CMD_USUP             0x50555355 /* UNSET_INBOUND_LSTX */
#define TBT_IECS_CMD_ENUM             0x4d554e45 /* ENUMERATE_RETIMERS */
#define TBT_IECS_CMD_LSEN             0x4e45534c /* RETIMER_OFFLINE_MODE */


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
#define TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET   	    8
#define TBT_USB4_PORT_CAPABILITY_TARGET_OFFSET  	   16
#define TBT_USB4_PORT_CAPABILITY_RETIMER_INDEX_OFFSET  20
#define TBT_USB4_PORT_CAPABILITY_WnR_OFFSET  		   24
#define TBT_USB4_PORT_CAPABILITY_TIMEOUT_OFFSET  	   25
#define TBT_USB4_PORT_CAPABILITY_RC_OFFSET  	   	   26
#define TBT_USB4_PORT_CAPABILITY_PND_OFFSET  	   	   31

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

void
RestoreTcssRetimerMode ();


/** Wait for command to be completed
  Operation:
    Poll on MSG_OUT_CMD register to see when local LC completes the sending of a command to retimer

  @param Retimer pointer to the RETIMER_THRU_HR structure
  @param MsgOutCmdOffset The MSG_OUT_CMD address in target space, different for each CIO port group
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
    data = 0xDEADBEEF;
    status = Retimer->Hr->ReadCioDevReg(Retimer->Hr, ADAPTER_CONFIG_SPACE, Retimer->YflMasterLane, MsgOutCmdOffset, &data);
#ifdef DEBUG_MODE
	DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: Read data = 0x%x\n", data));
#endif
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: ERROR! Reading register MSG_OUT_CMD is failed. \
        Status is %d. d=%dExiting...\n", status, DbgData));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
#ifdef DEBUG_MODE
	DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: IECS transaction read data=%x\n", data));
#endif
    accessCnt++;
  } while ((data & TBT_MSG_OUT_CMD_VALID) != 0 && accessCnt < TBT_TOTAL_ACCESSES_WHILE_WAIT_FOR_MSG_OUT);
  if ((data & TBT_MSG_OUT_CMD_VALID) != 0) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: ERROR! Local LC seems to be stuck. d=%d, data=%x, m=%x accessCnt=%d Exiting...\n", DbgData, data, MsgOutCmdOffset, accessCnt));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  if ((data & TBT_MSG_OUT_TIMEOUT) != 0) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: IECS transaction was timeouted d=%d, data=%x, m=%x accessCnt=%d\n", DbgData, data, MsgOutCmdOffset, accessCnt));
#endif
  }
  else if ((data & TBT_MSG_OUT_INVALID) != 0) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: IECS transaction was invalid d=%d, data=%x, m=%x accessCnt=%d\n", DbgData, data, MsgOutCmdOffset, accessCnt));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  else {
    return TBT_STATUS_SUCCESS;
  }

#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::WaitForMsgOutTxDone: TBT_STATUS_RETRY, d=%d\n", DbgData));
#endif
  return TBT_STATUS_RETRY;

}



/** Write Retimer's IECS register
  Operation:
    Write the data to write to MSG_OUT_WDATA corresponding to the port.
    Write the command to the MSG_OUT_CMD corresponding to the port.
    Wait for command to complete, return the status.

  @param This pointer to the generic device interface - TARGET_DEVICE
  @param RegNum Retimer's IECS register number to write to
  @param Data Data to write
  @param Length how many DWs to write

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
  ASSERT(Length <= TBT_IECS_MAILBOX_LEGTH_IN_DW && Length > 0);
  ASSERT(This != NULL);
  if (Length > TBT_IECS_MAILBOX_LEGTH_IN_DW || Length == 0 || This == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"RetimerThruHr::WriteIecs: IECS reg num - 0x%x, Length - 0x%x.\n", RegNum, Length));
#endif
  RETIMER_THRU_HR *retimer = (RETIMER_THRU_HR *)This->Impl;
  TBT_STATUS status;

  status = retimer->Hr->WriteCioDevReg(retimer->Hr, ADAPTER_CONFIG_SPACE, retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2, Length, Data);

  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHrWriteIecs: ERROR when writing the data, status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
   for (UINTN retryCnt = 0; retryCnt < TBT_TOTAL_RETRIES_ON_MSG_OUT; retryCnt++)
   {
	USB4CapRegWrite = (1<<TBT_USB4_PORT_CAPABILITY_PND_OFFSET) | (1<<TBT_USB4_PORT_CAPABILITY_WnR_OFFSET) | (retimer->RetimerIndex << TBT_USB4_PORT_CAPABILITY_RETIMER_INDEX_OFFSET)
                 | 2<<TBT_USB4_PORT_CAPABILITY_TARGET_OFFSET | (Length<<2)<<TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET | RegNum;

#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHrWriteIecs: Writing USB 4.0 reg, USB4CapRegWrite = 0x%08x\n", USB4CapRegWrite));
#endif
    status = retimer->Hr->WriteCioDevReg(retimer->Hr, ADAPTER_CONFIG_SPACE, retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 1, &USB4CapRegWrite);
  
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHrWriteIecs: ERROR when writing the data, status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  
    status = WaitForMsgOutTxDone(retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 0);
    if (status == TBT_STATUS_NON_RECOVERABLE_ERROR || status == TBT_STATUS_SUCCESS) {
#ifdef DEBUG_MODE
	   if (status == TBT_STATUS_NON_RECOVERABLE_ERROR)
		DEBUG((DEBUG_INFO,"RetimerThruHr::WriteIecs WaitForMsgOutTxDone::failed: RegNum=%x, Data[0]=%x, Length=%d, TBT_STATUS_NON_RECOVERABLE_ERROR. Exiting...\n", RegNum, *Data, Length, status));
#endif
      return status;
    }
	else if (status == TBT_STATUS_RETRY)
	{
#ifdef DEBUG_MODE
		DEBUG((DEBUG_INFO,"RetimerThruHr::WriteIecs TBT_STATUS_RETRY WaitForMsgOutTxDone::failed: RegNum=%x, Data[0]=%x, Length=%d, TBT_STATUS_NON_RECOVERABLE_ERROR. Exiting...\n", RegNum, *Data, Length, status));
#endif
	}
#ifdef DEBUG_MODE_FULL
    DEBUG((DEBUG_INFO,"RetimerThruHr::WriteIecs: retryCnt=%d, Off=%x, Cmd=%x\n", retryCnt, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, &RegNum));
#endif
  }

    return TBT_STATUS_SUCCESS;

}


/** Read Retimer's IECS register
  Operation:
    Write the command to the MSG_OUT_CMD corresponding to the port.
    Wait for command to complete
    Read MSG_OUT_RDDATA and assign it to buffer pointed by Data
    Return status

  @param This pointer to the generic device interface - TARGET_DEVICE
  @param RegNum Retimer's IECS register number to read from
  @param DataLength The length of the Data buffer parameter in DWs
  @param Data pointer to a buffer where the read data will be assigned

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
  ASSERT(This != NULL);
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"RetimerThruHr::ReadIecs: IECS reg num - 0x%x\n", RegNum));
#endif
  if (This == NULL || Data == NULL) {
    return TBT_STATUS_INVALID_PARAM;
  }
  RETIMER_THRU_HR *retimer = (RETIMER_THRU_HR *)This->Impl;
  TBT_STATUS status;

  for (UINTN retryCnt = 0; retryCnt < TBT_TOTAL_RETRIES_ON_MSG_OUT; retryCnt++)
  {
	USB4CapRegWrite = (1<<TBT_USB4_PORT_CAPABILITY_PND_OFFSET) | (retimer->RetimerIndex << TBT_USB4_PORT_CAPABILITY_RETIMER_INDEX_OFFSET)
                 | 2<<TBT_USB4_PORT_CAPABILITY_TARGET_OFFSET | (DataLength<<2)<<TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET | RegNum;
    status = retimer->Hr->WriteCioDevReg(retimer->Hr, ADAPTER_CONFIG_SPACE, retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 1, &USB4CapRegWrite);
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"RetimerThruHr::ReadIecs: ERROR when reading from IECS rdata, status - %d. Exiting...\n", status));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }

    status = WaitForMsgOutTxDone(retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 1);
    if (status == TBT_STATUS_NON_RECOVERABLE_ERROR) {
      return status;
    }
    else if (status == TBT_STATUS_SUCCESS) {
      break;
    }
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"RetimerThruHr::ReadIecs: retryCnt=%d, Off=%x, Cmd=%x\n", retryCnt, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, RegNum));
#endif

  }
  
  status = retimer->Hr->ReadCioDevReg(retimer->Hr, ADAPTER_CONFIG_SPACE, retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2, Data);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"RetimerThruHr::ReadIecs: ERROR when reading from IECS rdata, status - %d. Exiting...\n", status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  
  //*Data = rdata;
  return TBT_STATUS_SUCCESS;

}

/** Send command to the local LC
  Operation:
    If there is data to write it writes it to the data register.
    Writes the command
    Issues command indication
    Wait for command to be cleared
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
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"\nSendCommandToLocalLc::Sending Cmd - 0x%x to port %s of the HR\n",
    Cmd, Retimer->DnFacingPort == PORT_PA ? "A" : "B"));
#endif
  TBT_STATUS status;
  UINT32 accessCnt = 0;
  UINT32 USB4CapRegWrite = 0, USB4CapRegRead = 0;

  if (Data != NULL) {
    status = Retimer->Hr->WriteCioDevReg(Retimer->Hr, ConfigurationSpace, Retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2, 1, Data);
    if (TBT_STATUS_ERR(status)) {
      DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: ERROR when writing 0x%x data to local LC, status - %d. \
        Exiting...\n", Data, status));
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
	
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: Write USB4 port cap = %x\n", USB4CapRegWrite));
#endif
    USB4CapRegWrite = ((UINT32)1<<TBT_USB4_PORT_CAPABILITY_PND_OFFSET) | ((UINT32)1<<TBT_USB4_PORT_CAPABILITY_WnR_OFFSET) 
                 | (UINT32)0<<TBT_USB4_PORT_CAPABILITY_TARGET_OFFSET | (UINT32)4<<TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET | IECS_METADATA_ADDR;
    status = Retimer->Hr->WriteCioDevReg(Retimer->Hr, ConfigurationSpace, Retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 1, &USB4CapRegWrite);
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: ERROR when writing 0x%x data to local LC, status - %d. \
        Exiting...\n", Data, status));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
	status = WaitForMsgOutTxDone(Retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 2);
	//status = Retimer->Hr->ReadCioDevReg(Retimer->Hr, ConfigurationSpace, Retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, &USB4CapRegRead);
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: ERROR when writing 0x%x data to local LC, status - %d. \
        Exiting...\n", Data, status));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
  }

  status = Retimer->Hr->WriteCioDevReg(Retimer->Hr, ConfigurationSpace, Retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2, 1, &Cmd);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: ERROR when writing 0x%x cmd to local LC, status - %d.\
      Exiting...\n", Cmd, status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  USB4CapRegWrite = ((UINT32)1<<TBT_USB4_PORT_CAPABILITY_PND_OFFSET) | ((UINT32)1<<TBT_USB4_PORT_CAPABILITY_WnR_OFFSET) 
               | (UINT32)4<<TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET | IECS_CMD_ADDR;
  status = Retimer->Hr->WriteCioDevReg(Retimer->Hr, ConfigurationSpace, Retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 1, &USB4CapRegWrite);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: ERROR when writing 0x%x cmd to local LC, status - %d.\
      Exiting...\n", Cmd, status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  
  status = WaitForMsgOutTxDone(Retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 2);
  //status = Retimer->Hr->ReadCioDevReg(Retimer->Hr, ConfigurationSpace, Retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, &USB4CapRegRead);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: ERROR when writing 0x%x data to local LC, status - %d. \
        Exiting...\n", Data, status));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

  // TODO improve this with timer
  do {
    gBS->Stall(TBT_WAIT_TIME_BEFORE_NEXT_IECS_ACCESS);
    USB4CapRegWrite = ((UINT32)1<<TBT_USB4_PORT_CAPABILITY_PND_OFFSET) | (UINT32)4<<TBT_USB4_PORT_CAPABILITY_LENGTH_OFFSET | IECS_CMD_ADDR;
    status = Retimer->Hr->WriteCioDevReg(Retimer->Hr, ConfigurationSpace, Retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 1, &USB4CapRegWrite);
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: ERROR when writing 0x%x data to local LC, status - %d. \
        Exiting...\n", Data, status));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
	
	status = WaitForMsgOutTxDone(Retimer, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, 2);
    //status = Retimer->Hr->ReadCioDevReg(Retimer->Hr, ConfigurationSpace, Retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_1, &USB4CapRegRead);
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: ERROR when writing 0x%x data to local LC, status - %d. \
        Exiting...\n", Data, status));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }

    status = Retimer->Hr->ReadCioDevReg(Retimer->Hr, ConfigurationSpace, Retimer->YflMasterLane, TBT_USB4_PORT_CAPABILITY_OFFSET + PORT_CS_2, &USB4CapRegRead);
    if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: ERROR when waiting for command 0x%x to complete, \
        status - %d. Exiting...\n", Cmd, status));
#endif
      return TBT_STATUS_NON_RECOVERABLE_ERROR;
    }
    accessCnt++;
  } while (USB4CapRegRead == Cmd && accessCnt < TBT_TOTAL_ACCESSES_WHILE_WAIT_FOR_IECS);

  if (USB4CapRegRead == Cmd) {  // Timeouted
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: Local LC Couldn't perform 0x%x command - timeouted. \
      Exiting...\n", Cmd));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  else if (USB4CapRegRead != TBT_LC_CMD_SUCCESS) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::SendCommandToLocalLc: Local LC reported error while performing 0x%x command - got error: 0x%x. \
      Exiting...\n", Cmd, USB4CapRegRead));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  return TBT_STATUS_SUCCESS;
}

/** Send enumeration command to local LC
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
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"\nTbtNvmDrvRetimerThruHr::Sending ENUM to port %s of the HR\n", Retimer->DnFacingPort == PORT_PA ? "A" : "B"));
#endif
  TBT_STATUS status;
  UINTN i;
  for (i = 0; i < TBT_TOTAL_ENUM_ACCESSES; i++) { // Doing this 4 times becasue there is no indecation whether the operation succeeded or not
    status = SendCommandToLocalLc(Retimer, ADAPTER_CONFIG_SPACE, TBT_IECS_CMD_ENUM, NULL);
    gBS->Stall(TBT_WAIT_TIME_BETWEEN_ENUM_ACCESSES);
  }
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::Enum wasn't sent successefully, got error...\n"));
#endif
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }

#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::Enum was send successefully!\n"));
#endif
  return TBT_STATUS_SUCCESS;
}


/** Indicate to the device about the flow state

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

/** Send USUP disable command to the target retimer
    TODO: add description
**/
STATIC
TBT_STATUS
SendLsupCmdDis (
  IN RETIMER_THRU_HR *Retimer
  )
{
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"\nTbtNvmDrvRetimerThruHr::Sending LSUP to port %s of the HR, retimer index - %d.\
    The required operation is disable\n",
    Retimer->DnFacingPort == PORT_PA ? L"PA" : L"PB", (UINT32)Retimer->RetimerIndex));
#endif
  TBT_STATUS status;

  status = TbtNvmDrvSendCmd(Retimer->Comm, TBT_IECS_CMD_USUP, FALSE);
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::USUP send is failed!\n"));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::USUP was send successefully!\n"));
#endif
  return TBT_STATUS_SUCCESS;
}

/** Send LSUP enable command to the target retimer
    TODO: add description

**/
STATIC
TBT_STATUS
SendLsupCmdEn (
  IN RETIMER_THRU_HR *Retimer
  )
{
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"\nTbtNvmDrvRetimerThruHr::Sending LSUP to port %s of the HR, retimer index - %d. \
         The required operation is enable\n",
    Retimer->DnFacingPort == PORT_PA ? L"PA" : L"PB", (UINT32)Retimer->RetimerIndex));
#endif
  TBT_STATUS status;
  UINTN i;
  for (i = 0; i < TBT_TOTAL_LSUP_ACCESSES; i++) { // Doing this 3 times becasue there might be no indecation whether the operation succeeded or not on the first or second executions
    status = TbtNvmDrvSendCmd(Retimer->Comm, TBT_IECS_CMD_LSUP, TRUE);
    if (status == TBT_STATUS_SUCCESS) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::LSUP command send had succeeded.\n"));
#endif
      return status;
    }
	gBS->Stall(TBT_WAIT_TIME_BEFORE_NEXT_IECS_ACCESS);
  }
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::LSUP command send had failed\n"));
#endif
    return status;
  }
#ifdef DEBUG_MODE_FULL
  DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::LSUP was send successefully!\n"));
#endif
  return TBT_STATUS_SUCCESS;
}

/** Destroy the given connection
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
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::Dtor was called.\n"));
#endif
  status = SendLsupCmdDis(retimer);
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::Dtor Failed to send LSUP to retimer\n."));
  }

  data = 0x1;
  status = SendCommandToLocalLc(retimer, ADAPTER_CONFIG_SPACE, TBT_IECS_CMD_LSEN, &data);  // Enable LS back
  if (TBT_STATUS_ERR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHr::Dtor Failed to enable LS in HR\n."));
  }

  // Destroy all resources
  retimer->Hr->Dtor(retimer->Hr);
  TbtNvmDrvDeAllocateMem(retimer);
  TbtNvmDrvDeAllocateMem(This);
  RestoreTcssRetimerMode();
}

/** Constructs the Retimer thru HR module.
    Initializes all the internal data structures and initialize the required HW.

    @param PcieBdf The BDF of the HR connected to the target retimer.
	@param YflMasterLane The master lane of the YFL controller
    @param DnFacingPort The downstream port, connected to the target retimer.
    @param RetimerIndex The index of the retimer in the path from HR to the target retimer.
    @param ForcePwrFunc HR Force power function, applied if supplied.

    @retval A pointer to the device interface.

**/
TARGET_DEVICE*
TbtNvmDrvRetimerThruHrCtor (
  IN PCIE_BDF       PcieBdf,
  IN CIO_LANE       YflMasterLane,
  IN DN_PORT        DnFacingPort,
  IN RETIMER_INDEX  RetimerIndex,
  IN FORCE_PWR_HR   ForcePwrFunc OPTIONAL
  )
{
  EFI_STATUS        status;
  RETIMER_THRU_HR   *pRetimer;
  TARGET_DEVICE     *pCommunication;
  TBT_HR            *pHr;
  UINT32            data;
  //UINT32            Cmd;

  // Create all the resources
  pRetimer = TbtNvmDrvAllocateMem(sizeof(RETIMER_THRU_HR));
  if (pRetimer == NULL) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHrCtor: Failed to allocate memory for RETIMER_THRU_HR\n"));
    return NULL;
  }
  pCommunication = TbtNvmDrvAllocateMem(sizeof(TARGET_DEVICE));
  if (pCommunication == NULL) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHrCtor: Failed to allocate memory for DEVICE_COMMUNICATION_INTERFACE\n"));
    goto free_retimer;
  }
  pHr = TbtNvmDrvHrCtor(PcieBdf, ForcePwrFunc);
  if (pHr == NULL) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHrCtor: Failed to create DMA\n"));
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
  pRetimer->DnFacingPort = DnFacingPort;
  pRetimer->RetimerIndex = RetimerIndex;
  pRetimer->Hr = pHr;
	
  // Send LS disable, to prevent LC to bring up the link
  data = 0;
  status = SendCommandToLocalLc(pRetimer, ADAPTER_CONFIG_SPACE, TBT_IECS_CMD_LSEN, &data);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHrCtor: The retimer could not perform LS disable, status %d. Exiting...\n", status));
#endif
    goto free_hr;
  }
  // Enumerate retimers on a path to the target retimer
  status = SendEnumCmd(pRetimer);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHrCtor: The retimer could not enumerate, status %d. Exiting...\n", status));
#endif
    goto free_hr;
  }

  status = SendLsupCmdEn(pRetimer);
  if (TBT_STATUS_ERR(status)) {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"TbtNvmDrvRetimerThruHrCtor: The retimer could not perform LSUP, status %d. Exiting...\n", status));
#endif
    goto free_hr;
  }

  return pCommunication;

free_hr:
  pHr->Dtor(pHr);
free_communication:
  TbtNvmDrvDeAllocateMem(pCommunication);
free_retimer:
  TbtNvmDrvDeAllocateMem(pRetimer);
  return NULL;
}