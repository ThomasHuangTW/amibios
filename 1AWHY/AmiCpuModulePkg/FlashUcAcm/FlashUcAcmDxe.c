//***********************************************************************
//*                                                                     *
//*                  Copyright (c) 1985-2021, AMI.                      *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file UcEsrtUpdateDxe.c
    Main microcode esrt update driver file.

**/

#include "FlashUcAcmDxe.h"

/**
  Callback function executed when the EndOfDxe event group is signaled.

  Uninstall Flash microcode acm protocol until BDS signals EndOfDxe.

  @param[in]  Event    Event whose notification function is being invoked.
  @param[out] Context  Pointer to the MTRR_SETTINGS buffer to fill in.
**/
VOID
EFIAPI
UninstallProtocolEndOfDxe (
  IN  EFI_EVENT  Event,
  OUT VOID       *Context
  )
{
    EFI_STATUS                  Status;
    AMI_FLASH_UC_ACM_PROTOCOL   *AmiFlashUcAcmProtocol;
    EFI_HANDLE                  *Handles;
    UINTN                       Count;
    UINTN                       Index;

    gBS->CloseEvent (Event);

    Status = gBS->LocateHandleBuffer (ByProtocol, \
                          &gAmiFlashUcAcmProtocolGuid,  NULL, &Count, &Handles);

    if (EFI_ERROR(Status)) {
       return;
    }

    for (Index = 0; Index < Count; Index++) {
        AmiFlashUcAcmProtocol = NULL;
        Status = gBS->HandleProtocol (Handles[Index], &gAmiFlashUcAcmProtocolGuid, (VOID**)&AmiFlashUcAcmProtocol);
    
        if (EFI_ERROR(Status)) {
            continue;
        }

        Status = gBS->UninstallProtocolInterface (
                  Handles[Index],
                  &gAmiFlashUcAcmProtocolGuid,
                  AmiFlashUcAcmProtocol
                  );
        if (EFI_ERROR(Status)) {
            DEBUG ((DEBUG_ERROR, "FlashUcAcmDxe: UninstallProtocol fail Status = %r\n", Status));
            continue;
        }

        if ((!EFI_ERROR(Status)) && (AmiFlashUcAcmProtocol != NULL)) {
            FreePool (AmiFlashUcAcmProtocol);
        }
    }

    //Free the protocol memory
    FreePool (Handles);
}

/**
  This function handles ReadyToBootCallback task at the ready to boot

  @param[in]  Event     The Event this notify function registered to.
  @param[in]  Context   Pointer to the context data registered to the
                        Event.
**/
VOID
EFIAPI
AcmUcReadyToBootCallback (
  IN EFI_EVENT Event,
  IN VOID      *Context
  )
{
    EFI_STATUS       Status;
    EFI_GUID         AmiUcAcmGuid = AMI_UCACM_FMP_GUID;
    UINTN            DataSize;
    UINT32           Attributes;

    //In some special case, the variable will not be reset, check again here.
    DataSize = 0;
    Status = gRT->GetVariable(
              L"UcAcmFmp",
              &AmiUcAcmGuid,
              &Attributes,
              &DataSize,
              NULL
              );
    if ((Status == EFI_NOT_FOUND) || (DataSize != sizeof(UINT8))) {
        AmiResetVarInSmm(AMI_CLEAR_VAR_MODE);
    }
    gBS->CloseEvent (Event);
}

/**
  Install.

  @param[in] ImageHandle  Pointer to the loaded image protocol for this driver
  @param[in] SystemTable  Pointer to the EFI System Table

  @retval EFI_SUCCESS     The driver installes/initialized correctly.

**/

EFI_STATUS
EFIAPI
FlashUcAcmDxeEntry(
    IN  EFI_HANDLE          ImageHandle,
    IN  EFI_SYSTEM_TABLE    *SystemTable
)
{
    EFI_STATUS                  Status;
    EFI_EVENT                   Event;


    //For delete variable.
    Status = EfiCreateEventReadyToBootEx (
             TPL_NOTIFY,
             AcmUcReadyToBootCallback,
             NULL,
             &Event
             );
    
    ASSERT_EFI_ERROR (Status);

    Status = gBS->CreateEventEx (
                  EVT_NOTIFY_SIGNAL,
                  TPL_CALLBACK,
                  UninstallProtocolEndOfDxe,
                  NULL,
                  &gEfiEndOfDxeEventGroupGuid,
                  &Event
                  );
    ASSERT_EFI_ERROR (Status);

    return EFI_SUCCESS;
}
