/** @file
  Platform VTd Info Sample PEI driver.

  Copyright (c) 2018 - 2020, Intel Corporation.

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

**/

#include <PiPei.h>
#include <Ppi/VtdInfo.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <Library/PeiServicesLib.h>
#include <Library/DebugLib.h>
#include <Library/PciLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/PciSegmentLib.h>
#include <Library/VtdInfoLib.h>
#include <SetupVariable.h>
#include <Register/SaRegsHostBridge.h>
#include <Guid/VtdPmrInfoHob.h>
#include <IndustryStandard/Vtd.h>

typedef struct {
  EFI_ACPI_DMAR_HEADER                         DmarHeader;
  //
  // VTd engine - IOP
  //
  EFI_ACPI_DMAR_DRHD_HEADER                    IopDrhd;
} PLATFORM_VTD_INFO_IOP_PPI;

PLATFORM_VTD_INFO_IOP_PPI mPlatformIopVTdSample = {
  { // DmarHeader
    { // Header
      EFI_ACPI_4_0_DMA_REMAPPING_TABLE_SIGNATURE,
      sizeof(PLATFORM_VTD_INFO_IOP_PPI),
      EFI_ACPI_DMAR_REVISION,
    },
    0x26, // HostAddressWidth -- TO BE PATCHED
  },
  { // IopDrhd
    { // Header
      EFI_ACPI_DMAR_TYPE_DRHD,
      sizeof(EFI_ACPI_DMAR_DRHD_HEADER)
    },
    EFI_ACPI_DMAR_DRHD_FLAGS_INCLUDE_PCI_ALL, // Flags
    0, // Reserved
    0, // SegmentNumber
    /*
       IOP RegisterBaseAddress -- TO BE PATCHED:
       This address should match to the value in Silicon Policy
       In the preMem phase, we will only use one VTd hardware unit for PMR
    */
    0xFED91000
  },
};

