/** @file
  Overclocking early post initializations.

@copyright
  INTEL CONFIDENTIAL
  Copyright 2018 - 2021 Intel Corporation.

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

#include <Uefi.h>
#include <Library/CpuCommonLib.h>
#include <Library/PeiOcLib.h>
#include <Library/DebugLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/PeiServicesLib.h>
#include <Library/CpuMailboxLib.h>
#include <Library/ConfigBlockLib.h>
#include <Library/PostCodeLib.h>
#include <Library/CpuPlatformLib.h>
#include <Library/PeiServicesTablePointerLib.h>
#include <Library/PeiMeLib.h>
#include <Ppi/SiPolicy.h>
#include <Ppi/Wdt.h>
#include <CpuAccess.h>
#include <Library/VoltageRegulatorCommands.h>
#include <Register/CommonMsr.h>
#include <Library/BaseOcFruLib.h>
#include <Library/PmcPrivateLib.h>

/**
  Initializes VREF BOOST Bit in EPOC as per the policy.
  Changing this configuration will result in cold reset for the system.

  @param[in] OverClockingConfig      Pointer to CPU Overclocking Policy instance

  @retval EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
ColdBootBoost (
  IN OVERCLOCKING_PREMEM_CONFIG *OverClockingConfig
  )
{
  UINT32                     EpocValue;

  EpocValue = PmcGetCpuEpoc ();
  if (OverClockingConfig->BoostRefVoltage != ((EpocValue & EPOC_VREF_BOOST_BIT_MASK) >> EPOC_VREF_BOOST_BIT_OFFSET)) {
    DEBUG ((DEBUG_INFO, "(OC) Modifying RefVoltage bit to select between 0.7v/1.0v as per the policy\n"));
    // toggle bit 1 in EPOC register
    EpocValue ^= EPOC_VREF_BOOST_BIT_MASK;
    PmcSetCpuEpoc (EpocValue);
    DEBUG ((DEBUG_INFO, "(OC) EPOC is set to : 0x%x ... Issuing Cold Reset\n", EpocValue));
    PerformWarmOrColdReset (COLD_RESET);
  } else {
    DEBUG ((DEBUG_INFO, "(OC) RefVoltage bit selection between 0.7v/1.0v is as per the policy\n"));
  }
  return EFI_SUCCESS;
}

/**
  Initializes Ring related overclocking settings.

  @param[in] OverClockingConfig      Pointer to CPU Overclocking Policy instance

  @retval EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
CpuOcInitRingSettings (
  IN OVERCLOCKING_PREMEM_CONFIG *OverClockingConfig
  )
{
  EFI_STATUS              Status;
  UINT32                  MailboxStatus;
  UINT32                  MailboxData;
  UINT32                  CurrentRingDownBin;
  UINT32                  CurrentRingAutoGV;

  ///
  /// Program Ring Downbin feature if needed
  ///
  Status = MailboxRead (MAILBOX_TYPE_OC, OC_LIB_CMD_GET_MISC_TURBO_CONTROL, &MailboxData, &MailboxStatus);
  if ((Status == EFI_SUCCESS) && (MailboxStatus == PCODE_MAILBOX_CC_SUCCESS)) {
    ///
    /// Ring Downbin mailbox command uses reverse encoding. 0 - Enable Ring Downbin, 1 - Disable Ring Downbin
    ///
    CurrentRingDownBin = (~MailboxData & MISC_TURBO_RING_DOWNBIN_MASK) >> MISC_TURBO_RING_DOWNBIN_OFFSET;
    if (OverClockingConfig->RingDownBin != CurrentRingDownBin) {
      DEBUG ((DEBUG_INFO, "(OC) Updating Ring Downbin = %X\n", OverClockingConfig->RingDownBin));
      MailboxData = (~OverClockingConfig->RingDownBin << MISC_TURBO_RING_DOWNBIN_OFFSET) & MISC_TURBO_RING_DOWNBIN_MASK;
      MailboxWrite(MAILBOX_TYPE_OC, OC_LIB_CMD_SET_MISC_TURBO_CONTROL, MailboxData, &MailboxStatus);
      if (MailboxStatus != PCODE_MAILBOX_CC_SUCCESS) {
        DEBUG ((DEBUG_ERROR, "(OC) Ring Downbin message failed, mailbox status = %X\n", MailboxStatus));
      }
    }
  }

  ///
  /// Disable Ring CCF Auto GV Down
  /// - Only can be disabled by BIOS writing 0->1 or 1 -> 1
  ///   PCODE fused is reverse encoding:
  ///   0: Enabled; 1: Disabled
  ///
  CurrentRingAutoGV = 0;
  if (OverClockingConfig->RingCcfAutoGvDisable) {
    Status = MailboxRead (MAILBOX_TYPE_PCODE, (OC_LIB_CMD_MISC_ALG_CONFIG | (MISC_ALG_READ_RING_AUTOGV_DISABLE << OC_PARAM_1_OFFSET)), &MailboxData, &MailboxStatus);
    if ((Status == EFI_SUCCESS) && (MailboxStatus == PCODE_MAILBOX_CC_SUCCESS)) {
      CurrentRingAutoGV = MailboxData & MISC_ALG_RING_AUTOGV_DISABLE_MASK;
      DEBUG ((DEBUG_INFO, "(OC) Ring CCF Auto GV based on fused default = %X\n", CurrentRingAutoGV));
    }
  } else {
    ///
    /// Disable Ring CCF Auto GV Down command uses reverse encoding.
    ///
    MailboxData = MISC_ALG_RING_CCF_AUTOGV_TO_DISABLE;
    MailboxWrite (MAILBOX_TYPE_PCODE, (OC_LIB_CMD_MISC_ALG_CONFIG | (MISC_ALG_WRITE_RING_AUTOGV_DISABLE << OC_PARAM_1_OFFSET)), MailboxData, &MailboxStatus);
    if (MailboxStatus != PCODE_MAILBOX_CC_SUCCESS) {
      DEBUG ((DEBUG_ERROR, "(OC) Disable Ring CCF Auto GV Down failed, mailbox status = %X\n", MailboxStatus));
    }
  }

  return Status;
}

/**
  Initializes IA/Core related overclocking settings.

  @param[in] OverClockingConfig      Pointer to CPU Overclocking Policy instance
  @param[out] ResetType              Pointer to CPU reset type to indicate which reset should be performed

  @retval EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
CpuOcInitCoreSettings(
  IN OVERCLOCKING_PREMEM_CONFIG *OverClockingConfig,
  OUT CPU_RESET_TYPE *ResetType
  )
{
  EFI_STATUS          Status;
  UINT32              LibStatus;
  AVX_RATIO_ITEM      CurrentAvxRatioOffset;
  AVX_RATIO_ITEM      RequestedAvxRatioOffset;
  UINT32              CurrentPllOffset;
  UINT32              RequestedPllOffset;
  UINT32              MailboxReadCommand;
  UINT32              MailboxWriteCommand;
  UINT32              MailboxData;
  UINT32              CurrentTjMaxOffset;
  UINT32              RequestedTjMaxOffset;
  UINT32              MiscGlobalConfigData;
  UINT8               DomainId;
  UINT16              CurrentPerCoreHtDisMask;
  UINT16              RequestedPerCoreHtDisMask;
  UINT8               CoreIndex;
  UINT16              NumberOfActiveCores;
  MSR_CORE_THREAD_COUNT_REGISTER MsrCoreThreadCountReg;
  UINT32              TempData;
  UINT8               Avx2Voltage;
  UINT8               Avx512Voltage;

  NumberOfActiveCores = 0;

  ///
  /// Configure the Pll Voltage offsets for each CPU domain
  ///

  //
  // Initialize
  //
  RequestedPllOffset  = 0x00;
  MailboxReadCommand  = 0x00;
  MailboxWriteCommand = 0x00;

  for (DomainId = OC_LIB_DOMAIN_ID_IA_CORE; DomainId <= OC_LIB_DOMAIN_ID_MEMORY_CONTROLLER; DomainId++ ) {

    switch (DomainId) {
      case OC_LIB_DOMAIN_ID_IA_CORE:
        RequestedPllOffset = OverClockingConfig->CorePllVoltageOffset;
        MailboxReadCommand = OC_READ_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_IA_CORE << OC_PARAM_2_OFFSET);
        MailboxWriteCommand = OC_WRITE_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_IA_CORE << OC_PARAM_2_OFFSET);
      break;

      case OC_LIB_DOMAIN_ID_GT:
        RequestedPllOffset = OverClockingConfig->GtPllVoltageOffset;
        MailboxReadCommand = OC_READ_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_GT << OC_PARAM_2_OFFSET);
        MailboxWriteCommand = OC_WRITE_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_GT << OC_PARAM_2_OFFSET);
      break;

      case OC_LIB_DOMAIN_ID_RING:
        RequestedPllOffset = OverClockingConfig->RingPllVoltageOffset;
        MailboxReadCommand = OC_READ_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_RING << OC_PARAM_2_OFFSET);
        MailboxWriteCommand = OC_WRITE_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_RING << OC_PARAM_2_OFFSET);
      break;

      case OC_LIB_DOMAIN_ID_SYSTEM_AGENT:
        RequestedPllOffset = OverClockingConfig->SaPllVoltageOffset;
        MailboxReadCommand = OC_READ_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_SYSTEM_AGENT << OC_PARAM_2_OFFSET);
        MailboxWriteCommand = OC_WRITE_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_SYSTEM_AGENT << OC_PARAM_2_OFFSET);
      break;

      case OC_LIB_DOMAIN_ID_MEMORY_CONTROLLER:
        RequestedPllOffset = OverClockingConfig->McPllVoltageOffset;
        MailboxReadCommand = OC_READ_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_MEMORY_CONTROLLER << OC_PARAM_2_OFFSET);
        MailboxWriteCommand = OC_WRITE_PLL_VOLTAGE_OFFSET_CMD | (OC_LIB_DOMAIN_ID_MEMORY_CONTROLLER << OC_PARAM_2_OFFSET);
      break;

      default:
      break;
    }

    ///
    /// Read the current PLL voltage offset
    ///
    MailboxRead (MAILBOX_TYPE_PCODE, MailboxReadCommand, &CurrentPllOffset, &LibStatus);
    if (LibStatus == PCODE_MAILBOX_CC_SUCCESS) {
      ///
      /// If needed, write the new PLL voltage offset
      ///
      if (RequestedPllOffset != CurrentPllOffset) {
        DEBUG ((DEBUG_INFO, "(OC) Current Pll offset for domain %d  = %X\n", DomainId, CurrentPllOffset));
        DEBUG ((DEBUG_INFO, "(OC) Requested Pll offset for domain %d = %X\n",DomainId, RequestedPllOffset));
        MailboxWrite (MAILBOX_TYPE_PCODE, MailboxWriteCommand, RequestedPllOffset, &LibStatus);
        if (LibStatus != EFI_SUCCESS) {
          DEBUG ((DEBUG_INFO, "(OC) Pll message failed for Domain %d, mailbox status = %X\n", DomainId, LibStatus));
        } else {
          *ResetType = WARM_RESET;
        }
      }
    }
  }

  ///
  /// Get the current AVX ratio from OC mailbox
  ///
  Status = GetAvxRatioOffset (&CurrentAvxRatioOffset, &LibStatus);
  if (LibStatus == OC_LIB_COMPLETION_CODE_SUCCESS) {
    DEBUG ((DEBUG_INFO, "(OC) Current AVX2 Ratio Offset   = %X\n", CurrentAvxRatioOffset.Avx2Ratio));
    DEBUG ((DEBUG_INFO, "(OC) Current AVX3 Ratio Offset   = %X\n", CurrentAvxRatioOffset.Avx3Ratio));
    DEBUG ((DEBUG_INFO, "(OC) Requested AVX2 Ratio Offset = %X\n", OverClockingConfig->Avx2RatioOffset));
    DEBUG ((DEBUG_INFO, "(OC) Requested AVX3 Ratio Offset = %X\n", OverClockingConfig->Avx3RatioOffset));
    RequestedAvxRatioOffset.Avx2Ratio = (UINT8) OverClockingConfig->Avx2RatioOffset;
    RequestedAvxRatioOffset.Avx3Ratio = (UINT8) OverClockingConfig->Avx3RatioOffset;

    if (CompareMem ((VOID *) &RequestedAvxRatioOffset,(VOID *) &CurrentAvxRatioOffset, sizeof (AVX_RATIO_ITEM))) {
      ///
      /// Set the requested AVX ratio to OC mailbox
      ///
      Status = SetAvxRatioOffset (RequestedAvxRatioOffset, &LibStatus);
      if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
        DEBUG ((DEBUG_ERROR, "(OC) Set AVX ratio offset failed. EFI Status = %X, Library Status = %X\n", Status, LibStatus));
      }
    }
  } else {
    DEBUG ((DEBUG_INFO, "(OC) Get AVX Ratio offset failed. EFI Status = %X, Library Status = %X\n", Status, LibStatus));
  }

  ///
  ///  Avx Voltage Guardband Scaling
  ///
  if (IsAvxVoltageGuardBandSupport()) {
    if (OverClockingConfig->Avx2VoltageScaleFactor != 0 || OverClockingConfig->Avx512VoltageScaleFactor != 0) {
      ///
      ///  Mailbox Format for AVX Voltage Scaling Command:
      ///  [15:8] Avx512 Voltage Guardband Scale Factor in U1.7 format
      ///  [7:0]  Avx2 Voltage Guardband Scale Factor in U1.7 format
      ///
      Avx2Voltage = OverClockingConfig->Avx2VoltageScaleFactor;
      if (Avx2Voltage > AVX_VOLTAGE_SCALING_MAX) {
        Avx2Voltage = AVX_VOLTAGE_SCALING_MAX;
      }
      TempData = (UINT32) (((Avx2Voltage * 128) + 50 ) / 100);
      MailboxData = TempData;

      Avx512Voltage = OverClockingConfig->Avx512VoltageScaleFactor;
      if (Avx512Voltage > AVX_VOLTAGE_SCALING_MAX) {
        Avx512Voltage = AVX_VOLTAGE_SCALING_MAX;
      }
      TempData = (UINT32) (((Avx512Voltage * 128) + 50 ) / 100);
      MailboxData |= TempData << AVX512_VOLTAGE_SCALING_OFFSET;

      Status = MailboxWrite (MAILBOX_TYPE_OC, OC_LIB_CMD_SET_AVX_VOLTAGE_GUARDBAND, MailboxData, &LibStatus);
      if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
        DEBUG ((DEBUG_ERROR, "OC: Error Writing Avx Voltage Guardband Scaling. EFI_STATUS = %r, Mailbox Status = %X\n", Status, LibStatus));
      }
    }
  }

  ///
  /// Read the current TjMax Offset
  ///
  CurrentTjMaxOffset = 0;
  MailboxReadCommand = 0;
  MailboxWriteCommand = 0;
  ///
  /// Get Tjmax Offset mailbox command
  ///
  OcGetTjMaxOffsetCmd (&MailboxReadCommand, &MailboxWriteCommand);
  MailboxRead (MAILBOX_TYPE_PCODE, MailboxReadCommand, &CurrentTjMaxOffset, &LibStatus);
  if (LibStatus == PCODE_MAILBOX_CC_SUCCESS) {
    RequestedTjMaxOffset = (UINT8) OverClockingConfig->TjMaxOffset;
    //
    // If needed, write the new TjMax Offset. 0 indicates no offset / keep hardware defaults.
    //
    if ((RequestedTjMaxOffset) && (RequestedTjMaxOffset != CurrentTjMaxOffset)) {
      DEBUG ((DEBUG_INFO, "(OC) Current TjMax Offset  = %X\n", CurrentTjMaxOffset));
      DEBUG ((DEBUG_INFO, "(OC) Requested TjMax Offset  = %X\n", RequestedTjMaxOffset));

      //
      // Check if TjMax Offset is within acceptable range of 10 to 63.
      //
      if ((RequestedTjMaxOffset >= 10) && (RequestedTjMaxOffset <= 63)) {
        MailboxWrite (MAILBOX_TYPE_PCODE, MailboxWriteCommand, RequestedTjMaxOffset, &LibStatus);
        if (LibStatus != EFI_SUCCESS) {
          DEBUG((DEBUG_ERROR, "(OC) Failed to change TjMax Offset to %X, mailbox status = %X\n", RequestedTjMaxOffset, LibStatus));
        } else {
          *ResetType = WARM_RESET;
        }
      } else {
        DEBUG ((DEBUG_INFO, "(OC) Requested TjMax Offset is out of range and will not be applied. Valid Range 10 to 63.\n"));
      }
    }
  }

  ///
  /// Fivr options are reverse encoded in the config block defintion
  /// We need to convert to the mailbox format before writing
  ///
  MiscGlobalConfigData = (UINT32) (((OverClockingConfig->BclkAdaptiveVoltage << MISC_GLOBAL_BCLK_ADAPTIVE_OFFSET) |
                                 ((~OverClockingConfig->FivrEfficiency & BIT0) << MISC_GLOBAL_FIVR_EFFICIENCY_OFFSET) |
                                 (~OverClockingConfig->FivrFaults & BIT0)) & MISC_GLOBAL_CFG_COMMAND_MASK);

  DEBUG ((DEBUG_INFO, "(OC) Set Misc Global Config = %X\n", MiscGlobalConfigData));
  Status = MailboxWrite (MAILBOX_TYPE_OC, OC_LIB_CMD_SET_MISC_GLOBAL_CONFIG, MiscGlobalConfigData, &LibStatus);
  if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
    DEBUG ((DEBUG_ERROR, "(OC) Set Misc Global Config Failed. EFI Status = %X, Library Status = %X\n", Status, LibStatus));
  }

  ///
  /// Program Thermal Velocity Boost (TVB) features
  ///
  Status = MailboxRead (MAILBOX_TYPE_OC, OC_LIB_CMD_GET_MISC_TURBO_CONTROL, &MailboxData, &LibStatus);
  if ((Status == EFI_SUCCESS) && (LibStatus == PCODE_MAILBOX_CC_SUCCESS)) {
    ///
    /// TVB Ratio Clipping and TVB Voltage Optimization programming.
    /// Mailbox encoding is reversed,0 = enable, 1 = disable.
    ///
    MailboxData = (UINT32) ((MailboxData & MISC_TURBO_RING_DOWNBIN_MASK) |
                        (((~OverClockingConfig->TvbRatioClipping << MISC_TURBO_TVB_RATIO_OFFSET) & MISC_TURBO_TVB_RATIO_MASK) |
                        ((~OverClockingConfig->TvbVoltageOptimization << MISC_TURBO_TVB_VOLTAGE_OFFSET) & MISC_TURBO_TVB_VOLTAGE_MASK)));
    DEBUG ((DEBUG_INFO, "(OC) Updating Thermal Velocity Boost settings, RatioClipping = %X, VoltageOptimization = %X\n", OverClockingConfig->TvbRatioClipping, OverClockingConfig->TvbVoltageOptimization));
    MailboxWrite (MAILBOX_TYPE_OC, OC_LIB_CMD_SET_MISC_TURBO_CONTROL, MailboxData, &LibStatus);
    if (LibStatus != EFI_SUCCESS) {
      DEBUG ((DEBUG_INFO, "(OC) Thermal Velocity Boost message failed, mailbox status = %X\n", LibStatus));
    }
  }
  ///
  /// Check Program Per-Core HT Disable mask supported or not
  ///
  if (IsPerCoreHtDisableSupport ()) {
    CurrentPerCoreHtDisMask = 0;
    MailboxReadCommand = 0;
    MailboxWriteCommand = 0;
    ///
    /// Get PerCore HT Disable mailbox command
    ///
    OcGetPerCoreHtDisableCmd (&MailboxReadCommand, &MailboxWriteCommand);
    MailboxRead (MAILBOX_TYPE_PCODE, MailboxReadCommand, (UINT32*) &CurrentPerCoreHtDisMask, &LibStatus);
    if (LibStatus == PCODE_MAILBOX_CC_SUCCESS) {
      RequestedPerCoreHtDisMask = OverClockingConfig->PerCoreHtDisable;
      ///
      /// If needed, write the new per core HT disable mask
      ///
      if (RequestedPerCoreHtDisMask != CurrentPerCoreHtDisMask) {
        DEBUG ((DEBUG_INFO, "(OC) Current per-core HT Disable mask = %X\n", CurrentPerCoreHtDisMask));
        DEBUG ((DEBUG_INFO, "(OC) Requested per-core HT Disable mask = %X\n", RequestedPerCoreHtDisMask));
        MailboxWrite (MAILBOX_TYPE_PCODE, MailboxWriteCommand, (UINT32) RequestedPerCoreHtDisMask, &LibStatus);
        if (LibStatus != EFI_SUCCESS) {
          DEBUG ((DEBUG_ERROR, "(OC) Per-core HT Disable command failed, mailbox status = %X\n", LibStatus));
        } else {
          ///
          /// We need to determine the reset type.
          /// If Disabling a core, warm reset is required
          /// If Enabling a core, a cold reset is required
          /// We will default to warm reset and check for the cold reset condition
          ///
          *ResetType = WARM_RESET;

          //
          // Read MSR for Active Core and Thread Count.
          //
          MsrCoreThreadCountReg.Uint64 = AsmReadMsr64 (MSR_CORE_THREAD_COUNT);
          NumberOfActiveCores  = (UINT16) MsrCoreThreadCountReg.Bits.Corecount;

          ///
          /// Check if a core HT is being enabled
          ///
          for (CoreIndex = 0 ; CoreIndex < NumberOfActiveCores; CoreIndex++) {
            if ( ((CurrentPerCoreHtDisMask >> CoreIndex) & BIT0) == 1 &&
                 ((RequestedPerCoreHtDisMask >> CoreIndex) & BIT0) == 0) {
              DEBUG ((DEBUG_INFO, "(OC) Cold Reset required for Per-core HT enable flow\n"));
              *ResetType = COLD_RESET;
            }
          }
        }
      }
    }
  }
  return Status;
}

/**
  Sets the requested OC configuration according the existing confiuration value.

  @param[in]  DomainId           ID for different Domain.
  @param[in]  CurrentVfItem      The current domain VfSettings.
  @param[in]  RequestedVfItem    The requested domain VfSettings.

  @retval EFI_STATUS
**/
EFI_STATUS
CpuOcConfigVfItem (
  IN UINT8                   DomainId,
  IN VOLTAGE_FREQUENCY_ITEM  *CurrentVfItem,
  IN VOLTAGE_FREQUENCY_ITEM  *RequestedVfItem
  )
{
  WDT_PPI                 *WdtPei;
  UINT32                  LibStatus;
  EFI_STATUS              Status;

  Status = EFI_SUCCESS;

  DEBUG ((DEBUG_INFO, "CpuOcConfigVfItem Start for Domain: %d\n", DomainId));

  if (CurrentVfItem->DomainId != RequestedVfItem->DomainId || CurrentVfItem->VfSettings.VfPointIndex != RequestedVfItem->VfSettings.VfPointIndex) {
    DEBUG ((DEBUG_ERROR, "(OC) CpuOcConfigVfItem: EFI_INVALID_PARAMETER.\n"));
    return EFI_INVALID_PARAMETER;
  }

  if (CompareMem ((VOID *)RequestedVfItem, (VOID *)CurrentVfItem, sizeof (VOLTAGE_FREQUENCY_ITEM))) {
    //
    // Locate WDT_PPI (ICC WDT PPI)
    //
    Status = PeiServicesLocatePpi (
               &gWdtPpiGuid,
               0,
               NULL,
               (VOID **) &WdtPei
               );
    if (EFI_ERROR (Status)) {
      return Status;
    }

    ///
    /// Arm watchdog timer for OC changes
    ///
    Status = WdtPei->ReloadAndStart (WDT_TIMEOUT_BETWEEN_PEI_DXE);

    ///
    /// Need to update the requested voltage/frequency values
    ///
    DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.VfPointIndex      = %d\n", RequestedVfItem->VfSettings.VfPointIndex));
    DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.MaxOcRatio        = %d\n", RequestedVfItem->VfSettings.MaxOcRatio));
    DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.VoltageTargetMode = %d\n", RequestedVfItem->VfSettings.VoltageTargetMode));
    DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.VoltageTarget     = %d\n", RequestedVfItem->VfSettings.VoltageTarget));
    DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.VoltageOffset     = %d\n", RequestedVfItem->VfSettings.VoltageOffset));
    DEBUG ((DEBUG_INFO, "(OC) CurrentVfItem.VfSettings.MaxOcRatio          = %d\n", CurrentVfItem->VfSettings.MaxOcRatio));
    DEBUG ((DEBUG_INFO, "(OC) CurrentVfItem.VfSettings.VoltageTargetMode   = %d\n", CurrentVfItem->VfSettings.VoltageTargetMode));
    DEBUG ((DEBUG_INFO, "(OC) CurrentVfItem.VfSettings.VoltageTarget       = %d\n", CurrentVfItem->VfSettings.VoltageTarget));
    DEBUG ((DEBUG_INFO, "(OC) CurrentVfItem.VfSettings.VoltageOffset       = %d\n", CurrentVfItem->VfSettings.VoltageOffset));

    Status = SetVoltageFrequencyItem (*RequestedVfItem, &LibStatus);
    if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
      DEBUG ((DEBUG_ERROR, "(OC) Set Core Voltage Frequency failed. EFI Status = %X, Library Status = %X\n", Status, LibStatus));
    }
  } else {
    DEBUG ((DEBUG_INFO, "(OC) Requested OC configuration is same as current setting.\n"));
  }

  DEBUG ((DEBUG_INFO, "CpuOcConfigVfItem End\n"));
  return Status;
}

