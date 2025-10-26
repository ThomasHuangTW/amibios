//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

//------------------------------------------------------------------------------
// Include(s)
//------------------------------------------------------------------------------
#include <Efi.h>
#include <Dxe.h>
#include <Token.h>
#include <AmiLib.h>
#include <AmiDxeLib.h>
#include <Protocol/SmiFlash.h>
#include <Setup.h>
#include <AmiFlashRestorePolicyData.h>
#include <SetupVariable.h>


//------------------------------------------------------------------------------
// External Function/Variable Declaration
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
// Internal Function Declaration
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
// Global Variable Declaration
//------------------------------------------------------------------------------

FLASH_RESTORE_SETUP_POLICY   gFlashRestoreSetupPolicy = {0};
BOOLEAN                      gSmiFlashUpdate = FALSE;

//------------------------------------------------------------------------------
// Function Definitions
//------------------------------------------------------------------------------
/**
    This function save the Special Setup item value before Flash BIOS.

    @retval VOID

**/
VOID PreserveSetupPolicyData(VOID)
{
    UINTN       VariableSize = 0;
    EFI_STATUS  Status = EFI_SUCCESS;
    PCH_SETUP   PchSetup;
    SA_SETUP    SaSetup;
    UINT32      VarAttr = 0;
#if Restore_VMD_MODE_SUPPORT
    UINTN       Index;
#endif

    VariableSize = sizeof(PCH_SETUP);
    Status = pRS->GetVariable ( L"PchSetup", \
                            &gPchSetupVariableGuid, \
                            &VarAttr, \
                            &VariableSize, \
                            &PchSetup );
    ASSERT_EFI_ERROR (Status);
    if (EFI_ERROR(Status)) {
        return;
    }

    VariableSize = sizeof(SA_SETUP);
    Status = pRS->GetVariable ( L"SaSetup", \
                            &gSaSetupVariableGuid, \
                            &VarAttr, \
                            &VariableSize, \
                            &SaSetup );
    ASSERT_EFI_ERROR (Status);
    if (EFI_ERROR(Status)) {
        return;
    }

#if Restore_VMD_MODE_SUPPORT
    if(SaSetup.VmdEnable != 0)
    {
        gFlashRestoreSetupPolicy.HybridStorageMode = PchSetup.HybridStorageMode;
        gFlashRestoreSetupPolicy.VmdSupported      = SaSetup.VmdSupported;
        gFlashRestoreSetupPolicy.VmdEnable         = SaSetup.VmdEnable;
        gFlashRestoreSetupPolicy.VmdGlobalMapping  = SaSetup.VmdGlobalMapping;
        gFlashRestoreSetupPolicy.RaidR0            = SaSetup.RaidR0;
        gFlashRestoreSetupPolicy.RaidR1            = SaSetup.RaidR1;
        gFlashRestoreSetupPolicy.RaidR5            = SaSetup.RaidR5;
        gFlashRestoreSetupPolicy.RaidR10           = SaSetup.RaidR10;
        gFlashRestoreSetupPolicy.Rrt               = SaSetup.Rrt;
        gFlashRestoreSetupPolicy.RrtOnlyEsata      = SaSetup.RrtOnlyEsata;
        gFlashRestoreSetupPolicy.OptaneMemory      = SaSetup.OptaneMemory;
        for (Index = 0; Index < VMD_MAX_DEVICES; Index++) {
            gFlashRestoreSetupPolicy.VmdPort[Index] = SaSetup.VmdPort[Index];
            gFlashRestoreSetupPolicy.VmdPortDev[Index] = SaSetup.VmdPortDev[Index];
            gFlashRestoreSetupPolicy.VmdPortFunc[Index] = SaSetup.VmdPortFunc[Index];
        }
        gSmiFlashUpdate = TRUE;
    }
#endif
}

/**
    This function restore special item value for PEI policy.
    Create FlashRestoreSetupPolicyVar variable for PEI phase to update policy.

    @retval VOID

**/
VOID RestoreSetupPolicyData (VOID)
{
    UINTN       VariableSize = 0;
    EFI_STATUS  Status = EFI_SUCCESS;
    UINT32   VarAttr=0;
    EFI_GUID FlashRestoreSetupPolicyGuid = FLASH_RESTORE_SETUP_POLICY_GUID;

    if ( !gSmiFlashUpdate ) {
        return;
    }

    //BIOS have flash NVRAM. restore special item value for PEI policy.
    VarAttr = EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_NON_VOLATILE;
    VariableSize = sizeof(FLASH_RESTORE_SETUP_POLICY);
    Status = pRS->SetVariable (  FLASH_RESTORE_SETUP_POLICY_NAME, \
                            &FlashRestoreSetupPolicyGuid, \
                            VarAttr, \
                            VariableSize, \
                            &gFlashRestoreSetupPolicy );
    ASSERT_EFI_ERROR (Status);
}
