//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2019, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************


/** @file  CpuPolicyInitPei.c
	PeiCpuPolicyInitList eLink interface & its default child procedure
	for setting up PEI_CPU_PLATFORM_POLICY_PPI.
**/

#include <Token.h>
#include <Efi.h>
#include <Pei.h>
#include "Setup.h"
#include <Library/DebugLib.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <Library/PeiServicesTablePointerLib.h>
#include <CpuCspLib.h>
#include <Ppi/SiPolicy.h>
#include <Library/AmiBoardInfoLib.h>
#include <Library/AmiUpdatePeiPolicyLib.h>
#include <Library/AmiOemUpdatePeiPolicyLib.h>
#include <PolicyUpdateMacro.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/HobLib.h>
#if FixedPcdGetBool(PcdFspModeSelection) == 1
#include <CpuDataStruct.h>
#include <FspsUpd.h>
#endif
#include <CpuRegs.h>
#include <Register/TglMsr.h>
#include <Register/CommonMsr.h>

#define AMI_SGX_SINIT_DATA_GUID \
    { 0x51f30caa, 0x6f0b, 0x4460, 0x8a, 0x67, 0x91, 0x93, 0xf0, 0xf7, 0xd6,\
      0xf3}

typedef struct {
    EFI_HOB_GUID_TYPE   EfiHobGuidType;
	UINT32  uCodeAddr;
} AMI_INTERNAL_UCODE_HOB;

typedef struct {
	EFI_HOB_GUID_TYPE   EfiHobGuidType;
	UINT8  SgxSinitDataFromTpm;           ///< SGX SINIT Data from TPM
} SGX_SINIT_DATA_FROM_TPM;

/**
  Get the microcode patch pointer.

  @param gMicrocodeStart Microcode address.

  @retval EFI_PHYSICAL_ADDRESS - Address of the microcode patch, or NULL if not found.
**/

EFI_PHYSICAL_ADDRESS
AmiPlatformCpuRetrieveMicrocode (
    IN UINT32 gMicrocodeStart
)
{
    if ((gMicrocodeStart != 0) && (gMicrocodeStart != 0xFFFF)) {
    	return (EFI_PHYSICAL_ADDRESS) (UINTN) gMicrocodeStart;
    } else{
        return (EFI_PHYSICAL_ADDRESS) 0;
    }
}

/**
    Ami override policy function.

    @param PeiServices pointer to PEI services
    @param SiPolicyPpi pointer to CPU Pet policy

    @retval EFI_STATUS Return EFI status.
**/

