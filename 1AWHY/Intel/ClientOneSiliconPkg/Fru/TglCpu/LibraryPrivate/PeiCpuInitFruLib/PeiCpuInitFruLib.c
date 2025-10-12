/** @file
  This file is the implementation for PeiCpuInitFru library.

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

@par Specification
**/

#include <Register/CommonMsr.h>
#include <CpuRegs.h>
#include <CpuPowerMgmt.h>
#include <Library/PeiCpuInitFruLib.h>
#include <Library/PcdLib.h>
#include <Library/CpuPlatformLib.h>
#include <Register/Cpuid.h>
#include <Library/CpuMailboxLib.h>
#include <Library/PeiOcLib.h>
#include <Library/MsrFruLib.h>

///
/// Structure for CPU Strap settings
///
typedef struct {
  UINT32 HtDisabled              :  1; ///< Intel HT Technology Disable.
  UINT32 NumberOfActiveCores     :  4; ///< Number of Active Cores.
  UINT32 Bist                    :  1; ///< Built In Self Test (BIST) initiation.
  UINT32 FlexRatio               :  6; ///< Flex Ratio.
  UINT32 BootRatio               :  1; ///< Processor boot ratio; When set allows the processor to power up in maximum non-turbo ratio from the following boot.
  UINT32 JtagC10PowerGateDisable :  1; ///< JTAG Power gate disable.
  UINT32 Reserved                :  3; ///< RESERVED.
  UINT32 DisableCoreMask         :  8; ///< Disable core mask. Disable Core mask is a bitwise indication of which core should be disabled. Bit 0 - core 0, bit 7 - core 7.
  UINT32 Reserved2               :  7; ///< RESERVED.
} CPU_STRAP_SET;

/**
  Compare the hyper threading setup option against the CPU strap setting
  and in case of mismatch request a reset.

  @param[in] CpuStrapSetData           - The current strap setting data.
  @param[in] HyperThreading            - hyper threading setting from BIOS Setup option.

  @retval NO_RESET          - No reset is needed.
  @retval WARM_RESET        - Update requires a warm reset.
**/
CPU_RESET_TYPE
PeiCpuStrapHtEnableDisable (
  IN VOID              *CpuStrapSetData,
  IN UINT8             HyperThreading
  )
{
  CPU_STRAP_SET      *CpuStrapSet;
  CPU_RESET_TYPE     ResetType;
  UINT16             TotalThreadsPerCore;
  EFI_CPUID_REGISTER Cpuid0B;

  ResetType   = NO_RESET;
  CpuStrapSet = (CPU_STRAP_SET *) CpuStrapSetData;
  ZeroMem (&Cpuid0B, sizeof (EFI_CPUID_REGISTER));

  ///
  /// Read CPUID(0xB) with ECX=0 for number of logical processors per Core.
  /// This value does NOT change based on Intel HT Technology disable and core disables.
  ///
  Cpuid0B.RegEcx = 0;
  AsmCpuidEx (CPUID_EXTENDED_TOPOLOGY, 0, NULL, &Cpuid0B.RegEbx, NULL, NULL);
  TotalThreadsPerCore = (UINT16) Cpuid0B.RegEbx;

  if (TotalThreadsPerCore > 1) {
    ///
    /// HT is supported
    ///
    DEBUG ((DEBUG_INFO, "HT is supported\n"));
    ///
    /// Check if the configuration of HT matches the BIOS Setup option.
    ///
    if (CpuStrapSet->HtDisabled == HyperThreading) {
      ///
      /// HT configuration doesn't match BIOS Setup option; update the Strap Set Data and Issue a Warm reset
      ///
      DEBUG ((DEBUG_INFO, "HT configuration doesn't match the setup value\n"));
      CpuStrapSet->HtDisabled = !(HyperThreading);
      ResetType |= WARM_RESET;
    }
  } else {
    ///
    /// HT is not supported by default fusing.
    ///
    DEBUG ((DEBUG_WARN, "HT is NOT supported\n"));
    CpuStrapSet->HtDisabled = 1;
  }

  return ResetType;
}

