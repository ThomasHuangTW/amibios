//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file SpsFwRecoveryUpdate.c
**/
//----------------------------------------------------------------------------
// Includes
// Statements that include other files
#include <Token.h>
#include <AmiDxeLib.h>
#include <Protocol/SpsRecoveryProtocol.h>

//----------------------------------------------------------------------------
// Function Externs

//----------------------------------------------------------------------------
// Local prototypes
EFI_STATUS
EFIAPI
SpsRecoveryUpdate (
    IN  SPS_FW_RECOVERY_UPDATE_PROTOCOL *This,
    IN  VOID                            *ImageBuffer,
    IN  UINT32                          RegionMap
);

//----------------------------------------------------------------------------
// Local Variables
SPS_FW_RECOVERY_UPDATE_PROTOCOL *gSpsFwRecoveryUpdateProtocol    = NULL;
EFI_GUID                        gSpsFwRecoveryUpdateProtocolGuid = SPS_FW_RECOVERY_UPDATE_PROTOCOL_GUID;

//----------------------------------------------------------------------------
// Function Definitions
/**
   This hook is Module DXE driver entry.
   
   @param ImageHandle The handle associated with this image being loaded into memory
   @param SystemTable Pointer to the system table
   
   @return EFI_STATUS
**/
EFI_STATUS
EFIAPI
SpsFwRecoveryUpdateEntry(
    IN  EFI_HANDLE          ImageHandle,
    IN  EFI_SYSTEM_TABLE    *SystemTable
)
{
    EFI_STATUS  Status;
    EFI_HANDLE  pHandle = NULL;

    InitAmiLib( ImageHandle, SystemTable );
    //Prepare SPS firmware update local protocol
    Status = pBS->AllocatePool( EfiBootServicesData, \
                  sizeof(SPS_FW_RECOVERY_UPDATE_PROTOCOL), (VOID**)&gSpsFwRecoveryUpdateProtocol );
    if( EFI_ERROR(Status) ) return Status;

    gSpsFwRecoveryUpdateProtocol->SpsRecovery         = SpsRecoveryUpdate;
    gSpsFwRecoveryUpdateProtocol->AmiPostMgr          = NULL;

    Status = pBS->InstallProtocolInterface( 
                    &pHandle,
                    &gSpsFwRecoveryUpdateProtocolGuid,
                    EFI_NATIVE_INTERFACE,
                    gSpsFwRecoveryUpdateProtocol );

    return Status;
}
