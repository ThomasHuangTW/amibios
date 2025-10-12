//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file PlatformWrapperDxe.c
    This file contains code for Platform wrapper DXE driver
    in the DXE stage.
*/

#include <Library/DebugLib.h>
#include <Library/DxeMeLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Protocol/Reset.h>
#include <SetupVariable.h>
#include <Token.h>

/**
  Because we disable the token ALWAYS_PUBLISH_HII_RESOURCES, copy BiosIshDataPass from PchSetup.c.

**/
VOID
BiosIshDataPass (
  VOID
  )
{
  EFI_STATUS              Status;
  static CONST CHAR8      FileName[] = {'b','i','o','s','2','i','s','h'};

  Status = HeciPdtUnlockMsg (FileName);
  DEBUG ((DEBUG_INFO, "Sending PDT Unlock Message, Status =%r.\n", Status));
}

/**
  Check the initial flag was removed at last boot.

  @param Event     - A pointer to the Event that triggered the callback.
  @param Context   - A pointer to private data registered with the callback function.

**/
VOID
EFIAPI
InitIntelSetupVariable (
  EFI_EVENT Event,
  VOID      *Context
  )
{
  EFI_STATUS              Status;
  UINT32                  InitSetupVolVarAttr;
  UINTN                   Size;
  UINT8                   InitSetupFlag;

  DEBUG((DEBUG_INFO, "*** %a() ***\n", __FUNCTION__));

  Size = sizeof (InitSetupFlag);
  Status = gRT->GetVariable (L"InitSetupVariable", &gSetupVariableGuid, &InitSetupVolVarAttr, &Size, &InitSetupFlag);
  if (Status == EFI_NOT_FOUND) {
    InitSetupFlag = 1;
    InitSetupVolVarAttr = EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS;

    Status = gRT->SetVariable (
                    L"InitSetupVariable",
                    &gSetupVariableGuid,
                    InitSetupVolVarAttr,
                    sizeof (InitSetupFlag),
                    &InitSetupFlag
                    );
    ASSERT_EFI_ERROR (Status);
  }
  gBS->CloseEvent (Event);
}

/**
  This function handles PlatformWrapperDxe task at the end of DXE

  @param[in]  Event     The Event this notify function registered to.
  @param[in]  Context   Pointer to the context data registered to the Event.
**/
VOID
EFIAPI
PlatformDxeEndOfDxeCallback (
  IN EFI_EVENT Event,
  IN VOID      *Context
  )
{
  EFI_STATUS      Status;
  PCH_SETUP       PchSetup;
  UINT32          Attributes = 0;
  UINTN           VariableSize;

  VariableSize = sizeof (PCH_SETUP);
  Status = gRT->GetVariable (
                  L"PchSetup",
                  &gPchSetupVariableGuid,
                  &Attributes,
                  &VariableSize,
                  &PchSetup
                  );
  ASSERT_EFI_ERROR (Status);

  // Send PDT Unlock Message to ISH
  if (PchSetup.PchIshPdtUnlock == 1) {
    BiosIshDataPass ();
    //Set the value back to 0 so the user needs to manually enable the option to send the next PDT unlock message
    PchSetup.PchIshPdtUnlock = 0;

    Status = gRT->SetVariable (
                  L"PchSetup",
                  &gPchSetupVariableGuid,
                  Attributes,
                  sizeof (PCH_SETUP),
                  &PchSetup
                  );
    ASSERT_EFI_ERROR (Status);
  }

  gBS->CloseEvent (Event);
  return;
}

/**
  Registers callback for PlatformInitEndOfDxe

**/
VOID
RegisterEndOfDxeCallbacks (
  VOID
  )
{
  EFI_STATUS                     Status;
  EFI_EVENT                      Event;

  Status = gBS->CreateEventEx (
                  EVT_NOTIFY_SIGNAL,
                  TPL_CALLBACK,
                  PlatformDxeEndOfDxeCallback,
                  NULL,
                  &gEfiEndOfDxeEventGroupGuid,
                  &Event
                  );
  ASSERT_EFI_ERROR (Status);

}

/**
  Entry point for the driver.

  @param[in]  ImageHandle  Image Handle.
  @param[in]  SystemTable  EFI System Table.

  @retval     EFI_SUCCESS  Function has completed successfully.
  @retval     Others       All other error conditions encountered result in an ASSERT.
**/
EFI_STATUS
EFIAPI
PlatformWrapperDxeEntryPoint (
  IN EFI_HANDLE               ImageHandle,
  IN EFI_SYSTEM_TABLE         *SystemTable
  )
{
  EFI_STATUS                  Status;
  EFI_EVENT                   Event;
  VOID                        *NotifyReg;

  RegisterEndOfDxeCallbacks ();

  //
  // Since SecureBootDXE_Init() may reset the system when first boot after flashing the ROM,
  // Setting InitSetupVariable before SecureBootDXE_Init() can reduce default boot configuration
  // times too long. Refer to EIP573263.
  //
  Status = gBS->CreateEvent(
                  EVT_NOTIFY_SIGNAL,
                  TPL_CALLBACK,
                  InitIntelSetupVariable,
                  NULL,
                  &Event
                  );
  ASSERT_EFI_ERROR (Status);

  Status = gBS->RegisterProtocolNotify(
                  &gEfiResetArchProtocolGuid,
                  Event,
                  &NotifyReg
                  );
  ASSERT_EFI_ERROR (Status);

  return EFI_SUCCESS;
}