EFI_PEI_PPI_DESCRIPTOR mPlatformIopVTdInfoSampleDesc = {
  (EFI_PEI_PPI_DESCRIPTOR_PPI | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
  &gEdkiiVTdInfoPpiGuid,
  &mPlatformIopVTdSample
};

VOID PlatformDisablePMR (IN UINTN VtdUnitBaseAddress);
VOID PlatformEnablePMR (IN UINTN VtdUnitBaseAddress);
VOID PlatformDisableDmar (IN UINTN VtdUnitBaseAddress);
VOID PlatformEnableDmar (IN UINTN VtdUnitBaseAddress);

/**
  Platform set all memory DMA protected.
  @param VtdUnitBaseAddress The base address of the VTd engine.
**/
VOID
PlatformSetDmaProtectAll (
  IN UINTN            VtdUnitBaseAddress
  )
{
  UINTN                 LowBottom;
  UINTN                 LowTop;
  UINT64                HighBottom;
  UINT64                HighTop;

  //
  // Initialization
  //

  LowBottom = 0;
  LowTop = 0;
  HighBottom = 0;
  HighTop = LShiftU64 (1, mPlatformIopVTdSample.DmarHeader.HostAddressWidth + 1);

  DEBUG ((DEBUG_INFO, "IOMMU BaseAdr(0x%x)\n", VtdUnitBaseAddress));
  DEBUG ((DEBUG_INFO, "HostAddressWidth - %d\n", mPlatformIopVTdSample.DmarHeader.HostAddressWidth));
  DEBUG ((DEBUG_INFO, "SetDmaProtectedRange [0x%x, 0x%x] [0x%016lx, 0x%016lx]\n", LowBottom, LowTop, HighBottom, HighTop));

  MmioWrite32 (VtdUnitBaseAddress + R_PMEN_LOW_BASE_REG,    LowBottom);
  MmioWrite32 (VtdUnitBaseAddress + R_PMEN_LOW_LIMITE_REG,  LowTop);
  MmioWrite64 (VtdUnitBaseAddress + R_PMEN_HIGH_BASE_REG,   HighBottom);
  MmioWrite64 (VtdUnitBaseAddress + R_PMEN_HIGH_LIMITE_REG, HighTop);
}

/**
  Return if the PMR is enabled.

  @param VtdUnitBaseAddress The base address of the VTd engine.

  @retval TRUE  PMR is enabled.
  @retval FALSE PMR is disabled or unsupported.
**/
BOOLEAN
PlatformIsPmrEnabled (
  IN UINTN         VtdUnitBaseAddress
  )
{
  UINT32        Reg32;
  VTD_CAP_REG   CapReg;

  CapReg.Uint64 = MmioRead64 (VtdUnitBaseAddress + R_CAP_REG);
  if (CapReg.Bits.PLMR == 0 || CapReg.Bits.PHMR == 0) {
    DEBUG ((DEBUG_ERROR, "IOMMU BaseAdr(0x%x) CapReg.PLMR - 0x%x, CapReg.PHMR - 0x%x\n", VtdUnitBaseAddress, CapReg.Bits.PLMR, CapReg.Bits.PHMR));
    return FALSE;
  }

  Reg32 = MmioRead32 (VtdUnitBaseAddress + R_PMEN_ENABLE_REG);
  if ((Reg32 & BIT0) == 0) {
    DEBUG ((DEBUG_INFO, "IOMMU BaseAdr(0x%x) PMR Disabled\n", VtdUnitBaseAddress));
    return FALSE;
  }

  DEBUG ((DEBUG_INFO, "IOMMU BaseAdr(0x%x) PMR Enabled\n", VtdUnitBaseAddress));
  return TRUE;
}

/**
  Initialize VTd register.
  @retval     EFI_SUCCESS      The function complete the all system memory protection in platform driver.
  @retval     EFI_NOT_READY    Notify core driver to complete the all system memory protection.
**/
EFI_STATUS
InitGlobalVtd (
  VOID
  )
{
  UINT32              IopVtdBarReg;
  UINT32              McD0BaseAddress;
  UINT32              MchBar;
  BOOLEAN             isPmrEnabled;

  DEBUG ((DEBUG_INFO, "InitGlobalVtd\n"));

  McD0BaseAddress  = PCI_SEGMENT_LIB_ADDRESS (SA_SEG_NUM, SA_MC_BUS, 0, 0, 0);
  MchBar = PciSegmentRead32 (McD0BaseAddress + R_SA_MCHBAR) & ~B_SA_MCHBAR_MCHBAREN_MASK;
  DEBUG ((DEBUG_INFO, "MchBar - %x\n", MchBar));

  IopVtdBarReg = (MmioRead32 (MchBar + GetIopVtdOffset())&~1);
  DEBUG ((DEBUG_INFO, "Original IOP VTd BAR - %x\n", IopVtdBarReg));

  if (IopVtdBarReg == (mPlatformIopVTdSample.IopDrhd.RegisterBaseAddress)) {
    isPmrEnabled = PlatformIsPmrEnabled (IopVtdBarReg);

    if (isPmrEnabled) {
      PlatformEnableDmar (IopVtdBarReg);
    }

    PlatformDisablePMR (IopVtdBarReg);
    PlatformSetDmaProtectAll (IopVtdBarReg);
    PlatformEnablePMR(IopVtdBarReg);

    if (isPmrEnabled) {
      PlatformDisableDmar (IopVtdBarReg);
    }
  } else {
    MmioWrite32 (MchBar + GetIopVtdOffset(), (UINT32)mPlatformIopVTdSample.IopDrhd.RegisterBaseAddress | BIT0);
    DEBUG ((DEBUG_INFO, "IOP VTd - %x\n", (MmioRead32 (MchBar + GetIopVtdOffset()))));

    return EFI_NOT_READY;
  }

  return EFI_SUCCESS;
}

/**
  Platform set DMA protected region.
  @param VtdUnitBaseAddress The base address of the VTd engine.
**/
VOID
PlatformSetDmaProtectedRange (
  IN UINTN            VtdUnitBaseAddress
  )
{
  EFI_STATUS            Status;
  VTD_PMR_INFO_HOB      *VtdPmrHob;
  VOID                  *VtdPmrHobPtr;
  UINTN                 LowBottom;
  UINTN                 LowTop;
  UINT64                HighBottom;
  UINT64                HighTop;

  //
  // Initialization
  //
  Status                = EFI_SUCCESS;
  VtdPmrHobPtr          = GetFirstGuidHob (&gVtdPmrInfoDataHobGuid);
  if (VtdPmrHobPtr == NULL) {
    Status = EFI_UNSUPPORTED;
    DEBUG ((DEBUG_ERROR, "VtdPmrHobPtr == NULL, Status - 0x%r\n", Status));
    return;
  }

  VtdPmrHob             = GET_GUID_HOB_DATA (VtdPmrHobPtr);
  LowBottom = VtdPmrHob->ProtectedLowBase;
  LowTop = VtdPmrHob->ProtectedLowLimit - VtdPmrHob->ProtectedLowBase;
  HighBottom = VtdPmrHob->ProtectedHighBase;
  HighTop = VtdPmrHob->ProtectedHighLimit - VtdPmrHob->ProtectedHighBase;

  DEBUG ((DEBUG_INFO, "SetDmaProtectedRange(0x%x) \n", VtdUnitBaseAddress));
  DEBUG ((DEBUG_INFO, "[0x%x, 0x%x] [0x%016lx, 0x%016lx]\n", LowBottom, LowTop, HighBottom, HighTop));

  MmioWrite32 (VtdUnitBaseAddress + R_PMEN_LOW_BASE_REG,    VtdPmrHob->ProtectedLowBase);
  MmioWrite32 (VtdUnitBaseAddress + R_PMEN_LOW_LIMITE_REG,  VtdPmrHob->ProtectedLowLimit - 1);
  MmioWrite64 (VtdUnitBaseAddress + R_PMEN_HIGH_BASE_REG,   VtdPmrHob->ProtectedHighBase);
  MmioWrite64 (VtdUnitBaseAddress + R_PMEN_HIGH_LIMITE_REG, VtdPmrHob->ProtectedHighLimit - 1);
}

/**
  Platform enable PMR
  @param VtdUnitBaseAddress The base address of the VTd engine.
**/
VOID
PlatformEnablePMR (
  IN UINTN            VtdUnitBaseAddress
  )
{
  UINT32                Reg32;
  EFI_STATUS            Status;
  VTD_CAP_REG           CapReg;

  Status                = EFI_SUCCESS;
  DEBUG ((DEBUG_INFO, "IOMMU BaseAdr(0x%x) \n", VtdUnitBaseAddress));

  CapReg.Uint64 = MmioRead64 (VtdUnitBaseAddress + R_CAP_REG);
  if (CapReg.Bits.PLMR == 0 || CapReg.Bits.PHMR == 0) {
    DEBUG ((DEBUG_ERROR, "CapReg.PLMR - 0x%x, CapReg.PHMR - 0x%x\n", CapReg.Bits.PLMR, CapReg.Bits.PHMR));
    Status = EFI_UNSUPPORTED;
  }

  Reg32 = MmioRead32 (VtdUnitBaseAddress + R_PMEN_ENABLE_REG);
  if (Reg32 == 0xFFFFFFFF) {
    DEBUG ((DEBUG_ERROR, "R_PMEN_ENABLE_REG - 0x%x\n", Reg32));
    Status = EFI_ABORTED;
  }

  if (((Reg32 & BIT0) == 0) && (Status == EFI_SUCCESS)) {
    MmioWrite32 (VtdUnitBaseAddress + R_PMEN_ENABLE_REG, BIT31);
    do {
      Reg32 = MmioRead32 (VtdUnitBaseAddress + R_PMEN_ENABLE_REG);
    } while((Reg32 & BIT0) == 0);
  }

  DEBUG ((DEBUG_INFO, "EnablePmr Status - %r\n", Status));
}

/**
  Platform enable TE
  BIOS use TBT TE with a null root entry table to block VT-d engine access to block any DMA traffic while building environment to protect system memory.
  @param VtdUnitBaseAddress The base address of the VTd engine.
**/
VOID
PlatformEnableDmar (
  IN UINTN            VtdUnitBaseAddress
  )
{
  UINT32              Reg32;
  UINT32              RootEntryTable;
  //
  // Initialization
  //
  RootEntryTable      = 0xFED20000; // A null root entry table
  DEBUG ((DEBUG_INFO, "0x%x, set RootEntryTable to 0x%x\n", VtdUnitBaseAddress, RootEntryTable));

  //
  // Set RootEntryTable to a null root entry table that can't do DMA transcation
  //
  MmioWrite64 (VtdUnitBaseAddress + R_RTADDR_REG, (UINT64)(UINTN)RootEntryTable);

  //
  // Set TE
  //
  MmioWrite32 (VtdUnitBaseAddress + R_GCMD_REG, B_GMCD_REG_TE);
  DEBUG((DEBUG_INFO, "EnableTE: Waiting B_GSTS_REG_TE ...\n"));
  do {
    Reg32 = MmioRead32 (VtdUnitBaseAddress + R_GSTS_REG);
  } while ((Reg32 & B_GSTS_REG_TE) == 0);

  DEBUG ((DEBUG_INFO, "EnableTE Set\n"));
}

/**
  Platform Disable TE
  BIOS and SINIT use TBT TE with a null root entry table to block VT-d engine access to block any DMA traffic while building environment to protect system memory.
  @param VtdUnitBaseAddress The base address of the VTd engine.
**/
VOID
PlatformDisableDmar (
  IN UINTN            VtdUnitBaseAddress
  )
{
  UINT32              Reg32;
  UINT32              RootEntryTable;
  EFI_STATUS          Status;
  UINT32              Command;
  //
  // Initialization
  //
  RootEntryTable      = 0; // A null root entry table
  DEBUG ((DEBUG_INFO, "0x%x, set RootEntryTable to 0x%x\n", VtdUnitBaseAddress, RootEntryTable));

  //
  // Set RootEntryTable to a null root entry table that can't do DMA transcation
  //
  MmioWrite64 (VtdUnitBaseAddress + R_RTADDR_REG, (UINT64)(UINTN)RootEntryTable);

  //
  // Set TE (Translation Enable: BIT31) of Global command register to zero
  //
  Reg32 = MmioRead32 (VtdUnitBaseAddress + R_GSTS_REG);
  Status = (Reg32 & 0x96FFFFFF);       // Reset the one-shot bits
  Command = (Status & ~B_GMCD_REG_TE);
  MmioWrite32 (VtdUnitBaseAddress + R_GCMD_REG, Command);

  //
  // Poll on TE Status bit of Global status register to become zero
  //
  do {
    Reg32 = MmioRead32 (VtdUnitBaseAddress + R_GSTS_REG);
  } while ((Reg32 & B_GSTS_REG_TE) == B_GSTS_REG_TE);

  //
  // Set SRTP (Set Root Table Pointer: BIT30) of Global command register in order to update the root table pointer
  //
  Reg32 = MmioRead32 (VtdUnitBaseAddress + R_GSTS_REG);
  Status = (Reg32 & 0x96FFFFFF);       // Reset the one-shot bits
  Command = (Status | B_GMCD_REG_SRTP);
  MmioWrite32 (VtdUnitBaseAddress + R_GCMD_REG, Command);

  do {
    Reg32 = MmioRead32 (VtdUnitBaseAddress + R_GSTS_REG);
  } while((Reg32 & B_GSTS_REG_RTPS) == 0);

  DEBUG ((DEBUG_INFO, "Disable Set\n"));
}

/**
  Platform Disable PMR
  @param VtdUnitBaseAddress The base address of the VTd engine.
**/
VOID
PlatformDisablePMR (
  IN UINTN            VtdUnitBaseAddress
  )
{
  UINT32              Reg32;
  EFI_STATUS          Status;
  VTD_CAP_REG         CapReg;

  //
  // Initialization
  //
  Status = EFI_SUCCESS;
  DEBUG ((DEBUG_INFO, "IOMMU BaseAdr(0x%x) \n", VtdUnitBaseAddress));

  CapReg.Uint64 = MmioRead64 (VtdUnitBaseAddress + R_CAP_REG);
  if (CapReg.Bits.PLMR == 0 || CapReg.Bits.PHMR == 0) {
    Status = EFI_UNSUPPORTED;
  }

  Reg32 = MmioRead32 (VtdUnitBaseAddress + R_PMEN_ENABLE_REG);
  if (Reg32 == 0xFFFFFFFF) {
    DEBUG ((DEBUG_ERROR, "R_PMEN_ENABLE_REG - 0x%x\n", Reg32));
    Status = EFI_ABORTED;
  }

  if (((Reg32 & BIT0) != 0) && (Status == EFI_SUCCESS)) {
    MmioWrite32 (VtdUnitBaseAddress + R_PMEN_ENABLE_REG, 0x0);
    do {
      Reg32 = MmioRead32 (VtdUnitBaseAddress + R_PMEN_ENABLE_REG);
    } while((Reg32 & BIT0) != 0);
  }

  DEBUG ((DEBUG_INFO, "DisablePmr Status - %r\n", Status));
}

/**
  The callback function for SiInitDone.
  It reinstalls VTD_INFO_PPI.

  @param[in]  PeiServices       General purpose services available to every PEIM.
  @param[in]  NotifyDescriptor  Notify that this module published.
  @param[in]  Ppi               PPI that was installed.

  @retval     EFI_SUCCESS       The function completed successfully.
**/
EFI_STATUS
EFIAPI
SiInitDonePpiNotifyCallback (
  IN CONST EFI_PEI_SERVICES     **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR  *NotifyDescriptor,
  IN VOID                       *Ppi
  )
{
  EFI_STATUS               Status;
#if FixedPcdGetBool(PcdIpuEnable) == 1
  UINT32                   VtdBase;
#endif
  Status                   = EFI_UNSUPPORTED;
  DEBUG ((DEBUG_INFO, "SiInitDonePpiNotifyCallback for iommu\n"));

  Status = PeiServicesInstallPpi (&mPlatformIopVTdInfoSampleDesc);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR , "Failed to install a ppi - %r\n", Status));
  }

  //
  //Enable IPU IOMMU PMR
  //TODO: WA Tag for PMR enabling on individual IOMMU
  //
