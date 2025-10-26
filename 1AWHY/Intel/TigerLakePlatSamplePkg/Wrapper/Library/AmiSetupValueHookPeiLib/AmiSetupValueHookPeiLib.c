//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiSetupValueHookPeiLib.c
    AmiSetupValueHookPeiLib library to update Setup Value during Pei.

**/

#include <Setup.h>
#include <Library/DebugLib.h>
#include <CachedVariableLib.h>
#include <Library/AmiOemSetupValueHookPeiLib.h>
#include <PiPei.h>
#include <Library/PeiServicesLib.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <AmiFlashRestorePolicyData.h>
#include <CachedVariableLib.h>
#include <SetupVariable.h>
#include <Guid/AmiGlobalVariable.h>
#if PLATFORM_DEBUG_CONSENT_DEFAULT != 0
#include <Token.h>
#include <Pei.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <Library/PeiServicesLib.h>
#include <Library/PeiServicesTablePointerLib.h>
#include <AmiCspVariables.h>
#include <TraceHubConfig.h>

typedef enum {
  ProbeTypeDisabled    = 0x00,
  ProbeTypeDciOob      = 0x02,
  ProbeTypeUsb3Dbc     = 0x03,
  ProbeTypeXdp3        = 0x04,
  ProbeTypeUsb2Dbc     = 0x05,
  ProbeType2WireDciOob = 0x06,
  ProbeTypeManual      = 0x07,
  ProbeTypeMax
} PLATFORM_DEBUG_CONSENT_PROBE_TYPE;

#pragma pack (push,1)
typedef enum {
  DciDbcDisabled       = 0x0,
  DciDbcUsb2           = 0x1,
  DciDbcUsb3           = 0x2,
  DciDbcBoth           = 0x3,
  DciDbcNoChange       = 0x4,
  DciDbcMax
} DCI_DBC_MODE;
#pragma pack (pop)
#endif

#if defined(FlashRestorePeiPolicyData_SUPPORT) && FlashRestorePeiPolicyData_SUPPORT == 1

