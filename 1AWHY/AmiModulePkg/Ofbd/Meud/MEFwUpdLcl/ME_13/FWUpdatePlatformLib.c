//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file MEFwUpdatePlatformLib.c

**/

//----------------------------------------------------------------------------
// Includes
// Statements that include other files
#include <Token.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/DxeMeLib.h>
#include <Library/MeChipsetLib.h>
#include <MeBiosPayloadHob.h>
#include <Protocol/MeFwUpdLclProtocol.h>
#include <Protocol/PciRootBridgeIo.h>
#include <PchResetPlatformSpecific.h>
#include <AmiDxeLib.h>
#include "FWUpdateLib.h"
#include "me_status.h"

//----------------------------------------------------------------------------
// Function Externs

//----------------------------------------------------------------------------
// Local prototypes
typedef struct _PCH_PLATFORM_POLICY  PRIVATE_PCH_PLATFORM_POLICY_PROTOCOL;

// Last Reset Types
#define MFT_PART_INFO_EXT_UPDATE_ACTION_NONE         0
#define MFT_PART_INFO_EXT_UPDATE_ACTION_HOST_RESET   1
#define MFT_PART_INFO_EXT_UPDATE_ACTION_CSE_RESET    2
#define MFT_PART_INFO_EXT_UPDATE_ACTION_GLOBAL_RESET 3

// Get Interface
#define FW_UPDATE_DISABLED 0
#define FW_UPDATE_ENABLED 1
#define FW_UPDATE_PASSWORD_PROTECTED 2

//----------------------------------------------------------------------------
// Local Variables
_UUID                       gOemId = ME_FW_OEM_ID;
AMI_POST_MANAGER_PROTOCOL   *gAmiPostMgr = NULL;

//----------------------------------------------------------------------------
// Function Definitions

/**
    This hook updates the BiosLock function of the PchPlatformPolicy to disabled.

    @param This A pointer to the ME_FW_UPDATE_LOCAL_PROTOCOL instance.
    @param UnlockType Type to be set.

    @retval EFI_STATUS Return the EFI Stauts
**/
EFI_STATUS
EFIAPI
MeUpdPlatformUnlock(
    IN  ME_FW_UPDATE_LOCAL_PROTOCOL *This,
    IN  UINT32                      UnlockType
)
{
    // ==== PORTING REQUEST ==== 
    // if (gPchPlatformPolicy != NULL) gPchPlatformPolicy->LockDownConfig.BiosLock = 0;
    // Patch disabling IDE_R if ME is Disabled for system assert if DEBUG_MODE is ON.
    // The IDE-R device will be disabled if ME is in Normal state (HeciInit.c), 
    // Here ME is in ME_MODE_SECOVER, the IDE-R is active and could cause assert error
    // in IdeBus.Start proceduce.
    // MeDeviceControl (IDER, Disabled);
    // ==== PORTING REQUEST ==== 
    return EFI_SUCCESS;
}

