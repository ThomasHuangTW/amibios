//***********************************************************************
//*                                                                     *
//*                  Copyright (c) 1985-2021, AMI.                      *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file FlashUcAcmSmm.c
    Provide functions for updating microcode/Acm

**/

#include "FlashUcAcmSmm.h"

typedef struct {
    UINT64 Address;
    UINT32 Size:24; //Multiple of 16 bytes.
    UINT32 Rsv:8;
    UINT16 Ver;
    UINT8  Type:7;  //Optmization?
    UINT8  C_V:1;
    UINT8  Checksum;
} FIT_ENTRY;

extern MICROCODE_HASH_DATA    gMicrocodeHashData;
extern UINTN                  gMicrocodeCount;
extern UINT8                  gCapsuleAcmHash256Val[32];

static EFI_PHYSICAL_ADDRESS   gRtBufferAddress = 0;
static UINTN                  gRtBufferSize = 0;
static EFI_GUID               gBpmTableFfsGuid = {0xC30FFF4A, 0x10C6, 0x4C0F, { 0xA4, 0x54, 0xFD, 0x31, 0x9B, 0xAF, 0x6C, 0xE6 }};
// Need to the same with FIT_TABLE_GUID/FIT_BAK_TABLE_GUID
static EFI_GUID               gFitTblFfsGuid = {0xB52282EE, 0x9B66, 0x44B9, { 0xB1, 0xCF, 0x7E, 0x50, 0x40, 0xF7, 0x87, 0xC1 }};

/**
    This function erases a block of Flash.

    @param Address          Address of the block to write.
    @param NumberOfBytes    The number of bytes to write

    @retval EFI_SUCCESS Return Status based on errors that occurred while writing.

**/

EFI_STATUS 
EFIAPI
FlashWithErase(
    IN VOID     *Address,
    IN UINT32   Length
);

EFI_STATUS 
EFIAPI
FlashWithWrite(
    IN VOID     *Address,
    IN VOID     *Data, 
    IN UINT32   Length
);


/**
    This function compute hash.

    @param[in]  Data       Data to hash
    @param[in]  DataSize   the size of data
    @param[out] HashValue  Hash Value

    @retval EFI_SUCCESS Return Status.

**/

EFI_STATUS 
EFIAPI
ComputeHash(
    IN      VOID        *Data,
    IN      UINTN       DataSize,
    OUT     UINT8       *HashValue
)
{
    EFI_STATUS              Status;
    VOID                    *UcSha256Context;
    UINTN                   UcHashDataSize = 0;

    UcHashDataSize = Sha256GetContextSize ();  
    
    Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, UcHashDataSize, (VOID**)&UcSha256Context);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: DataInit allocate fail, Status = %r\n", Status));
        return Status;
    }

    // Get the hash value of the public key
    Sha256Init(UcSha256Context);
    Sha256Update(UcSha256Context, (VOID *)Data, DataSize);
    Sha256Final(UcSha256Context,  HashValue);
    
    gSmst->SmmFreePool(UcSha256Context);

/*    {
        UINT8 Index;
        DEBUG ((DEBUG_INFO, "Hash value = {"));
        for(Index = 0; Index < 32; Index++){
            DEBUG ((DEBUG_INFO, "%02x ", HashValue[Index]));
        }
        DEBUG ((DEBUG_INFO, "}\n"));
    }
*/
    return EFI_SUCCESS;
}

/**
    This function will backup microcode if needed.

    @retval EFI_SUCCESS Return Status based on errors that occurred while writing.

**/

EFI_STATUS 
EFIAPI
BackupUcInit(
    VOID
)
{
    EFI_STATUS                      Status;
    EFI_PHYSICAL_ADDRESS            BackUpRuntimeBuffer;
    CPU_MICROCODE_HEADER            *MicrocodeAddr = NULL;
    UINT32                          MicrocodeSize;
    UINTN                           OffsetHead;
    EFI_PHYSICAL_ADDRESS            AlignedFlashAddress;

    //Find microcode in Flash
    MicrocodeAddr = (CPU_MICROCODE_HEADER *)CPULib_FindMicrocode();
    if( MicrocodeAddr == NULL ){
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: BackupUcInit can't find microcode\n"));
        return EFI_UNSUPPORTED;
    }
    //Get Microcode size
    MicrocodeSize = GetMicrocodeSize((MICROCODE_HEADER *)MicrocodeAddr);

    if (MicrocodeSize > MICROCODE_ALIGNMENT) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: BackupUcInit microcode size too large\n"));
        return EFI_OUT_OF_RESOURCES;
    }

    //If backup already has the same microcode, don't need to flash again
    if (CompareMem ((VOID*)(UINTN)FV_MICROCODE_BINARY_BACKUP_BASE,(VOID*)(UINTN) MicrocodeAddr, MicrocodeSize) == 0) {
        return EFI_SUCCESS;
    }
    
    Status = gBS->AllocatePages (AllocateAnyPages, EfiRuntimeServicesData, EFI_SIZE_TO_PAGES (MICROCODE_ALIGNMENT), &BackUpRuntimeBuffer);
    if ( EFI_ERROR( Status )) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: BackupUcInit allocate fail\n"));
        return Status;
    }
    
    OffsetHead = FV_MICROCODE_BINARY_BACKUP_BASE & (FLASH_BLOCK_SIZE - 1);
    AlignedFlashAddress = FV_MICROCODE_BINARY_BACKUP_BASE - OffsetHead;

    SetMem ((VOID *)BackUpRuntimeBuffer, MICROCODE_ALIGNMENT, 0xFF);
    CopyMem((VOID *)(UINTN)BackUpRuntimeBuffer, (VOID *)(UINTN)AlignedFlashAddress, OffsetHead);
    CopyMem((VOID *)(UINTN)(BackUpRuntimeBuffer + OffsetHead), (VOID *)(UINTN)MicrocodeAddr, MicrocodeSize);

    Status = FlashWithErase((VOID *)(UINTN)(FV_MICROCODE_BINARY_BACKUP_BASE - OffsetHead), (UINT32)MICROCODE_ALIGNMENT);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Erase Status = %r\n", Status));
    } else {
    	Status = FlashWithWrite((VOID *)(UINTN)(FV_MICROCODE_BINARY_BACKUP_BASE - OffsetHead), (VOID *)BackUpRuntimeBuffer, MICROCODE_ALIGNMENT);
    	if (EFI_ERROR (Status)) {
        	DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Flash Status = %r\n", Status));
    	}
	}

    gBS->FreePages (BackUpRuntimeBuffer, EFI_SIZE_TO_PAGES (MICROCODE_ALIGNMENT));
    return Status;
}