/**
  Initializes CPU domain voltage settings for overclocking.

  @param[in] OverClockingConfig      Pointer to CPU Overclocking Policy instance

  @retval EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
CpuOcInitVoltageSettings (
  IN OVERCLOCKING_PREMEM_CONFIG *OverClockingConfig
  )
{
  EFI_STATUS              Status;
  OC_CAPABILITIES_ITEM    OcCaps;
  VOLTAGE_FREQUENCY_ITEM  CurrentVfItem;
  VOLTAGE_FREQUENCY_ITEM  RequestedVfItem;
  UINT32                  LibStatus;
  UINT8                   DomainId;
  UINT8                   MinDomainId;
  UINT8                   MaxDomainId;
  UINT8                   VfPointIndex;
  UINT8                   CoreVfPointCount;
  UINT32                  TempVccInVoltage;
  UINT32                  MailboxData;
  UINT32                  TempVccInMaxLimit;

  MinDomainId = OC_LIB_DOMAIN_ID_DDR;
  MaxDomainId = OC_LIB_DOMAIN_ID_SYSTEM_AGENT;
  Status = EFI_SUCCESS;
  VfPointIndex = 0;
  CoreVfPointCount = 0;

  ///
  ///  Config VccIn Max Voltage LimitMILLIVOLTS_PER_VOLT
  ///
  ///  Override new maximum VccIn Voltage Limit before any domain voltage override.
  ///  Multiplying by 2^13 (8192), then divide the result by 1000 to convert Millivolts to U3.13 Volts for PCODE VR Mailbox format request.
  ///  Adding half of divisor to dividend to account for rounding errors in fixed point arithmetic.
  ///
  if (OverClockingConfig->VccInMaxLimit != 0) {
    TempVccInMaxLimit = (UINT32)(((OverClockingConfig->VccInMaxLimit * U3_13V_EXPONENTS) + 500) / MILLIVOLTS_PER_VOLT);
    MailboxData = (UINT32)(TempVccInMaxLimit & OC_VCCIN_MAX_VOLTAGE_LIMIT_MASK);

    Status = MailboxWrite (MAILBOX_TYPE_VR_MSR, MAILBOX_WRITE_OC_VCCIN_MAX_LIMIT, MailboxData, &LibStatus);
    if ((Status != EFI_SUCCESS) || (LibStatus != PCODE_MAILBOX_CC_SUCCESS)) {
      DEBUG ((DEBUG_ERROR, "OC VR: Error Writing VccIn Max Limit. EFI_STATUS = %r, Mailbox Status = %X\n", Status, LibStatus));
    }
  }

  ///
  /// We will loop on the CPU domains to manage the voltage/frequency settings
  ///
  for (DomainId = MinDomainId; DomainId < MaxDomainId; DomainId++) {
    ///
    /// Only IA_CORE and RING is valid for CPU Core
    ///
    if ((DomainId == OC_LIB_DOMAIN_ID_IA_CORE) || (DomainId == OC_LIB_DOMAIN_ID_RING)) {
      ///
      /// Get OC Capabilities of the domain
      ///
      ZeroMem (&OcCaps, sizeof (OcCaps));
      OcCaps.DomainId = DomainId;
      Status = GetOcCapabilities (&OcCaps, &LibStatus);

      if (LibStatus == OC_LIB_COMPLETION_CODE_SUCCESS) {
        ///
        /// If any OC is supported on this domain, then proceed
        ///
        if (OcCaps.RatioOcSupported || OcCaps.VoltageOverridesSupported || OcCaps.VoltageOffsetSupported) {
          ///
          /// Need to populate the user requested settings from the Policy
          /// to determine if OC changes are desired.
          ///
          if (IsVfPointSelectionModeSupport () == TRUE) {
            if (DomainId == OC_LIB_DOMAIN_ID_IA_CORE) {
              ZeroMem (&CurrentVfItem, sizeof (CurrentVfItem));
              CurrentVfItem.DomainId = DomainId;

              ///
              /// Initialize the supported VfPointCount & each VF point ratio.
              ///
              for (VfPointIndex = 0; VfPointIndex < CPU_OC_MAX_VF_POINTS; VfPointIndex++) {
                CurrentVfItem.VfSettings.VfPointIndex = VfPointIndex + 1;
                Status = GetVoltageFrequencyItem (&CurrentVfItem, &LibStatus);
                if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
                  break;
                }
                CoreVfPointCount++;

                ///
                /// Initialize each supported VF point ratio.
                ///
                OverClockingConfig->CoreVfPointRatio[VfPointIndex] = CurrentVfItem.VfSettings.MaxOcRatio;
              }

              DEBUG ((DEBUG_INFO, "(OC) VF Point Count = %d\n", CoreVfPointCount));
              OverClockingConfig->CoreVfPointCount = CoreVfPointCount;
            }
          }
          ///
          /// Populate the user requested VfSettings struct
          ///
          ZeroMem (&CurrentVfItem, sizeof (CurrentVfItem));
          CurrentVfItem.DomainId = DomainId;
          ZeroMem (&RequestedVfItem, sizeof (RequestedVfItem));
          RequestedVfItem.DomainId = DomainId;

          if (DomainId == OC_LIB_DOMAIN_ID_IA_CORE) {
            RequestedVfItem.VfSettings.VoltageTargetMode = (UINT8) OverClockingConfig->CoreVoltageMode;
            if (RequestedVfItem.VfSettings.VoltageTargetMode == OC_LIB_OFFSET_ADAPTIVE) {
              RequestedVfItem.VfSettings.VoltageTarget = OverClockingConfig->CoreVoltageAdaptive;
            } else {
              RequestedVfItem.VfSettings.VoltageTarget = OverClockingConfig->CoreVoltageOverride;
            }

            if (OverClockingConfig->CoreVfPointOffsetMode == 0) {
              ///
              /// Get a copy of the current domain VfSettings from the Mailbox Library
              ///
              CurrentVfItem.VfSettings.VfPointIndex = 0;
              Status = GetVoltageFrequencyItem (&CurrentVfItem, &LibStatus);
              if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
                continue;
              }
              RequestedVfItem.VfSettings.MaxOcRatio    = (UINT8) OverClockingConfig->CoreMaxOcRatio;
              RequestedVfItem.VfSettings.VfPointIndex  = 0;
              RequestedVfItem.VfSettings.VoltageOffset = OverClockingConfig->CoreVoltageOffset;

              Status = CpuOcConfigVfItem (DomainId, &CurrentVfItem, &RequestedVfItem);
            } else {
              for (VfPointIndex = 0; VfPointIndex < OverClockingConfig->CoreVfPointCount; VfPointIndex++) {
                if (VfPointIndex >= CPU_OC_MAX_VF_POINTS) {
                  break;
                }

                ///
                /// Get a copy of the current domain VfSettings for each Vf point from the Mailbox Library
                ///
                CurrentVfItem.VfSettings.VfPointIndex = VfPointIndex + 1;
                Status = GetVoltageFrequencyItem (&CurrentVfItem, &LibStatus);
                if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
                  continue;
                }

                RequestedVfItem.VfSettings.MaxOcRatio    = CurrentVfItem.VfSettings.MaxOcRatio; ///< For info purpose, not change the current ratio.
                RequestedVfItem.VfSettings.VfPointIndex  = VfPointIndex + 1; ///< Update the VF Point Index.
                RequestedVfItem.VfSettings.VoltageOffset = OverClockingConfig->CoreVfPointOffset[VfPointIndex]; ///< Update the VF point offset.

                Status = CpuOcConfigVfItem (DomainId, &CurrentVfItem, &RequestedVfItem);
              }
            }
          } else if (DomainId == OC_LIB_DOMAIN_ID_RING) {
            ///
            /// Get a copy of the current domain VfSettings from the Mailbox Library
            ///
            CurrentVfItem.VfSettings.VfPointIndex = 0;
            Status = GetVoltageFrequencyItem (&CurrentVfItem, &LibStatus);
            if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
              continue;
            }

            RequestedVfItem.VfSettings.MaxOcRatio = (UINT8) OverClockingConfig->RingMaxOcRatio;
            RequestedVfItem.VfSettings.VoltageOffset = OverClockingConfig->RingVoltageOffset;

            RequestedVfItem.VfSettings.VoltageTargetMode = (UINT8) OverClockingConfig->RingVoltageMode;
            if (RequestedVfItem.VfSettings.VoltageTargetMode == OC_LIB_OFFSET_ADAPTIVE) {
              RequestedVfItem.VfSettings.VoltageTarget = OverClockingConfig->RingVoltageAdaptive;
            } else {
              RequestedVfItem.VfSettings.VoltageTarget = OverClockingConfig->RingVoltageOverride;
            }
            Status = CpuOcConfigVfItem (DomainId, &CurrentVfItem, &RequestedVfItem);
          }
        }
      } else {
        DEBUG ((DEBUG_ERROR, "(OC) GetOcCapabilities message failed. Library Status = %X, Domain = %X\n", LibStatus, DomainId));
      }
    }
  }

  ///
  ///  VccIn Fixed Voltage Override Programming
  ///
  ///  VccIn Fixed Voltage Override is defined milliVolt units. Mailbox interface requires voltage in U3.13V format.
  ///  After multiplying by 2^13 (8192), we must divide the result by 1000 to convert to Volts.
  ///  Adding half of divisor to dividend to account for rounding errors in fixed point arithmetic.
  ///
  if (OverClockingConfig->VccInVoltageOverride != 0) {
    TempVccInVoltage = OverClockingConfig->VccInVoltageOverride * 8192;
    TempVccInVoltage = (TempVccInVoltage + 500) / 1000;
    MailboxData = (UINT32)(TempVccInVoltage & VCCIN_FIXED_VOLTAGE_MASK);

    Status = MailboxWrite (MAILBOX_TYPE_OC, OC_LIB_CMD_SET_VCCIN_VOLTAGE, MailboxData, &LibStatus);
    if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
      DEBUG ((DEBUG_ERROR, "VR: Error Writing VccIn Fixed Voltage Override. EFI_STATUS = %r, Mailbox Status = %X\n", Status, LibStatus));
    }
  }

  return Status;
}

/**
  Initializes pre-memory Overclocking settings in the processor.

  @param[in] OverclockingtConfig      Pointer to Policy protocol instance

  @retval EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
CpuOcInitPreMem (
  IN SI_PREMEM_POLICY_PPI *SiPreMemPolicyPpi
  )
{
  EFI_STATUS    Status;
  OVERCLOCKING_PREMEM_CONFIG *OverClockingConfig;
  CPU_RESET_TYPE             ResetType;

  DEBUG((DEBUG_INFO, "CpuOcInitPreMem Start \n"));
  PostCode (0xC26);

  ResetType = NO_RESET;
  Status = GetConfigBlock ((VOID *) SiPreMemPolicyPpi, &gOverclockingPreMemConfigGuid, (VOID *) &OverClockingConfig);
  ASSERT_EFI_ERROR (Status);

  ///
  /// Check for Overclocking support
  ///
  if (OverClockingConfig->OcSupport == 0) {
    DEBUG ((DEBUG_INFO, "(OC) Overclocking is disabled. Bypassing CPU core overclocking flow.\n"));
    return EFI_SUCCESS;
  }

  ///
  /// Check for BoostRefVoltage configuration
  ///
  Status = ColdBootBoost (OverClockingConfig);

  ///
  /// Configure Ring related settings
  ///
  Status = CpuOcInitRingSettings (OverClockingConfig);

  ///
  /// Configure Core related settings
  ///
  Status = CpuOcInitCoreSettings (OverClockingConfig, &ResetType);

  ///
  /// Configure OC voltage settings
  ///
  Status = CpuOcInitVoltageSettings (OverClockingConfig);


  ///
  /// Perform reset if required by oc programming flows
  ///
  if (ResetType != NO_RESET) {
    DEBUG ((DEBUG_INFO, "(OC) Perform Reset, type = %X\n", ResetType));
    DEBUG ((DEBUG_INFO, "CpuOcInit Reset \n"));
    PostCode (0xC27);
    PerformWarmOrColdReset (ResetType);
  }

  DEBUG((DEBUG_INFO, "CpuOcInitPreMem End\n"));
  return Status;
}

/**
  This function will perform the BCLK warm reset overclocking flow.

  @param[in] UINT8  BclkSource       BCLK Source
  @param[in] UINT32 BclkFrequency    Required BCLK frequency in 10 KHz unit.

  @retval EFI_SUCCESS          Function successfully executed.

  Appropriate failure code on error.
**/
EFI_STATUS
EFIAPI
PerformBclkOcFlow (
  IN UINT8  BclkSource,
  IN UINT32 BclkFrequency
  )
{
  EFI_STATUS        Status;
  WDT_PPI           *WdtPei;
  UINT8             WarmResetRequired;
  UINT8             WdtTimeout;
  UINT32            MailboxStatus;
  UINT32            RequiredBclkFrequency;
  UINT32            MailboxReadCmd;
  UINT32            MailboxWriteCmd;
  UINT32            CurrentBclkFrequency;
  BOOLEAN           UpdateCpuBclk;

  Status = EFI_SUCCESS;
  WarmResetRequired = FALSE;
  WdtTimeout = FALSE;
  MailboxStatus = 0;
  RequiredBclkFrequency = 0;
  MailboxReadCmd = 0;
  MailboxWriteCmd = 0;
  UpdateCpuBclk = FALSE;

  //
  // Locate WDT_PPI (ICC WDT PPI)
  //
  Status = PeiServicesLocatePpi (
             &gWdtPpiGuid,
             0,
             NULL,
             (VOID **) &WdtPei
             );
  ASSERT_EFI_ERROR (Status);

  //
  // Check for WDT timeout on previous boot
  //
  WdtTimeout = WdtPei->CheckStatus();

  //
  // If no WDT timeout, ramp BCLK, otherwise, continue boot to recover.
  //
  if (WdtTimeout == FALSE) {

    if (BclkSource == PCH_BCLK) {
      Status = PeiHeciIccBclkMsg (&WarmResetRequired);
      if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_WARN, "(ICC) PeiHeciIccBclkMsg failed with Status = %X\n", Status));
        return Status;
      }
    } else if (BclkSource == CPU_BCLK && IsCpuBclkOcFreqSupport ()) {
      if (BclkFrequency != 0) {
        RequiredBclkFrequency = BclkFrequency * 10;
        OcGetCpuBclkFreqCmd (&MailboxReadCmd, &MailboxWriteCmd);
        DEBUG ((DEBUG_INFO, "(CPU BCLK) Required CPU BCLK (KHz)= %d\n", RequiredBclkFrequency));
        Status = MailboxRead (MAILBOX_TYPE_OC, MailboxReadCmd, &CurrentBclkFrequency, &MailboxStatus);
        DEBUG ((DEBUG_INFO, "(CPU BCLK) Current CPU BCLK (KHz) = %d\n", CurrentBclkFrequency));
        if ((RequiredBclkFrequency > (CurrentBclkFrequency + BCLK_ACCURACY_TOLERANCE)) || (CurrentBclkFrequency > (RequiredBclkFrequency + BCLK_ACCURACY_TOLERANCE))) {
          UpdateCpuBclk = TRUE;
        }
        //
        // Update CPU BCLK Frequency
        // - Require Bclk frequency is different with current Bclk frequency
        // - Bclk frequency accuracy tolerance greater than 500 KHz
        //
        if ((RequiredBclkFrequency != CurrentBclkFrequency) && (UpdateCpuBclk == TRUE)) {
          Status = MailboxWrite (MAILBOX_TYPE_OC, MailboxWriteCmd, RequiredBclkFrequency, &MailboxStatus);
          if ((Status == EFI_SUCCESS) && (MailboxStatus == PCODE_MAILBOX_CC_SUCCESS)) {
            WarmResetRequired = 1;
          }
        }
      }
    } else {
      return EFI_SUCCESS;
    }
    DEBUG ((DEBUG_INFO, "(OC) PerformBclkOcFlow start.\n"));

    if (WarmResetRequired == 1) {
      DEBUG ((DEBUG_INFO, "(OC) Acknowledged BCLK Ramp reset is required.\n"));

      //
      // Start the Watchdog Timer
      //
      Status = WdtPei->ReloadAndStart (60);
      ASSERT_EFI_ERROR (Status);

      //
      // Warm reset is required for BCLK frequency changes. The BCLK frequency
      // is ramped while the CPU is in reset.
      //
      DEBUG ((DEBUG_INFO, "(OC) Performing Warm Reset for BCLK frequency change.\n"));
      WdtPei->AllowKnownReset ();
      (*GetPeiServicesTablePointer ())->ResetSystem2 (EfiResetWarm, EFI_SUCCESS, 0, NULL);
    }
  }

  DEBUG ((DEBUG_INFO, "(OC) No BCLK warm reset required.\n"));
  return Status;
}