/**
    This hook initial for the ME_FW_UPDATE_LOCAL_PROTOCOL.

    @param VOID

    @retval VOID

**/
VOID
MeFwUpdateLibInit(
    VOID
)
{
    return;
}
/**
    This hook resets system via PchResetProtocol.

    @param This A pointer to the ME_FW_UPDATE_LOCAL_PROTOCOL instance.
    @param ResetType Type to be reset.

    @retval EFI_SUCCESS Command succeeded

**/
EFI_STATUS
EFIAPI
MeUpdPlatformReset(
    IN  ME_FW_UPDATE_LOCAL_PROTOCOL *This,
    IN  EFI_RESET_TYPE              ResetType
)
{
    PCH_RESET_DATA  ResetData;

    CopyGuid( &ResetData.Guid, &gPchGlobalResetGuid );

    StrCpyS(
        ResetData.Description,
        PCH_RESET_DATA_STRING_MAX_LENGTH,
        PCH_PLATFORM_SPECIFIC_RESET_STRING );

    gRT->ResetSystem(
            EfiResetPlatformSpecific,
            EFI_SUCCESS,
            sizeof(PCH_RESET_DATA),
            &ResetData );

    return EFI_SUCCESS;
}
/**
    This hook checks the ME FW state.

    @param This A pointer to the ME_FW_UPDATE_LOCAL_PROTOCOL instance.
    @param MeFwState ME FW state to be checked.

    @retval EFI_SUCCESS ME FW state match.
    @retval EFI_UNSUPPORTED ME FW state not match.

**/
EFI_STATUS
EFIAPI
MeCheckFwState(
    IN  ME_FW_UPDATE_LOCAL_PROTOCOL *This,
    IN  ME_FW_STATE                 MeFwState
)
{
    // ==== Porting requirement ==== 
    return EFI_SUCCESS;
}
/**
    This hook gets the ME FW version from MeBiosPayloadData Protocol..

    @param This A pointer to the ME_FW_UPDATE_LOCAL_PROTOCOL instance.
    @param MeFwVersion ME FW Version returned. 

    @retval EFI_SUCCESS Get ME FW Version succeeded
**/
EFI_STATUS
EFIAPI
MeGetFwVersion(
    IN      ME_FW_UPDATE_LOCAL_PROTOCOL *This,
    IN  OUT ME_FW_UPD_VERSION           *MeFwVersion
)
{
    ME_BIOS_PAYLOAD_HOB   *MbpHob;

    //
    // Get Mbp Data HOB
    //
    MbpHob = GetFirstGuidHob (&gMeBiosPayloadHobGuid);
    if (MbpHob == NULL) {
      DEBUG ((DEBUG_ERROR, "MeGetFwVersion: No MBP Data Protocol available\n"));
      return EFI_UNSUPPORTED;
    }

    MeFwVersion->MajorVersion  = MbpHob->MeBiosPayload.FwVersionName.MajorVersion;
    MeFwVersion->MinorVersion  = MbpHob->MeBiosPayload.FwVersionName.MinorVersion;
    MeFwVersion->HotfixVersion = MbpHob->MeBiosPayload.FwVersionName.HotfixVersion;
    MeFwVersion->BuildVersion  = MbpHob->MeBiosPayload.FwVersionName.BuildVersion;

    return EFI_SUCCESS;
}

/**
    This hook sends HMRFPO Enable MEI to disable ME/TXE FW for Firmware Update.

    @param This A pointer to the ME_FW_UPDATE_LOCAL_PROTOCOL instance.

    @retval EFI_SUCCESS Command succeeded
    @retval EFI_DEVICE_ERROR HECI Device error, command aborts abnormally
    @retval EFI_TIMEOUT HECI does not return the buffer before timeout

**/
EFI_STATUS
EFIAPI
MeUpdHmrfpoEnable(
    IN  ME_FW_UPDATE_LOCAL_PROTOCOL *This
)
{
    // ==== Porting requirement ==== 
    return EFI_SUCCESS;
}