/**
  Compare the cores enable/disable setup option against the CPU strap setting
  and in case of mismatch request a reset.

  @param[in] CpuStrapSetData      - The current strap setting.
  @param[in] ActiveCoreCount      - Active big core count.
  @param[in] ActiveSmallCoreCount - Active small core count.
  @param[in] DisableCoreMask      - Disable Core mask is a bitwise indication of which core should be disabled. Bit 0 - core 0, bit 7 - core 7.

  @retval NO_RESET          - No reset is needed.
  @retval WARM_RESET        - Update requires a warm reset.
  @retval COLD_RESET        - Update requires a cold reset.
**/
CPU_RESET_TYPE
PeiCpuStrapCoresEnableDisable (
  IN VOID              *CpuStrapSetData,
  IN UINT8             ActiveCoreCount,
  IN UINT8             ActiveSmallCoreCount,
  IN UINT32            DisableCoreMask
  )
{
  CPU_STRAP_SET                   *CpuStrapSet;
  CPU_RESET_TYPE                  ResetType;
  UINT8                           TotalNumberofCores;
  MSR_CORE_THREAD_COUNT_REGISTER  MsrCoreThreadCount;
  UINT32                          NumberOfActiveCores;
  UINT32                          NumberOfActiveThreads;
  OC_MAILBOX_ITEM                 EnabledCoresMsg;
  UINT32                          TempDisableCoreMask;
  UINT8                           DisableCoreCount;
  UINT32                          LibStatus;
  EFI_STATUS                      Status;

  ResetType          = NO_RESET;
  TotalNumberofCores = 0;
  DisableCoreCount   = 0;
  CpuStrapSet        = (CPU_STRAP_SET *) CpuStrapSetData;

  TotalNumberofCores        = GetCpuNumberofCores ();
  MsrCoreThreadCount.Uint64 = AsmReadMsr64 (MSR_CORE_THREAD_COUNT);
  NumberOfActiveCores       = MsrCoreThreadCount.Bits.Corecount;
  NumberOfActiveThreads     = MsrCoreThreadCount.Bits.Threadcount;

  DEBUG ((DEBUG_INFO, "Number of Total Cores = 0x%x. Number of Active Cores / Threads = 0x%x / 0x%x\n", TotalNumberofCores, NumberOfActiveCores, NumberOfActiveThreads));


  if (DisableCoreMask != 0 || CpuStrapSet->DisableCoreMask != (UINT8) DisableCoreMask) {
    //
    // Update ActiveCoreCount.
    //
    TempDisableCoreMask = DisableCoreMask;
    while (TempDisableCoreMask > 0) {
      if ((TempDisableCoreMask & 1) == 1) {
        DisableCoreCount ++;
      }
      TempDisableCoreMask >>= 1;
    }

    if (DisableCoreCount < TotalNumberofCores) {
      if (TotalNumberofCores - DisableCoreCount != ActiveCoreCount) {
        DEBUG ((DEBUG_WARN, "ActiveCoreCount setting mismatch the DisableCoreMask, will update it according DisableCoreMask.\n"));
      }

      if (DisableCoreCount == 0) {
        ActiveCoreCount = 0;
      } else {
        ActiveCoreCount = TotalNumberofCores - DisableCoreCount;
      }
    } else {
      DEBUG ((DEBUG_INFO, "Invalid Disable Core Mask Setting.\n"));
      return ResetType;
    }
  }

  //
  // Check if there is any "DisableCoreMask" configuration and whether it matches the BIOS Setup option.
  //
  if (CpuStrapSet->DisableCoreMask != (UINT8) DisableCoreMask) {
    DEBUG ((
      DEBUG_INFO,
      "DisableCoreMask value doesn't match the value from Setup = %x / %x\n",
      CpuStrapSet->DisableCoreMask,
      DisableCoreMask
      ));

    //
    // Step 1: BIOS is to query enabled core mask using BIOS mailbox OC_Interface.read_enabled_cores.
    //
    ZeroMem (&EnabledCoresMsg, sizeof (EnabledCoresMsg));
    EnabledCoresMsg.Interface.Fields.CommandCompletion = OC_LIB_CMD_READ_ENABLED_IA_CORES;
    EnabledCoresMsg.Interface.Fields.Param1            = 0xC;
    Status = MailboxRead (MAILBOX_TYPE_PCODE, EnabledCoresMsg.Interface.InterfaceData, &EnabledCoresMsg.Data, &LibStatus);
    if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
      DEBUG ((DEBUG_INFO, "BIOS failed to query enabled core mask.\n"));
      return ResetType;
    }

    //
    // Step 2: BIOS writes to STRAP bits 24:17 to update core mask.
    //
    CpuStrapSet->DisableCoreMask = (UINT8) DisableCoreMask;

    //
    // Step 3: BIOS writes to STRAP bits 4:1 to update active core number according the DisableCoreMask.
    //
    CpuStrapSet->NumberOfActiveCores = ActiveCoreCount;
    //
    // Step 4: BIOS pulls a cold reset.
    //
    ResetType |= COLD_RESET;
  }

  ///
  /// Check if the configuration of "Active Core" matches the BIOS Setup option.
  ///
  if (CpuStrapSet->NumberOfActiveCores != ActiveCoreCount) {
    DEBUG ((
      DEBUG_INFO,
      "NumberOfActiveCores doesn't match the value from Setup = %x / %x\n",
      CpuStrapSet->NumberOfActiveCores,
      ActiveCoreCount
      ));
    CpuStrapSet->NumberOfActiveCores = ActiveCoreCount;
    ResetType |= COLD_RESET;
  }

  return ResetType;
}

