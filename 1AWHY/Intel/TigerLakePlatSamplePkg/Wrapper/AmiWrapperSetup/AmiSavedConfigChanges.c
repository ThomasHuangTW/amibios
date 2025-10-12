//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiSavedConfigChanges.c
    Wrapper Tse hook function

**/

#include <SetupVariable.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <PciSetup.h>

/**
    This function is a hook called after some control
    modified in the setup utility by user. This
    function is available as ELINK.

    @param VOID

    @retval VOID

**/

VOID
AmiPcieResizableBarSupportSavedConfigChanges (
    VOID
)
{
    EFI_STATUS              Status;
    UINTN                   VariableSize;
    UINTN                   SaVariableSize;
    SA_SETUP                SaSetup;
    UINT32                  SaVariableAttributes;
#if (PCI_SETUP_USE_APTIO_4_STYLE == 0)   
    PCI_COMMON_SETUP_DATA   PciCommonSetupData;
    EFI_GUID                PciSetupGuid = PCI_FORM_SET_GUID;
#else
    SETUP_DATA              SetupData;
#endif

    SaVariableSize = sizeof(SA_SETUP);
    Status = gRT->GetVariable (
                      L"SaSetup", 
                      &gSaSetupVariableGuid,
                      &SaVariableAttributes,
                      &SaVariableSize,
                      &SaSetup
                      );
    if(EFI_ERROR(Status)) {
        return;
    }
        
#if (PCI_SETUP_USE_APTIO_4_STYLE == 0) 
    VariableSize = sizeof(PCI_COMMON_SETUP_DATA);
    Status = gRT->GetVariable (
                      L"PCI_COMMON",
                      &PciSetupGuid,
                      NULL,
                      &VariableSize,
                      &PciCommonSetupData
#else                                                                  
    VariableSize = sizeof(SETUP_DATA);
    Status = gRT->GetVariable (
                      L"Setup",
                      &gSetupVariableGuid,
                      NULL,
                      &VariableSize,
                      &SetupData
#endif                  
                      );
    if(EFI_ERROR(Status)) {
        return;
    }
    
#if (PCI_SETUP_USE_APTIO_4_STYLE == 0)     
    SaSetup.PcieResizableBarSupport = PciCommonSetupData.ResizableBarSupport;
#else
    SaSetup.PcieResizableBarSupport = SetupData.ResizableBarSupport;    
#endif
    
    Status = gRT->SetVariable (
                      L"SaSetup",
                      &gSaSetupVariableGuid,
                      SaVariableAttributes,
                      SaVariableSize,
                      &SaSetup
                      );    
}
