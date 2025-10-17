//**********************************************************************
//**********************************************************************
//**                                                                  **
//**        (C)Copyright 1985-2010, American Megatrends, Inc.         **
//**                                                                  **
//**                       All Rights Reserved.                       **
//**                                                                  **
//**      5555 Oakbrook Parkway, Suite 200, Norcross, GA 30093        **
//**                                                                  **
//**                       Phone: (770)-246-8600                      **
//**                                                                  **
//**********************************************************************
//**********************************************************************
// Revision History
// ----------------
// $Log: /MaitaPkg/MenuShow/MenuShow.c $
// 
// 
//**********************************************************************
//
// Name:  MenuShow.c
//
// Description:	
//	To get the variable "MenuShowVariable".
//	If we can get the variable, then set the flag "MenuShow" that we have already declared in the sd file.
//	Then the flag "MenuShow" could control all the other sd file's suppressif condition
//	Make it more convenient for us to show or hide the items.
//**********************************************************************

#include <AmiDxeLib.h>
#include <Setup.h>

// GUID Definition(s)
static EFI_GUID     gMenuShowGuid = { 0x55016f3f, 0x81f8, 0x4cd2, 0x95, 0x41, 0x84, 0x18, 0xea, 0x74, 0xdd, 0x19};

VOID MenuShowCheck (
    IN EFI_HII_HANDLE   HiiHandle,
    IN UINT16           Class )
{
    EFI_STATUS                Status = EFI_SUCCESS;
    EFI_GUID                  gSetupGuid = SETUP_GUID;
    UINT32                    SetupAttributes;
    SETUP_DATA                SetupData;
    UINTN                     SetupSize= sizeof(SETUP_DATA);
    UINT8                     MenuShowFlag;
    UINTN                     MenuShowFlagSize;

    MenuShowFlagSize = sizeof(UINT8);

    //  1. At first, get the SetupData for following steps use.
    Status = pRS->GetVariable(
		    L"Setup",
		    &gSetupGuid,
		    &SetupAttributes,
		    &SetupSize,
		    &SetupData
    	    	    );
    //  "ASSERT_EFI_ERROR" should only use for debugging since if error it'll stop the boot process, so comment it out.
    //    ASSERT_EFI_ERROR(Status);

    //  2. Get the variable that set by tool.        
    Status = pRS->GetVariable (
		    L"MenuShowVariable",
		    &gMenuShowGuid,
		    NULL,
		    &MenuShowFlagSize,
		    &MenuShowFlag
    	    );
    //  "ASSERT_EFI_ERROR" should only use for debugging since if error it'll stop the boot process, so comment it out.
    //    ASSERT_EFI_ERROR(Status);
    
    //  3. Backward compatibility, if MENU_SHOW == 1, just hide the items permanently.
    #if MENU_SHOW == 1
        SetupData.MenuShow = 1;
    #else
    //  4. If we couldn't get the variable, then set the MenuShow to 0. (Hide the items)
    //     If we could get the variable, the set the MenuShow to 1. (Show the items)
    if ( EFI_ERROR(Status) ) {
	    SetupData.MenuShow = 0;
    } else {
	    SetupData.MenuShow = 1;
    }
    #endif

    //  5. Save the MenuShow back to the SetupData to make it workable.    
    Status = pRS->SetVariable(
		    L"Setup",
		    &gSetupGuid,
		    SetupAttributes,
		    SetupSize,
		    &SetupData
		    );
    //  "ASSERT_EFI_ERROR" should only use for debugging since if error it'll stop the boot process, so comment it out.
    //    ASSERT_EFI_ERROR(Status);

}

//**********************************************************************
//**********************************************************************
//**                                                                  **
//**        (C)Copyright 1985-2010, American Megatrends, Inc.         **
//**                                                                  **
//**                       All Rights Reserved.                       **
//**                                                                  **
//**      5555 Oakbrook Parkway, Suite 200, Norcross, GA 30093        **
//**                                                                  **
//**                       Phone: (770)-246-8600                      **
//**                                                                  **
//**********************************************************************
//**********************************************************************