VOID AmiPeiCpuPolicyInit(
    IN CONST EFI_PEI_SERVICES   **PeiServices,
    IN OUT SI_POLICY_PPI        *SiPolicyPpi
)
{
  EFI_STATUS                  Status;
  UINT64                      TempMsr;
  AMI_CPU_INTERNAL_INFO_HOB   *CpuInternalHob;
  AMI_INTERNAL_UCODE_HOB      *uCodeHob = NULL;
  UINT32                      gMicrocodeStart;
#if defined(AMI_SGX_SUPPORT) && AMI_SGX_SUPPORT
  EFI_GUID                    gSgxSinitDataGuid = AMI_SGX_SINIT_DATA_GUID;
  SGX_SINIT_DATA_FROM_TPM       *SgxSinitDataFromTpm = NULL;
  CPU_SGX_CONFIG                *CpuSgxConfig = NULL;
#endif
  CPU_CONFIG                    *CpuConfig = NULL;
  CPU_POWER_MGMT_BASIC_CONFIG   *CpuPowerMgmtBasicConfig = NULL;
  SI_PREMEM_POLICY_PPI          *SiPreMemPolicy = NULL;
  CPU_SECURITY_PREMEM_CONFIG    *CpuSecurityPreMemConfig = NULL;
  CPU_CONFIG_LIB_PREMEM_CONFIG  *CpuConfigLibPreMemConfig = NULL;
  VOID                          *FspsUpd = NULL;

#if FixedPcdGetBool(PcdFspModeSelection) == 1
  FspsUpd = (FSPS_UPD *) PcdGet32 (PcdFspsUpdDataAddress);
  ASSERT (FspsUpd != NULL);
#else
  Status = GetConfigBlock ((VOID *) SiPolicyPpi, &gCpuConfigGuid, (VOID *) &CpuConfig);
  ASSERT_EFI_ERROR (Status);
  Status = GetConfigBlock ((VOID *) SiPolicyPpi, &gCpuPowerMgmtBasicConfigGuid, (VOID *) &CpuPowerMgmtBasicConfig);
  ASSERT_EFI_ERROR (Status);
#if defined(AMI_SGX_SUPPORT) && AMI_SGX_SUPPORT
  Status = GetConfigBlock ((VOID *) SiPolicyPpi, &gCpuSgxConfigGuid, (VOID *) &CpuSgxConfig);
  ASSERT_EFI_ERROR (Status);
#endif

  Status = (*PeiServices)->LocatePpi (
                             PeiServices,
                             &gSiPreMemPolicyPpiGuid,
                             0,
                             NULL,
                             (VOID **) &SiPreMemPolicy
                             );
  ASSERT_EFI_ERROR (Status);

  Status = GetConfigBlock ((VOID *) SiPreMemPolicy, &gCpuSecurityPreMemConfigGuid, (VOID *) &CpuSecurityPreMemConfig);
  ASSERT_EFI_ERROR (Status);

  Status = GetConfigBlock ((VOID *) SiPreMemPolicy, &gCpuConfigLibPreMemConfigGuid, (VOID *) &CpuConfigLibPreMemConfig);
  ASSERT_EFI_ERROR (Status);
#endif
  //
  // Create Cpu internal HOB
  //
  Status = (*PeiServices)->CreateHob(
            PeiServices,
            EFI_HOB_TYPE_GUID_EXTENSION,
            sizeof(AMI_CPU_INTERNAL_INFO_HOB),
            (VOID **)&CpuInternalHob
        );

  CpuInternalHob->EfiHobGuidType.Name = gAmiCpuInternalInfoHobGuid;
  CpuInternalHob->Revision = 1;

  TempMsr = AsmReadMsr64 (MSR_PACKAGE_RAPL_LIMIT);

  CpuInternalHob->FactoryTdc = (UINT16)(RShiftU64 (TempMsr, 32) & 0x7fff);
  CpuInternalHob->FactoryTdp = (UINT16)(TempMsr & 0x7fff);
  CpuInternalHob->FactoryTdpLimitTime = (UINT8)(RShiftU64 (TempMsr, 17) & 0x7f);

  TempMsr = AsmReadMsr64 (MSR_PACKAGE_POWER_SKU);
  CpuInternalHob->FactoryPowerConv = 1 << ((UINT8)(TempMsr & 0xf));
  CpuInternalHob->FactoryTimeConv = RShiftU64(TempMsr, 16) & 0xf ;   // 1 / (2 ^ TIME_UINT)

  TempMsr = AsmReadMsr64 (MSR_TURBO_RATIO_LIMIT);
  CpuInternalHob->FactoryOneCoreRatioLimit = (UINT8)TempMsr;
  CpuInternalHob->FactoryTwoCoreRatioLimit = (UINT8)(RShiftU64 (TempMsr, 8));
  CpuInternalHob->FactoryThreeCoreRatioLimit = (UINT8)(RShiftU64 (TempMsr, 16));
  CpuInternalHob->FactoryFourCoreRatioLimit = (UINT8)(RShiftU64 (TempMsr, 24));
  CpuInternalHob->FactoryFiveCoreRatioLimit = (UINT8)(RShiftU64 (TempMsr, 32));
  CpuInternalHob->FactorySixCoreRatioLimit = (UINT8)(RShiftU64 (TempMsr, 40));
  CpuInternalHob->FactoryIaCoreCurrentMax = (UINT16)(AsmReadMsr64(MSR_VR_CURRENT_CONFIG) & 0xfff);
  CpuInternalHob->AesAvailable = AmiIsAesSupported();

  uCodeHob = (AMI_INTERNAL_UCODE_HOB *) GetFirstGuidHob (&gAmiInternaluCodeHobGuid);

  if (uCodeHob != NULL) {
    UINT32  MicrocodePatchAddress;

	gMicrocodeStart = uCodeHob->uCodeAddr;
	MicrocodePatchAddress = (UINT32)AmiPlatformCpuRetrieveMicrocode(gMicrocodeStart);
	if (MicrocodePatchAddress != 0) {
	  CPU_MICROCODE_HEADER    *MicrocodeData = (CPU_MICROCODE_HEADER *)MicrocodePatchAddress;
	  UINT32  TotalSize;

	  TotalSize =(UINT32)(MicrocodeData->TotalSize);
	  if (TotalSize == 0) {
	    TotalSize = 2048;
	  }
	  if (TotalSize != (UINT32) -1) { //if it is not empty region (0xFFFFFFFF), write policy
        // cppcheck-suppress nullPointer
	    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.MicrocodeRegionBase, CpuConfig->MicrocodePatchAddress, (UINT32)MicrocodePatchAddress);
	    PcdSetEx64S (&gUefiCpuPkgTokenSpaceGuid, PcdCpuMicrocodePatchAddress, MicrocodePatchAddress);
	    // cppcheck-suppress nullPointer
	    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.MicrocodeRegionSize, CpuConfig->MicrocodePatchRegionSize, TotalSize);
	    PcdSetEx64S (&gUefiCpuPkgTokenSpaceGuid, PcdCpuMicrocodePatchRegionSize, TotalSize);
	  }
	}
  }