/**
  Compare the BIST setup option against the CPU strap setting
  and in case of mismatch request a reset.

  @param[in] CpuStrapSetData    - The current strap setting.
  @param[in] BistOnReset        - BistOnReset CPU Test Config Policy.

  @retval NO_RESET          - No reset is needed.
  @retval WARM_RESET        - Update requires a warm reset.
**/
CPU_RESET_TYPE
PeiCpuStrapBistEnableDisable (
  IN VOID              *CpuStrapSetData,
  IN UINT8             BistOnReset
  )
{
  CPU_STRAP_SET     *CpuStrapSet;

  CpuStrapSet = (CPU_STRAP_SET *) CpuStrapSetData;

  if (CpuStrapSet->Bist == BistOnReset) {
    return NO_RESET;
  } else {
    CpuStrapSet->Bist = BistOnReset;
    DEBUG ((DEBUG_INFO, "BIST configuration doesn't match the setup value\n"));
    return WARM_RESET;
  }
}

/**
  Compare the flex multiplier setup options against the CPU strap settings
  and in case of mismatch request a reset.

  @param[in] CpuStrapSetData    - The current strap setting.
  @param[in] CpuRatio           - CpuRatio CPU policy.

  @retval NO_RESET          - No reset is needed.
  @retval WARM_RESET        - Update requires a warm reset.
**/
CPU_RESET_TYPE
PeiCpuStrapProgramFlexMultiplier (
  IN VOID                        *CpuStrapSetData,
  IN UINT8                       CpuRatio
  )
{
  CPU_STRAP_SET             *CpuStrapSet;
  MSR_FLEX_RATIO_REGISTER   MsrFlexRatio;
  CPU_RESET_TYPE            ResetType;

  ResetType     = NO_RESET;
  CpuStrapSet   = (CPU_STRAP_SET *) CpuStrapSetData;

  DEBUG ((DEBUG_INFO, "Ratio from Policy is 0x%X\n", CpuRatio));

  ///
  /// Read and save current Flex Ratio data; disregard enable bit (MSR 194h [15:8])
  ///
  MsrFlexRatio.Uint64 = AsmReadMsr64 (MSR_FLEX_RATIO);
  DEBUG ((DEBUG_INFO, "Current Flex Ratio from MSR is 0x%X\n", MsrFlexRatio.Bits.FlexRatio));
  DEBUG ((DEBUG_INFO, "Current Flex Ratio from CPU Strap: 0x%X\n", CpuStrapSet->FlexRatio));
  ///
  /// Check and set Flex Ratio to requested ratio if possible
  ///
  if (CpuRatio == CpuStrapSet->FlexRatio) {
    ///
    /// Do nothing, ratio is already set to requested value and enabled
    ///
    DEBUG ((DEBUG_INFO, "No need to set Flex Ratio.\n"));
  } else {
    ///
    /// Set Flex Ratio to user selected value
    ///
    MsrFlexRatio.Bits.FlexRatio = CpuRatio;
    MsrFlexRatio.Bits.Enable = 1;
    AsmWriteMsr64 (MSR_FLEX_RATIO, MsrFlexRatio.Uint64);

    ///
    /// Set Soft Reset Data for Flex Ratio
    ///
    CpuStrapSet->FlexRatio = CpuRatio;

    ///
    /// Set RESET flag
    ///
    DEBUG ((DEBUG_INFO, "Setting Flex Ratio to 0x%X\n", CpuStrapSet->FlexRatio));
    ResetType = WARM_RESET;
  }

  return ResetType;
}

