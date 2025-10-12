//*************************************************************************
//**                                                                     **
//**   Copyright (c) 1985-2019, American Megatrends International LLC.   **
//**                                                                     **
//**      All rights reserved. Subject to AMI licensing agreement.       **
//**                                                                     **
//*************************************************************************

// @file TpvSetup.c

//----------------------------------------------------------------------------
// Include(s)
//----------------------------------------------------------------------------
#include <Setup.h>
#include <Library/AmiSetupLibrary.h>
#include <Library/UefiLib.h>
#include <SetupVariable.h>
#include <Library/DebugLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/HiiLib.h>
#include <Library/MemoryAllocationLib.h>
#include <TpvSetupVariable.h>

EFI_STATUS
EFIAPI
TpvSetupCallback (
  AMI_HII_CALLBACK_PARAMETERS  *CallbackValues
  )
{
  EFI_STATUS              Status = EFI_SUCCESS;
  EFI_GUID                SetupGuid = SETUP_GUID;
  SETUP_DATA              *SetupData = NULL;
  UINTN                   BufferSize;
  SA_SETUP                *SaSetup = NULL;

  DEBUG ((DEBUG_INFO, "TpvSetupCallback start\n"));

  BufferSize = sizeof(SETUP_DATA);
  SetupData = AllocatePool(BufferSize);
  if (SetupData == NULL) {	  
    DEBUG ((DEBUG_ERROR, "AllocatePool for SetupData Failed, Status = %r\n", EFI_OUT_OF_RESOURCES));
    return EFI_OUT_OF_RESOURCES; 
  }

  if (!HiiGetBrowserData(&SetupGuid, L"Setup",BufferSize, (UINT8*) SetupData)){
    DEBUG ((DEBUG_ERROR, "Get Setup BrowserData Failed, Status = %r\n", EFI_NOT_FOUND));
    return EFI_NOT_FOUND;
  }

  BufferSize = sizeof(SA_SETUP);
  SaSetup = AllocatePool(BufferSize);
  if (SaSetup == NULL) {
    DEBUG ((DEBUG_ERROR, "AllocatePool for SaSetup Failed, Status = %r\n", EFI_OUT_OF_RESOURCES));
    return EFI_OUT_OF_RESOURCES; 
  }

  if(!HiiGetBrowserData(&gSaSetupVariableGuid, L"SaSetup", BufferSize, (UINT8*) SaSetup)){
    DEBUG ((DEBUG_ERROR, "Get SaSetup BrowserData Failed, Status = %r\n", EFI_NOT_FOUND));
    return EFI_NOT_FOUND;
  }

  switch (SetupData->DisplayMode) {
    case iGPU_ONLY:
      SaSetup->PrimaryDisplay = 0; // IGD
    break;

    case dGPU_ONLY: 
      SaSetup->PrimaryDisplay = 1;//  PEG
    break;

    case MSHybrid:
    case Dynamic:
      SaSetup->PrimaryDisplay = 4;//  SG
    break;      
  }

  if(!HiiSetBrowserData(&gSaSetupVariableGuid, L"SaSetup", BufferSize, (UINT8 *) SaSetup, NULL)) {
    DEBUG ((DEBUG_ERROR, "Set SaSetup BrowserData Failed, Status = %r\n", EFI_NOT_FOUND));
    return EFI_NOT_FOUND;
  }

  FreePool (SaSetup);
  FreePool (SetupData);
 
  DEBUG ((DEBUG_INFO, "TpvSetupCallback end\n"));

  return Status;
}

/**
    Initializes ThirdPartyVideo Setup String

    @param HiiHandle Handle to HII database
    @param Class Indicates the setup class

    @retval VOID
**/

VOID 
InitTpvStrings (
    IN EFI_HII_HANDLE   HiiHandle,
    IN UINT16           Class )
{     	
  EFI_STATUS             Status;
  UINTN                  VariableSize;
  UINT32                 VariableAttributes = 0;
  SETUP_DATA             SetupData;  
  SA_SETUP               SaSetup;

  DEBUG ((DEBUG_INFO, "InitSaStrings start\n"));

  if (Class == ADVANCED_FORM_SET_CLASS) {	  
    AmiSetupRegisterCallbackHandler (TPV_DISPLAY_MODE_FLAG, TpvSetupCallback);

    VariableSize = sizeof (SETUP_DATA);
    Status = gRT->GetVariable (L"Setup", &gSetupVariableGuid, &VariableAttributes, &VariableSize, &SetupData);
    if (EFI_ERROR (Status)) {	    
      DEBUG ((DEBUG_ERROR, "Get SetupVariable Failed, Status = %r\n", Status));
      return;
    }

    VariableSize = sizeof (SA_SETUP);
    Status = gRT->GetVariable (L"SaSetup", &gSaSetupVariableGuid, &VariableAttributes, &VariableSize, &SaSetup);
    if (EFI_ERROR (Status)) {	    
      DEBUG ((DEBUG_ERROR, "Get SaSetupVariable Failed, Status = %r\n", Status));
      return;
    }

    switch (SetupData.DisplayMode) {
      case iGPU_ONLY:
        if (SaSetup.PrimaryDisplay == 0) {
          return;		
        }		
        SaSetup.PrimaryDisplay = 0; // IGD
      break;

      case dGPU_ONLY: 
        if (SaSetup.PrimaryDisplay == 1) {
          return;		
        }		
        SaSetup.PrimaryDisplay = 1; //  PEG
      break;

      case MSHybrid:
      case Dynamic:
        if (SaSetup.PrimaryDisplay == 4) {
          return;		
        }		
        SaSetup.PrimaryDisplay = 4; //  SG
      break;      
    }

    Status = gRT->SetVariable (L"SaSetup", &gSaSetupVariableGuid, VariableAttributes, VariableSize, &SaSetup);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "Set SaSetup Variable Failed, Status = %r\n", Status));
    } else {
      DEBUG ((DEBUG_INFO, "Set SaSetup Variable Success!\n"));
    }
  }

  return;
}