#if FixedPcdGetBool(PcdIpuEnable) == 1
  VtdBase = ReadVtdBaseAddress (1);
  if (VtdBase != 0) {
    PlatformSetDmaProtectedRange (VtdBase);
    PlatformEnablePMR (VtdBase);
  } else {
    DEBUG ((DEBUG_ERROR, "IPU VTd base is zero, don't enable PMR\n"));
    Status = EFI_UNSUPPORTED;
  }
#endif

  return Status;
}

#if FixedPcdGetBool(PcdFspModeSelection) == 1
EFI_PEI_NOTIFY_DESCRIPTOR mSiInitDoneNotifyList = {
  (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
  &gFspSiliconInitDonePpiGuid,
  (EFI_PEIM_NOTIFY_ENTRY_POINT) SiInitDonePpiNotifyCallback
};
#else
EFI_PEI_NOTIFY_DESCRIPTOR mSiInitDoneNotifyList = {
  (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
  &gEndOfSiInitPpiGuid,
  (EFI_PEIM_NOTIFY_ENTRY_POINT) SiInitDonePpiNotifyCallback
};
#endif

/**
  The callback function for EndOfPeiPpi.
  It enables IGD IOMMU PMR

  @param[in]  PeiServices       General purpose services available to every PEIM.
  @param[in]  NotifyDescriptor  Notify that this module published.
  @param[in]  Ppi               PPI that was installed.

  @retval     EFI_SUCCESS            The function completed successfully.
  @retval     EFI_UNSUPPORTED        Either IGD or IPU VTd is disabled or not supported
**/
EFI_STATUS
EFIAPI
EndOfPeiPpiNotifyCallback (
  IN CONST EFI_PEI_SERVICES     **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR  *NotifyDescriptor,
  IN VOID                       *Ppi
  )
{
  EFI_STATUS          Status;
  UINT32              VtdBase;
  UINT8               Index;
  DEBUG ((DEBUG_INFO, "EndOfPeiPpiNotifyCallback for iommu: Enable IGD PMR and iTBT TE\n"));
  Status = EFI_SUCCESS;

  //
  // Enable IGD IOMMU PMR
  //
  VtdBase = ReadVtdBaseAddress (0);
  if (VtdBase != 0) {
    PlatformSetDmaProtectedRange (VtdBase);
    PlatformEnablePMR (VtdBase);
  } else {
    DEBUG ((DEBUG_ERROR, "IGD VTd base is zero\n"));
    Status = EFI_UNSUPPORTED;
  }

  // Enable iTBT IOMMU DMAR
  for (Index = 0; Index < MAX_ITBT_PCIE_PORT; Index++){
    VtdBase = ReadVtdBaseAddress (Index + 3);
    if (VtdBase != 0) {
        PlatformEnableDmar (VtdBase);
    } else {
      DEBUG ((DEBUG_ERROR, "iTbt VTd(%d) base is zero\n", Index + 3));
      Status = EFI_UNSUPPORTED;
    }
  }
  return Status;
}

EFI_PEI_NOTIFY_DESCRIPTOR mEndOfPeiNotifyList = {
  (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
  &gEfiEndOfPeiSignalPpiGuid,
  (EFI_PEIM_NOTIFY_ENTRY_POINT) EndOfPeiPpiNotifyCallback
};

/**
  Check Iommu Ability base on Vtd Policy.
**/
VOID
PeiCheckIommuSupport (
  VOID
  )
{
  EFI_STATUS                      Status;
  SA_SETUP                        *SaSetup;
  SETUP_DATA                      *SetupData;
  UINTN                           VarSize;
  EFI_PEI_READ_ONLY_VARIABLE2_PPI *VariableServices;

  SetupData                       = NULL;
  SaSetup                         = NULL;
  VarSize                         = 0;
  //
  // Locate Setup variables
  //
  Status = PeiServicesLocatePpi (
             &gEfiPeiReadOnlyVariable2PpiGuid,
             0,
             NULL,
             (VOID **) &VariableServices
             );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "PeiServicesLocatePpi failed\n"));
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  VarSize = sizeof (SETUP_DATA);
  SetupData = AllocateZeroPool (VarSize);
  if (SetupData == NULL) {
    DEBUG ((DEBUG_ERROR, "Failed to allocate SetupData size\n"));
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  Status = VariableServices->GetVariable (
                               VariableServices,
                               L"Setup",
                               &gSetupVariableGuid,
                               NULL,
                               &VarSize,
                               SetupData
                               );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "GetVariable (SetupData) failed, Status:%r\n", Status));
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  //
  // Locate SaSetup variables
  //
  VarSize = sizeof (SA_SETUP);
  SaSetup = AllocateZeroPool (VarSize);
  if (SaSetup == NULL) {
    DEBUG ((DEBUG_ERROR, "Failed to allocate SaSetup size\n"));
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  Status = VariableServices->GetVariable (
                               VariableServices,
                               L"SaSetup",
                               &gSaSetupVariableGuid,
                               NULL,
                               &VarSize,
                               SaSetup
                               );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "GetVariable (SaSetup) failed, Status:%r\n", Status));
    Status = EFI_OUT_OF_RESOURCES;
    goto Exit;
  }

  if (SaSetup->EnableVtd == 0x00) {
    //
    // Set PcdVTdPolicyPropertyMask to 0 when VTd disable
    //
    PcdSet8S (PcdVTdPolicyPropertyMask, 0x00);
  } else {

    //
    // This Control Iommu setup option is mainly for debug purpose.
    // It might be removed when feature is stable
    //
    if (SetupData->ControlIommu != 0x00) {
      PcdSet8S (PcdVTdPolicyPropertyMask, 0x01);
    } else {
      PcdSet8S (PcdVTdPolicyPropertyMask, 0x00);
    }
  }

