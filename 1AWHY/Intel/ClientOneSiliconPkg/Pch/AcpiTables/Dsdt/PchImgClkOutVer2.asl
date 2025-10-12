/**@file
  IPU IMG Clock Output Control
  Set of ACPI methods to enable, disable and select frequency of IMG Clock Output
  In Specs please refer to IMGCLKOUT_x where x is Clock Output index

 @copyright
  INTEL CONFIDENTIAL
  Copyright 2020 Intel Corporation.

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

  This file contains an 'Intel Peripheral Driver' and is uniquely identified as
  "Intel Reference Module" and is licensed for Intel CPUs and chipsets under
  the terms of your license agreement with Intel or your vendor. This file may
  be modified by the user, subject to additional terms of the license agreement.

@par Specification Reference:
**/

#include "Register/PchRegsClk.h"

Scope(\_SB)
{
  OperationRegion (ICLK, SystemMemory, Add(SBRG, Add(ShiftLeft(ICKP, 16), R_ICLK_PCR_CAMERA1)), 0x40)
  If(LEqual(PCHS, PCHL)) {
    Field(ICLK,AnyAcc,Lock,Preserve) {
      CLL0, 8,
      Offset(0x0C),
      CLL1, 8,
      Offset(0x18),
      CLL2, 8,
      Offset(0x24),
      CLL3, 8,
      Offset(0x30),
      CLL4, 8,
      Offset(0x3C),
      CLL5, 8,
    }
  } Else {
    Field(ICLK,AnyAcc,Lock,Preserve) {
      CLH0, 8,
      Offset(0x0C),
      CLH1, 8,
    }
  }

  //
  // Number Of Clocks
  //
  Method(NCLK, 0x0, NotSerialized)
  {
    If(LEqual(PCHS, PCHL)) {
      Return (6) // IMGCLKOUT_0, IMGCLKOUT_1, IMGCLKOUT_2, IMGCLKOUT_3, IMGCLKOUT_4, IMGCLKOUT_5
    } Else {
      Return (2) // IMGCLKOUT_0, IMGCLKOUT_1
    }
  }

  //
  // Clock Control
  //
  Method(CLKC, 0x2, NotSerialized)
  {
    //
    // Arg0 - Clock number (0:IMGCLKOUT_0, etc)
    // Arg1 - Desired state (0:Disable, 1:Enable)
    //
    If(LEqual(PCHS, PCHL)) {
      Switch(Arg0) {
        Case (0) {
          Store(CLL0, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_REQUEST)), ShiftLeft(Arg1, 1)), CLL0)
        }
        Case (1) {
          Store(CLL1, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_REQUEST)), ShiftLeft(Arg1, 1)), CLL1)
        }
        Case (2) {
          Store(CLL2, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_REQUEST)), ShiftLeft(Arg1, 1)), CLL2)
        }
        Case (3) {
          Store(CLL3, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_REQUEST)), ShiftLeft(Arg1, 1)), CLL3)
        }
        Case (4) {
          Store(CLL4, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_REQUEST)), ShiftLeft(Arg1, 1)), CLL4)
        }
        Case (5) {
          Store(CLL5, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_REQUEST)), ShiftLeft(Arg1, 1)), CLL5)
        }
      }
    } Else {
      Switch(Arg0) {
        Case (0) {
          Store(CLH0, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_REQUEST)), ShiftLeft(Arg1, 1)), CLH0)
        }
        Case (1) {
          Store(CLH1, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_REQUEST)), ShiftLeft(Arg1, 1)), CLH1)
        }
      }
    }
  }

  //
  // Clock Frequency
  //
  Method(CLKF, 0x2, NotSerialized)
  {
    //
    // Arg0 - Clock number (0:IMGCLKOUT_0, etc)
    // Arg1 - Clock frequency (0:24MHz, 1:19.2MHz)
    //
    If(LEqual(PCHS, PCHL)) {
      Switch(Arg0) {
        Case (0) {
          Store(CLL0, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_FREQUENCY)), Arg1), CLL0)
        }
        Case (1) {
          Store(CLL1, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_FREQUENCY)), Arg1), CLL1)
        }
        Case (2) {
          Store(CLL2, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_FREQUENCY)), Arg1), CLL2)
        }
        Case (3) {
          Store(CLL3, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_FREQUENCY)), Arg1), CLL3)
        }
        Case (4) {
          Store(CLL4, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_FREQUENCY)), Arg1), CLL4)
        }
        Case (5) {
          Store(CLL5, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_FREQUENCY)), Arg1), CLL5)
        }
      }
    } Else {
      Switch(Arg0) {
        Case (0) {
          Store(CLH0, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_FREQUENCY)), Arg1), CLH0)
        }
        Case (1) {
          Store(CLH1, Local0)
          Store(Or(And(Local0, Not(B_ICLK_PCR_FREQUENCY)), Arg1), CLH1)
        }
      }
    }
  }
} // \_SB