#if defined(AMI_SGX_SUPPORT) && AMI_SGX_SUPPORT
  SgxSinitDataFromTpm = (SGX_SINIT_DATA_FROM_TPM *) GetFirstGuidHob (&gSgxSinitDataGuid);

  if (SgxSinitDataFromTpm != NULL) {
    // cppcheck-suppress nullPointer
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.SgxSinitDataFromTpm, CpuSgxConfig->SgxSinitDataFromTpm, SgxSinitDataFromTpm->SgxSinitDataFromTpm);
//    DEBUG ((DEBUG_INFO, "SgxSinitDataFromTpm = %X\n", SgxSinitDataFromTpm->SgxSinitDataFromTpm));
  }
#endif
}

/**
    This function will call CPU PEI policy override function.

    @param PeiServices pointer to PEI services
    @param SiPolicyPpi pointer to CPU Pet policy

    @retval EFI_STATUS Return EFI status.
**/

EFI_STATUS
EFIAPI
AmiUpdatePeiCpuPolicy(
    IN OUT  SI_POLICY_PPI *SiPolicyPpi
)
{
    EFI_STATUS                          Status;
    CONST EFI_PEI_SERVICES              **PeiServices;
    UINT16                              BoardId;
    VOID                                *FspsUpd = NULL;

    DEBUG((DEBUG_INFO, "AmiUpdatePeiCpuPolicy Start.\n"));

#if FixedPcdGetBool(PcdFspModeSelection) == 1
    FspsUpd = (FSPS_UPD *) PcdGet32 (PcdFspsUpdDataAddress);
    ASSERT (FspsUpd != NULL);
#endif

    PeiServices = GetPeiServicesTablePointer ();

    Status = AmiGetBoardInfo(&BoardId);
    ASSERT_EFI_ERROR (Status);

    AmiPeiCpuPolicyInit(PeiServices, SiPolicyPpi);

    AmiOemUpdatePeiCpuPolicy(PeiServices, SiPolicyPpi, FspsUpd, BoardId);

    DEBUG((DEBUG_INFO, "AmiUpdatePeiCpuPolicy End.\n"));

	return EFI_SUCCESS;
}
