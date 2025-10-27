//#***********************************************************************
//#*                                                                     *
//#*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//#*                                                                     *
//#*      All rights reserved. Subject to AMI licensing agreement.       *
//#*                                                                     *
//#***********************************************************************

#include <Uefi.h>
#include <PiPei.h>
#include <Library/BaseMemoryLib.h>
#include <Library/PeiServicesLib.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include "Token.h"
#include "AmiCertificate.h"
#include <FlashUpd.h>
#include <AmiHobs.h>
#include <Library/AmiBiosGuardVerifyRomPeiLib.h>
#include <Library/AmiBiosGuardMiscLib.h>
#include <AmiBiosGuard.h>
#include <Capsule.h>

//
// GUID definition
//
EFI_GUID FWCapsuleGuid                     = APTIO_FW_CAPSULE_GUID;
static EFI_GUID FwCapFfsGuid               = AMI_FW_CAPSULE_FFS_GUID;
static EFI_GUID FwCapSectionGuid           = AMI_FW_CAPSULE_SECTION_GUID;


#if defined(BIOS_GUARD_MEUD_SUPPORT) && (BIOS_GUARD_MEUD_SUPPORT == 1)
/**    
    Function to call SecureFlash to verify ME image.
    
    @param  PeiServices - Pointer to pointer to EFI_PEI_SERVICES structure.
    @param  MeImageAddress - Me Image address.
    @param  MeImageSize - ME image size.

    @retval  EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
VerifyMeImage(
  IN CONST EFI_PEI_SERVICES     **PeiServices,
  IN EFI_PHYSICAL_ADDRESS       MeImageAddress,
  IN UINT32                     MeImageSize
)
{
    EFI_STATUS  Status;
    UINT32      FailedStage;
    
    Status = VerifyFwImage(PeiServices, (VOID**)&MeImageAddress, (UINT32*)&MeImageSize,(UINT32*)&FailedStage ); 
    
    return Status;
}

/**    
    Function to verify ME image.
    
    @param  PeiServices - Pointer to pointer to EFI_PEI_SERVICES structure

    @retval  EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
VerifyMe(
  IN CONST EFI_PEI_SERVICES       **PeiServices
  )
{
    EFI_STATUS              Status;    
    EFI_PEI_HOB_POINTERS    HobPointer;
    UINT8                   *RecoveryRomAddress;
    UINTN                   i;
    UINT8*                  MePtr;
    EFI_PHYSICAL_ADDRESS    TempAddress = 0;
    UINTN                   HeaderSize;
    EFI_CAPSULE_HEADER      *FwCapHdr = (EFI_CAPSULE_HEADER*)NULL;
    UINT8                   FindMeFVData = 0;
    UINT32                  CapsuleSize = 0;
    UINT32                  MeOffset;
    UINT32                  BiosGuardMeFwCapSize;
    const UINT32            BiosGuardMeAlignmentHdrSize = BIOSGUARD_ME_ALIGNMENT_SIZE - FV_MEFW_CAPSULE_SIZE;
    UINT32                  BiosGuardMeAlignmentSize = 0;
    EFI_GUID                mMeFwCapsuleFvGuid = {0x9F8B1DEF, 0xB62B, 0x45F3, 0x82, 0x82, 0xBF, 0xD7, 0xEA, 0x19, 0x80, 0x1B};

    DEBUG((DEBUG_INFO," VerifyMe\n"));

    HobPointer.Raw = GetHobList ();
    while ( (HobPointer.Raw = GetNextHob (EFI_HOB_TYPE_UEFI_CAPSULE, HobPointer.Raw)) != NULL ) {    
        FwCapHdr = (EFI_CAPSULE_HEADER*)((UINTN)HobPointer.Capsule->BaseAddress);

        CapsuleSize = (UINT32)HobPointer.Capsule->Length;
        RecoveryRomAddress = (UINT8*)FwCapHdr;
        HeaderSize = ((APTIO_FW_CAPSULE_HEADER*)RecoveryRomAddress)->CapHdr.HeaderSize;
        BiosGuardMeFwCapSize = ((APTIO_FW_CAPSULE_HEADER *)(RecoveryRomAddress + FLASH_SIZE + HeaderSize))->CapHdr.CapsuleImageSize - ((APTIO_FW_CAPSULE_HEADER *)(RecoveryRomAddress + FLASH_SIZE + HeaderSize))->RomImageOffset;
        BiosGuardMeAlignmentSize = BiosGuardMeFwCapSize + BiosGuardMeAlignmentHdrSize;
        DEBUG((DEBUG_INFO," Capsule Length: %x\n", CapsuleSize));
        DEBUG((DEBUG_INFO," Capsule HeaderSize: %x\n", HeaderSize));
        DEBUG((DEBUG_INFO," BiosGuardMeFwCapSize: %x\n",BiosGuardMeFwCapSize));
        DEBUG((DEBUG_INFO," BiosGuardMeAlignmentSize: %x\n",BiosGuardMeAlignmentSize));
        if (FLASH_SIZE > (CapsuleSize - HeaderSize)){
            HobPointer.Raw = GET_NEXT_HOB (HobPointer);            
            continue;
        }
        for (i = FLASH_SIZE; i < CapsuleSize; i+=16) {
            if( ((EFI_FIRMWARE_VOLUME_HEADER*)(RecoveryRomAddress + \
                            i))->Signature != EFI_FVH_SIGNATURE ) continue;
            if( !CompareMem( (UINT8*)RecoveryRomAddress + i + ((EFI_FIRMWARE_VOLUME_HEADER*)(RecoveryRomAddress + i))->ExtHeaderOffset, &mMeFwCapsuleFvGuid, sizeof(EFI_GUID)) ) {
                // DEBUG((DEBUG_INFO," ((EFI_FIRMWARE_VOLUME_HEADER*)(RecoveryRomAddress + i))->ExtHeaderOffset:%x\n",((EFI_FIRMWARE_VOLUME_HEADER*)(RecoveryRomAddress + i))->ExtHeaderOffset));
                FindMeFVData = 1;
                MeOffset = i - HeaderSize;
                DEBUG((DEBUG_INFO," Find the MeFwCapusleFv Guid!!!\n"));
                DEBUG((DEBUG_INFO," MeOffset: %x\n",MeOffset));
                break;
            }
            i += (UINT32)(((EFI_FIRMWARE_VOLUME_HEADER*)(RecoveryRomAddress + i))->FvLength - 16);
        }
        if (FindMeFVData)
            break;
        HobPointer.Raw = GET_NEXT_HOB (HobPointer);
    }
    if (FindMeFVData) {
        MePtr = (UINT8 *)((EFI_PHYSICAL_ADDRESS)RecoveryRomAddress + MeOffset);
        Status = VerifyMeImage(PeiServices, (EFI_PHYSICAL_ADDRESS)RecoveryRomAddress + MeOffset, CapsuleSize);
        DEBUG ((DEBUG_INFO, "Verify ME Image Status(%r)\n", Status));
        if (EFI_ERROR(Status)) {            
            for (i = 0; i < 0x100; i++) {
                *MePtr = 0xFF;
                MePtr++;
            }
            return Status;
        }
        if (BiosGuardMeAlignmentSize != 0) {
            Status = PeiServicesAllocatePages (EfiBootServicesData, EFI_SIZE_TO_PAGES (BiosGuardMeAlignmentSize), &TempAddress);
            if ( EFI_ERROR( Status ) ) {
                ASSERT_EFI_ERROR (Status);
                return Status;
            }
            MePtr = (UINT8 *)((EFI_PHYSICAL_ADDRESS)RecoveryRomAddress + MeOffset + ((APTIO_FW_CAPSULE_HEADER *)(RecoveryRomAddress + MeOffset))->RomImageOffset);
            CopyMem((UINT8*)TempAddress, MePtr, BiosGuardMeAlignmentSize);
            MePtr = (UINT8 *)((EFI_PHYSICAL_ADDRESS)RecoveryRomAddress + MeOffset);
            CopyMem(MePtr, (UINT8*)TempAddress, BiosGuardMeAlignmentSize);
        }
    }

    return EFI_SUCCESS;
}
#endif

/**    
    Function to read FW Cap Sig data from Ffs.
    
    @param  pCapsule - pointer to data buffer to read from.
    @param  pFfsData - pointer to output buffer.

    @retval  EFI_SUCCESS - EFI_SUCCESS if Capsule Hdr with Signature is retrieved.
**/
EFI_STATUS
BiosGuardFindCapHdrFFS (
    IN  VOID    *pCapsule,
    OUT UINT8   **pFfsData
)
{
    UINT32                          Signature;
    UINT32                          *SearchPointer;
    AMI_FFS_COMMON_SECTION_HEADER   *FileSection;
    APTIO_FW_CAPSULE_HEADER         *pFwCapHdr;

    if (pCapsule == NULL) return EFI_INVALID_PARAMETER;

    SearchPointer = (UINT32 *)((UINT8 *)pCapsule - sizeof(AMI_FFS_COMMON_SECTION_HEADER) + FLASH_SIZE);
    Signature = FwCapFfsGuid.Data1;

    do {
        if ( *SearchPointer == Signature ) {
            FileSection = (AMI_FFS_COMMON_SECTION_HEADER *)SearchPointer;
            if ( CompareGuid(&FwCapFfsGuid, &(FileSection->FfsHdr.Name)) && CompareGuid(&FwCapSectionGuid, &(FileSection->SectionGuid)) ) {
                pFwCapHdr = (APTIO_FW_CAPSULE_HEADER*)(FileSection->FwCapHdr);
                // just a sanity check - Cap Size must match the Section size
                if(((UINT32)(FFS_FILE_SIZE (&FileSection->FfsHdr)) & 0xffffff) >= pFwCapHdr->CapHdr.HeaderSize + sizeof(AMI_FFS_COMMON_SECTION_HEADER) &&
                        CompareGuid((EFI_GUID*)&pFwCapHdr->CapHdr.CapsuleGuid, &FWCapsuleGuid)) {
                    *pFfsData = (UINT8*)pFwCapHdr;
                    return EFI_SUCCESS;
                }
            }
        }
    } while ( SearchPointer-- != pCapsule );

    return EFI_NOT_FOUND;
}