/**
    This hook displays the progress status when ME Firmware update.

    @param BytesSent
    @param BytestobeSent

    @retval void

**/
void
DisplaySendStatus(
    UINT32   BytesSent,
    UINT32   BytestobeSent
)
{
    if( gAmiPostMgr != NULL )
    {
        UINT32              PercentWritten = (UINT32)(BytesSent * 100/BytestobeSent);
        static VOID         *DisplayHandle;
        static UINT8        BoxState = 0;
        AMI_POST_MGR_KEY    OutKey;

        if( !BoxState )
            BoxState = AMI_PROGRESS_BOX_INIT;
        else if( PercentWritten == 100 )
            BoxState = AMI_PROGRESS_BOX_CLOSE;
        else
            BoxState = AMI_PROGRESS_BOX_UPDATE;

        gAmiPostMgr->DisplayProgress(
                        BoxState,
                        L"ME FW update",
                        L"Loading New ME Firmware",
                        NULL,
                        PercentWritten,
                        &DisplayHandle,
                        &OutKey );

        if( PercentWritten == 100 )
            gAmiPostMgr = NULL;
    }
}
/**
    This hook displays the progress status when ISH Firmware update.

    @param BytesSent
    @param BytestobeSent

    @retval void

**/
void
DisplayIshSendStatus(
    UINT32     BytesSent,
    UINT32     BytestobeSent
)
{
    if( gAmiPostMgr != NULL )
    {
        UINT32              PercentWritten = (UINT32)(BytesSent * 100/BytestobeSent);
        static VOID         *DisplayHandle;
        static UINT8        BoxState = 0;
        AMI_POST_MGR_KEY    OutKey;

        if( !BoxState )
            BoxState = AMI_PROGRESS_BOX_INIT;
        else if( PercentWritten == 100 )
            BoxState = AMI_PROGRESS_BOX_CLOSE;
        else
            BoxState = AMI_PROGRESS_BOX_UPDATE;

        gAmiPostMgr->DisplayProgress(
                        BoxState,
                        L"ISH FW update",
                        L"Loading New ISH Firmware",
                        NULL,
                        PercentWritten,
                        &DisplayHandle,
                        &OutKey );
        
        if( PercentWritten == 100 )
            gAmiPostMgr = NULL;
    }
}
/**
    This hook update the ME/TXE Firmware via FWUpdateLib.

    @param FileBuffer buffer to be updated.
    @param FileLength length to be updated.

    @retval EFI_SUCCESS Command succeeded

**/
EFI_STATUS
EFIAPI
FwUpdLclFunc(
    IN  ME_FW_UPDATE_LOCAL_PROTOCOL *This,
    IN  UINT8                       *FileBuffer,
    IN  UINTN                       FileLength,
    IN  UINT8                       FirmwareType
)
{
    EFI_STATUS          Status;
    UINTN               ImageLength = 0;
    UINT8               *ImageBuffer;
    UPDATE_FLAGS_LIB    update_flags;
    CHAR8               Password[9];
    UINT32              FWUpdateStatus;
    UINT32              QueryStatus;
    UINT32              UpdateStatus = 0;
    UINT32              TotalStages = 0;
    UINT32              PercentWritten = 0;
    UINT32              LastStatus;
    UINT32              LastResetType;
    UINT16              Interfaces;
    UINT32              CheckPolicyStatus = 0;
    UINT32              Timer = 0;
    UINT32              PreviousPercent = 0;
    BOOLEAN             AllowSV = TRUE;
    UPDATE_TYPE         UpdType;
    VersionLib          Ver;
    VOID                *DisplayHandle;
    AMI_POST_MGR_KEY    OutKey;

    ImageBuffer = FileBuffer;
    ImageLength = FileLength;


    //
    // Zero out the update flag structure
    //
    ZeroMem( &update_flags, sizeof(UPDATE_FLAGS_LIB) );

    // PDT Data Update.
    if( FirmwareType == PDT_DATA_TYPE )
    {
        FWUpdateStatus = (UINT32)HeciPdt( ImageBuffer, (UINT32)ImageLength );
        if( This->AmiPostMgr != NULL )
        {
            EFI_EVENT Event;

            if( FWUpdateStatus == FWU_ERROR_SUCCESS )
            {
                This->AmiPostMgr->DisplayInfoBox(
                                    L"PDT Data update",
                                    L"Set ISH config succeeded.",
                                    1,
                                    &Event );
            }
            else
            {
                This->AmiPostMgr->DisplayInfoBox(
                                    L"PDT Data update",
                                    L"Set ISH config failed.",
                                    1,
                                    &Event );
            }
        }

        return EFI_SUCCESS;
    }

    //
    // Get the current status of the ME FWUpdate Client - verifies if the client is 
    // installed
    //

    Status = GetLastStatus( &LastStatus );
    if( EFI_ERROR(Status) )
    {
        return Status;
    }

    //
    // Is there a pending reset?
    //
    Status = GetLastUpdateResetType( &LastResetType );
    if( EFI_ERROR(Status) )
    {
        return Status;
    }

    if( LastStatus == STATUS_UPDATE_HOST_RESET_REQUIRED )
    {
        DEBUG((EFI_D_ERROR, "PLEASE REBOOT YOUR SYSTEM. "));
        DEBUG((EFI_D_ERROR, "Firmware update cannot be initiated without a reboot.\n"));
        return EFI_SUCCESS;
    }

    if( IsUpdateStatusPending( LastStatus ) )
    {
        DEBUG((EFI_D_ERROR, "Firmware Update operation not initiated "));
        DEBUG((EFI_D_ERROR, "because a firmware update is already in progress\n"));
        return EFI_SUCCESS;
    }

    switch( LastResetType )
    {
        case MFT_PART_INFO_EXT_UPDATE_ACTION_HOST_RESET:
        case MFT_PART_INFO_EXT_UPDATE_ACTION_GLOBAL_RESET:
            DEBUG((EFI_D_ERROR, "PLEASE REBOOT YOUR SYSTEM. "));
            DEBUG((EFI_D_ERROR, "Firmware update cannot be initiated without a reboot.\n"));
            return EFI_SUCCESS;
            break;
        default:
            break;
	}

    //
    // Is update supported? 
    //
    Status = GetInterfaces( &Interfaces );
    if( EFI_ERROR(Status) )
        return Status;

    switch( Interfaces )
    {
        case FW_UPDATE_DISABLED:
            DEBUG((EFI_D_ERROR, "Local FWUpdate is Disabled\n"));
            return EFI_SUCCESS;
        case FW_UPDATE_PASSWORD_PROTECTED:
            DEBUG((EFI_D_ERROR, "Local FWUpdate is Password Protected\n"));
            break;
        case FW_UPDATE_ENABLED:
            break;
        default:
            break;
    }

    DEBUG((EFI_D_ERROR, "Checking firmware parameters...\n"));

    CheckPolicyStatus = CheckPolicyBuffer(
                            (char*)ImageBuffer,
                            (INT32)ImageLength,
                            (INT32)AllowSV,
                            &UpdType,
                            &Ver );
    if( EFI_ERROR(CheckPolicyStatus) )
        return EFI_NOT_READY;

    switch( UpdType )
    {
        case DOWNGRADE_SUCCESS:
        case SAMEVERSION_SUCCESS:
        case UPGRADE_SUCCESS:
            break;

        case DOWNGRADE_FAILURE:
            DEBUG((EFI_D_ERROR, "FW Update downgrade not allowed\n"));
            return EFI_SUCCESS;
            break;

        case SAMEVERSION_FAILURE:
            DEBUG((EFI_D_ERROR, "FW Update same version not allowed, specify /s on command line\n"));
            return EFI_SUCCESS;

        default:
            break;
    }

    // Initial "gAmiPostMgr" for loading progress.
    if( This->AmiPostMgr != NULL )
        gAmiPostMgr = This->AmiPostMgr;

    ZeroMem( Password, sizeof (Password) );

    if( FirmwareType == ISH_FIRMWARE )
    {
        IPU_UPDATED_INFO                IpuUpdatedInfo;
        ZeroMem( (CHAR8*)&IpuUpdatedInfo, sizeof(IPU_UPDATED_INFO) );

        FWUpdateStatus = FwUpdatePartialBuffer(
                            (char*)ImageBuffer,
                            (UINT32)ImageLength,
                            FPT_PARTITION_NAME_ISHC,
                            0,
                            &IpuUpdatedInfo,
                            NULL,
                            FWU_ENV_MANUFACTURING,
                            gOemId,
                            update_flags,
                            &DisplayIshSendStatus );
        
        if( FWUpdateStatus != FWU_ERROR_SUCCESS )
        {
            DEBUG((EFI_D_ERROR, "FWUpdateStatus: %x\n", FWUpdateStatus));
            return EFI_SUCCESS;
        }
    }
    else
    {
        FWUpdateStatus = FwUpdateFullBuffer(
                            (char*)ImageBuffer,
                            (unsigned int)ImageLength,
                            Password,
                            0,
                            FWU_ENV_MANUFACTURING,
                            gOemId,
                            update_flags,
                            &DisplaySendStatus );
        if( FWUpdateStatus != FWU_ERROR_SUCCESS )
        {
            DEBUG((EFI_D_ERROR, "FWUpdateStatus: %x\n", FWUpdateStatus));
            return EFI_SUCCESS;
        }
    }
        if( This->AmiPostMgr != NULL )
        {
            if( FirmwareType == ISH_FIRMWARE )
            {
                This->AmiPostMgr->DisplayProgress(
                                    AMI_PROGRESS_BOX_INIT,
                                    L"ISH FW update", L"Flash New ISH Firmware",
                                    NULL,
                                    0,
                                    &DisplayHandle,
                                    &OutKey );
            }
            else
            {
                This->AmiPostMgr->DisplayProgress(
                                    AMI_PROGRESS_BOX_INIT,
                                    L"ME FW update", L"Flash New ME Firmware",
                                    NULL,
                                    0,
                                    &DisplayHandle,
                                    &OutKey );
            }
        }

        do
        {
            QueryStatus = FWUpdate_QueryStatus_Get_Response(
                            &UpdateStatus,
                            &TotalStages,
                            &PercentWritten,
                            &LastStatus,
                            &LastResetType );
			if( PercentWritten > 100 )
			{
				break;
			}
            if( QueryStatus == FWU_ERROR_SUCCESS )
            {
                DEBUG((EFI_D_ERROR, "FW Update:  [ %d%% (Stage: %d of %d)]\r", PercentWritten, UpdateStatus, TotalStages));
                if( This->AmiPostMgr != NULL )
                {
                    if( FirmwareType == ISH_FIRMWARE )
                    {
                        This->AmiPostMgr->DisplayProgress(
                                            AMI_PROGRESS_BOX_UPDATE,
                                            L"ISH FW update",
                                            L"Flash New ISH Firmware",
                                            NULL,
                                            PercentWritten,
                                            &DisplayHandle,
                                            &OutKey );
                    }
                    else
                    {
                        This->AmiPostMgr->DisplayProgress(
                                            AMI_PROGRESS_BOX_UPDATE,
                                            L"ME FW update",
                                            L"Flash New ME Firmware",
                                            NULL,
                                            PercentWritten,
                                            &DisplayHandle,
                                            &OutKey );
                    }
                }
            }
            else if( LastStatus != STATUS_UPDATE_NOT_READY )
            {
                DEBUG((EFI_D_ERROR, "\nLastStatus: %x\n", LastStatus));
                break;
            }

            gBS->Stall(250000); // wait 250 milliseconds before polling again
			if( Timer >= 30000 ) 
			{
                if (PercentWritten == PreviousPercent) // If percent didn't change in 30 seconds
                {
                    FWUpdateStatus = FWU_UPDATE_TIMEOUT;
                    break;
                }
                
                // Percent changed
                PreviousPercent = PercentWritten;
                Timer = 0;
			}
            else
			{
                Timer += 250;
			}
        }while( (PercentWritten != 100) && (QueryStatus == FWU_ERROR_SUCCESS) );

        if( This->AmiPostMgr != NULL )
        {
            if( FirmwareType == ISH_FIRMWARE )
            {
                This->AmiPostMgr->DisplayProgress(
                                    AMI_PROGRESS_BOX_CLOSE,
                                    L"ME FW update",
                                    L"Flash New ME Firmware",
                                    NULL,
                                    0,
                                    &DisplayHandle,
                                    &OutKey );
            }
            else
            {
                This->AmiPostMgr->DisplayProgress(
                                    AMI_PROGRESS_BOX_CLOSE,
                                    L"ME FW update",
                                    L"Flash New ME Firmware",
                                    NULL,
                                    0,
                                    &DisplayHandle,
                                    &OutKey );
            }
        }
    return EFI_SUCCESS;
}
