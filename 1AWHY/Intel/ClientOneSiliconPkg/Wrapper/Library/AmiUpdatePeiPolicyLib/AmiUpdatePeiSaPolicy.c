//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiUpdatePeiSaPolicy.c
    This file provides services for SA policy update in PEI phase.

**/

#include <Token.h>
#include <Efi.h>
#include <Library/DebugLib.h>
#include <Library/PeiServicesTablePointerLib.h>
#include <Library/AmiBoardInfoLib.h>
#include <Library/AmiUpdatePeiPolicyLib.h>
#include <Library/AmiOemUpdatePeiPolicyLib.h>
#include <PolicyUpdateMacro.h>
#if FixedPcdGetBool(PcdFspModeSelection) == 1
#include <FspsUpd.h>
#endif
#include <AmiFlashRestorePolicyData.h>
#include <VmdPeiConfig.h>
#include <SetupVariable.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <Library/PeiServicesLib.h>

//----------------------------------------------------------------------------
// Constant, Macro and Type Definition(s)
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Variable and External Declaration(s)
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------

VOID
AmiRestoreVmdPeiConfig(
    IN OUT VOID *SiPolicyPpiPtr
) {
    EFI_STATUS                      Status;
    UINTN                           VariableSize;
    UINTN                           Index;
    EFI_PEI_READ_ONLY_VARIABLE2_PPI *VariableServices;
#if FixedPcdGet8(PcdFspModeSelection) == 0
    VMD_PEI_CONFIG                  *VmdPeiConfig = NULL;
#else
    VOID                            *FspsUpd = NULL;
#endif
    FLASH_RESTORE_SETUP_POLICY      FlashRestoreSetupPolicy;
    EFI_GUID                        FlashRestoreSetupPolicyGuid = FLASH_RESTORE_SETUP_POLICY_GUID;

    DEBUG ((DEBUG_INFO, "AmiRestoreVmdPeiConfig Entry\n"));
    Status = PeiServicesLocatePpi(
        &gEfiPeiReadOnlyVariable2PpiGuid,
        0,
        NULL,
        (VOID **)&VariableServices
    );
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) {
        return;
    }


#if FixedPcdGetBool(PcdFspModeSelection) == 0
    Status = GetConfigBlock((VOID *)SiPolicyPpiPtr, &gVmdPeiConfigGuid, (VOID *)&VmdPeiConfig);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) {
        return;
    }
#else
    FspsUpd = (FSPS_UPD *) PcdGet32 (PcdFspsUpdDataAddress);
    ASSERT (FspsUpd != NULL);
    if (FspsUpd == NULL) {
        return;
    }
#endif


    VariableSize = sizeof(FLASH_RESTORE_SETUP_POLICY);
    Status = VariableServices->GetVariable(
        VariableServices,
        FLASH_RESTORE_SETUP_POLICY_NAME,
        &FlashRestoreSetupPolicyGuid,
        NULL,
        &VariableSize,
        &FlashRestoreSetupPolicy
    );
    if (Status == EFI_NOT_FOUND) {
        DEBUG ((DEBUG_INFO, "AmiRestoreVmdPeiConfig: FlashRestoreSetupPolicyGuid not found, leaving\n"));
        return;
    }
    ASSERT_EFI_ERROR (Status);
    if (EFI_ERROR(Status)) {
        return;
    }
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.VmdEnable, VmdPeiConfig->VmdEnable, FlashRestoreSetupPolicy.VmdEnable);
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.VmdGlobalMapping, VmdPeiConfig->VmdGlobalMapping, FlashRestoreSetupPolicy.VmdGlobalMapping);
    for (Index = 0; Index < VMD_MAX_DEVICES; Index++)
    {
        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.VmdPort[Index], VmdPeiConfig->VmdPortEnable[Index].RpEnable, FlashRestoreSetupPolicy.VmdPort[Index]);
        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.VmdPortDev[Index], VmdPeiConfig->VmdPortEnable[Index].RpDevice, FlashRestoreSetupPolicy.VmdPortDev[Index]);
        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.VmdPortFunc[Index], VmdPeiConfig->VmdPortEnable[Index].RpFunction, FlashRestoreSetupPolicy.VmdPortFunc[Index]);
    }
    DEBUG ((DEBUG_INFO, "AmiRestoreVmdPeiConfig done\n"));
}

/**
    Ami override policy function.

    @param PeiServices pointer to PEI services
    @param SiPreMemPolicyPpi pointer to SiPreMem Pet policy
	@param FspsUpd      Pointer to Fsp-S Upd data

    @retval EFI_STATUS Return EFI status.
**/

VOID
AmiUpdatePeiSaPolicyInit(
    IN CONST EFI_PEI_SERVICES   **PeiServices,
    IN OUT VOID                 *SiPolicyPpiPtr,
	IN VOID                     *FspsUpd
)
{
#if FixedPcdGetBool(PcdFspModeSelection) == 0
    EFI_STATUS              Status;
#endif
    HOST_BRIDGE_PEI_CONFIG  *HostBridgePeiConfig = NULL;

#if FixedPcdGetBool(PcdFspModeSelection) == 0
    Status = GetConfigBlock((VOID *)SiPolicyPpiPtr, &gHostBridgePeiConfigGuid, (VOID *)&HostBridgePeiConfig);
    ASSERT_EFI_ERROR(Status);
#endif

    // Skip PamLock in RC code, move to SaPamLock in NbDxe.c
    // cppcheck-suppress nullPointer
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.SkipPamLock, HostBridgePeiConfig->SkipPamLock, TRUE);

#if Restore_VMD_MODE_SUPPORT
    AmiRestoreVmdPeiConfig (SiPolicyPpiPtr);
#endif
}

/**
    This function performs SA PEI Platform Policy initialization.

    @param SiPolicyPpiPtr - The SA Platform Policy PPI instance

    @retval EFI_SUCCESS

**/

EFI_STATUS
EFIAPI
AmiUpdatePeiSaPolicy(
    IN OUT  VOID    *SiPolicyPpiPtr
)
{
    CONST EFI_PEI_SERVICES  **PeiServices;
    EFI_STATUS              Status;
    UINT16                  BoardId;
    VOID                    *FspsUpd = NULL;

    DEBUG((DEBUG_INFO, "AmiUpdatePeiSaPolicy Start.\n"));

#if FixedPcdGetBool(PcdFspModeSelection) == 1
    FspsUpd = (FSPS_UPD *) PcdGet32 (PcdFspsUpdDataAddress);
    ASSERT (FspsUpd != NULL);
#endif

    PeiServices = GetPeiServicesTablePointer();

    Status = AmiGetBoardInfo(&BoardId);
    ASSERT_EFI_ERROR (Status);

    AmiUpdatePeiSaPolicyInit(PeiServices, SiPolicyPpiPtr, FspsUpd);

    AmiOemUpdatePeiSaPolicy(PeiServices, SiPolicyPpiPtr, FspsUpd, BoardId);

    DEBUG((DEBUG_INFO, "AmiUpdatePeiSaPolicy End.\n"));

    return EFI_SUCCESS;
}