/**    
    When verify capsule image signature fail, set CapsuleImageSize to 0xFFFFFFFF
    to let VerifyFwImage() to return EFI_SECURITY_VIOLATION
    
    @param  PeiServices Pointer to pointer to EFI_PEI_SERVICES structure
    
**/
VOID CancelFlashUpdate(
  IN CONST EFI_PEI_SERVICES       **PeiServices
  )
{
    EFI_PEI_HOB_POINTERS    HobPointer;
    EFI_CAPSULE_HEADER      *BiosGuardCapsuleHeader;
    EFI_PHYSICAL_ADDRESS    CapsuleAddress;
    APTIO_FW_CAPSULE_HEADER *FWCapsuleHdr;
    //EFI_GUID                EraseGuid = { 0xFFFFFFFF, 0xFFFF, 0xFFFF, {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }};
    
    HobPointer.Raw = GetHobList ();
    while ( (HobPointer.Raw = GetNextHob (EFI_HOB_TYPE_UEFI_CAPSULE, HobPointer.Raw)) != NULL ) {
        BiosGuardCapsuleHeader = (EFI_CAPSULE_HEADER*)((UINTN)HobPointer.Capsule->BaseAddress);
        //CopyMem(&BiosGuardCapsuleHeader->CapsuleGuid, &EraseGuid, sizeof(EFI_GUID));
        CapsuleAddress = HobPointer.Capsule->BaseAddress + (EFI_PHYSICAL_ADDRESS)BiosGuardCapsuleHeader->HeaderSize;
        
        if(CompareGuid((EFI_GUID*)&BiosGuardCapsuleHeader->CapsuleGuid, &FWCapsuleGuid)) {
            FWCapsuleHdr = (APTIO_FW_CAPSULE_HEADER *)BiosGuardCapsuleHeader;
        } else {
            if (EFI_ERROR(BiosGuardFindCapHdrFFS((VOID *)(UINTN)(CapsuleAddress), (UINT8**)&FWCapsuleHdr))) {
                HobPointer.Raw = GET_NEXT_HOB (HobPointer);
                continue;
            }
        }
        
        // Let VerifyFwImage() to return EFI_SECURITY_VIOLATION
        FWCapsuleHdr->CapHdr.CapsuleImageSize = 0xFFFFFFFF;        
        HobPointer.Raw = GET_NEXT_HOB (HobPointer);
    }
}