/**
    Update Setup value to keep specific bios setting after flash bios.

    @param  VOID
    @retval EFI_SUCCESS Update complete.

**/
EFI_STATUS
EFIAPI
AmiRestoreSetupValuePei(
    VOID
)
{

    PCH_SETUP                        PchSetupDataPtrHob;
    SA_SETUP                         SaSetupDataPtrHob;
    EFI_STATUS                       Status ;
    UINTN                            VariableSize;
    FLASH_RESTORE_SETUP_POLICY       FlashRestoreSetupPolicy;
    EFI_PEI_READ_ONLY_VARIABLE2_PPI  *VariableServices;
    UINT32                           Counter;
    EFI_GUID                         FlashRestoreSetupPolicyGuid = FLASH_RESTORE_SETUP_POLICY_GUID;

    Status = PeiServicesLocatePpi (
                 &gEfiPeiReadOnlyVariable2PpiGuid, // GUID
                 0,                                // INSTANCE
                 NULL,                             // EFI_PEI_PPI_DESCRIPTOR
                 (VOID **) &VariableServices       // PPI
                 );
    ASSERT_EFI_ERROR (Status);
    if (EFI_ERROR(Status)) {
        return Status;
    }

    VariableSize = sizeof(PCH_SETUP);
    Status = GetCachedVariable(L"PchSetup", &gPchSetupVariableGuid, &VariableSize, &PchSetupDataPtrHob);
    ASSERT_EFI_ERROR (Status);
    if (EFI_ERROR(Status)) {
        return Status;
    }

    VariableSize = sizeof(SA_SETUP);
    Status = GetCachedVariable(L"SaSetup", &gSaSetupVariableGuid, &VariableSize, &SaSetupDataPtrHob);
    ASSERT_EFI_ERROR (Status);
    if (EFI_ERROR(Status)) {
        return Status;
    }

    VariableSize = sizeof(UINT32);
    Status = VariableServices->GetVariable (
                                   VariableServices,
                                   L"MonotonicCounter",
                                   &gAmiGlobalVariableGuid,
                                   NULL,
                                   &VariableSize,
                                   &Counter
                                   );
    if (EFI_ERROR(Status) && Status == EFI_NOT_FOUND) {
        VariableSize = sizeof(FLASH_RESTORE_SETUP_POLICY);
        Status = VariableServices->GetVariable (
                                       VariableServices,
                                       FLASH_RESTORE_SETUP_POLICY_NAME,
                                       &FlashRestoreSetupPolicyGuid,
                                       NULL,
                                       &VariableSize,
                                       &FlashRestoreSetupPolicy
                                       );
        if (!EFI_ERROR(Status)) {
#if Restore_VMD_MODE_SUPPORT
            PchSetupDataPtrHob.HybridStorageMode = FlashRestoreSetupPolicy.HybridStorageMode;
            SaSetupDataPtrHob.VmdSupported       = FlashRestoreSetupPolicy.VmdSupported;
            SaSetupDataPtrHob.VmdEnable          = FlashRestoreSetupPolicy.VmdEnable;
            SaSetupDataPtrHob.VmdGlobalMapping   = FlashRestoreSetupPolicy.VmdGlobalMapping;
            SaSetupDataPtrHob.RaidR0             = FlashRestoreSetupPolicy.RaidR0;
            SaSetupDataPtrHob.RaidR1             = FlashRestoreSetupPolicy.RaidR1;
            SaSetupDataPtrHob.RaidR5             = FlashRestoreSetupPolicy.RaidR5;
            SaSetupDataPtrHob.RaidR10            = FlashRestoreSetupPolicy.RaidR10;
            SaSetupDataPtrHob.Rrt                = FlashRestoreSetupPolicy.Rrt;
            SaSetupDataPtrHob.RrtOnlyEsata       = FlashRestoreSetupPolicy.RrtOnlyEsata;
            SaSetupDataPtrHob.OptaneMemory       = FlashRestoreSetupPolicy.OptaneMemory;
            for (Counter = 0; Counter < VMD_MAX_DEVICES; Counter++) {
                SaSetupDataPtrHob.VmdPort[Counter] = FlashRestoreSetupPolicy.VmdPort[Counter];
                SaSetupDataPtrHob.VmdPortDev[Counter] = FlashRestoreSetupPolicy.VmdPortDev[Counter];
                SaSetupDataPtrHob.VmdPortFunc[Counter] = FlashRestoreSetupPolicy.VmdPortFunc[Counter];
            }
#endif
            //
            // Update Setup values
            //
            VariableSize = sizeof(PCH_SETUP);
            Status = SetCachedVariable(L"PchSetup", &gPchSetupVariableGuid, VariableSize, &PchSetupDataPtrHob);
            ASSERT_EFI_ERROR(Status);

            VariableSize = sizeof(SA_SETUP);
            Status = SetCachedVariable(L"SaSetup", &gSaSetupVariableGuid, VariableSize, &SaSetupDataPtrHob);
            ASSERT_EFI_ERROR(Status);
        }
    }

    return EFI_SUCCESS;
}
#endif

/**
    Ami hook library to update Setup valus during PreMem

    @param  VOID
    @retval EFI_SUCCESS Update complete.

**/