Exit:
  DEBUG ((DEBUG_INFO, "PcdVTdPolicyPropertyMask value: %x\n", PcdGet8(PcdVTdPolicyPropertyMask)));

  if (SetupData != NULL) {
    FreePool (SetupData);
  }

  if (SaSetup != NULL) {
    FreePool (SaSetup);
  }

}

/**
  This function handles S3 resume task at the end of PEI

  @param[in] PeiServices    Pointer to PEI Services Table.
  @param[in] NotifyDesc     Pointer to the descriptor for the Notification event that
                            caused this function to execute.
  @param[in] Ppi            Pointer to the PPI data associated with this function.

  @retval EFI_STATUS        Always return EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
S3EndOfPeiNotify(
  IN EFI_PEI_SERVICES          **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDesc,
  IN VOID                      *Ppi
  )
{
  EFI_STATUS          Status;
  UINT32              VtdBase;
  UINT8               Index;

  Status = EFI_SUCCESS;

  DEBUG((DEBUG_INFO, "PlatfromVTdPmr S3EndOfPeiNotify\n"));

  if ((PcdGet8(PcdVTdPolicyPropertyMask) & BIT1) == 0) {

    //Disable IGD IOMMU PMR
    VtdBase = ReadVtdBaseAddress (0);
    if (VtdBase != 0) {
        PlatformDisablePMR (VtdBase);
    } else {
      DEBUG ((DEBUG_ERROR, "IGD VTd base is zero\n"));
      Status = EFI_UNSUPPORTED;
    }

    //Disable IPU IOMMU PMR
#if FixedPcdGetBool(PcdIpuEnable) == 1
    VtdBase = ReadVtdBaseAddress (1);
    if (VtdBase != 0) {
        PlatformDisablePMR (VtdBase);
    } else {
      DEBUG ((DEBUG_ERROR, "IPU VTd base is zero\n"));
      Status = EFI_UNSUPPORTED;
    }
#endif
  }

  // Disable iTBT IOMMU DMAR
  for (Index = 0; Index < MAX_ITBT_PCIE_PORT; Index++){
    VtdBase = ReadVtdBaseAddress (Index + 3);
    if (VtdBase != 0) {
        PlatformDisableDmar (VtdBase);
    } else {
      DEBUG ((DEBUG_ERROR, "iTbt VTd(%d) base is zero\n", Index + 3));
      Status = EFI_UNSUPPORTED;
    }
  }
  return EFI_SUCCESS;
}

EFI_PEI_NOTIFY_DESCRIPTOR mS3EndOfPeiNotifyDesc = {
  (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
  &gEfiEndOfPeiSignalPpiGuid,
  S3EndOfPeiNotify
};

/**
  This function handles S3 resume task at the end of PEI to disable PMR on IOP IOMMU

  @param[in] PeiServices    Pointer to PEI Services Table.
  @param[in] NotifyDesc     Pointer to the descriptor for the Notification event that
                            caused this function to execute.
  @param[in] Ppi            Pointer to the PPI data associated with this function.

  @retval EFI_STATUS        Always return EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
S3IopEndOfPeiNotify(
  IN EFI_PEI_SERVICES          **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDesc,
  IN VOID                      *Ppi
  )
{
  UINTN              VtdBase;

  DEBUG((DEBUG_INFO, "PlatfromVTdPmr S3IopEndOfPeiNotify\n"));

  VtdBase = (UINTN)mPlatformIopVTdSample.IopDrhd.RegisterBaseAddress;

  if ((PcdGet8(PcdVTdPolicyPropertyMask) & BIT1) == 0) {
    PlatformDisablePMR(VtdBase);
  }

  return EFI_SUCCESS;
}

EFI_PEI_NOTIFY_DESCRIPTOR mS3IopEndOfPeiNotifyDesc = {
  (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
  &gEfiEndOfPeiSignalPpiGuid,
  S3IopEndOfPeiNotify
};

/**
  Platform VTd Info sample driver.

  @param[in] FileHandle         Handle of the file being invoked.
  @param[in] PeiServices        Describes the list of possible PEI Services.

  @retval EFI_SUCCESS           The function completed successfully.
  @retval EFI_UNSUPPORTED       Iommu is unsupported.
**/
EFI_STATUS
EFIAPI
PlatformVTdInfoSampleInitialize (
  IN       EFI_PEI_FILE_HANDLE  FileHandle,
  IN CONST EFI_PEI_SERVICES     **PeiServices
  )
{
  EFI_STATUS                      Status;
  EFI_BOOT_MODE                   BootMode;

  Status = EFI_UNSUPPORTED;
  BootMode = 0;

  DEBUG ((DEBUG_INFO, "PlatformVTdInfoSampleInitialize START\n"));

  //
  // check if we should enable Iommu
  //
  PeiCheckIommuSupport ();

  if ((PcdGet8(PcdVTdPolicyPropertyMask) & BIT0) == 0) {
    DEBUG ((DEBUG_INFO, "Iommu is unsupported\n"));
    DEBUG ((DEBUG_INFO, "PlatformVTdInfoSampleInitialize END\n"));
    return Status;
  }

  //
  // Register a notification for SiInitDone to reprogram the IOP and IPU PMR
  //
  Status = PeiServicesNotifyPpi (&mSiInitDoneNotifyList);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR , "Failed to register a notification - %r\n", Status));
  }

  //
  // Register a notification for End of PEI to program the IGD PMR
  //
  Status = PeiServicesNotifyPpi (&mEndOfPeiNotifyList);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR , "Failed to register a notification - %r\n", Status));
  }

  if (InitGlobalVtd () != EFI_SUCCESS) {
    Status = PeiServicesInstallPpi (&mPlatformIopVTdInfoSampleDesc);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR , "Failed to install a ppi - %r\n", Status));
    }
  } else {
    //
    // Register EndOfPei Notify for S3 to Disable PMR on IOP IOMMU
    //
    PeiServicesGetBootMode (&BootMode);
    DEBUG ((DEBUG_INFO, "BootMode - 0x%x\n", BootMode));
    if (BootMode == BOOT_ON_S3_RESUME) {
      Status = PeiServicesNotifyPpi (&mS3IopEndOfPeiNotifyDesc);
      if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR , "Failed to install a notification - %r\n", Status));
      }
    }
  }

  //
  // Register EndOfPei Notify for S3
  //
  PeiServicesGetBootMode (&BootMode);
  if (BootMode == BOOT_ON_S3_RESUME) {
    Status = PeiServicesNotifyPpi (&mS3EndOfPeiNotifyDesc);
    DEBUG ((DEBUG_ERROR , "Failed to install a notification - %r\n", Status));
  }

  DEBUG ((DEBUG_INFO, "PlatformVTdInfoSampleInitialize END\n"));
  return Status;
}