/**
  Compare the boot frequency setup option against the boot ratio strap setting
  and in case of mismatch request a reset.

  @param[in] CpuStrapSetData    - The current strap setting.
  @param[in] BootFrequency      - BootFrequency CPU policy.

  @retval NO_RESET          - No reset is needed.
  @retval WARM_RESET        - Update requires a warm reset.
**/
CPU_RESET_TYPE
PeiCpuStrapBootRatioEnableDisable (
  IN VOID                *CpuStrapSetData,
  IN UINT8               BootFrequency
  )
{
  CPU_STRAP_SET       *CpuStrapSet;
  CPU_RESET_TYPE      ResetType;

  ResetType   = NO_RESET;
  CpuStrapSet = (CPU_STRAP_SET *) CpuStrapSetData;

  ///
  /// Check if the configuration of BootRatio from Bit12 of strap setting is not aligned with the BootFrequency setup option.
  ///
  if (((CpuStrapSet->BootRatio == 1) && (BootFrequency == 0)) ||
      ((CpuStrapSet->BootRatio == 0) && (BootFrequency > 0))) {
    DEBUG ((
      DEBUG_INFO,
      "Boot Ratio strap setting of %x does not match the BootFrequency policy %x\n",
      CpuStrapSet->BootRatio,
      BootFrequency
      ));
    if (BootFrequency > 0) {
      CpuStrapSet->BootRatio = 1;
    } else {
      CpuStrapSet->BootRatio = 0;
    }
    ResetType |= WARM_RESET;
  }

  return ResetType;
}

/**
  Compare the JTAG power gate setup option against the CPU strap setting
  and in case of mismatch request a reset.

  @param[in] CpuStrapSet    - The current strap setting.
  @param[in] JtagC10PowerGateDisable - JtagC10PowerGateDisable CPU policy.

  @retval NO_RESET          - No reset is needed.
  @retval WARM_RESET        - Update requires a warm reset.
**/
CPU_RESET_TYPE
PeiCpuStrapJtagPowerGateEnableDisable (
  IN VOID                    *CpuStrapSetData,
  IN UINT8                   JtagC10PowerGateDisable
  )
{
  CPU_STRAP_SET       *CpuStrapSet;
  CPU_RESET_TYPE      ResetType;

  ResetType   = NO_RESET;
  CpuStrapSet = (CPU_STRAP_SET *) CpuStrapSetData;

  ///
  /// Check if the configuration of "JtagC10PowerGateDisable" from Bit13 of strap setting matches the BIOS Setup option.
  ///
  if (CpuStrapSet->JtagC10PowerGateDisable != JtagC10PowerGateDisable) {
    DEBUG ((
      DEBUG_INFO,
      "JtagC10PowerGateDisable strap setting doesn't match the value from Setup = %x / %x\n",
      CpuStrapSet->JtagC10PowerGateDisable,
      JtagC10PowerGateDisable
      ));
    CpuStrapSet->JtagC10PowerGateDisable = JtagC10PowerGateDisable;
    ResetType |= WARM_RESET;
  }

  return ResetType;
}

/**
  This function is to set the CPU Epoc on early phase and return the reset type.

  @param[in]  CpuConfigData  CPU Configuration

  @retval NO_RESET          - No reset is needed.
  @retval COLD_RESET        - Update requires a cold reset.
**/
CPU_RESET_TYPE
PeiCpuEarlyEpocSet (
  IN VOID *CpuConfigData
  )
{
  return NO_RESET;
}

