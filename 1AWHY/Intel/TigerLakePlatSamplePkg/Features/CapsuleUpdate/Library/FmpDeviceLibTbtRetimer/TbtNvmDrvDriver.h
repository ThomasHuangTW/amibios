/** @file
Driver responsibilities:
-- Implement UEFI interface to the program.
-- Execute common NVM update flow.
-- Delete all the acquired resources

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

#ifndef TBT_NVM_DRV_MAIN_
#define TBT_NVM_DRV_MAIN_


#include "TbtNvmDrvUtils.h"
#include "TbtNvmDrvDevice.h"
#include "TbtNvmDrvRetimerThruHr.h"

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
  );

/** Initializes the driver and install the FMP protocol

  @param[in] Devices Pointer to the devices interface array
  @param[in] NumOfDevices Number of devices to update
  @param[in] Guid 

  @retval TBT_STATUS_SUCCESS If auth passed
  @retval TBT_STATUS_TIMEOUT If device is not responding
  @retval TBT_STATUS_NON_RECOVERABLE_ERROR On any other communication error
  @retval TBT_STATUS_GENERIC_ERR If auth is failed
**/
EFI_STATUS
TbtNvmDrvInit (
  IN TARGET_DEVICE   *DeviceCommunicationMethods,
  IN EFI_GUID        Guid       
  );

#endif /* TBT_NVM_DRV_MAIN_ */
