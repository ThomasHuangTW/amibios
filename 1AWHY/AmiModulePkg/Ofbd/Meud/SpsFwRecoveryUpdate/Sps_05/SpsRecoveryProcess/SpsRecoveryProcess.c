//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************
/** @file SpsRecoveryProcess.c
**/
//----------------------------------------------------------------------------
// Includes
// Statements that include other files
#include <SpsRecoveryProcess.h>

//----------------------------------------------------------------------------
// Function Externs
extern volatile UINT8   *gSpiBase;

//----------------------------------------------------------------------------
// Local prototypes

BOOLEAN
AmiFlashErase(
    IN  volatile UINT8  *BlockAddress,
    IN  UINT32          Length,
    BOOLEAN             AdressOffset
);

//----------------------------------------------------------------------------
// Local Variables
EFI_BOOT_SERVICES               *gBS;

UINT32                          gFlashDensity = 0;
UINT32                          gBiosLimit;
BOOLEAN                         gUpdateFtprToOpr = 0;
CHAR16                          gOutputMessages[100];
EFI_SMM_COMMUNICATE_HEADER      *gCommunicateHeader = NULL;
EFI_SMM_COMMUNICATION_PROTOCOL  *gSmmCommuncation;
AMI_SPS_COMMAND                 *gAmiSpsCommand;
SPS_SMM_HMRFPO_PROTOCOL         *gSpsSmmHmrfpo = NULL;
AMI_POST_MANAGER_PROTOCOL       *gAmiPostMgr = NULL;

#define SPS_UPDATE_CAPTION      L"SPS update"
#define FLASH_BASE_ADDRESS(a)   (UINTN)(0xFFFFFFFF - gBiosLimit + 1 + (UINTN)a)

//Flash Regions for the Afu
FLASH_REGIONS_DESCRIPTOR
FlashRegionsDescriptor[] =
{
    { FDT_BLK, L"FDR" },
    { BIOS_BLK, L"BIOS" },
    { GBE_BLK, L"GBER" },
    { PDR_BLK, L"PDR" },
    { DER_BLK, L"DER" },
    { BIOS_2ND_BLK, L"BIOS" },
    { REG7_BLK, L"REG7" },
    { REG8_BLK, L"BMC" },
    { REG9_BLK, L"DER2" },
    { REGA_BLK, L"IE" },
    { REGB_BLK, L"GBEA" },
    { REGC_BLK, L"REGC" },
    { REGD_BLK, L"REGD" },
    { PFR_BLK, L"PFR" },
    { REGF_BLK, L"PTT" },
    { ME_BLK, L"MER" },
    { MAX_BLK, L"" }
};

//----------------------------------------------------------------------------
// Function Definitions

/**
    Triggers SMM Communication event to execute HmrfpoProtocol

    @param UINT8 Command Command of Hmrfpo

    @retval EFI_STATUS
**/
EFI_STATUS
SendHmrfpoSmi(
    IN  UINT8 Command
)
{
    
    EFI_STATUS  Status;
    UINTN       SmmCommunicateSize;

    if( (gSmmCommuncation == NULL) || (gCommunicateHeader == NULL) )
        return EFI_UNSUPPORTED;

    SetMem( gAmiSpsCommand, sizeof(AMI_SPS_COMMAND), 0 );

    SmmCommunicateSize = AMI_SPS_COMMAND_SIZE;
    gAmiSpsCommand->Command = Command;
    gAmiSpsCommand->Status  = EFI_NOT_FOUND;

    Status = gSmmCommuncation->Communicate(
                                gSmmCommuncation,
                                (VOID*)gCommunicateHeader,
                                &SmmCommunicateSize );
    if( EFI_ERROR(Status) )
        return Status;

    return gAmiSpsCommand->Status;
}

/**
  Draw message box during flash on screen

  @param Caption    Pointer to AMI_POST_MANAGER_PROTOCOL
  @param Caption    Pointer to a Message Box caption string 
  @param Message    Pointer to a Message Box message string 

**/
VOID UpdateMessageBox(
    IN AMI_POST_MANAGER_PROTOCOL   *AmiPostMgr,
    IN CHAR16                      *Caption,
    IN CHAR16                      *Message
)
{
    EFI_EVENT ev = NULL;

    if(AmiPostMgr != NULL) {
        AmiPostMgr->DisplayInfoBox(Caption, Message, 10, &ev);
    }
}

/**
  Draws progress bar during flash on screen.
  
  @param AMI_POST_MANAGER_PROTOCOL   Pointer to AMI_POST_MANAGER_PROTOCOL
  @param ProgressBoxState            State of progress bar 
  @param Caption                     Pointer to a Message Box caption string 
  @param Message                     Pointer to a Message Box message string
  @param Percent                     Percent of update progress 

**/
VOID UpdateProgressBar(
    IN AMI_POST_MANAGER_PROTOCOL   *AmiPostMgr,
    IN UINT8                       ProgressBoxState,
    IN CHAR16                      *Caption,
    IN CHAR16                      *Message,
    IN UINTN                       Percent,
    IN OUT VOID                    **DisplayHandle,
    IN OUT AMI_POST_MGR_KEY        *OutKey
)
{
    if(AmiPostMgr != NULL) {
        AmiPostMgr->DisplayProgress(
                            ProgressBoxState,
                            Caption, 
                            Message,
                            NULL,
                            Percent,
                            DisplayHandle,
                            OutKey );
    }
}

