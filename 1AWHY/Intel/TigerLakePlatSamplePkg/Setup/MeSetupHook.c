//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2019, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file MeSetupHook.c
    Provide functions for Me setup page.

**/

#include <Token.h>
#include <AmiDxeLib.h>
#include <MeSetup.h>

extern BOOLEAN gBrowserCallbackEnabled;

static ME_SETUP_STORAGE      gMeStorageData = {0};
static ME_SETUP_STORAGE      gMeBackupStorage = {0};

/**
    Callback function to load default config

    @param VOID

    @retval VOID

**/
VOID
MeLoadDefaultSetupHook (
    VOID
)
{
    EFI_STATUS      Status;
    UINTN           VariableSize;
    BOOLEAN         OrgBrowserCallbackEnabled;
    UINTN           DataSize;

    DEBUG((DEBUG_INFO, "AmiMeLoadDefaultSetupHook Enter\n"));
    
    OrgBrowserCallbackEnabled = gBrowserCallbackEnabled;
    gBrowserCallbackEnabled = TRUE;

    VariableSize = sizeof(ME_SETUP_STORAGE);
    Status = pRS->GetVariable(
                    L"MeSetupStorage", 
                    &gMeSetupVariableGuid, 
                    NULL, 
                    &VariableSize, 
                    &gMeBackupStorage);
    
    if (!EFI_ERROR(Status)) {
        DataSize = sizeof(ME_SETUP_STORAGE);
        
        Status = HiiLibGetBrowserData(&DataSize, &gMeStorageData, 
                &gMeSetupVariableGuid, L"MeSetupStorage");
        
        if (!EFI_ERROR(Status)) {
            gMeStorageData.MngState = 1; //the default value is 1 in the MeSetup.hfr
            gMeStorageData.RemoteSessionActive = gMeBackupStorage.RemoteSessionActive;
            gMeStorageData.AfterEoP = gMeBackupStorage.AfterEoP;
        
            HiiLibSetBrowserData(DataSize, &gMeStorageData,
                        &gMeSetupVariableGuid, L"MeSetupStorage");
            
        }
    }

    gBrowserCallbackEnabled = OrgBrowserCallbackEnabled;

    DEBUG((DEBUG_INFO, "AmiMeLoadDefaultSetupHook Exit\n"));
}