/**
    Find the FIT Table address in specific firmware volume.

    @param Fv - Firmware Volume

    @retval VOID 0 if not found or the FIT Table Address.
**/

VOID * FindFitInFv(
    IN  VOID    *Fv,
    OUT UINT32  *FitTblFfsSize,
    OUT UINT32  *FitTblFfsOffset
    )
{
    UINT8  *pEndOfFv = (UINT8*)Fv + ((EFI_FIRMWARE_VOLUME_HEADER*)Fv)->FvLength - 1;
    UINT8  *pFfs;
    UINT32 FfsSize;
    UINT32 FitTblOffset;
    EFI_FIRMWARE_VOLUME_HEADER      *FvHeader = (EFI_FIRMWARE_VOLUME_HEADER *)Fv;
    FIT_ENTRY                       *Fit = NULL;

    DEBUG ((DEBUG_INFO, "FindFitInFv: Start..\n"));
    //Check for corrupt firmware volume.
    if (((EFI_FIRMWARE_VOLUME_HEADER*)Fv)->Signature != EFI_FVH_SIGNATURE) {
        DEBUG ((DEBUG_ERROR, "FindFitInFv: Fv at 0x%x does not exist ..\n", Fv));
        return 0;
    }

    if (FvHeader->ExtHeaderOffset != 0) {
        EFI_FIRMWARE_VOLUME_EXT_HEADER  *ExtHdr;

        // Skip extended Header if exists.
        ExtHdr = (EFI_FIRMWARE_VOLUME_EXT_HEADER *)((UINT8*)FvHeader + (FvHeader->ExtHeaderOffset));
        pFfs = (UINT8*)ExtHdr + ExtHdr->ExtHeaderSize;
    } else {
        pFfs = (UINT8*)FvHeader + FvHeader->HeaderLength;
    }

    //Align to 8 bytes
    pFfs = (UINT8*)(((UINTN)pFfs + 7)& ~7);

    if (pEndOfFv <= pFfs) return 0;

    FitTblOffset = (UINT32)(pFfs - (UINT8*)Fv);

    while(TRUE) {
        // ...AMI_OVERRIDE...  >>>
          // if (*(UINT32*)pFfs == 0xffffffff) return 0;
        // ...AMI_OVERRIDE...  <<<
        if (pFfs >= pEndOfFv) return 0;

        FfsSize = FFS_FILE_SIZE(pFfs);

        //Find Microcode file
        if (CompareGuid(&((EFI_FFS_FILE_HEADER*)pFfs)->Name, &gFitTblFfsGuid)){
            DEBUG ((DEBUG_ERROR, "FindFitInFv: Fit Bp Table is found.\n"));
            break;
        }
        if ((pFfs + FfsSize) <= pFfs) return 0; //Corruption?
        pFfs +=  FfsSize;  //Next file.
        FitTblOffset +=  FfsSize;
        pFfs = (UINT8*)(((UINTN)pFfs + 7) & ~7);  //Align on 8 byte boundary.
    }

    Fit = (FIT_ENTRY *)(pFfs + sizeof(EFI_FFS_FILE_HEADER));
    if (Fit->Address != 0x2020205F5449465F) { //"   _FIT_"
        DEBUG ((DEBUG_ERROR, "FindFitInFv: Fit->Address (0x%lx) is incorrect.\n", Fit->Address));
        return 0;
    }

    *FitTblFfsSize = FfsSize - sizeof(EFI_FFS_FILE_HEADER);
    FitTblOffset +=  sizeof(EFI_FFS_FILE_HEADER);
    *FitTblFfsOffset = FitTblOffset;
    return (pFfs + sizeof(EFI_FFS_FILE_HEADER));
}


/**
    Find the BPM Table address in specific firmware volume.

    @param Fv - Firmware Volume

    @retval VOID 0 if not found or the BPM Table Address.
**/

VOID * FindBpmInFv(
    IN  VOID    *Fv,
    OUT UINT32  *BpmFfsSize,
    OUT UINT32  *BpmTblOffset
    )
{
    UINT8  *pEndOfFv = (UINT8*)Fv + ((EFI_FIRMWARE_VOLUME_HEADER*)Fv)->FvLength - 1;
    UINT8  *pFfs;
    UINT32 FfsSize;
    UINT32 BpmOffset;
    EFI_FIRMWARE_VOLUME_HEADER      *FvHeader = (EFI_FIRMWARE_VOLUME_HEADER *)Fv;

    DEBUG ((DEBUG_INFO, "FindBpmInFv: Start ..\n"));
    //Check for corrupt firmware volume.
    if (((EFI_FIRMWARE_VOLUME_HEADER*)Fv)->Signature != EFI_FVH_SIGNATURE) {
        DEBUG ((DEBUG_ERROR, "FindBpmInFv: Fv at 0x%x does not exist ..\n", Fv));
        return 0;
    }

    if (FvHeader->ExtHeaderOffset != 0) {
        EFI_FIRMWARE_VOLUME_EXT_HEADER  *ExtHdr;

        // Skip extended Header if exists.
        ExtHdr = (EFI_FIRMWARE_VOLUME_EXT_HEADER *)((UINT8*)FvHeader + (FvHeader->ExtHeaderOffset));
        pFfs = (UINT8*)ExtHdr + ExtHdr->ExtHeaderSize;
    } else {
        pFfs = (UINT8*)FvHeader + FvHeader->HeaderLength;
    }

    //Align to 8 bytes
    pFfs = (UINT8*)(((UINTN)pFfs + 7)& ~7);

    if (pEndOfFv <= pFfs) return 0;

    BpmOffset = (UINT32)(pFfs - (UINT8*)Fv);

    while(TRUE) {
        // ...AMI_OVERRIDE...  >>>
          // if (*(UINT32*)pFfs == 0xffffffff) return 0;
        // ...AMI_OVERRIDE...  <<<
        if (pFfs >= pEndOfFv) return 0;

        FfsSize = FFS_FILE_SIZE(pFfs);

        //Find Microcode file
        if (CompareGuid(&((EFI_FFS_FILE_HEADER*)pFfs)->Name, &gBpmTableFfsGuid)){
            DEBUG ((DEBUG_ERROR, "FindBpmInFv: Bpm Table is found.\n"));
            break;
        }
        if ((pFfs + FfsSize) <= pFfs) return 0; //Corruption?
        pFfs +=  FfsSize;  //Next file.
        BpmOffset +=  FfsSize;
        pFfs = (UINT8*)(((UINTN)pFfs + 7) & ~7);  //Align on 8 byte boundary.
    }

    *BpmFfsSize = FfsSize;
    *BpmTblOffset = BpmOffset + sizeof (EFI_FFS_FILE_HEADER);
    return pFfs;
}