/**
    Check Heci PCI device

    @param VOID

    @retval BOOLEAN
**/
BOOLEAN
IsHeciHidden(
    IN  VOID
)
{
    UINT32  D22F0FunctionDisable;

    D22F0FunctionDisable = PchPcrRead32(
                            PID_PSF1,
                            CSP_MEUD_PSF1_PCR_T0_SHDW_HECI1_REG_BASE + R_PCH_PSFX_PCR_T0_SHDW_PCIEN );

    return ((D22F0FunctionDisable & B_PCH_PSFX_PCR_T0_SHDW_PCIEN_FUNDIS) == B_PCH_PSFX_PCR_T0_SHDW_PCIEN_FUNDIS);
}

/**
    UnHide Heci PCI device

    @param VOID

    @retval BOOLEAN
**/
BOOLEAN
UnHideHeci(
    IN  VOID 
)
{
    if( IsHeciHidden() )
    {
        PchPcrAndThenOr32(
            PID_PSF1,
            CSP_MEUD_PSF1_PCR_T0_SHDW_HECI1_REG_BASE + R_PCH_PSFX_PCR_T0_SHDW_PCIEN,
            (UINT32)~B_PCH_PSFX_PCR_T0_SHDW_PCIEN_FUNDIS,
            0 );
        return TRUE;
    }
    else
        return FALSE;
}
/**
    Hide Heci PCI device

    @param HeciHide

    @retval VOID
**/
VOID
HideHeci(
    IN  BOOLEAN HeciHide
)
{
    if( HeciHide )
    {
        PchPcrAndThenOr32(
            PID_PSF1,
            CSP_MEUD_PSF1_PCR_T0_SHDW_HECI1_REG_BASE + R_PCH_PSFX_PCR_T0_SHDW_PCIEN,
            (UINT32)~0,
            B_PCH_PSFX_PCR_T0_SHDW_PCIEN_FUNDIS );
    }
}

/**
    Get Host Firmware Status pass to MEUD

    @param VOID

    @retval UINT32
**/
UINT32
GetHfs(
    IN  VOID
)
{
    UINT32  Hfs = 0;
    BOOLEAN HeciIsHide;

    HeciIsHide = UnHideHeci();

    Hfs = MeHeci1PciRead32( HECI_R_HFS );
    if( Hfs == 0xFFFFFFFF )
        Hfs = 0;

    HideHeci( HeciIsHide );

    return Hfs;
}

/**
    Send Hmrfpo command by SpsSmmHmrfpoProtocol

    @param UINT8 Command Command of Hmrfpo

    @retval EFI_STATUS
**/
EFI_STATUS
SendHmrfpoMsg(
    IN  UINT8 Command
)
{
    EFI_STATUS  Status;
    BOOLEAN     HeciIsHide;
    UINT8       Counter;

    DEBUG((EFI_D_ERROR, "SendHmrfpoMsg: %x\n", SendHmrfpoMsg));
    if(Command == 1)
    {
        //If FDOPSS bit in SPI address is not set, the access is accepted
        if( ((*(UINT32*)(gSpiBase + 0x04)) & BIT13) == 0 )
            return EFI_SUCCESS;
    }
    
    HeciIsHide = UnHideHeci();
    if(Command == 2)
    {
        Status = SendHmrfpoSmi(Command); 
    }
    else
    {
        Counter = 0;
        do
        {
            Status = SendHmrfpoSmi(Command);
            if( !EFI_ERROR(Status) )
                break;
            Counter++;
        }while( Counter < 5 );
    }
    HideHeci( HeciIsHide );

    return Status;
}

/**
    Find index of FlashRegionsDescriptor

    @param AmiRegDef AMI defined region type

    @retval UINT8 Return MAX_BLK if not found match index
**/
UINT8
FindDescriptorIndex(
    IN  UINT8   AmiRegDef
)
{
    UINT8   Index;
    UINT8   Regions;

    Regions = sizeof(FlashRegionsDescriptor) / sizeof(FLASH_REGIONS_DESCRIPTOR);
    for( Index = 0; Index < Regions; Index++ )
    {
        if( FlashRegionsDescriptor[Index].FlashRegion == AmiRegDef )
            return Index;
    }

    return MAX_BLK;
}

