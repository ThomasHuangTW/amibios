//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

#include <Token.h>
#include <AmiDxeLib.h>
#include <AmiFlashRestorePolicyData.h>

/**
    This function clear the FlashRestoreSetupPolicyVar variable.

    @retval EFI_SUCCESS

**/
EFI_STATUS
EFIAPI
ClearFlashSaveVarEntry (
    IN  EFI_HANDLE          ImageHandle,
    IN  EFI_SYSTEM_TABLE    *SystemTable
)
{
    EFI_STATUS                   Status  = EFI_SUCCESS;
    UINTN                        VarSize = sizeof(FLASH_RESTORE_SETUP_POLICY);
    FLASH_RESTORE_SETUP_POLICY   FlashRestoreSetupPolicy;
    UINT32                       Attribute = 0;
    EFI_GUID                     FlashRestoreSetupPolicyGuid = FLASH_RESTORE_SETUP_POLICY_GUID;

    InitAmiLib( ImageHandle, SystemTable );

    Status = pRS->GetVariable(
                    FLASH_RESTORE_SETUP_POLICY_NAME,
                    &FlashRestoreSetupPolicyGuid,
                    &Attribute,
                    &VarSize,
                    &FlashRestoreSetupPolicy
                  );
    if(!EFI_ERROR(Status)){
        //Clear Variable
        Status = pRS->SetVariable(
                FLASH_RESTORE_SETUP_POLICY_NAME,
                &FlashRestoreSetupPolicyGuid,
                Attribute,
                0,
                &FlashRestoreSetupPolicy
              );
    }

    return EFI_SUCCESS;
}
