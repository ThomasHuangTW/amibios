//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiUpdateMemoryRecordLib.c
    Functions for AmiUpdateMemoryRecordLib

*/

#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/SaPolicy.h>


extern MEMORY_DXE_CONFIG  *mMemoryDxeConfig;

/**
    Updates mMemoryDxeConfig.

    @param None 

    @retval EFI_STATUS

**/
EFI_STATUS
UpdateMemoryDxeConfig(
    VOID
)
{
    EFI_STATUS                      Status;
    SA_POLICY_PROTOCOL              *SaPolicy;
    
    ///
    /// Get the platform setup policy.
    ///
    Status = gBS->LocateProtocol (&gSaPolicyProtocolGuid, NULL, (VOID **)&SaPolicy);
    if (!EFI_ERROR(Status)) {
        Status = GetConfigBlock ((VOID *)SaPolicy, &gMemoryDxeConfigGuid, (VOID *)&mMemoryDxeConfig);
    }

    return Status;
}