/**
    This function will update Bpm backup table Address if needed.

    @retval EFI_SUCCESS Return Status based on errors that occurred while writing.

**/

EFI_STATUS 
EFIAPI
UptBpmBpAddr(
    VOID
)
{
#ifdef FV_BB_BACKUP_BASE
    UINT8                           *FitBpTblAddr = NULL;
    UINT32                          FitBpFfsSize = 0;
    UINT32                          FitBpFfsOffset = 0;
    UINT8                           *BpmBpTblAddr = NULL;
    UINT32                          BpmBpFfsSize = 0;
    UINT32                          BpmTblOffset = 0;
    EFI_STATUS                      Status;
    EFI_PHYSICAL_ADDRESS            BackUpRuntimeBuffer;
    FIT_ENTRY                       *Fit = NULL;
    UINTN                           FitStartAddr;
    UINTN                           FitStartAddr2;
    EFI_FIRMWARE_VOLUME_HEADER      *BackupFvHdr;
#endif

    DEBUG ((DEBUG_INFO, "UptBpmBpAddr Start ..\n"));
    
#ifdef FV_BB_BACKUP_BASE
    BackupFvHdr = (EFI_FIRMWARE_VOLUME_HEADER*)FV_BB_BACKUP_BASE;
    if(BackupFvHdr->Signature == EFI_FVH_SIGNATURE) {
        DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: FV_BB_BACKUP exists .. Return..\n"));
        return EFI_UNSUPPORTED;
    }

    //Find Bpm Backup Table and size in Flash
    BpmBpTblAddr  = (UINT8 *)FindBpmInFv((VOID*)FV_DATA_BACKUP_BASE, &BpmBpFfsSize, &BpmTblOffset);
    if ((BpmBpTblAddr == NULL) || (BpmBpFfsSize == 0)) {
        DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: BPM Table not found .. Return..\n"));
        return EFI_UNSUPPORTED;
    }

    FitBpTblAddr  = (UINT8 *)FindFitInFv((VOID*)FV_DATA_BACKUP_BASE, &FitBpFfsSize, &FitBpFfsOffset);
    if ((FitBpTblAddr == NULL) || (FitBpFfsSize == 0)) {
        DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: FitBp Table not found .. Return..\n"));
        return EFI_UNSUPPORTED;
    }
    
    Status = gBS->AllocatePages (AllocateAnyPages, EfiRuntimeServicesData, EFI_SIZE_TO_PAGES (FLASH_BLOCK_SIZE), &BackUpRuntimeBuffer);
    if (EFI_ERROR(Status)) {
        DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: AllocatePages Status = %r\n", Status));
        return Status;
    }
    SetMem ((VOID *)BackUpRuntimeBuffer, FLASH_BLOCK_SIZE, 0xFF);

    FitStartAddr = (UINTN)((FitBpFfsOffset / FLASH_BLOCK_SIZE) * FLASH_BLOCK_SIZE);
    FitStartAddr += (UINTN)FV_DATA_BACKUP_BASE;
    CopyMem((VOID *)(UINTN)BackUpRuntimeBuffer, (VOID *)FitStartAddr, FLASH_BLOCK_SIZE);

/*    DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: BpmBpTblAddr = %x\n", BpmBpTblAddr));
    DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: BpmBpFfsSize = %x\n", BpmBpFfsSize));
    DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: BpmTblOffset = %x\n", BpmTblOffset));
    DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: FitBpTblAddr = %x\n", FitBpTblAddr));
    DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: FitBpFfsSize = %x\n", FitBpFfsSize));
    DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: FitBpFfsOffset = %x\n", FitBpFfsOffset));
    DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: FitStartAddr = %x\n", FitStartAddr));*/

    FitStartAddr2 = (UINTN)(FitBpFfsOffset % FLASH_BLOCK_SIZE);
//    DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: FitStartAddr2 = %x\n", FitStartAddr2));
    Fit = (FIT_ENTRY *)((UINTN)BackUpRuntimeBuffer + FitStartAddr2);
    
    while(TRUE) {
        if (Fit->Address == 0xFFFFFFFFFFFFFFFF) break;
        if (Fit->Type == 0x0C) {
            DEBUG ((DEBUG_INFO, "UptBpmBpAddr: Fit->Type (0x%x) is found. ", Fit->Type));
            if (Fit->Address == (UINT64)(FV_DATA_BACKUP_BASE + BpmTblOffset + RESERVE_BPM_BIN_SIZE/2)) {
                DEBUG ((DEBUG_INFO, "Fit->Address has been updated .. Return..\n"));
                return EFI_SUCCESS;
            } else {
                Fit->Address = (UINT64)(FV_DATA_BACKUP_BASE + BpmTblOffset + RESERVE_BPM_BIN_SIZE/2);
                DEBUG ((DEBUG_INFO, "Modify Fit->Address to %x\n", Fit->Address));
            }            
        }
        Fit ++;
    }

    Status = FlashWithErase((VOID *)(UINTN)FitStartAddr, (UINT32)FLASH_BLOCK_SIZE);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: Erase Status = %r\n", Status));
    } else {
        Status = FlashWithWrite((VOID *)(UINTN)FitStartAddr, (VOID *)BackUpRuntimeBuffer, FLASH_BLOCK_SIZE);
        if (EFI_ERROR (Status)) {
            DEBUG ((DEBUG_ERROR, "UptBpmBpAddr: Flash Status = %r\n", Status));
        }      
    }

    gBS->FreePages (BackUpRuntimeBuffer, EFI_SIZE_TO_PAGES (FLASH_BLOCK_SIZE));
#endif
    DEBUG ((DEBUG_INFO, "UptBpmBpAddr End ..\n"));
    return Status;
}

/**
    This function will backup microcode if needed.

    @retval EFI_SUCCESS Return Status based on errors that occurred while writing.

**/

