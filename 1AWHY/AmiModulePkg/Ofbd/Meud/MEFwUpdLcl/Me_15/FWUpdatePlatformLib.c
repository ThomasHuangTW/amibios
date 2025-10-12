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
#include "errorlist.h"

#if defined(MeEsrtUpdate_SUPPORT) && (MeEsrtUpdate_SUPPORT == 1)
#include <Library/AmiProgressReportLib.h>
#endif

//----------------------------------------------------------------------------
// Function Externs

//----------------------------------------------------------------------------
// Local prototypes
typedef struct _PCH_PLATFORM_POLICY  PRIVATE_PCH_PLATFORM_POLICY_PROTOCOL;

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
    UINTN               ImageLength = 0;
    UINT8               *ImageBuffer;
    UINT32              FwUpdateStatus = 0;
    UINT32              FwStatus;
    UINT16              EnabledState = FALSE;
    UINT32              CurrentPercent = 0;
    UINT32              NeededResetType = MFT_PART_INFO_EXT_UPDATE_ACTION_NONE;
    UINT32              Timer = 0;
    BOOLEAN             InProgress = FALSE;
    UINT32              PreviousPercent = 0;
    VOID                *DisplayHandle;
    AMI_POST_MGR_KEY    OutKey;

    ImageBuffer = FileBuffer;
    ImageLength = FileLength;

    // Set ISH config file (PDT Data).
    if( FirmwareType == PDT_DATA_TYPE )
    {
        FwStatus = FwuSetIshConfig( ImageBuffer, (UINT32)ImageLength );
        if( This->AmiPostMgr != NULL )
        {
            EFI_EVENT Event;

            if( FwStatus == FW_SUCCESS )
            {
                This->AmiPostMgr->DisplayInfoBox(
                                    L"ISH config update",
                                    L"Flash New ISH config Completed.",
                                    1,
                                    &Event );
            }
            else
            {
                This->AmiPostMgr->DisplayInfoBox(
                                    L"ISH config update",
                                    L"Flash New ISH config Failed.",
                                    1,
                                    &Event );
                
                DEBUG((EFI_D_ERROR, "ISH config Failed :%x\n", FwStatus));
            }
        }
        
        return EFI_SUCCESS;
    }

    //
    // Is update supported? 
    //
    FwStatus = FwuEnabledState(&EnabledState);
    if( FW_SUCCESS != FwStatus )
    {
        return EFI_UNSUPPORTED;
    }

    switch( EnabledState )
    {
        case FW_UPDATE_DISABLED:
            DEBUG((EFI_D_ERROR, "FW Update is disabled. MEBX has options to disable / enable FW Update.\n"));
            return EFI_UNSUPPORTED;
        case FW_UPDATE_ENABLED:
            break;
        default:
            break;
    }

    // Initial "gAmiPostMgr" for loading progress.
    if( This->AmiPostMgr != NULL )
        gAmiPostMgr = This->AmiPostMgr;


    if( FirmwareType == ISH_FIRMWARE )
    {

        DEBUG((EFI_D_ERROR, "Executing ISHC Partial FW Update.\n\n"));
        DEBUG((EFI_D_ERROR, "Warning: Do not exit the process or power off the machine before the firmware update process ends.\n"));
        
        FwStatus = FwuPartialUpdateFromBuffer(ImageBuffer, (UINT32)ImageLength, FPT_PARTITION_NAME_ISHC, &DisplayIshSendStatus);
        
        if( FwStatus != FW_SUCCESS )
        {
            DEBUG((EFI_D_ERROR, "FwStatus: %x\n", FwStatus));
            return EFI_SUCCESS;
        }
    }
    else
    {
        FwStatus = FwuFullUpdateFromBuffer(
                         ImageBuffer,
                         (UINT32)ImageLength,
                         &gOemId,                    //Please make sure it same with FwUpdateOemId in the FIT tool.
                         &DisplaySendStatus
                         );
                
        
        if( FwStatus != FW_SUCCESS )
        {
            DEBUG((EFI_D_ERROR, "FwStatus: %x\n", FwStatus));
            return EFI_SUCCESS;
        }
    }

        if( This->AmiPostMgr != NULL )
        {
            if( FirmwareType == ISH_FIRMWARE )
            {
                This->AmiPostMgr->DisplayProgress(
                                    AMI_PROGRESS_BOX_INIT,
                                    L"ISH FW update", 
                                    L"Flash New ISH Firmware",
                                    NULL,
                                    0,
                                    &DisplayHandle,
                                    &OutKey );
            }
            else
            {
                This->AmiPostMgr->DisplayProgress(
                                    AMI_PROGRESS_BOX_INIT,
                                    L"ME FW update", 
                                    L"Flash New ME Firmware",
                                    NULL,
                                    0,
                                    &DisplayHandle,
                                    &OutKey );
            }
        }

        do
        {
            FwStatus = FwuCheckUpdateProgress(&InProgress,
                                              &CurrentPercent,
                                              &FwUpdateStatus,
                                              &NeededResetType);
            
            if (FwStatus != FW_SUCCESS) // update failed
            {
                break;
            }
            
            DEBUG((EFI_D_ERROR, "FW Update:  %d\r" ,CurrentPercent));
            if( This->AmiPostMgr != NULL )
            {
                if( FirmwareType == ISH_FIRMWARE )
                {
                    This->AmiPostMgr->DisplayProgress(
                                        AMI_PROGRESS_BOX_UPDATE,
                                        L"ISH FW update",
                                        L"Flash New ISH Firmware",
                                        NULL,
                                        CurrentPercent,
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
                                        CurrentPercent,
                                        &DisplayHandle,
                                        &OutKey );
                }
            }
#if defined(MeEsrtUpdate_SUPPORT) && (MeEsrtUpdate_SUPPORT == 1)
            else
            {
                // InitProgressBar() is invoked from OsUpdateCapsuleWrap() based on Windows screen image
                // Skip 0% to avoid InitProgressBar() call from AmiShowProgress().
                if(CurrentPercent != 0) 
                {
                    AmiShowProgress (CurrentPercent);
                }
            }
#endif
            if( !InProgress ) // Update finished successfully
            {
                break;
            }

            gBS->Stall(250000); // Wait 250 milliseconds before polling again
			if( Timer >= 30000 ) 
			{
	            if (CurrentPercent == PreviousPercent) // If percent didn't change in 30 seconds
	            {
	                FwStatus = FWU_UPDATE_TIMEOUT;
	                break;
	            }
	            
	            // Percent changed
	            PreviousPercent = CurrentPercent;
	            Timer = 0;
			}
            else
			{
                Timer += 250;
			}
        }while(TRUE);

        if( This->AmiPostMgr != NULL )
        {
            if( FirmwareType == ISH_FIRMWARE )
            {
                This->AmiPostMgr->DisplayProgress(
                                    AMI_PROGRESS_BOX_CLOSE,
                                    L"ISH FW update",
                                    L"Flash New ISH Firmware",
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