/**
    Verifies if the device has been erased properly or if the current
    byte is the same as the byte to be written at this location

    @param Destination Starting address of where the data will be written
    @param Source Starting address of the data that is supposed to be written 
                    or "NULL" for checking erase completed
    @param Length Length of the data set to check

    @retval BOOLEAN
**/
static
BOOLEAN
IsEqualOrClean(
    IN  UINT8   *Destination,
    IN  UINT8   *Source,
    IN  UINT32  Length
)
{
    UINT8   Buffer[256];
    UINT8   Data;
    UINT32  TempLength = Length;
    UINT32  RemainBytes = Length;
    UINT32  i, j;

    for( i = 0; i < Length; TempLength = RemainBytes, i = (Length - RemainBytes) )
    {
        // Initial local read buffer.
        MemSet( Buffer, 256, 0 );
        // Read flash through SPI Cycle if SpiCycle is requested.
        AmiFlashReadEx( Destination + i, Buffer, 256, TRUE );
        RemainBytes -= 256;
        // Verify whether flash contents is the same as written Data or is clean.
        for( j = 0; j < (TempLength - RemainBytes); j++ )
        {
            Data = (Source != NULL) ? *(Source + i + j) : 0xFF;
            if( Buffer[j] != Data )
                return FALSE;    
        }
    }

    return TRUE;
}

/**
    Compare the FLREG register from SPI base and in update image 
    to determine whether region is changed.
    If this function checks descriptor region, it will check all
    FREG and FLREG registers in order to avoiding region layout
    change.

    @param  Region Region Index
    @param  ImageBuffer   Input Image buffer

    @retval BOOLEAN TRUE region range is different, FALSE region range is same
**/
BOOLEAN
RegionRangeChanged(
    IN  UINT8   Region,
    IN  UINT8   *ImageBuffer
)
{
    UINT8   Limit;
    UINT8   EdsRegion;
    
    EdsRegion = RegionMapping( Region );

    //Undefined region or OPR just assume not changed
    if( (EdsRegion == 0xFF) || (EdsRegion == MAX_BLK) )
        return FALSE;

    if( Region == FDT_BLK )
        Limit = 0x10;  //Check all registers if it's descriptor
    else
        Limit = Region + 0x01;  //Only check single region register

    for( ; EdsRegion < Limit; EdsRegion++ )
    {
        UINT32  OnboardFlreg;
        UINT32  ImageFlreg;
        volatile UINT32 *Fdoc;
        volatile UINT32 *Fdod;

        //Get on-board FLREG from FDOC and FDOD
        Fdoc = (UINT32*)(gSpiBase + R_SPI_MEM_FDOC); 
        Fdod = (UINT32*)(gSpiBase + R_SPI_MEM_FDOD);
        
        *Fdoc = (V_SPI_MEM_FDOC_FDSS_REGN + (EdsRegion * S_SPI_MEM_FREGX));
        OnboardFlreg = *Fdod;

        //Get FLREG from image's descriptor region
        ImageFlreg = *(UINT32*)(ImageBuffer + 0x40 + (EdsRegion * S_SPI_MEM_FREGX));

        if( OnboardFlreg != ImageFlreg )
            return TRUE;
    }

    return FALSE;
}

/**
    Read the FLMSTR1 (Flash Master 1) in descriptor for checking write access

    @param Region type

    @retval BOOLEAN TRUE region can be written, FALSE region can't be written

**/
BOOLEAN
CheckRegionWriteAccess(
    IN  UINT8   Region
)
{
    static UINT32   Flmstr1 = 0;
    UINT32          Value32;
    UINT8           Shift;
    UINT8           EdsRegion;

    //If FDOPSS bit in SPI address is not set, the access is accepted
    if( ((*(UINT32*)(gSpiBase + R_SPI_MEM_HSFSC)) & B_SPI_MEM_HSFSC_FDOPSS) == 0 )
        return TRUE;
    
    if( Flmstr1 == 0 )
    {
        UINT8   *Address;
        
        //Read FLMAP1 Address(Flash Map 1 register)
        Address = (UINT8*)FLASH_BASE_ADDRESS(0x18);
        AmiFlashReadEx( Address, (UINT8*)&Value32, sizeof(UINT32), TRUE );
                
        //Get FMBA (Flash Master Base Address)
        Address = (UINT8*)FLASH_BASE_ADDRESS(((Value32 & (B_SPI_FLASH_FDBAR_FMBA)) << 0x04));
        
        //Read FLMSTR1 for write access
        AmiFlashReadEx( Address, (UINT8*)&Value32, sizeof(UINT32), TRUE );

        Flmstr1 = Value32;
    }
    else
    {
        //Since the descriptor region may be changed in the update process,
        //it should read onboard FLMSTR1 only once.
        Value32 = Flmstr1;
    }

    //ME region register should be locked, but we will call HMRFPO to unlock
    //just return true here.
    if( Region == ME_BLK )
        return TRUE;
    
    EdsRegion = RegionMapping( Region );
    if( (EdsRegion == 0xFF) || (EdsRegion == MAX_BLK) )
        return TRUE;
    
    //Each bit [31:20] corresponds to regions [11:0] and Each bit [7:4] corresponds to regions [15:12]
    if( EdsRegion >= 0x0C )
        Shift = EdsRegion - 0x08; //Region 12 to 15 is bit[4:7]
    else
        Shift = EdsRegion + 0x14; //Region 0 to 11 is bit[20:31]

    return (((Value32 >> Shift) & 0x01) == 0x01) ? TRUE : FALSE;
}