EFI_STATUS 
EFIAPI
BackupAcmInit(
    VOID
)
{
    EFI_STATUS                      Status;
    EFI_PHYSICAL_ADDRESS            BackUpRuntimeBuffer;
    
    //If backup already has the same ACM, don't need to flash again
    if (CompareMem ((VOID*)(UINTN)FV_BOOT_GUARD_ACM_BACKUP_BASE,(VOID*)(UINTN) FV_BOOT_GUARD_ACM_BASE, MODIFY_ACMSIZE) == 0) {
        return EFI_SUCCESS;
    }

    DEBUG ((DEBUG_INFO, "BackupAcmInit Start ..\n"));
    Status = gBS->AllocatePages (AllocateAnyPages, EfiRuntimeServicesData, EFI_SIZE_TO_PAGES (MODIFY_ACMSIZE), &BackUpRuntimeBuffer);
    if (EFI_ERROR(Status)) {
        DEBUG ((DEBUG_ERROR, "BackupAcmInit: AllocatePages Status = %r\n", Status));
        return Status;
    }

    CopyMem((VOID *)(UINTN)BackUpRuntimeBuffer, (VOID *)(UINTN)FV_BOOT_GUARD_ACM_BASE, MODIFY_ACMSIZE);

    Status = FlashWithErase((VOID *)(UINTN)FV_BOOT_GUARD_ACM_BACKUP_BASE, (UINT32)MODIFY_ACMSIZE);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "BackupAcmInit: Erase Status = %r\n", Status));
    } else {
        Status = FlashWithWrite((VOID *)(UINTN)FV_BOOT_GUARD_ACM_BACKUP_BASE, (VOID *)BackUpRuntimeBuffer, MODIFY_ACMSIZE);
        if (EFI_ERROR (Status)) {
            DEBUG ((DEBUG_ERROR, "BackupAcmInit: Flash Status = %r\n", Status));
        }
    }

    gBS->FreePages (BackUpRuntimeBuffer, EFI_SIZE_TO_PAGES (MODIFY_ACMSIZE));
    DEBUG ((DEBUG_INFO, "BackupAcmInit End ..\n"));
    return Status;
}

/**
    This function create runtime buffer for SMM use and install protocol to 
    pass buffer address


    @retval EFI_SUCCESS create successfully.

**/

EFI_STATUS 
EFIAPI
CreateRtBufferAndProtocol(
    void
)
{
    EFI_STATUS                  Status;
    BOOLEAN                     Result;
    EFI_PHYSICAL_ADDRESS        BackUpRuntimeBuffer;
    UINTN                       AlignedBufferSize;
    UINT8                       *CommunicateBuffer = NULL;
    UINTN                       CommunicateBufferSize;
    AMI_FLASH_UC_ACM_PROTOCOL   *AmiFlashUcAcmProtocol = NULL;
    VOID                        *MicrocodePatchAddress;
    VOID                        *MicrocodeFfsAddress;
    UINTN                       MicrocodePatchRegionSize;
    UINTN                       OffsetHead;
    UINTN                       OffsetTail;
    UINTN                       AlignedAcmSize;
    EFI_HANDLE                  Handle = NULL;

    // Decide how much memory need to allocate for microcode update
#if MICROCODE_SPLIT_BB_UPDATE
    Result = GetMicrocodeInformation((VOID*)FV_MICROCODE_UPDATE_BASE, &MicrocodePatchAddress, &MicrocodeFfsAddress, &MicrocodePatchRegionSize);
    if (!Result) Result = GetMicrocodeInformation((VOID*)FV_MICROCODE_BASE, &MicrocodePatchAddress, &MicrocodeFfsAddress, &MicrocodePatchRegionSize);
#else
    Result = GetMicrocodeInformation((VOID*)FV_MICROCODE_BASE, &MicrocodePatchAddress, &MicrocodeFfsAddress, &MicrocodePatchRegionSize);
#endif
    
    if (!Result) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Fail to get Microcode Region\n"));
        return EFI_SUCCESS;
    }

    //Microcode range size.
    OffsetHead = (UINTN)MicrocodePatchAddress & (FLASH_BLOCK_SIZE - 1);
    OffsetTail = ((UINTN)MicrocodePatchAddress + MicrocodePatchRegionSize) & (FLASH_BLOCK_SIZE - 1);
    if (OffsetTail != 0) {
        OffsetTail = FLASH_BLOCK_SIZE - OffsetTail;
    }

    AlignedBufferSize = MicrocodePatchRegionSize + OffsetHead + OffsetTail;

    //Acm range size
/*    OffsetHead = (UINTN)FV_BOOT_GUARD_ACM_BASE & (FLASH_BLOCK_SIZE - 1);
    OffsetTail = (UINTN)(FV_BOOT_GUARD_ACM_BASE + MODIFY_ACMSIZE) & (FLASH_BLOCK_SIZE - 1);
    if (OffsetTail != 0) {
        OffsetTail = FLASH_BLOCK_SIZE - OffsetTail;
    }
    
    AlignedAcmSize = MODIFY_ACMSIZE + OffsetHead + OffsetTail;*/

    //Since FV_BOOT_GUARD_ACM_BASE will align on 256K, so the base would align on FLASH_BLOCK_SIZE.
    //And MODIFY_ACMSIZE will be 2^N >= actual ACM binary size, also currently ACM size will > FLASH_BLOCK_SIZE,
    //so the base + size would align on FLASH_BLOCK_SIZE. 
    //Therefore, We can skip check align.
    AlignedAcmSize = MODIFY_ACMSIZE;

    //Check with ACM size, chose which need more memory.
    if (AlignedBufferSize < AlignedAcmSize) {
        AlignedBufferSize = AlignedAcmSize;
    }
    
    //Allocate EfiRuntimeServicesData buffer as Smm buffer.
    Status = gBS->AllocatePages (AllocateAnyPages, EfiRuntimeServicesData, EFI_SIZE_TO_PAGES (AlignedBufferSize), &BackUpRuntimeBuffer);
    if (EFI_ERROR(Status)) {
        ASSERT_EFI_ERROR (Status);
        return Status;
    }

    //SMM communicate buffer
    //Communicate buffer size
    CommunicateBufferSize  = OFFSET_OF (EFI_SMM_COMMUNICATE_HEADER, Data) + sizeof(AMI_COMMUNICATION_UC_ACM_DATA);

    //Allocate Memory for Communication buffer.   
    Status = gBS->AllocatePool( EfiRuntimeServicesData,
                                CommunicateBufferSize,
                                (VOID**)&CommunicateBuffer );
    
    if (EFI_ERROR(Status)) {
        if (BackUpRuntimeBuffer != 0) {
            gBS->FreePages(BackUpRuntimeBuffer, EFI_SIZE_TO_PAGES (AlignedBufferSize));
        }
        return Status;
    }
    
    Status = gBS->AllocatePool( EfiBootServicesData,
                                sizeof(AMI_FLASH_UC_ACM_PROTOCOL),
                                (VOID**)&AmiFlashUcAcmProtocol );

    if (EFI_ERROR(Status)) {
        if (BackUpRuntimeBuffer != 0) {
            gBS->FreePages(BackUpRuntimeBuffer, EFI_SIZE_TO_PAGES (AlignedBufferSize));
        }
        if (CommunicateBuffer != NULL) {
            gBS->FreePool (CommunicateBuffer);
        }
        return Status;
    }

