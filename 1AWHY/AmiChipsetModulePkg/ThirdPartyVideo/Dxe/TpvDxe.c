//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2019, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************
/** @file SgTpvDXE.c
    This file contains the entry point of SgTpv Support driver

*/
#include <TpvDxe.h>
#include <TpvSetupVariable.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/IoLib.h>

#if defined(NV_DDS_SUPPORT) && (NV_DDS_SUPPORT == 1)
VOID
EFIAPI 
TpvSaveTpvNvsAdrCallback(
  IN EFI_EVENT Event, 
  IN VOID *Context        
  )    
{
  EFI_STATUS                  Status;
  TPV_SETUP_DATA              *TpvSetupVariable;
  TPV_NVS_AREA_PROTOCOL       *TpvNvsAreaProtocol;  
  EFI_GUID                    TpvSetupVariableGuid = TPV_SETUP_VARIABLE_GUID;
  UINTN                       TpvVariableSize;
  UINTN                       VariableSize = 0;
  UINT32                      Attributes = 0;
  SETUP_DATA                  SetupData;
  UINT32                      TpvSetupAttributes = EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS;

  DEBUG ((DEBUG_INFO, "TpvSaveTpvNvsAdrCallback start\n"));

  Status = pBS->LocateProtocol(
                  &gAmiTpvNvsAreaProtocolGuid,
                  NULL, 
                  (VOID **) &TpvNvsAreaProtocol
                  );

  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "LocateProtocol gPlatformNvsAreaProtocolGuid failed, Status = %r\n", Status));
    ASSERT_EFI_ERROR (Status);
    return ;
  }

  DEBUG ((DEBUG_INFO, "TpvNvsAreaProtocol->Area->SetDisplayModeFlag = %x\n", TpvNvsAreaProtocol->Area->SetDisplayModeFlag));

  VariableSize  = sizeof (SETUP_DATA);
  Status = pRS->GetVariable (L"Setup", &gSetupVariableGuid, &Attributes, &VariableSize, &SetupData);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Get SetupVariable failed. Status = %r\n", Status));  
    return;
  }

  TpvVariableSize = sizeof (TPV_SETUP_DATA);
  TpvSetupVariable = AllocateZeroPool (TpvVariableSize);

  TpvSetupVariable->SetupDisplayMode = SetupData.DisplayMode;  
  TpvSetupVariable->TpvNvsAddress = (UINTN)TpvNvsAreaProtocol->Area;  
  DEBUG ((DEBUG_INFO, "TpvSetupVariable->TpvNvsAddress = %x\n", TpvSetupVariable->TpvNvsAddress));
  DEBUG ((DEBUG_INFO, "TpvSetupVariable->SetupDisplayMode = %x\n", TpvSetupVariable->SetupDisplayMode));

  Status = pRS->SetVariable (L"TpvSetup", &TpvSetupVariableGuid, TpvSetupAttributes, TpvVariableSize, TpvSetupVariable);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "SmmSetVariable failed, Status = %r\n", Status));
    ASSERT_EFI_ERROR (Status);
    return;
  }

  return;
}
#endif

//<AMI_PHDR_START>
//----------------------------------------------------------------------------
// Procedure:   TpvDxeEntryPoint
//
// Description: Entry point of EFI SG Support driver.
//
// Input:       EFI_HANDLE           ImageHandle,
//              EFI_SYSTEM_TABLE     *SystemTable
//
// Output:      EFI_STATUS
//
// Modified:
//
// Referrals:
//
// Notes:
//----------------------------------------------------------------------------
//<AMI_PHDR_END>
EFI_STATUS
EFIAPI
TpvDxeEntryPoint (
  IN EFI_HANDLE         ImageHandle,
  IN EFI_SYSTEM_TABLE   *SystemTable
  )
{
  EFI_STATUS      Status;    
  EFI_EVENT       Event;
  VOID            *p;
  UINTN           VariableSize = 0;
  SA_SETUP        SaSetup;
  UINT32          Attributes = 0;
#if defined(NV_DDS_SUPPORT) && (NV_DDS_SUPPORT == 1) 
  UINTN           TpvVariableSize; 
  EFI_GUID        TpvSetupVariableGuid = TPV_SETUP_VARIABLE_GUID;  
  TPV_SETUP_DATA  TpvSetupVariable; 
  UINT32          TpvSetupAttributes = EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS;  
  SETUP_DATA      SetupData;
#endif
  
  InitAmiLib(ImageHandle, SystemTable);
  
  DEBUG ((DEBUG_ERROR, " ==========TpvDxeEntryPoint========\n"));

  Status = RegisterProtocolCallback(
             &gSaNvsAreaProtocolGuid,
             TpvAcpiTablesInit,
             NULL,
             &Event,
             &p
             );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "TpvDxe:: Register TpvAcpiTablesInit failed.\n"));  
    return Status;
  }   
  
  Status = pBS->CreateEventEx (
                  EVT_NOTIFY_SIGNAL,
                  TPL_CALLBACK,
                  TpvDgpuVbios,
                  NULL,
                  &gEfiEndOfDxeEventGroupGuid,
                  &Event
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "TpvDxe:: Create EndOfDxeEvent of TpvDgpuVbios failed.\n"));  
    return Status;
  }   
  
  // Initialize SaSetup Data 
  VariableSize  = sizeof (SA_SETUP);
  Status = pRS->GetVariable (
                  L"SaSetup",
                  &gSaSetupVariableGuid,
                  &Attributes,
                  &VariableSize,
                  &SaSetup
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "TpvDxe:: Get SaSetupVariable failed.\n"));  
    return Status;
  }

