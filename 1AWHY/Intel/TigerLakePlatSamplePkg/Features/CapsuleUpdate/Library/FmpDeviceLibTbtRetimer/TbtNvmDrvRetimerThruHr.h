/** @file
Declares the interface for TbtNvmDrvRetimerThruHr class.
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

#ifndef TBT_NVM_DRV_RETIMER_THRU_HR_
#define TBT_NVM_DRV_RETIMER_THRU_HR_

#include "TbtNvmDrvUtils.h"
#include "TbtNvmDrvDevice.h"
#include "TbtNvmDrvHr.h"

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
  USB4_LANE          YflMasterLane;
  RETIMER_INDEX     RetimerIndex;
  TBT_HR            *Hr;
  TARGET_DEVICE     *Comm;
} RETIMER_THRU_HR;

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
  );

/** Constructs the Retimer thru HR module.
  Initializes all the internal data structures and initialize the required HW.

  @param PcieBdf The BDF of the HR connected to the target retimer.
  @param YflMasterLane The master lane of the YFL controller
  @param RetimerIndex The index of the retimer in the path from HR to the target retimer.
  @param ForcePwrFunc HR Force power function, applied if supplied.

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