/*    DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: BackUpRuntimeBuffer = %x\n", BackUpRuntimeBuffer));
    DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: AlignedMicrocodeSize = %x\n", AlignedMicrocodeSize));
    DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: CommunicateBuffer = %x\n", CommunicateBuffer));
    DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: CommunicateBufferSize = %x\n", CommunicateBufferSize));*/

    ZeroMem((VOID *)(UINTN)AmiFlashUcAcmProtocol, sizeof(AMI_FLASH_UC_ACM_PROTOCOL));
    AmiFlashUcAcmProtocol->BufferAddress = BackUpRuntimeBuffer;
    AmiFlashUcAcmProtocol->BufferSize = AlignedBufferSize;
    AmiFlashUcAcmProtocol->CommunicateBufferAddress = (EFI_PHYSICAL_ADDRESS)(UINTN)CommunicateBuffer;
    AmiFlashUcAcmProtocol->CommunicateBufferSize = CommunicateBufferSize;
    
    Status = gBS->InstallProtocolInterface(
                &Handle,
                &gAmiFlashUcAcmProtocolGuid,
                EFI_NATIVE_INTERFACE,
                AmiFlashUcAcmProtocol
    );
    ASSERT_EFI_ERROR (Status);

    if (EFI_ERROR(Status)) {
        if (BackUpRuntimeBuffer != 0) {
            gBS->FreePages(BackUpRuntimeBuffer, EFI_SIZE_TO_PAGES (AlignedBufferSize));
        }
        if (CommunicateBuffer != NULL) {
            gBS->FreePool (CommunicateBuffer);
        }
        if (AmiFlashUcAcmProtocol != NULL) {
            gBS->FreePool (AmiFlashUcAcmProtocol);
        }
        return Status;
    }

    gRtBufferAddress = AmiFlashUcAcmProtocol->BufferAddress;
    gRtBufferSize = AmiFlashUcAcmProtocol->BufferSize;
    
    return Status;
}

/**
    This function initialize global variable.

    @param[out] IsPayloadAmiBiosGuardRom  Payload is Ami Bios guard image

    @retval EFI_SUCCESS initialize success.

**/

EFI_STATUS 
EFIAPI
DataInit(
    OUT BOOLEAN     *IsPayloadAmiBiosGuardRom
)
{
    EFI_STATUS                      Status;
    EFI_GUID                        AmiUcAcmGuid = AMI_UCACM_FMP_GUID;
    UINTN                           DataSize;
    UCACM_HASH_DATA                 UcAcmHash;
    UINT32                          Attributes = 0;
    BOOLEAN                         McuBtGAcmCapsuleCheck;
    UINT8                           Dummy = 0;

    //Initialize as 0
    //Currently, we only support on board CPU  FMP update.
    SetMem ((VOID *)&gMicrocodeHashData, sizeof(MICROCODE_HASH_DATA), 0);
    SetMem ((VOID *)gCapsuleAcmHash256Val, sizeof(gCapsuleAcmHash256Val), 0);

    //Find microcode capsule
    McuBtGAcmCapsuleCheck = GetCapsuleInMemory(IsPayloadAmiBiosGuardRom);
    if (!McuBtGAcmCapsuleCheck) {
        //if didn't find FMP in memory, check variable second.
        DataSize = 0;
        Status = gRT->GetVariable(
                  L"UcAcmFmp",
                  &AmiUcAcmGuid,
                  &Attributes,
                  &DataSize,
                  NULL
                 );
        if (Status == EFI_BUFFER_TOO_SMALL) {
            if (DataSize == sizeof(UINT8)) {
                DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: No Fmp update.\n"));
                Status = EFI_UNSUPPORTED;
            } else if (DataSize != sizeof(UCACM_HASH_DATA)){
                //Data size should only be sizeof(UINT8) or sizeof(UCACM_HASH_DATA)
                //If other size delete it and re-created it.
                gRT->SetVariable (
                            L"UcAcmFmp",
                            &AmiUcAcmGuid,
                            0,
                            0,
                            NULL
                            );

                //Create variable for init.
                DataSize = sizeof(UINT8);
                gRT->SetVariable (
                         L"UcAcmFmp",
                         &AmiUcAcmGuid,
                         EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                         DataSize,
                         &Dummy
                );
                DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: No Fmp update1.\n"));
                Status = EFI_UNSUPPORTED;
            } else {
                //DataSize == sizeof(UCACM_HASH_DATA)
                Status = gRT->GetVariable(
                                  L"UcAcmFmp",
                                  &AmiUcAcmGuid,
                                  &Attributes,
                                  &DataSize,
                                  &UcAcmHash
                                 );

                if (EFI_ERROR (Status)) {
                    DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: Can't get variable\n"));
                    Status = EFI_UNSUPPORTED;
                } else {
                    //Copy Hash
                    CopyMem((VOID *)(UINTN)&gMicrocodeHashData, (VOID *)(UINTN)&UcAcmHash.MicrocodeHashData, sizeof(MICROCODE_HASH_DATA));
                    CopyMem((VOID *)(UINTN)gCapsuleAcmHash256Val, (VOID *)(UINTN)UcAcmHash.CapsuleAcmHash256Val, sizeof(UcAcmHash.CapsuleAcmHash256Val));    
                    Status = EFI_SUCCESS;
                }
            }
        } else if (Status == EFI_NOT_FOUND) {
            //Create variable for init.
            DataSize = sizeof(UINT8);
            gRT->SetVariable (
                     L"UcAcmFmp",
                     &AmiUcAcmGuid,
                     EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                     DataSize,
                     &Dummy
            );
            DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: create UCACM var\n"));
            Status = EFI_UNSUPPORTED;
        } else {
            //Should not happen
            Status =  EFI_UNSUPPORTED;
        }
    } else {
        //Find capsule in memory
        //Keep the data if update from disk is needed
        UcAcmHash.MicrocodeHashData.ProcessorFlags = gMicrocodeHashData.ProcessorFlags;
        UcAcmHash.MicrocodeHashData.ProcessorSignature = gMicrocodeHashData.ProcessorSignature;
        CopyMem((VOID *)(UINTN)UcAcmHash.MicrocodeHashData.CapsuleUcHash256Val, (VOID *)(UINTN)gMicrocodeHashData.CapsuleUcHash256Val, sizeof(gMicrocodeHashData.CapsuleUcHash256Val));
        CopyMem((VOID *)(UINTN)UcAcmHash.CapsuleAcmHash256Val, (VOID *)(UINTN)gCapsuleAcmHash256Val, sizeof(gCapsuleAcmHash256Val));

        //Delete first
        gRT->SetVariable (
                    L"UcAcmFmp",
                    &AmiUcAcmGuid,
                    0,
                    0,
                    NULL
                    );
        DataSize = sizeof(UCACM_HASH_DATA);
        Status = gRT->SetVariable (
                 L"UcAcmFmp",
                 &AmiUcAcmGuid,
                 EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                 DataSize,
                 &UcAcmHash
        );
        if (EFI_ERROR (Status)) {
            DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Set UcAcmFmp fail Status = %r\n", Status));
        } 
    }

    if (EFI_ERROR(Status)) {
        DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: No hash\n"));
        return Status;
    }

    Status = CreateRtBufferAndProtocol();
    if (EFI_ERROR(Status)) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: create RT buffer fail\n", Status));
        return Status;
    }

    return Status;
}