/**
    Compare the FPT partition between on-board and image.

    @param MeRegion ME region in memory buffer
    @param IsIdentical Return true if content is identical

    @retval EFI_STATUS
**/
EFI_STATUS
CheckFptPartition(
    IN  UINT8    *MeRegion,
    OUT BOOLEAN  *IsIdentical
)
{
    EFI_STATUS  Status;
    UINTN       BufferSize;
    UINT8       *Buffer;
    UINT8       *Address;
    UINT8       *ImageFpt;
    UINT8       *RomFpt;

    BufferSize = FPT_LENGTH;
    Status = gBS->AllocatePool(
                    EfiRuntimeServicesData,
                    BufferSize,
                    &Buffer );
    if( EFI_ERROR(Status) )
    {
        SendHmrfpoMsg(MeLock);
        return Status;
    }

    //Read on-board FPT partition
    Address = (UINT8*)FLASH_BASE_ADDRESS(FPT_START);
    AmiFlashReadEx( Address, Buffer, (UINT32)BufferSize, TRUE );

    //First 48 bytes seems version, skip compare it
    ImageFpt = (MeRegion + FPT_OFFSET + 0x30);
    RomFpt = (Buffer + 0x30);

    if((UINT32)MemCmp( ImageFpt, RomFpt, (BufferSize - 0x30)))
        *IsIdentical = FALSE;
    else
        *IsIdentical = TRUE;

    gBS->FreePool( Buffer );

    return EFI_SUCCESS;
}

/**
    Update the buffer to the address.

    @param ProgramBuffer Data buffer which want to update
    @param RegionAddress Memory address which will be updated
    @param RegionLength Length of data buffer

    @retval EFI_STATUS
**/
EFI_STATUS
UpdateRegions(
    IN  UINT8    *ProgramBuffer,
    IN  UINT8    *RegionAddress,
    IN  UINT32   RegionLength
)
{
    EFI_STATUS      Status;
    AmiFlashDeviceWriteEnable();
    if( IsEqualOrClean( RegionAddress, NULL, RegionLength ) )
    {
        //The flash content is clean
        AmiFlashProgramEx( RegionAddress, ProgramBuffer, RegionLength, TRUE );
        if( IsEqualOrClean( RegionAddress, ProgramBuffer, RegionLength ) )
            Status = EFI_SUCCESS;
        else
            Status = EFI_DEVICE_ERROR;
    }
    else
    {
        //The flash content is not clean
        if( IsEqualOrClean( RegionAddress, ProgramBuffer, RegionLength ) )
        {
            //The flash content is same
            Status = EFI_SUCCESS;
        }
        else
        {
            //The flash content is different;
            AmiFlashErase( RegionAddress, RegionLength, TRUE);
            AmiFlashProgramEx( RegionAddress, ProgramBuffer, RegionLength, TRUE );
            if( IsEqualOrClean( RegionAddress, ProgramBuffer, RegionLength ) )
                Status = EFI_SUCCESS;
            else
                Status = EFI_DEVICE_ERROR;
        }
    }
    AmiFlashDeviceWriteDisable();
    
    return Status;
}

