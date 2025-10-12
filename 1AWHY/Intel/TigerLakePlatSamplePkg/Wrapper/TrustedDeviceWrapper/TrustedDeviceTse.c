//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

#include <Uefi.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/DebugLib.h>
#include <Token.h>

extern BOOLEAN gEnterSetup;

static BOOLEAN gEnterSetupTemp;
static BOOLEAN mTdsSupportedStatusIsSaved = FALSE;
static BOOLEAN mTrustedDeviceSupported = FALSE;

VOID TrustedDeviceBeforeTseCheckForKey (EFI_EVENT Event, VOID *Context)
{
  EFI_STATUS  Status;
  BOOLEAN     TrustedDeviceSupported;
  UINTN       DataSize;
  UINT32      Attribute = 0;
  EFI_GUID    gTrustedDeviceSupportedVariableGuid = TRUSTED_DEVICE_SUPPORTED_VARIABLE_GUID;

  if (!mTdsSupportedStatusIsSaved) {
    DataSize = sizeof (TrustedDeviceSupported);
    Status = gRT->GetVariable (L"TrustedDeviceSupported",
                    &gTrustedDeviceSupportedVariableGuid,
                    &Attribute,
                    &DataSize,
                    (VOID *)&TrustedDeviceSupported
                    );
    if (!EFI_ERROR (Status)) {              
      mTrustedDeviceSupported = TrustedDeviceSupported;
    }
    else {
      mTrustedDeviceSupported = FALSE;
    }
    if (mTrustedDeviceSupported) {
      // Only show debug message in first time.
      DEBUG((DEBUG_INFO,"TrustedDevice: Skip all key\n"));  
    }
    mTdsSupportedStatusIsSaved = TRUE;
  }             
  
  if (mTrustedDeviceSupported) {      
    gEnterSetupTemp = gEnterSetup;
    gEnterSetup = TRUE; // TRUE mean by pass all KEY and BIOS can't enter setup.
  }
}

VOID TrustedDeviceAfterTseCheckForKey (EFI_EVENT Event, VOID *Context)
{
  if (mTrustedDeviceSupported) {
    gEnterSetup = gEnterSetupTemp;
  }
}