/**
  Initializes Overclocking settings in the processor.

  @param[in] *OcConfig                 - OcConfig Instance of OVERCLOCKING_PREMEM_CONFIG
  @param[in] *CpuConfigLibPreMemConfig - CpuConfigLibPreMemConfig Instance of CPU_CONFIG_LIB_PREMEM_CONFIG

  @retval EFI_SUCCESS
**/
EFI_STATUS
SaOcInit (
  IN OVERCLOCKING_PREMEM_CONFIG   *OcConfig,
  IN CPU_CONFIG_LIB_PREMEM_CONFIG *CpuConfigLibPreMemConfig
  )
{
  EFI_STATUS    Status;
  OC_CAPABILITIES_ITEM OcCaps;
  VOLTAGE_FREQUENCY_ITEM CurrentVfItem;
  VOLTAGE_FREQUENCY_ITEM RequestedVfItem;
  UINT32      LibStatus;
  UINT8       DomainId;
  BOOLEAN     VfUpdateNeeded;
  WDT_PPI     *gWdtPei;
  UINT32      CurrentRealtimeMemory;
  UINT32      CurrentDynamicMemoryChange;

  LibStatus = 0;
  VfUpdateNeeded = FALSE;

  DEBUG((DEBUG_INFO, "SaOcInit Start \n"));

  if (OcConfig->OcSupport == FALSE) {
    ///
    /// Overclocking is disabled
    ///
    DEBUG ((DEBUG_INFO, "(OC) Overclocking is disabled. Bypassing SA overclocking flow.\n"));
    return EFI_SUCCESS;
  }

  Status = EFI_SUCCESS;
  ZeroMem (&CurrentVfItem,sizeof (CurrentVfItem));
  ZeroMem (&RequestedVfItem,sizeof (RequestedVfItem));

  //
  // Locate WDT_PPI (ICC WDT PPI)
  //
  Status = PeiServicesLocatePpi (
             &gWdtPpiGuid,
             0,
             NULL,
             (VOID **) &gWdtPei
             );
  ASSERT_EFI_ERROR (Status);

  ///
  /// Update Realtime Memory Timings if needed
  ///
  MailboxRead(MAILBOX_TYPE_OC, OC_LIB_CMD_GET_REALTIME_MEMORY_STATUS, &CurrentRealtimeMemory, &LibStatus);
  if (OcConfig->RealtimeMemoryTiming != CurrentRealtimeMemory) {
    DEBUG ((DEBUG_INFO, "(OC) Current Realtime Memory Timing = %X\n", CurrentRealtimeMemory));
    DEBUG ((DEBUG_INFO, "(OC) Requested Realtime Memory Timing = %X\n", OcConfig->RealtimeMemoryTiming));
    MailboxWrite (MAILBOX_TYPE_OC, OC_LIB_CMD_SET_REALTIME_MEMORY_STATUS, OcConfig->RealtimeMemoryTiming, &LibStatus);
    if (LibStatus != EFI_SUCCESS) {
      DEBUG ((DEBUG_INFO, "(OC) Set Realtime Memory Timing Status failed, mailbox status = %X\n", LibStatus));
    }
  }

  MailboxRead(MAILBOX_TYPE_PCODE, MAILBOX_READ_OC_MISC_CONFIG, &CurrentDynamicMemoryChange, &LibStatus);
  if ( (LibStatus == PCODE_MAILBOX_CC_SUCCESS) &&
      (OcConfig->DynamicMemoryChange != (CurrentDynamicMemoryChange & DYNAMIC_MEMORY_TIMING_CHANGES_EN_MASK) >> 1)) {
    DEBUG ((DEBUG_INFO, "(OC) Current Dynamic Memory Change = %X\n", CurrentDynamicMemoryChange));
    DEBUG ((DEBUG_INFO, "(OC) Requested Dynamic Memory Change = %X\n", OcConfig->DynamicMemoryChange));
    MailboxWrite(MAILBOX_TYPE_PCODE, MAILBOX_WRITE_OC_MISC_CONFIG, (OcConfig->DynamicMemoryChange << 1) & DYNAMIC_MEMORY_TIMING_CHANGES_EN_MASK, &LibStatus);
    if (LibStatus != EFI_SUCCESS) {
      DEBUG ((DEBUG_INFO, "(OC) Set Dynamic Memory Change failed, mailbox status = %X\n", LibStatus));
    }
  }

  ///
  /// We will loop on the CPU domains to manage the voltage/frequency settings
  ///
  for (DomainId = OC_LIB_DOMAIN_ID_GT; DomainId <= OC_LIB_DOMAIN_ID_VCCIO; DomainId++) {
    ///
    /// Only GT, Uncore, IOA, and IOD are valid for System Agent
    ///
    if ((DomainId == OC_LIB_DOMAIN_ID_GT) || (DomainId == OC_LIB_DOMAIN_ID_SYSTEM_AGENT) || (DomainId == OC_LIB_DOMAIN_ID_VCCIO)) {
      ///
      /// Get OC Capabilities of the domain
      ///
      ZeroMem (&OcCaps,sizeof (OcCaps));
      OcCaps.DomainId = DomainId;
      Status = GetOcCapabilities (&OcCaps,&LibStatus);

      if (LibStatus == OC_LIB_COMPLETION_CODE_SUCCESS) {
        ///
        /// If any OC is supported on this domain, then proceed
        ///
        if (OcCaps.RatioOcSupported || OcCaps.VoltageOverridesSupported || OcCaps.VoltageOffsetSupported) {
          ///
          /// Need to populate the user requested settings from the policy
          /// to determine if OC changes are desired.
          ///
          ZeroMem (&CurrentVfItem,sizeof (CurrentVfItem));
          CurrentVfItem.DomainId = DomainId;

          ///
          /// Get a copy of the current domain VfSettings from the Mailbox Library
          ///
          Status = GetVoltageFrequencyItem (&CurrentVfItem,&LibStatus);
          if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
            continue;
          }

          ///
          /// Populate the user requested VfSettings struct
          ///
          ZeroMem (&RequestedVfItem,sizeof (RequestedVfItem));
          RequestedVfItem.DomainId = DomainId;
          switch (DomainId) {
            case OC_LIB_DOMAIN_ID_GT:
              RequestedVfItem.VfSettings.MaxOcRatio = (UINT8) OcConfig->GtMaxOcRatio;

              ///
              /// VoltageTarget has 2 uses and we need to update the target based
              /// on the voltagemode requested
              ///
              RequestedVfItem.VfSettings.VoltageTargetMode = (UINT8) OcConfig->GtVoltageMode;
              if (RequestedVfItem.VfSettings.VoltageTargetMode == OC_LIB_OFFSET_ADAPTIVE) {
                RequestedVfItem.VfSettings.VoltageTarget = OcConfig->GtExtraTurboVoltage;
              }
              else {
                RequestedVfItem.VfSettings.VoltageTarget = OcConfig->GtVoltageOverride;
              }
              RequestedVfItem.VfSettings.VoltageOffset = OcConfig->GtVoltageOffset;
              break;

            case OC_LIB_DOMAIN_ID_SYSTEM_AGENT:
              ///
              /// VoltageTarget has 2 uses and we need to update the target based
              /// on the voltagemode requested
              ///
              RequestedVfItem.VfSettings.VoltageTargetMode = (UINT8) OcConfig->SaVoltageMode;
              if (RequestedVfItem.VfSettings.VoltageTargetMode == OC_LIB_OFFSET_ADAPTIVE) {
                RequestedVfItem.VfSettings.VoltageTarget = OcConfig->SaExtraTurboVoltage;
              } else {
                RequestedVfItem.VfSettings.VoltageTarget = OcConfig->SaVoltageOverride;
              }
              RequestedVfItem.VfSettings.VoltageOffset = OcConfig->SaVoltageOffset;
              break;

            case OC_LIB_DOMAIN_ID_VCCIO:
              RequestedVfItem.VfSettings.VoltageTargetMode = OC_LIB_OFFSET_OVERRIDE;
              RequestedVfItem.VfSettings.VoltageTarget = OcConfig->VccIoVoltageOverride;
              break;
          }
          VfUpdateNeeded = (BOOLEAN) CompareMem ((VOID*)&RequestedVfItem,(VOID*)&CurrentVfItem,sizeof (VOLTAGE_FREQUENCY_ITEM));

          if (VfUpdateNeeded) {
            VfUpdateNeeded = FALSE;
            RequestedVfItem.VfSettings.VfResetRequest = VF_APPLIED_WARM_RESET_REQUEST;

            ///
            /// Arm watchdog timer for OC changes
            ///
            Status = gWdtPei->ReloadAndStart (WDT_TIMEOUT_BETWEEN_PEI_DXE);

            ///
            /// Need to update the requested voltage/frequency values
            ///
            DEBUG ((DEBUG_INFO, "(OC) Set Voltage Frequency for Domain = %X\n", DomainId));
            DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.MaxOcRatio     = %X\n", RequestedVfItem.VfSettings.MaxOcRatio));
            DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.TargetMode     = %X\n", RequestedVfItem.VfSettings.VoltageTargetMode));
            DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.VoltageTarget  = %X\n", RequestedVfItem.VfSettings.VoltageTarget));
            DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.VoltageOffset  = %X\n", RequestedVfItem.VfSettings.VoltageOffset));
            DEBUG ((DEBUG_INFO, "(OC) RequestedVfItem.VfSettings.VfResetRequest = %X\n", RequestedVfItem.VfSettings.VfResetRequest));
            DEBUG ((DEBUG_INFO, "(OC) CurrentVfItem.VfSettings.MaxOcRatio       = %X\n", CurrentVfItem.VfSettings.MaxOcRatio));
            DEBUG ((DEBUG_INFO, "(OC) CurrentVfItem.VfSettings.TargetMode       = %X\n", CurrentVfItem.VfSettings.VoltageTargetMode));
            DEBUG ((DEBUG_INFO, "(OC) CurrentVfItem.VfSettings.VoltageTarget    = %X\n", CurrentVfItem.VfSettings.VoltageTarget));
            DEBUG ((DEBUG_INFO, "(OC) CurrentVfItem.VfSettings.VoltageOffset    = %X\n", CurrentVfItem.VfSettings.VoltageOffset));

            Status = SetVoltageFrequencyItem (RequestedVfItem,&LibStatus);
            if ((Status != EFI_SUCCESS) || (LibStatus != OC_LIB_COMPLETION_CODE_SUCCESS)) {
              DEBUG ((DEBUG_WARN, "(OC) Set Voltage Frequency failed. EFI Status = %X, Library Status = %X\n", Status, LibStatus));
            } else {
              //
              // Warm reset is required for Uncore voltage change. New voltage will be applied in reset.
              //
              (*GetPeiServicesTablePointer ())->ResetSystem2 (EfiResetWarm, EFI_SUCCESS, 0, NULL);
            }
          }
        }
        else {
          DEBUG ((DEBUG_INFO, "(OC) No OC support for this Domain = %X\n", DomainId));
        }
      }
      else {
        DEBUG ((DEBUG_WARN, "(OC) GetOcCapabilities message failed. Library Status = %X, Domain = %X\n", LibStatus, DomainId));
      }
    }
  }

  Status = PerformBclkOcFlow ((UINT8) CpuConfigLibPreMemConfig->BclkSource, (UINT32) OcConfig->CpuBclkOcFrequency);
  DEBUG ((DEBUG_INFO, "(ICC) PerformBclkOcFlow status = %X.\n", Status));

  return Status;
}