#if defined(NV_DDS_SUPPORT) && (NV_DDS_SUPPORT == 1)
  Status = RegisterProtocolCallback(
             &gAmiTpvNvsAreaProtocolGuid,
             TpvSaveTpvNvsAdrCallback,
             NULL,
             &Event,
             &p
             );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Register TpvSaveTpnvsAdrCallback failed. Status = %r\n", Status));  
    return Status;
  }

  TpvVariableSize  = sizeof (TPV_SETUP_DATA);  
  pBS->SetMem (&TpvSetupVariable, sizeof (TPV_SETUP_DATA), 0);

  Status = pRS->GetVariable (L"TpvSetup", &TpvSetupVariableGuid, NULL, &TpvVariableSize, &TpvSetupVariable);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Get TpvSetupVariable failed. Status = %r\n", Status));  
  }

  if ((!(EFI_ERROR(Status))) && TpvSetupVariable.TPVInterfaceRtUpdated == 1) {
    SaSetup.PrimaryDisplay =  TpvSetupVariable.PrimaryDisplay;    
    TpvSetupVariable.TPVInterfaceRtUpdated = 0;

    Status = pRS->SetVariable (L"SaSetup", &gSaSetupVariableGuid, Attributes, VariableSize, &SaSetup);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Set SaSetupVariable failed. Status = %r\n", Status));
      return Status;
    }

    VariableSize  = sizeof (SETUP_DATA);
    Status = pRS->GetVariable (L"Setup", &gSetupVariableGuid, &Attributes, &VariableSize, &SetupData);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Get SetupVariable failed. Status = %r\n", Status));  
      return Status;
    }

    SetupData.DisplayMode = TpvSetupVariable.SetupDisplayMode;
    Status = pRS->SetVariable (L"Setup", &gSetupVariableGuid, Attributes, VariableSize, &SetupData);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Set SetupVariable failed. Status = %r\n", Status));
      return Status;
    }

    Status = pRS->SetVariable (L"TpvSetup", &TpvSetupVariableGuid, TpvSetupAttributes, TpvVariableSize, &TpvSetupVariable);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Set TpvSetupVariable failed. Status = %r\n", Status));
      return Status;
    }

    DEBUG ((DEBUG_INFO, "TpvDxeEntryPoint::Reset system after SetTpvSetupVariable\n"));
    IoWrite8 (0xCF9, 0x06);
  }
#endif  

  //
  // If Select SG mode
  //
#if defined(TPV_ACPITABLE_DSC_SUPPORT) && (TPV_ACPITABLE_DSC_SUPPORT == 1)
#if ((defined(TPV_DSC_SSDT_ATI_SUPPORT) && (TPV_DSC_SSDT_ATI_SUPPORT == 1)) || \
  (defined(TPV_DSC_SSDT_NVIDIA_SUPPORT) && (TPV_DSC_SSDT_NVIDIA_SUPPORT == 1)))
  if ((SaSetup.PrimaryDisplay == 1) || (SaSetup.PrimaryDisplay == 3) || (SaSetup.PrimaryDisplay == 4)) {
#endif
#else  
  if (SaSetup.PrimaryDisplay == 4) {
#endif      
    Status = pBS->CreateEventEx (
                    EVT_NOTIFY_SIGNAL,
                    TPL_CALLBACK,
                    SgTpvAcpiS3Save,
                    NULL,
                    &gEfiEndOfDxeEventGroupGuid,
                    &Event
                    );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "TpvDxe:: Create EndOfDxeEvent of SgTpvAcpiS3Save failed.\n"));  
      return Status;
    }      
  }  
  
  return EFI_SUCCESS;
}