/**    
    This function verify BiosGuard capsule image signature.
    
    @param  PeiServices Pointer to pointer to EFI_PEI_SERVICES structure

    @retval  EFI_SUCCESS - BiosGuard capsule image signature verify pass.
**/
EFI_STATUS
EFIAPI
BiosGuardVerifyCapsule(
  IN CONST EFI_PEI_SERVICES       **PeiServices
  )
{
    EFI_STATUS              Status;    
    EFI_GUID                BiosGuardRecoveryImageHobGuid = AMI_BIOSGUARD_RECOVERY_IMAGE_HOB_GUID;
    RECOVERY_IMAGE_HOB      *RecoveryHob = NULL;
    EFI_HOB_GENERIC_HEADER  *Hobs = NULL;
    UINT32                  ImageSize = 0;
    
    Status = (*PeiServices)->GetHobList(PeiServices, (VOID**)&Hobs);
    if(EFI_ERROR(Status))
        return Status;

    RecoveryHob = GetNextGuidHob(&BiosGuardRecoveryImageHobGuid, (VOID*)Hobs);
    if(RecoveryHob == NULL) {
        return EFI_NOT_FOUND;
    }
    
    DEBUG((DEBUG_INFO, "RecoveryHob->ImageSize = %x\n", RecoveryHob->ImageSize));
    ImageSize = RecoveryHob->ImageSize;
    
    if (ImageSize == 0) {
        DEBUG((DEBUG_ERROR, "BiosGuardVerifyCapsule : ImageSize can not be zero.\n"));
        CancelFlashUpdate(PeiServices);
        return EFI_INVALID_PARAMETER;
    }
    
    Status = AmiBiosGuardVerifiyBiosImage((EFI_PEI_SERVICES **)PeiServices, RecoveryHob->Address, ImageSize);
    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_ERROR, "Verify BIOS image fail(%r)\n", Status));
        CancelFlashUpdate(PeiServices);
    }
    DEBUG((DEBUG_ERROR, "AmiBiosGuardVerifiyBiosImage(%r)\n", Status));
    return Status;
}

/** 
    This is the entry point of the BiosGuardVerifyRomImage driver.

    @param FileHandle  Handle of this PEIM
    @param PeiServices Pointer to pointer to EFI_PEI_SERVICES structure

    @retval EFI_STATUS

**/
EFI_STATUS
EFIAPI
BiosGuardVerifyRomImageEntry (
    IN       EFI_PEI_FILE_HANDLE  FileHandle,
    IN CONST EFI_PEI_SERVICES     **PeiServices
)
{
    EFI_STATUS                       Status;
    EFI_BOOT_MODE                    BootMode;
    
    Status = PeiServicesGetBootMode (&BootMode);
    if ( EFI_ERROR( Status ) ) {
        DEBUG ((DEBUG_ERROR, "[BootGuardPei.c] Get Boot Mode is fail\n"));
        return   Status;
    }
    
    if ( PcdGet8 (PcdAmiBiosGuard) == 1 && BootMode == BOOT_ON_FLASH_UPDATE) {
        BiosGuardVerifyCapsule(PeiServices);
#if defined(BIOS_GUARD_MEUD_SUPPORT) && (BIOS_GUARD_MEUD_SUPPORT == 1)
        VerifyMe(PeiServices);
#endif
    }

    return Status;
}
