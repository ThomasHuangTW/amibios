/** @file
  VTD Info library.
  All function in this library is available for PEI, DXE, and SMM,
  But do not support UEFI RUNTIME environment call.

@copyright
  INTEL CONFIDENTIAL
  Copyright 2018 - 2019 Intel Corporation.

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

#include <Ppi/SiPolicy.h>
#include <Library/IoLib.h>
#include <Library/DebugLib.h>
#include <Library/BaseLib.h>
#include <Library/PciSegmentLib.h>
#include <Library/VtdInfoLib.h>
#include <Register/VtdRegs.h>

/**
  Get VTD Engine Base Address from PCD value

  @param[in]  VtdEngineNumber        - Engine number for which VTD Base Adderess is required.

  @retval   VTD Engine Base Address
**/
UINT32
GetVtdBaseAddress (
  IN UINT8        VtdEngineNumber
  )
{
  switch (VtdEngineNumber) {
    case 0:
      return PcdGet32(VtdEngine1BaseAddeess);
      break;
#if FixedPcdGetBool(PcdIpuEnable) == 1
    case 1:
      return PcdGet32(VtdEngine2BaseAddeess);
      break;
#endif
    case 2:
      return PcdGet32(VtdEngine3BaseAddeess);
      break;
#if FixedPcdGetBool(PcdITbtEnable) == 1
    case 3:
      return PcdGet32(VtdEngine4BaseAddeess);
      break;
    case 4:
      return PcdGet32(VtdEngine5BaseAddeess);
      break;
    case 5:
      return PcdGet32(VtdEngine6BaseAddeess);
      break;
    case 6:
      return PcdGet32(VtdEngine7BaseAddeess);
      break;
#endif
    default:
      return 0x0;
      break;
  }
}


/**
  Read VTD Engine Base Address from VTD BAR Offsets.

  @param[in]  VtdEngineNumber        - Engine number for which VTD Base Adderess is required.

  @retval   VTD Engine Base Address
**/
UINT32
ReadVtdBaseAddress (
  IN UINT8        VtdEngineNumber
  )
{
  UINT64              McD0BaseAddress;
  UINTN               MchBar;

  McD0BaseAddress = PCI_SEGMENT_LIB_ADDRESS (SA_SEG_NUM, SA_MC_BUS, 0, 0, 0);
  MchBar          = PciSegmentRead32 (McD0BaseAddress + R_SA_MCHBAR) & (~BIT0);

  switch (VtdEngineNumber) {
    case 0:
      return (MmioRead32 (MchBar + R_MCHBAR_VTD1_OFFSET) & (~BIT0));
      break;
#if FixedPcdGetBool(PcdIpuEnable) == 1
    case 1:
      return (MmioRead32 (MchBar + R_MCHBAR_VTD2_LOW_OFFSET) & (~BIT0));
      break;
#endif
    case 2:
      return (MmioRead32 (MchBar + R_MCHBAR_VTD3_OFFSET) & (~BIT0));
      break;
#if FixedPcdGetBool(PcdITbtEnable) == 1
    case 3:
      return (MmioRead32 (MchBar + R_MCHBAR_ITBT_PCIE_0_VTD_LOW_OFFSET) & (~BIT0));
      break;
    case 4:
      return (MmioRead32 (MchBar + R_MCHBAR_ITBT_PCIE_1_VTD_LOW_OFFSET) & (~BIT0));
      break;
    case 5:
      return (MmioRead32 (MchBar + R_MCHBAR_ITBT_PCIE_2_VTD_LOW_OFFSET) & (~BIT0));
      break;
    case 6:
      return (MmioRead32 (MchBar + R_MCHBAR_ITBT_PCIE_3_VTD_LOW_OFFSET) & (~BIT0));
      break;
#endif
    default:
      return 0x0;
      break;
  }
}

/**
  GetMaxVtdEngineNumber: Get Maximum Vtd Engine Number

  @retval Vtd Engine Number
**/
UINT8
GetMaxVtdEngineNumber(
  VOID
)
{
  return (UINT8)VTD_ENGINE_NUMBER;
}

/**
  GetIgdVtdOffset: Get IGD Vtd Engine Base Address

  @retval Vtd Engine Base Address for IGD
**/
UINT64
GetIgdVtdOffset(
  VOID
)
{
  return (UINT64)R_MCHBAR_VTD1_OFFSET;
}

/**
  GetIpuVtdLowOffset: Get IPU Vtd Engine Low Base Address

  @retval Vtd Engine Low Base Address for IPU
**/
UINT64
GetIpuVtdLowOffset(
  VOID
)
{
  return (UINT64)R_MCHBAR_VTD2_LOW_OFFSET;
}

/**
  GetItbtPcie0VtdLowOffset: Get iTBT PCIE0 Vtd Engine Low Base Address

  @retval Vtd Engine Low Base Address for iTBT PCIE0
**/
UINT32
GetItbtPcie0VtdLowOffset(
  VOID
)
{
  return (UINT32)R_MCHBAR_ITBT_PCIE_0_VTD_LOW_OFFSET;
}

/**
  GetItbtPcie1VtdLowOffset: Get iTBT PCIE1 Vtd Engine Low Base Address

  @retval Vtd Engine Low Base Address for iTBT PCIE1
**/
UINT32
GetItbtPcie1VtdLowOffset(
  VOID
)
{
  return (UINT32)R_MCHBAR_ITBT_PCIE_1_VTD_LOW_OFFSET;
}

/**
  GetItbtPcie2VtdLowOffset: Get iTBT PCIE2 Vtd Engine Low Base Address

  @retval Vtd Engine Low Base Address for iTBT PCIE2
**/
UINT32
GetItbtPcie2VtdLowOffset(
  VOID
)
{
  return (UINT32)R_MCHBAR_ITBT_PCIE_2_VTD_LOW_OFFSET;
}

/**
  GetItbtPcie3VtdLowOffset: Get iTBT PCIE3 Vtd Engine Low Base Address

  @retval Vtd Engine Low Base Address for iTBT PCIE3
**/
UINT32
GetItbtPcie3VtdLowOffset(
  VOID
)
{
  return (UINT32)R_MCHBAR_ITBT_PCIE_3_VTD_LOW_OFFSET;
}

/**
  GetIopVtdOffset: Get Iop Vtd Engine Base Address

  @retval Vtd Engine Base Address for all other - PEG, USB, SATA etc
**/
UINT32
GetIopVtdOffset(
  VOID
)
{
  return (UINT32)R_MCHBAR_VTD3_OFFSET;
}