/**
    This will Flash buffer data to rom if verify pass.

    @param DispatchHandle  The unique handle assigned to this handler by SmiHandlerRegister().
    @param Context         Points to an optional handler context which was specified when the
                           handler was registered.
    @param CommBuffer      A pointer to a collection of data in memory that will
                           be conveyed from a non-SMM environment into an SMM environment.
    @param CommBufferSize  The size of the CommBuffer.

    @retval EFI_SUCCESS Command is handled successfully.

**/
EFI_STATUS
EFIAPI
FlashUcAcmCallback (
    IN  EFI_HANDLE      DispatchHandle,
    IN  CONST   VOID    *Context        OPTIONAL,
    IN  OUT     VOID    *CommBuffer     OPTIONAL,
    IN  OUT     UINTN   *CommBufferSize OPTIONAL
)
{
    EFI_STATUS                      Status;
    AMI_COMMUNICATION_UC_ACM_DATA   CommunicationData;
    CPU_MICROCODE_HEADER            *DataInRtBuffer;
    UINTN                           DataSizeInRtBuffer;
    UINT8                           Hash256Val[32] = {0};
    UINT8                           *TempHash256Val = NULL;
    BOOLEAN                         HashCmpStatus = FALSE;

    if (CommBuffer == NULL || CommBufferSize == NULL) {
        return EFI_SUCCESS;
    }

    if (*CommBufferSize != sizeof(AMI_COMMUNICATION_UC_ACM_DATA)) {
        return EFI_SUCCESS;
    }

    Status = AmiValidateMemoryBuffer(CommBuffer, *CommBufferSize);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Verify input buffer fail\n"));
        return EFI_SUCCESS;
    }

    CopyMem((VOID *)(UINTN)&CommunicationData, (VOID *)(UINTN)CommBuffer, sizeof(AMI_COMMUNICATION_UC_ACM_DATA));

 /*   DEBUG ((DEBUG_ERROR, "FlashStartAddress = %x\n", CommunicationData.FlashStartAddress));
    DEBUG ((DEBUG_ERROR, "FlashStartAddress rom = %x\n", (32 << 20) - (BASE_4GB - CommunicationData.FlashStartAddress)));
    DEBUG ((DEBUG_ERROR, "BufferSize = %x\n", CommunicationData.BufferSize));
    DEBUG ((DEBUG_ERROR, "OffsetHead = %x\n", CommunicationData.OffsetHead));
    DEBUG ((DEBUG_ERROR, "FlashMode = %x\n", CommunicationData.FlashMode));*/

    //Reset the variable.
    if (((CommunicationData.FlashMode & AMI_CLEAR_VAR_MODE) == AMI_CLEAR_VAR_MODE) && \
        (CommunicationData.FlashStartAddress == 0) && \
        (CommunicationData.BufferSize == 0) && \
        (CommunicationData.OffsetHead == 0)) {
        EFI_SMM_VARIABLE_PROTOCOL    *SmmVariable;

        if (IsTopSwapOn()) {
			//If TopSwap is on, we should not reset the variable.
            return EFI_SUCCESS;
        }

        Status = gSmst->SmmLocateProtocol(&gEfiSmmVariableProtocolGuid, NULL, (VOID**)&SmmVariable);
        if (!EFI_ERROR(Status)) {
            EFI_GUID                    AmiUcAcmGuid = AMI_UCACM_FMP_GUID;
            UINTN                       DataSize;
            UINT8                       Dummy = 0;
            UCACM_HASH_DATA             UcAcmHash;
            UINT32                      Attributes;

            DataSize = 0;
            Status = SmmVariable->SmmGetVariable(
                        L"UcAcmFmp",
                        &AmiUcAcmGuid,
                        &Attributes,
                        &DataSize,
                        NULL
                        );
            if (Status == EFI_BUFFER_TOO_SMALL) {
                if (DataSize == sizeof(UINT8)) {
                    DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: Already reset\n"));
                    return EFI_SUCCESS;
                } else if (DataSize != sizeof(UCACM_HASH_DATA)){
                    //Data size should only be sizeof(UINT8) or sizeof(UCACM_HASH_DATA)
                    //If other size delete it and re-created it.
                    SmmVariable->SmmSetVariable (
                                    L"UcAcmFmp",
                                    &AmiUcAcmGuid,
                                    0,
                                    0,
                                    NULL
                                    );

                    //Create variable for init.
                    DataSize = sizeof(UINT8);
                    SmmVariable->SmmSetVariable (
                            L"UcAcmFmp",
                            &AmiUcAcmGuid,
                            EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                            DataSize,
                            &Dummy
                            );
                    DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: Size unknow, reset it\n"));
                    return EFI_SUCCESS;
                } else {
                    //DataSize == sizeof(UCACM_HASH_DATA)
                    Status = SmmVariable->SmmGetVariable(
                                        L"UcAcmFmp",
                                        &AmiUcAcmGuid,
                                        &Attributes,
                                        &DataSize,
                                        &UcAcmHash
                                        );

                    if (EFI_ERROR (Status)) {
                        DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: Can't get variable\n"));
                        return EFI_SUCCESS;
                    }
                }
            } else if (Status == EFI_NOT_FOUND) {
                //Create variable for init.
                DataSize = sizeof(UINT8);
                SmmVariable->SmmSetVariable (
                        L"UcAcmFmp",
                        &AmiUcAcmGuid,
                        EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                        DataSize,
                        &Dummy
                );
                DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: Can't get variable 2\n"));
                return EFI_SUCCESS;
            } else {
                //Should not happen
                return EFI_SUCCESS;
            }

            //Get Variable in UcAcmHash
            //Delete microcode hash
            if (((CommunicationData.FlashMode & AMI_MICROCODE_MODE) == AMI_MICROCODE_MODE) && \
                (IsZeroBuffer((VOID *)UcAcmHash.CapsuleAcmHash256Val, sizeof(UcAcmHash.CapsuleAcmHash256Val)) == FALSE)) {
                //ACM has hash value, only clear microcode hash value
                DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: Reset MCU only\n"));
                SetMem ((VOID *)&UcAcmHash.MicrocodeHashData, sizeof(MICROCODE_HASH_DATA), 0);
                Status = SmmVariable->SmmSetVariable (
                                 L"UcAcmFmp",
                                 &AmiUcAcmGuid,
                                 Attributes,
                                 DataSize,
                                 &UcAcmHash
                                );
            } else if (((CommunicationData.FlashMode & AMI_ACM_MODE) == AMI_ACM_MODE) && \
                      (IsZeroBuffer(UcAcmHash.MicrocodeHashData.CapsuleUcHash256Val, sizeof(UcAcmHash.MicrocodeHashData.CapsuleUcHash256Val)) == FALSE)) {
                //Microcode has hash value, only clear ACM hash value
                DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: Reset ACM only\n"));
                SetMem ((VOID *)UcAcmHash.CapsuleAcmHash256Val, sizeof(UcAcmHash.CapsuleAcmHash256Val), 0);
                Status = SmmVariable->SmmSetVariable (
                                 L"UcAcmFmp",
                                 &AmiUcAcmGuid,
                                 Attributes,
                                 DataSize,
                                 &UcAcmHash
                                );
            } else {
                //Clear variable to default
                DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: Reset all\n"));
                SmmVariable->SmmSetVariable (
                                L"UcAcmFmp",
                                &AmiUcAcmGuid,
                                0,
                                0,
                                NULL
                                );

                DataSize = sizeof (UINT8);
                Status = SmmVariable->SmmSetVariable (
                                    L"UcAcmFmp",
                                    &AmiUcAcmGuid,
                                    Attributes,
                                    DataSize,
                                    &Dummy
                                    );
            }
            if (EFI_ERROR(Status)) {
                DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Reset Var fail, Status = %r\n", Status));
            } else {
                DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: Reset success\n"));
            }
        }
        return EFI_SUCCESS;
    }

    //Verify the flash size.
    if (CommunicationData.BufferSize == 0) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Flash size should not be 0\n"));
        return EFI_SUCCESS;
    }

    //Verify the flash address. 
    Status = AmiValidateMmioBuffer((VOID*)(UINTN)CommunicationData.FlashStartAddress, CommunicationData.BufferSize);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Verify MMIO fail\n"));
        return EFI_SUCCESS;
    }

    //Verify the buffer address that store flash data.
    Status = AmiValidateMemoryBuffer((VOID*)(UINTN)gRtBufferAddress, CommunicationData.BufferSize);
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Verify buffer fail\n"));
        return EFI_SUCCESS;
    }

    if ((CommunicationData.FlashStartAddress < FV_DATA_BASE) || 
        (CommunicationData.FlashStartAddress > (FV_DATA_BASE + FV_DATA_SIZE))) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Flash address not in FV_Data\n"));
        return EFI_SUCCESS;
    }

    if (((CommunicationData.FlashStartAddress + CommunicationData.BufferSize) < FV_DATA_BASE) || 
        ((CommunicationData.FlashStartAddress + CommunicationData.BufferSize) > (FV_DATA_BASE + FV_DATA_SIZE))) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Flash range not in FV_Data\n"));
        return EFI_SUCCESS;
    }

    //flash size check
    if (CommunicationData.BufferSize > gRtBufferSize) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Rt buffer is not enough for Flash size\n"));
        return EFI_SUCCESS;
    }

    //Align check
    if (((UINTN)CommunicationData.FlashStartAddress & (FLASH_BLOCK_SIZE - 1)) != 0) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Flash address not align on FLASH_BLOCK_SIZE\n"));
        return EFI_SUCCESS;
    }

    //Align check
    if ((CommunicationData.BufferSize & (FLASH_BLOCK_SIZE - 1)) != 0) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Flash size not align on FLASH_BLOCK_SIZE\n"));
        return EFI_SUCCESS;
    }

    //Offset head size check
    if (CommunicationData.OffsetHead > CommunicationData.BufferSize) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Offset is larger than buffer\n"));
        return EFI_SUCCESS;
    }
    
    //Flash mode check, currently only Flash mode = AMI_MICROCODE_MODE or AMI_ACM_MODE
    if (!((CommunicationData.FlashMode == AMI_MICROCODE_MODE) || (CommunicationData.FlashMode == AMI_ACM_MODE))) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Flash mode not support\n"));
        return EFI_SUCCESS;
    }

