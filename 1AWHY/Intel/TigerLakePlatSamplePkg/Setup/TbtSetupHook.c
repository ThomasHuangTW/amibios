//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2019, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file TbtSetupHook.c
    Provide functions for Thunderbolt setup page.

**/

#include <AmiLib.h>
#include <AmiDxeLib.h>
#include <SetupVariable.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>

STATIC SA_SETUP              gPreviousSaSetup;
STATIC SETUP_DATA            gPreviousSetupData;
STATIC BOOLEAN               gIsSetupDataValid = FALSE;
STATIC BOOLEAN               gIsLoadDefault    = FALSE;

/**
  This function is a hook called when TSE determines
  that it has to load the boot options in the boot
  order. This function is available as ELINK.

  @param  VOID                  No parameter

  @return                       No return value
**/
VOID
TbtSetupEnterHook (
  VOID
  )
{
  EFI_STATUS                    Status;
  EFI_STATUS                    SaStatus;
  UINTN                         VariableSize;
  EFI_GUID                      SetupVariableGuid = SETUP_GUID;

  VariableSize = sizeof (SETUP_DATA);
  Status = gRT->GetVariable (
                  L"Setup",
                  &SetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &gPreviousSetupData
                  );

  VariableSize = sizeof (SA_SETUP);
  SaStatus = gRT->GetVariable (
                  L"SaSetup",
                  &gSaSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &gPreviousSaSetup
                  );

  if (!EFI_ERROR (Status) || !EFI_ERROR (SaStatus)) {
    gIsSetupDataValid = TRUE;
  }
}

/**
  Callback function to load default config

  @param  VOID                  No parameter

  @return                       No return value
**/
VOID
TbtSetupLoadDefaultHook (
  VOID
  )
{
  if (!gIsSetupDataValid) {
    return;
  }

  gIsLoadDefault = TRUE;
}

/**
  This function is a hook called after some control
  modified in the setup utility by user. This
  function is available as ELINK.

  @param  VOID                  No parameter

  @return                       No return value
**/
VOID
TbtSetupResetHook (
  VOID
  )
{
  EFI_STATUS                    Status;
  UINTN                         VariableSize;
  EFI_GUID                      SetupVariableGuid = SETUP_GUID;
  SA_SETUP                      CurrentSaSetup;
  SETUP_DATA                    CurrentSetupData;
  UINT32                        SaVariableAttribute;
  UINT32                        VariableAttribute;

  if (!gIsLoadDefault) {
    return;
  }

  VariableSize = sizeof(SETUP_DATA);
  Status = gRT->GetVariable (
                  L"Setup",
                  &SetupVariableGuid,
                  &VariableAttribute,
                  &VariableSize,
                  &CurrentSetupData
                  );
  if (EFI_ERROR (Status)) {
    return;
  }

  VariableSize = sizeof(SA_SETUP);
  Status = gRT->GetVariable (
                  L"SaSetup",
                  &gSaSetupVariableGuid,
                  &SaVariableAttribute,
                  &VariableSize,
                  &CurrentSaSetup
                  );
  if (EFI_ERROR (Status)) {
    return;
  }

  //
  // This data is stored into HW, we can't change SLx unless we send the SET_SLX command
  //
  CurrentSetupData.SecurityMode = gPreviousSetupData.SecurityMode;
  VariableSize = sizeof(SETUP_DATA);
  Status = gRT->SetVariable (
                  L"Setup",
                  &SetupVariableGuid,
                  VariableAttribute,
                  VariableSize,
                  &CurrentSetupData
                  );

  VariableSize = sizeof(SA_SETUP);
  Status = gRT->SetVariable (
                  L"SaSetup",
                  &gSaSetupVariableGuid,
                  SaVariableAttribute,
                  VariableSize,
                  &CurrentSaSetup
                  );
}