/**
    Process Safe update.

    @param SpsRegionBuffer Data buffer which want to update
    @param SpsRegionAddress Memory address which will be updated

    @retval EFI_STATUS
**/
EFI_STATUS
SpsSafeUpdate(
    IN  UINT8  *SpsRegionBuffer,
    IN  UINT8  *SpsRegionAddress
)
{
    EFI_STATUS         Status;
    UINT8              *Source;
    UINT8              *Destination;
    UINT32             Length;
    VOID               *DisplayHandle;
    AMI_POST_MGR_KEY   OutKey;

    //Initial update progress bar
    UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_INIT, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
    
    //Program FTPR to OPR1 and OPR2, if gUpdateFtprToOpr is 0, skip it.
    if(gUpdateFtprToOpr)
    {
        UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_UPDATE, SPS_UPDATE_CAPTION, L"Program FTPR to OPR", 0, &DisplayHandle, &OutKey);
        Status = SendHmrfpoMsg(MeEnable);
        DEBUG((EFI_D_INFO, "SendEnableMessage before erase OPR: %r.\n", Status));
        if( EFI_ERROR(Status) )
        {
            UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
            UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when sending enable Message to ME.");
            return Status;
        }

        //Erase OPR1 and write OPR1.
        Destination = SpsRegionAddress + OPR1_OFFSET;
        Length = OPR1_LENGTH;
        AmiFlashErase( Destination, Length, TRUE);
        
        Source = SpsRegionBuffer + FTPR_OFFSET;
        AmiFlashProgramEx( Destination, Source, Length, TRUE );
        if( !IsEqualOrClean( Destination, Source, Length ) )
        {
            UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
            UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when update FTPR to OPR1.");
            return EFI_DEVICE_ERROR;
        }
        DEBUG((EFI_D_INFO, "FTPR is written to OPR1: %x (%x)\n", Destination, Length));
        
        //Erase OPR2 and write OPR2 if exist.
        if( OPR2_LENGTH )
        {
            Destination = SpsRegionAddress + OPR2_OFFSET;
            Length = OPR2_LENGTH;
            AmiFlashErase( Destination, Length, TRUE);
            
            Source = SpsRegionBuffer + FTPR_OFFSET;
            AmiFlashProgramEx( Destination, Source, Length, TRUE );
            if( !IsEqualOrClean( Destination, Source, Length ) )
            {
                UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
                UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when updating FPTR to OPR2.");
                return EFI_DEVICE_ERROR;
            }
            
            DEBUG((EFI_D_INFO, "FTPR is written to OPR2: %x.\n", Destination));
        }
        
        //Verify with HmrfpoLock
        Status = SendHmrfpoMsg(MeLock);
        DEBUG((EFI_D_INFO, "Send HmrfpoLockMsg after FTPR to OPR: %r\n", Status));
        if( EFI_ERROR(Status) )
        {
            UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
            UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"HMRFPO_LOCK message fails, abort update procedure, please update again.");
            return Status;
        }        
    }
    
    //Send HmrfpoEnable again to update MFSB.
    UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_UPDATE, SPS_UPDATE_CAPTION, L"Update MFSB", 25, &DisplayHandle, &OutKey);
    Status = SendHmrfpoMsg(MeEnable);
    DEBUG((EFI_D_INFO, "SendEnableMessage before erase MFSB: %r\n", Status));
    if( EFI_ERROR(Status) )
    {
        UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
        UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when sending enable Message to ME.");
        return Status;
    }

    //Erase and write MFSB.
    Destination = SpsRegionAddress + MFSB_OFFSET;
    Length = MFSB_LENGTH;
    AmiFlashErase( Destination, Length, TRUE);

    Source = SpsRegionBuffer + MFSB_OFFSET;
    AmiFlashProgramEx( Destination, Source, Length, TRUE );
    if( !IsEqualOrClean( Destination, Source, Length ) )
    {
        UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
        UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when updating MFSB.");
        return EFI_DEVICE_ERROR;
    }
    
    DEBUG((EFI_D_INFO, "MFSB update to: %x (%x)\n", Destination, Length));

    //Erase and write factory data partitions and FTPR.
    UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_UPDATE, SPS_UPDATE_CAPTION, L"Update FTPR and factory data", 50, &DisplayHandle, &OutKey);
    Destination = SpsRegionAddress + MFS_OFFSET;
    Length = (MFS_LENGTH + IVB1_LENGTH + IVB2_LENGTH + BIS_LENGTH + FLOG_LENGTH + UTOK_LENGTH + UEP_LENGTH + FTPR_LENGTH);
    AmiFlashErase( Destination, Length, TRUE);

    Source = SpsRegionBuffer + MFS_OFFSET;
    AmiFlashProgramEx( Destination, Source, Length, TRUE );
    if( !IsEqualOrClean( Destination, Source, Length ) )
    {
        UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
        UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when updating FTPR and factory data.");
        return EFI_DEVICE_ERROR;
    }

    DEBUG((EFI_D_INFO, "Factory data update to: %x (%x)\n", Destination, Length));

    //Erase OPR and write OPR.
    UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_UPDATE, SPS_UPDATE_CAPTION, L"Update OPR", 75, &DisplayHandle, &OutKey);
    Destination = (UINT8*)(SpsRegionAddress + OPR1_OFFSET);
    Length = OPR1_LENGTH + OPR2_LENGTH;
    AmiFlashErase( Destination, Length, TRUE);

    Source = SpsRegionBuffer + OPR1_OFFSET;
    AmiFlashProgramEx( Destination, Source, Length, TRUE );
    if( !IsEqualOrClean( Destination, Source, Length ) )
    {
        UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
        UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when updating OPR.");
        return EFI_DEVICE_ERROR;
    }

    DEBUG((EFI_D_INFO, "OPR data update to: %x (%x)\n", Destination, Length));

    UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_UPDATE, SPS_UPDATE_CAPTION, L"Update OPR", 100, &DisplayHandle, &OutKey);
    UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);

    return EFI_SUCCESS;
}

/**
  Event to get smm communication protocol.
  
  @param[in] Event         - Event based on gEfiSmmCommunicationProtocolGuid.
  @param[in] Context       - Pointer to the notification function's context.

  @return Void

**/
VOID
EFIAPI
SmmCommunicationReady(
    IN  EFI_EVENT   Event, 
    IN  VOID        *Context
)
{
    gBS->CloseEvent( Event );

    gBS->LocateProtocol(
            &gEfiSmmCommunicationProtocolGuid,
            NULL,
            (VOID **)&gSmmCommuncation );
}