#if defined(FMP_DEVICE_DXE_BTGACM_SUPPORT) && FMP_DEVICE_DXE_BTGACM_SUPPORT == 0
    if (CommunicationData.FlashMode == AMI_ACM_MODE) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: FMP ACM not support\n"));
        return EFI_SUCCESS;
    }
#endif
    
    DataInRtBuffer = (CPU_MICROCODE_HEADER *)((UINTN)gRtBufferAddress + CommunicationData.OffsetHead);
    if (CommunicationData.FlashMode == AMI_ACM_MODE) {
        //get Boot guard ACM size
        DataSizeInRtBuffer = MODIFY_ACMSIZE;
    }
    if (CommunicationData.FlashMode == AMI_MICROCODE_MODE) {
        //get microcode size
        DataSizeInRtBuffer = GetMicrocodeSize((MICROCODE_HEADER *)DataInRtBuffer);
    }
    
    //size check
    if (DataSizeInRtBuffer > CommunicationData.BufferSize) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: data size incorrect\n"));
        return EFI_SUCCESS;
    }
    
    //size check
    if ((DataSizeInRtBuffer + CommunicationData.OffsetHead) > CommunicationData.BufferSize) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: data size error\n"));
        return EFI_SUCCESS;
    }

    //microcode hash check
    if (CommunicationData.FlashMode == AMI_MICROCODE_MODE) {
        //Hash check
        Status = ComputeHash((VOID *)DataInRtBuffer, DataSizeInRtBuffer, Hash256Val);
        if (EFI_ERROR (Status)) {
            DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: microcode hash check fail\n"));
            return EFI_SUCCESS;
        }
        if (gMicrocodeHashData.ProcessorSignature.Uint32 == DataInRtBuffer->ProcessorSignature.Uint32) {
            TempHash256Val = gMicrocodeHashData.CapsuleUcHash256Val;
            if (CompareMem(Hash256Val, TempHash256Val, sizeof(UINT8) * 32) == 0) {
                HashCmpStatus = TRUE;
            }
        }
    }
    
    //Boot guard ACM hash check
    if (CommunicationData.FlashMode == AMI_ACM_MODE) {
        //Hash check
        Status = ComputeHash((VOID *)gRtBufferAddress, CommunicationData.BufferSize, Hash256Val);
        if (EFI_ERROR (Status)) {
            DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Boot guard ACM hash check fail\n"));
            return EFI_SUCCESS;
        }
        if (CompareMem(Hash256Val, gCapsuleAcmHash256Val, sizeof(UINT8) * 32) == 0) {
            HashCmpStatus = TRUE;
        }
    }
 
    if (HashCmpStatus == FALSE) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: hash verify fail\n"));
        return EFI_SUCCESS;
    }
	
    //Fill non-microcode body data in buffer
    if (CommunicationData.OffsetHead != 0) {
        //Fill offset buffer form flash
        CopyMem((VOID *)(UINTN)gRtBufferAddress, (VOID *)(UINTN)CommunicationData.FlashStartAddress, CommunicationData.OffsetHead);
    }
        
    if ((CommunicationData.OffsetHead + DataSizeInRtBuffer) < CommunicationData.BufferSize) {
        UINTN   DataEndAddress = (UINTN)gRtBufferAddress + CommunicationData.OffsetHead + DataSizeInRtBuffer;
        UINTN   EmptySize = CommunicationData.BufferSize - CommunicationData.OffsetHead - DataSizeInRtBuffer;

        //Fill buffer after data as 0xff
        if (EmptySize != 0) {
            SetMem ((VOID *)DataEndAddress, EmptySize, 0xFF);
        }
    }

    Status = FlashWithErase((VOID *)(UINTN)CommunicationData.FlashStartAddress, (UINT32)CommunicationData.BufferSize);
    if (EFI_ERROR (Status)) {
          DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Erase Status = %r\n", Status));
    } else {
        Status = FlashWithWrite((VOID *)(UINTN)CommunicationData.FlashStartAddress, (VOID *)(UINTN)gRtBufferAddress, (UINT32)CommunicationData.BufferSize);
        if (EFI_ERROR (Status)) {
            DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Flash Status = %r\n", Status));
        }
    }

    return EFI_SUCCESS;
}