EFI_STATUS
EFIAPI
AmiUpdateSetupValuePreMem(
    VOID
)
{
    EFI_STATUS                         Status;
#if PLATFORM_DEBUG_CONSENT_DEFAULT != 0
    CONST EFI_PEI_SERVICES             **PeiServices;
    EFI_PEI_READ_ONLY_VARIABLE2_PPI    *VariableServices;
    EFI_GUID                           EfiSetupGuid = SETUP_GUID;
    UINTN                              Size;
    UINT8                              InitSetupFlag;
    AMI_CPU_SETUP                      CpuDataHob;
    EFI_GUID                           CpuSetupGuid = AMI_CPU_SETUP_GUID;
    UINTN                              CpuVariableSize= sizeof(AMI_CPU_SETUP);
    AMI_NB_SETUP                       SaDataHob;
    EFI_GUID                           SaSetupGuid = AMI_NB_SETUP_GUID;
    UINTN                              SaVariableSize= sizeof(AMI_NB_SETUP);
    AMI_SB_SETUP                       PchDataHob;
    EFI_GUID                           PchSetupGuid = AMI_SB_SETUP_GUID;
    UINTN                              PchVariableSize= sizeof(AMI_SB_SETUP);

    PeiServices = GetPeiServicesTablePointer ();

    Status = PeiServicesLocatePpi (
                        &gEfiPeiReadOnlyVariable2PpiGuid,
                        0,
                        NULL,
                        (VOID **) &VariableServices
                        );
    if(!(EFI_ERROR(Status))){
        // Check whether first boot
        Size = sizeof (InitSetupFlag);
        Status = VariableServices->GetVariable(
                                    VariableServices,
                                    L"InitSetupVariable",
                                    &EfiSetupGuid,
                                    NULL,
                                    &Size,
                                    &InitSetupFlag
                                    );
    }

    if(Status == EFI_NOT_FOUND){
        Status = GetCachedVariable(AMI_CPU_SETUP_NAME, &CpuSetupGuid, &CpuVariableSize, &CpuDataHob);
        if(!(EFI_ERROR(Status))){
            CpuDataHob.DebugInterfaceEnable = TRUE;
            Status = SetCachedVariable(AMI_CPU_SETUP_NAME, &CpuSetupGuid, CpuVariableSize, &CpuDataHob);
        }
        Status = GetCachedVariable(AMI_SB_SETUP_NAME, &PchSetupGuid, &PchVariableSize, &PchDataHob);
        if(!(EFI_ERROR(Status))){
            PchDataHob.PchTraceHubMemReg0Size     = TraceBuffer8M;
            PchDataHob.PchTraceHubMemReg1Size     = TraceBuffer8M;
            PchDataHob.DciEn                      = TRUE;
            PchDataHob.PchTraceHubMode            = TraceHubModeHostDebugger;
            switch (PLATFORM_DEBUG_CONSENT_DEFAULT) {
                    case ProbeTypeUsb2Dbc:
                        PchDataHob.DciDbcMode     = DciDbcBoth;
                        break;

                    case ProbeTypeDciOob:
                        PchDataHob.DciDbcMode     = DciDbcDisabled;
                        break;

                    case ProbeTypeUsb3Dbc:
                        PchDataHob.DciDbcMode     = DciDbcUsb3;
                        break;

                    case ProbeTypeXdp3:
                    case ProbeType2WireDciOob:
                        PchDataHob.DciDbcMode     = DciDbcDisabled;
                        break;

                    default:
                        break;
            }
            Status = SetCachedVariable(AMI_SB_SETUP_NAME, &PchSetupGuid, PchVariableSize, &PchDataHob);
        }
        Status = GetCachedVariable(AMI_NB_SETUP_NAME, &SaSetupGuid, &SaVariableSize, &SaDataHob);
        if(!(EFI_ERROR(Status))){
            SaDataHob.CpuTraceHubMemReg0Size      = TraceBuffer8M;
            SaDataHob.CpuTraceHubMemReg1Size      = TraceBuffer8M;
            SaDataHob.CpuTraceHubMode             = TraceHubModeHostDebugger;
            Status = SetCachedVariable(AMI_NB_SETUP_NAME, &SaSetupGuid, SaVariableSize, &SaDataHob);
        }
    }
#endif
/*
    EFI_GUID    EfiSetupGuid = SETUP_GUID;
    SETUP_DATA  SetupDataPtrHob;
    UINTN       VariableSize= sizeof(SETUP_DATA);

    Status = GetCachedVariable(L"Setup", &EfiSetupGuid, &VariableSize, &SetupDataPtrHob);

    if (EFI_ERROR(Status)) {
        return Status;
    }

    Status = SetCachedVariable(L"Setup", &EfiSetupGuid, VariableSize, &SetupDataPtrHob);

    if (EFI_ERROR(Status)) {
        return Status;
    }
*/

    Status = AmiOemUpdateSetupValuePreMem();

    return Status;
}

/**
    Ami hook library to update Setup valus during Pei

    @param  VOID
    @retval EFI_SUCCESS Update complete.

**/

EFI_STATUS
EFIAPI
AmiUpdateSetupValuePei(
    VOID
)
{
    EFI_STATUS  Status;
/*
    EFI_GUID    EfiSetupGuid = SETUP_GUID;
    SETUP_DATA  SetupDataPtrHob;
    UINTN       VariableSize= sizeof(SETUP_DATA);

    Status = GetCachedVariable(L"Setup", &EfiSetupGuid, &VariableSize, &SetupDataPtrHob);

    if (EFI_ERROR(Status)) {
        return Status;
    }

    Status = SetCachedVariable(L"Setup", &EfiSetupGuid, VariableSize, &SetupDataPtrHob);

    if (EFI_ERROR(Status)) {
        return Status;
    }
*/

#if defined(FlashRestorePeiPolicyData_SUPPORT) && FlashRestorePeiPolicyData_SUPPORT == 1
    Status = AmiRestoreSetupValuePei();
#endif
    Status = AmiOemUpdateSetupValuePei();

    return Status;
}