/**
    Entry function of SPS recovery update

    @param This Pointer to SPS_FW_RECOVERY_UPDATE_PROTOCOL
    @param *ImageBuffer Recovery image buffer
    @param RegionMap    Indicate which region should be updated

    @retval EFI_STATUS
**/
EFI_STATUS
EFIAPI
SpsRecoveryUpdate(
    IN  SPS_FW_RECOVERY_UPDATE_PROTOCOL *This,        
    IN  UINT8    *ImageBuffer,
    IN  UINT32   RegionMap
)
{
    EFI_STATUS         Status;
    UINT8              Index = 0;
    UINT8              DescriptorIndex;
    UINT32             RegionOffset;
    UINT8              *RegionAddress;
    UINT32             RegionLength;
    static BOOLEAN     WriteAccess = FALSE;
    static BOOLEAN     RegionChanged = FALSE;
    UINT8              *ProgramBuffer;
    UINT64             Nonce = 0;
    UINT32             Hfs = GetHfs();
    UINT8              MacAddr[6];
    UINT8              SsidAddr[6];
    UINT8              SvidAddr[6];
    BOOLEAN            FptIsIdentical;
    UINT8              *SpsRegionBuffer;
    UINT8              *SpsRegionAddress;
    UINTN              Counter = 0;
    VOID               *DisplayHandle;
    AMI_POST_MGR_KEY   OutKey;
    VOID               *RegSmmCommunicationReady;
    UINTN              BufferSize;
    VOID               *Buffer;
    CHAR16             ResultString[300] = L"Update Result\n";
    CHAR16             StringBuffer[100];
    UINT8              TotalRegion = 0;
    UINT8              RegionCounter = 0;

    //If RegionMap is 0, Afu command may lost, stop update
    if(RegionMap == 0)
    {
        UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"AFU Command lost, stop process");
        return EFI_UNSUPPORTED;
    }

    //Initialize flash library
    AmiFlashInit( 0x00 );

    if( This->AmiPostMgr != NULL )
        gAmiPostMgr = This->AmiPostMgr;

    if( *(UINT32*)(ImageBuffer + 0x10) != 0x0FF0A55A )
    {
        DEBUG((EFI_D_INFO, "Input image is not FIT image\n"));
        UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Input image is not correct.");
        return EFI_UNSUPPORTED;
    }

    //Locate Smm communicate
    Status = gBS->LocateProtocol(
                    &gEfiSmmCommunicationProtocolGuid,
                    NULL,
                    (VOID **)&gSmmCommuncation );
    if( EFI_ERROR(Status) )
    {
        RegSmmCommunicationReady = NULL;
        Status = EfiNamedEventListen(
                    &gEfiSmmCommunicationProtocolGuid,
                    TPL_CALLBACK,
                    SmmCommunicationReady,
                    NULL,
                    RegSmmCommunicationReady );
        if( EFI_ERROR(Status) )
            return EFI_UNSUPPORTED;
    }

    //Allocate buffer for communicate prorocol
    BufferSize = AMI_SPS_COMMAND_SIZE;
    Buffer = NULL;
    Status = gBS->AllocatePool(
                    EfiReservedMemoryType,
                    BufferSize,
                    &Buffer );
    if( EFI_ERROR(Status) )
        return EFI_SUCCESS;

    //Prepare Smm communicate header
    SetMem( Buffer, BufferSize, 0 );
    gCommunicateHeader = (EFI_SMM_COMMUNICATE_HEADER*)Buffer;
    CopyMem( &gCommunicateHeader->HeaderGuid, &gSpsSmmHmrfpoProtocolGuid, sizeof(EFI_GUID) );
    gCommunicateHeader->MessageLength = sizeof(AMI_SPS_COMMAND);

    gAmiSpsCommand = (AMI_SPS_COMMAND*)gCommunicateHeader->Data;

    //Calculate BIOS limit 
    Status = GetRegionOffset( BIOS_BLK, &RegionOffset, &RegionLength );
    if( !EFI_ERROR(Status) )
        gBiosLimit = RegionOffset + RegionLength;
    else
        gBiosLimit = GetFlashCapacity();
    
    //Get the total regions counter except ME region and BIOS region
    for( Index = 0; Index < MAX_BLK; Index++ )
    {
        if(Index == BIOS_BLK)
           continue;

        //Update ME region after other regions has been updated.
        if(Index == ME_BLK || Index == ME_OPR_BLK)
           continue;
        
        if((RegionMap & (1 << Index)))
            TotalRegion++;
    }

    //Update Regions except ME region and BIOS region
    UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_INIT, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
    for( Index = 0; Index < MAX_BLK; Index++ )
    {
        if(Index == BIOS_BLK)
           continue;

        //Update ME region after other regions has been updated.
        if(Index == ME_BLK || Index == ME_OPR_BLK)
           continue;

        if(!(RegionMap & (1 << Index)))
            continue;

        Status = GetRegionOffset( Index, &RegionOffset, &RegionLength );
        DEBUG((EFI_D_INFO, "GetRegionOffset Status: %r(Index:%x), RegionOffset: %x, RegionLength: %x\n", Status, Index, RegionOffset, RegionLength));
        if( !EFI_ERROR(Status) )
        {
            RegionCounter++;
            ProgramBuffer = (UINT8*)(ImageBuffer + RegionOffset);

            if(Index == GBE_BLK && RegionLength)
            {
                UINT8   *GbeAddress = (UINT8*)FLASH_BASE_ADDRESS(RegionOffset);
                UINT8   SharedInitControlOffset = 0x27;  //Shared Init Control Word (Word 0x13)
                UINT8   SsidOffset = 0x16;               //Subsystem ID (Word 0x0B)
                UINT8   SvidOffset = 0x18;               //Subsystem Vendor ID (Word 0x0C)
                UINT8   SharedInitHigh;
                UINT16  *GbePtr;
                UINT16  CheckSum16;
                UINT32  i;

                //Save Ssid and Svid
                AmiFlashReadEx( (GbeAddress + SsidOffset), SsidAddr, 0x02, TRUE );                
                AmiFlashReadEx( (GbeAddress + SvidOffset), SvidAddr, 0x02, TRUE );

                // Save Mac address
                AmiFlashReadEx( (GbeAddress + SharedInitControlOffset), &SharedInitHigh, 1, TRUE );

                //Bit 15:14, if the valid field doesn't equal 10b the NVM data is not valid
                if( (SharedInitHigh & 0xC0) != 0x80 )
                {
                    //Other MAC will be in next 0x1000 
                    GbeAddress = (UINT8*)FLASH_BASE_ADDRESS(RegionOffset +0x1000);
                }

                AmiFlashReadEx( GbeAddress, MacAddr, 0x06, TRUE );

                // Set MAC address to buffer
                MemCpy( ImageBuffer + RegionOffset, MacAddr, 0x06 );
                // Set SSID and SVID address to buffer
                MemCpy( (ImageBuffer + RegionOffset + SsidOffset), SsidAddr, 0x02 );
                MemCpy( (ImageBuffer + RegionOffset + SvidOffset), SvidAddr, 0x02 );

                //Calculate the checksum
                GbePtr = (UINT16*)(ImageBuffer + RegionOffset);
                CheckSum16 = 0;
                // GBE checksum is from word offset 0x00 to 0x3F
                for( i = 0; i < 0x3F; i++ )
                    CheckSum16 += GbePtr[i];
                // Checksum should be 0xBABA, also include itself.
                CheckSum16 = 0xBABA - CheckSum16;
                // Checksum word is at offset 0x3F;
                MemCpy( &GbePtr[0x3F], &CheckSum16, sizeof(UINT16) );
            }

            // MAC information of two Ports is available in GBEA and two ports in GBEB.
            if(((Index == REGB_BLK)) && RegionLength)
            {
                UINT8   *Gbe10Address = (UINT8*)FLASH_BASE_ADDRESS(RegionOffset);
                UINT8   *Gbe10Buffer;

                //Process10GbeMac is a sample code for Intel Ethernet Connection X722.
                //Please following the 10GBE spec and porting these functions if needed.

                //Save Mac address
                Process10GbeMac(Gbe10Address, Save10GbeMac);

                //Restore Mac Address
                Gbe10Buffer = ImageBuffer + RegionOffset;
                Process10GbeMac(Gbe10Buffer, Restore10GbeMac);
            }

            //Get Region address and write access
            RegionAddress = (UINT8*)FLASH_BASE_ADDRESS(RegionOffset);
            WriteAccess = CheckRegionWriteAccess(Index);
            RegionChanged = RegionRangeChanged(Index, ImageBuffer);
            DEBUG((EFI_D_INFO, "WriteAccess: %x, RegionChanged: %x, Index:%x\n", WriteAccess, RegionChanged, Index));

            if(WriteAccess == TRUE)
            {
                //Initial Output string.
                DescriptorIndex = FindDescriptorIndex( Index );
                UnicodeSPrint(
                        gOutputMessages,
                        sizeof(gOutputMessages),
                        L"Updating %s.",
                        FlashRegionsDescriptor[DescriptorIndex].Command );

                UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_UPDATE, SPS_UPDATE_CAPTION, gOutputMessages, ((RegionCounter - 1)* 100) / TotalRegion, &DisplayHandle, &OutKey);
                Status = UpdateRegions(ProgramBuffer, RegionAddress, RegionLength);
                DEBUG((EFI_D_INFO, "UpdateRegions Status: %r, Region Index:%x\n", Status, Index));
               
               //If update failed, return and stop updating.
               if(EFI_ERROR(Status))
               {
                   UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);

                   UnicodeSPrint(
                       gOutputMessages,
                       sizeof(gOutputMessages),
                       L"Error when updating %s.",
                       FlashRegionsDescriptor[DescriptorIndex].Command );
                   UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, gOutputMessages);

                   return Status;
               }

               UnicodeSPrint(
                   StringBuffer,
                   sizeof(StringBuffer),
                   L"Update success for %s\n",
                   FlashRegionsDescriptor[DescriptorIndex].Command );
               StrCatS(ResultString, sizeof(ResultString), StringBuffer);
            }
            //Region is lock
            else
            {
                //The region range changed, there should be layout changed.
                //Force to stop whole update process.
                DescriptorIndex = FindDescriptorIndex( Index );
                if( RegionChanged == TRUE )
                {
                    UnicodeSPrint(
                        StringBuffer,
                        sizeof(StringBuffer),
                        L"%s is locked and layout changed, block updating. Or trying assert HDA_SDO pin.\n",
                        FlashRegionsDescriptor[DescriptorIndex].Command );
                    UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, StringBuffer);

                    return EFI_UNSUPPORTED;
                }
                else
                {
                    UnicodeSPrint(
                        StringBuffer,
                        sizeof(StringBuffer),
                        L"%s is locked, trying assert HDA_SDO pin.\n",
                        FlashRegionsDescriptor[DescriptorIndex].Command );
                    StrCatS(ResultString, sizeof(ResultString), StringBuffer);
                }
            }
        }
    }
    
    //Close progress bar before update ME region.
    UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_UPDATE, SPS_UPDATE_CAPTION, gOutputMessages, 100, &DisplayHandle, &OutKey);
    UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);

    //Check ME bit
    if((RegionMap & (1 << ME_BLK)))
    {
        //Start to update ME region

        //If FPT or Factory Presets Bad (bit 5) or Recovery BUP Loader Fault (bit 10), 
        //skip to write a new recovery (FTPR) image to OPR1 partition.
        if((Hfs & BIT05) || (Hfs & BIT10))
           gUpdateFtprToOpr = 0;
        else
           gUpdateFtprToOpr = 1;

        //Send Hmrfpo enable to get read access to ME region
        Status = SendHmrfpoMsg(MeEnable);
        if( EFI_ERROR(Status) )
        {
            DEBUG((EFI_D_ERROR, "HmrfpoEnableMsg: %r\n", Status));
            UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when sending HmrfpoEnable message.");
            return Status;
        }

        Status = GetRegionOffset( ME_BLK, &RegionOffset, &RegionLength );
        if(EFI_ERROR(Status))
        {
            UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Can't find ME region.");
            SendHmrfpoMsg(MeLock);
            return EFI_DEVICE_ERROR;
        }

        SpsRegionBuffer = ImageBuffer + RegionOffset;
        SpsRegionAddress = (UINT8*)FLASH_BASE_ADDRESS(RegionOffset);    
        Status = CheckFptPartition( SpsRegionBuffer, &FptIsIdentical );
        if( EFI_ERROR(Status) )
            return Status;
    
        DEBUG((EFI_D_INFO, "FptIsIdentical: %x\n", FptIsIdentical));

        //FPT partition is identical with input image, process Safe Update.
        if( FptIsIdentical == TRUE )
        {
            DEBUG((EFI_D_INFO, "Safe Update Process\n"));
            AmiFlashDeviceWriteEnable();
            Status = SpsSafeUpdate( SpsRegionBuffer, SpsRegionAddress);
            AmiFlashDeviceWriteDisable();
            if( EFI_ERROR(Status) )
            {
                SendHmrfpoMsg(MeLock);
                return Status;
            }
        }
        //FPT partition is not identical with input image, process DFU (Direct FW Update)
        else
        {
            DEBUG((EFI_D_INFO, "Direct FW Update Process\n"));
            Status = SendHmrfpoMsg(MeEnable);
 
            if( EFI_ERROR(Status) )
            {
                DEBUG((EFI_D_ERROR, "HmrfpoEnableMsg: %r\n", Status));
                UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when sending HmrfpoEnable message");
                return Status;
            }

            UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_INIT, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
            UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_UPDATE, SPS_UPDATE_CAPTION, L"Update entire ME image", 0, &DisplayHandle, &OutKey);        
            Status = UpdateRegions(SpsRegionBuffer, SpsRegionAddress, RegionLength);
            DEBUG((EFI_D_INFO, "Me UpdateRegions Status: %r\n", Status));

            //If update failed, close progress box and send message.
            if( EFI_ERROR(Status) )
            {
                SendHmrfpoMsg(MeLock);
                UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
                UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"Error when updating entire ME Image");
                return Status;
            }
            else
            {
               UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_UPDATE, SPS_UPDATE_CAPTION, L"Update entire ME image", 100, &DisplayHandle, &OutKey);
               UpdateProgressBar(gAmiPostMgr, AMI_PROGRESS_BOX_CLOSE, SPS_UPDATE_CAPTION, NULL, 0, &DisplayHandle, &OutKey);
            }
        }
    
        //Verify with HmrfpoLock and send HmrfpoMeReset after ME update successfully
        Status = SendHmrfpoMsg(MeLock);
        DEBUG((EFI_D_ERROR, "HmrfpoLockMsg: %r\n", Status));

        // Send HmrfpoMeReset after lock command
        if( !EFI_ERROR(Status) )
        {
            Status = SendHmrfpoMsg(MeReset);
            DEBUG((EFI_D_ERROR, "HmrfpoResetMsg: %r\n", Status));
            if( !EFI_ERROR(Status) )
            {
                UnicodeSPrint(
                    StringBuffer,
                    sizeof(StringBuffer),
                    L"Update success for %s\n",
                    FlashRegionsDescriptor[15].Command );
                StrCatS(ResultString, sizeof(ResultString), StringBuffer);
            }
            //Once HMRFPO_Reset status is not correct, abort update procedure.
            else
            {
                UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"HMRFPO_Reset message fails after updating, please perform cold reset");
                return EFI_NOT_READY;
            }
        }
        //Once HMRFPO_Lock status is not equal to 0, abort update procedure.
        else
        {    
            UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, L"HMRFPO_Lock message fails after updating, please make sure image is valid");
            return EFI_NOT_READY;
        }
    }

    UpdateMessageBox(gAmiPostMgr, SPS_UPDATE_CAPTION, ResultString);
    return EFI_SUCCESS;
}