/**
    Install microcode or ACM SMM handler.

    @param[in] ImageHandle  Image handle of this driver.
    @param[in] SystemTable  A Pointer to the EFI System Table.

    @retval EFI_SUCCESS

    @note Here is the control flow of this function
**/
EFI_STATUS 
EFIAPI 
FlashUcAcmSmmEntry(
    IN EFI_HANDLE       ImageHandle,
    IN EFI_SYSTEM_TABLE *SystemTable
 )
{
    EFI_STATUS                      Status;
    EFI_STATUS                      Status2;
    EFI_HANDLE                      DispatchHandle;
    UINTN                           DataSize;
    UINT64                          InitStatus = 0;
    EDKII_VARIABLE_LOCK_PROTOCOL    *VariableLockProtocol = NULL;
    EFI_GUID                        AmiUcAcmGuid = AMI_UCACM_FMP_GUID;
    BOOLEAN                         IsPayloadAmiBiosGuardRom = FALSE;
    //Initialize global variable
    Status = DataInit(&IsPayloadAmiBiosGuardRom);
    
    //Always lock the variable
    Status2 = gBS->LocateProtocol (
                      &gEdkiiVariableLockProtocolGuid,
                      NULL,
                      (VOID **) &VariableLockProtocol
                      );
    if (!EFI_ERROR (Status2)) {
        Status2 = VariableLockProtocol->RequestToLock (
                        VariableLockProtocol, 
                        L"UcAcmFmp", 
                        &AmiUcAcmGuid);
        DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: lock UcAcmFmp Status2 = %r\n", Status2));
    }

    if (EFI_ERROR (Status) && IsPayloadAmiBiosGuardRom) {
        //If the format of payload is BiosGuard sign image, the DataInit status would be fail
        //But we still need to do backup function. So we ignore DataInit status.
        //when IsPayloadAmiBiosGuardRom is True, then it means that image is auth verified 
        //pass and it is Acm or Microcode BiosGuard capsule, we can do backup.
        Status = EFI_SUCCESS;
    } else {
        //Neither should be error.
        Status = Status | Status2;
    }

    if (!EFI_ERROR (Status) && !IsTopSwapOn()) {
        Status = BackupUcInit();
    }

#if defined(FMP_DEVICE_DXE_BTGACM_SUPPORT) && FMP_DEVICE_DXE_BTGACM_SUPPORT == 1
    if (!EFI_ERROR (Status) && !IsTopSwapOn()) {
        Status = BackupAcmInit();
    }
#endif

    if (!EFI_ERROR (Status) && !IsTopSwapOn()) {
        if ((IsBootGuardSupported() == TRUE) && ((UINT32)AsmReadMsr64 (MSR_BOOT_GUARD_SACM_INFO) != 0)) {
            //Btg is supported and enabled.
            Status = UptBpmBpAddr ();
        }
    }

    if ((!EFI_ERROR (Status)) && (gRtBufferAddress != 0) && (gRtBufferSize != 0) && (IsPayloadAmiBiosGuardRom == FALSE)) {
        Status = gSmst->SmiHandlerRegister (
                    FlashUcAcmCallback,
                    &gAmiFlashUcAcmSmmHandlerGuid,
                    &DispatchHandle);
        ASSERT_EFI_ERROR (Status);
    }

    //If initialize error in any steps, set this variable to stop any FMP microcode/ACM update.
    gRT->SetVariable (
            L"UcAcmFmpInit",
            &AmiUcAcmGuid,
            0,
            0,
            NULL
            );

    InitStatus = (UINT64)Status;
    DataSize = sizeof(InitStatus);
    Status = gRT->SetVariable (
             L"UcAcmFmpInit",
             &AmiUcAcmGuid,
             EFI_VARIABLE_BOOTSERVICE_ACCESS,
             DataSize,
             &InitStatus
    );
    if (EFI_ERROR (Status)) {
        DEBUG ((DEBUG_ERROR, "FlashUcAcmSmm: Set UcAcmFmpInit fail Status = %r\n", Status));
    } else {
        if (VariableLockProtocol != NULL) {
            Status = VariableLockProtocol->RequestToLock (
                            VariableLockProtocol, 
                            L"UcAcmFmpInit", 
                            &AmiUcAcmGuid);
            DEBUG ((DEBUG_INFO, "FlashUcAcmSmm: lock UcAcmFmpInit Status = %r\n", Status));
        }
    }

    return EFI_SUCCESS;
}
