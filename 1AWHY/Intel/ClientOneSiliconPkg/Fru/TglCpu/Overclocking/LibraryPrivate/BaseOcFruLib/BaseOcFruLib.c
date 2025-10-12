/** @file
  This file contains Overclocking tolopolgy for specific generation.

@copyright
  INTEL CONFIDENTIAL
  Copyright 2020 - 2021 Intel Corporation.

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

@par Specification
**/

#include <Library/DebugLib.h>
#include <Library/CpuPlatformLib.h>

/**
  This function return whether AVX2 and AVX512 voltage Guard Band supported.

  @retval TRUE  - AVX voltage Guard Band supported.
  @retval FALSE - AVX voltage Guard Band unsupported.
**/
BOOLEAN
IsAvxVoltageGuardBandSupport (
  VOID
  )
{
  return TRUE;
}

/**
  This function return whether Per Core HyperThread Disable supported.

  @retval TRUE  - Per Core HyperThread Disable supported.
  @retval FALSE - Per Core HyperThread Disable unsupported.
**/
BOOLEAN
IsPerCoreHtDisableSupport (
  VOID
  )
{
  return TRUE;
}

/**
  This function return PerCore HT Disable Command.

  @param[out]  ReadCommand   PerCore HT Disable Read Command
  @param[out]  WriteCommand  PerCore HT Disable Write Command
**/
VOID
OcGetPerCoreHtDisableCmd (
  OUT UINT32 *ReadCommand,
  OUT UINT32 *WriteCommand
  )
{

  ///
  /// TGL PCODE mailbox 0x37
  ///
  *ReadCommand  = (UINT32) 0x00000E37;
  *WriteCommand = (UINT32) 0x00000F37;
}

/**
  This function return TjMax Offset Command.

  @param[out]  ReadCommand   TjMax Offset Read Command
  @param[out]  WriteCommand  TjMax Offset Write Command
**/
VOID
OcGetTjMaxOffsetCmd (
  OUT UINT32 *ReadCommand,
  OUT UINT32 *WriteCommand
  )
{
  ///
  /// TGL PCODE mailbox SubCommand 0x4/0x5
  ///
  *ReadCommand  = (UINT32) 0x00000437;
  *WriteCommand = (UINT32) 0x00000537;
}

/**
  This function return whether VF point selection mode supported.

  @retval TRUE  - VF point selection mode supported.
  @retval FALSE - VF point selection mode unsupported.
**/
BOOLEAN
IsVfPointSelectionModeSupport (
  VOID
  )
{
  return FALSE;
}

/**
  This function return whether CPU BCLK OC Freq. supported.

  @retval TRUE  - CPU BCLK OC Freq. supported.
  @retval FALSE - CPU BCLK OC Freq. unsupported.
**/
BOOLEAN
IsCpuBclkOcFreqSupport (
  VOID
  )
{
  return TRUE;
}

/**
  This function return CPU BCLK Freq. mailbox command.

  @param[out]  ReadCommand   CPU BCLK Freq. Read Command
  @param[out]  WriteCommand  CPU BCLK Freq. Write Command
**/
VOID
OcGetCpuBclkFreqCmd (
  OUT UINT32 *ReadCommand,
  OUT UINT32 *WriteCommand
  )
{
  ///
  /// TGL OC mailbox 0x24/0x25
  ///
  *ReadCommand  = (UINT32) 0x00000024;
  *WriteCommand = (UINT32) 0x00000025;
}

