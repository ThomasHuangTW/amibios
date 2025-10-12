//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file BiosGuardSecSMIFlash.c
    This file contains code for Bios Guard SMM

**/

#include <Token.h>
#include <Library/BaseLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/UefiLib.h>
#include <Library/IoLib.h>
#include <Library/DebugLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/SmmServicesTableLib.h>
#include <Library/PrintLib.h>
#include <Protocol/SmmSxDispatch2.h>
#include <Protocol/SmmVariable.h>
#include <Protocol/SecSmiFlash.h>
#include <Library/AmiBufferValidationLib.h>
#include <Guid/CapsuleVendor.h>
#include <Protocol/AmiDigitalSignature.h>
#include <AmiBiosGuardHeader.h>
#include <Library/HobLib.h>
#include <AmiBiosGuard.h>
#include <BiosGuardNvs.h>
#include <Protocol/AmiBiosGuardProtocol.h>
#include <Library/AmiBiosGuardVerifyOemBinLib.h>
#include <Library/AmiBiosGuardMiscLib.h>
#include <Library/AmiBiosGuardBaseLib.h>
#include <Guid/AmiGlobalVariable.h>
#include "AmiCertificate.h"
#include <Fid.h>
#include <Library/CryptLib.h>

//
//  GUID
//
static EFI_GUID     gAmiBiosGuardSecSmiFlashProtocolGuid = AMI_BIOSGUARD_SEC_SMI_FLASH_PROTOCOL_GUID;
EFI_GUID            BiosGuardCapsuleGuid = BIOS_GUARD_CAPSULE_GUID;
EFI_GUID            BiosGuardRecoveryGuid = BIOS_GUARD_RECOVERY_GUID;
EFI_GUID            BiosGuardCapsuleVariableGuid = BIOS_GUARD_CAPSULE_VARIABLE_GUID;
EFI_GUID            gAmiBiosGuardCommunicationGuid = AMI_BIOSGUARD_COMMUNICATION_GUID;
extern EFI_GUID     gEfiCapsuleVendorGuid;
EFI_GUID gPRKeyGuid             = PR_KEY_GUID;

#ifndef EFI_SMM_RUNTIME_SERVICES_TABLE_GUID
#define EFI_SMM_RUNTIME_SERVICES_TABLE_GUID \
    { 0x395c33fe, 0x287f, 0x413e, { 0xa0, 0x55, 0x80, 0x88, 0xc0, 0xe1, 0xd4, 0x3e } }
#endif

//
//  Global Variable
//
static EFI_PHYSICAL_ADDRESS gBiosGuardFwCapsuleBuffer = 0;
UINT32                      gBiosGuardFwCapsuleSize = 0; 
UINT32                      gBiosguardFwCapMaxSize = 0;
static EFI_PHYSICAL_ADDRESS gpFwBiosGuardCapsuleMailbox = 0;
static EFI_PHYSICAL_ADDRESS gpFwBiosGuardHeader = 0;
UINT32                      gpFwBiosGuardHeaderSize = 0;
static UINTN                gpFwBiosGuardCapsuleMailboxSize = 0;
static CHAR16               gCapsuleNameBuffer[30];
EFI_CAPSULE_HEADER          *gBiosGuardCapsuleHdr;
EFI_SMM_VARIABLE_PROTOCOL   *mSmmVariable;
UINT8                       *BiosGuardPubKeyHash256Val;
static EFI_PHYSICAL_ADDRESS gBiosImageBuffer = 0;
static AMI_BIOS_GUARD_RECOVERY gApRecoveryAddress = {SIGNATURE_64('_', 'A', 'M', 'I', 'B', 'S', 'G', 'D'),0,0,0};

#ifdef FWCAPSULE_IMAGE_SIZE
#if FWCAPSULE_IMAGE_SIZE < FLASH_SIZE
#error FwCapsule buffer is too small
#endif
UINTN gBGFwCapMaxSize = FWCAPSULE_IMAGE_SIZE;
#else
UINTN gBGFwCapMaxSize = FLASH_SIZE;
#endif

typedef struct {
    UINT64    BiosGuardMemAddress;
    UINT32    BiosGuardMemSize;
    UINT16    BiosGuardIoTrapAddress;
    UINT64    BgupCertificate;
} BIOS_GUARD_INFO;

BIOS_GUARD_INFO             BiosGuardInfo = {0,0,0,0};

CRYPT_HANDLE      gpPubKeyHndl;
EFI_SHA256_HASH  *gHashTbl = NULL;
UINT8             AmiBGFlashWearOutProtection = FALSE;

//
//  Function Declaration
//
AMI_DIGITAL_SIGNATURE_PROTOCOL *gAmiSig;

EFI_STATUS
GetBiosGuardOderList (
    IN EFI_PHYSICAL_ADDRESS OrgBiosAddress,
    IN OUT AMI_BIOS_GUARD_AREA   *pFuncBlock
);

VOID
PlatformBiosGuardNvsUpdate (
    AMI_BIOS_GUARD_NVS_AREA  *AmiBiosGuardNvsArea
);

EFI_STATUS 
EFIAPI
LoadBiosGuardFwImage(
    IN OUT FUNC_BLOCK   *pFuncBlock
);

EFI_STATUS 
EFIAPI
SetBiosGuardFlUpdMethod(
    IN OUT FUNC_FLASH_SESSION_BLOCK  *pSessionBlock
);

EFI_STATUS 
EFIAPI
CheckMeStateDisable(
    VOID
);

EFI_STATUS 
EFIAPI
BiosGuardWriteFlash(
    IN OUT PUP_SECTIONINFO   *pFuncBlock
);

EFI_STATUS 
EFIAPI
BiosGuardStatusInfo(
    IN OUT AMI_BIOS_GUARD_AREA   *pFuncBlock
);

AMI_BIOSGUARD_SEC_SMI_FLASH_PROTOCOL    BiosGuardSecSmiFlash = {
    LoadBiosGuardFwImage,
    SetBiosGuardFlUpdMethod,
    CheckMeStateDisable,
    BiosGuardWriteFlash,
    BiosGuardStatusInfo
};

#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1
EFI_STATUS CapsuleValidate (
    IN OUT UINT8     **pFwCapsule,
    IN OUT APTIO_FW_CAPSULE_HEADER     **pFwCapsuleHdr
);
#endif //#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1
#if BIOSGUARD_FLASH_CONTROL_SUPPORT == 1
VOID UpdateFlashRegionAccess(EFI_PHYSICAL_ADDRESS Address, IN OUT AMI_BIOS_GUARD_AREA   *pFuncBlock);
#endif //#if BIOSGUARD_FLASH_CONTROL_SUPPORT == 1

#if defined(BIOSGUARD_UPDATE_HOOK_SUPPORT) && BIOSGUARD_UPDATE_HOOK_SUPPORT == 1
VOID BiosGuardFlashUpdateHook(
    IN BOOLEAN              StatusFlag,
    IN EFI_PHYSICAL_ADDRESS Address,
    IN PUP_SECTIONINFO   *pFuncBlock);
#endif //#if BIOSGUARD_UPDATE_HOOK_SUPPORT == 1

EFI_STATUS HashFwRomMapImage (
    IN APTIO_FW_CAPSULE_HEADER  *FWCapsuleHdr,
    IN UINT8                    *Payload,
    IN UINTN                     RomSize,
    IN EFI_GUID                 *HashAlgorithm,
    IN OUT UINT8                *HashDB
);

static EFI_PHYSICAL_ADDRESS gBiosGuardReOrgImageBuffer = 0;

/**    
    Swap byte reverse.

    @param Key - pointer to the public key
    
    @retval  EFI_SUCCESS - Set Capsule Update EFI Variable success.
**/
VOID SwapByteReverse(
    UINT8           *Key
)
{
    UINTN       unKeySize = 0x100;
    UINTN       unIdx, unLastOfst;
    UINT8       u8TmpVal;

    for( unIdx=0, unLastOfst=0xff; unIdx < unKeySize/2; ++unIdx, --unLastOfst ) {
        u8TmpVal = Key[unIdx];
        Key[unIdx] = Key[unLastOfst];
        Key[unLastOfst] = u8TmpVal;
    }
}

/**    
    Verify Image hash value with signature.

    @param Pubkey - pointer to the public key
    @param unTpmPubKeySize - size of the public key
    @param messageHash - verify Image hash
    @param SignValue - pointer to the signature
    @param unSignSize - size of the signature

    @retval  EFI_SUCCESS - Set Capsule Update EFI Variable success.
**/
EFI_STATUS BIOS_Verify256(
    UINT8           *Pubkey,
    UINTN           unTpmPubKeySize,
    UINT8           *messageHash,
    UINT8           *SignValue,
    UINTN           unSignSize
)
{
    EFI_STATUS              Status = EFI_SUCCESS;
    UINT8                   *pDecData;
    UINTN                   pDecDataSize = 0x100;
    struct crypto_rsa_key*  pPubKey;
    const UINT32            expE = 0x10001;
    UINT8                   *pPubkey = NULL;
    UINTN                   PubKeySize = 0x100;
    UINT8                   *pEncData;
    UINTN                   unEncDataSize;

    Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, pDecDataSize, (VOID **)&pPubkey);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) return Status;

    CopyMem( pPubkey, Pubkey, PubKeySize );
    
    SwapByteReverse( pPubkey );

    Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, pDecDataSize, (VOID **)&pDecData);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) return Status;
    ResetCRmm();

    pEncData = SignValue;
    unEncDataSize = unSignSize;

    pPubKey = crypto_import_rsa2048_public_key( pPubkey, PubKeySize, (UINT8*)&expE, 3);
    Status = crypto_rsa_exptmod( (UINT8*)pEncData, unEncDataSize, pDecData, &pDecDataSize, pPubKey, 0);
    if (EFI_ERROR(Status)) {
        goto Verify_RSASSAPKCS1v15_SHA1_end;
    }

    // Compare the Hash and Sign Hash
    if( 0 == CompareMem( &pDecData[0x100-SHA256_DIGEST_SIZE], messageHash, SHA256_DIGEST_SIZE) ) {
        Status = EFI_SUCCESS;
    } else {
        Status = EFI_UNSUPPORTED;
    }

Verify_RSASSAPKCS1v15_SHA1_end:
    //
    // security concern need to clear the key data.
    //

    if( pDecData ) {
        SetMem(pDecData, pDecDataSize, 0xff);
        gSmst->SmmFreePool(pDecData);
    }

    if( pPubkey ) {
        SetMem(pPubkey, PubKeySize, 0xff);
        gSmst->SmmFreePool(pPubkey);
    }

    return Status;
}

#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1
/**    
    This function is use to verify FW     
    @param FlashOpType - FlashOpType
    @retval  EFI_SUCCESS - Verify FW pass.
**/
EFI_STATUS 
BiosGuardCapsuleValidate (UINT8 FlashOpType)
{
    EFI_STATUS                      Status = EFI_SUCCESS;
    UINT32                          CurrentBGUPAddress = 0;
    APTIO_FW_CAPSULE_HEADER         *FWCapsuleHdr;
    UINT32                          BiosOffset;
    EFI_GUID                        FWCapsuleGuid = APTIO_FW_CAPSULE_GUID;
    
    switch (*(UINT8*)(gBiosGuardFwCapsuleBuffer + 0x10)) {
        case BiosGuardUpdateImageFull:
            BiosOffset = AmiGetBiosGuardStartAddress();
            break;
        case BiosGuardUpdateImageBios:
        case BiosGuardUpdateImageBiosMe:
        case BiosGuardUpdateImageBiosMeEc:
        case BiosGuardUpdateImageBiosEc:
            BiosOffset = 0;
            break;
        case BiosGuardUpdateBiosGuardBin:
            return EFI_SUCCESS;
        default:
            switch (gBiosGuardFwCapsuleSize) {
                case BIOSGUARD_RECOVERY_IMAGE_SIZE:
                    BiosOffset = AmiGetBiosGuardStartAddress();             
                    break;
                default:
                    BiosOffset = 0;
                    break;
            }
            break;
    }

    // Re-Org BIOS image.
    if (FWCAPSULE_FILE_FORMAT){
        Status = AmiBiosGuardReOrgnizeRomImageBios(gBiosGuardFwCapsuleBuffer, (gBiosImageBuffer + FWCAPSULE_MAX_HDR_SIZE), gBiosGuardFwCapsuleSize, &CurrentBGUPAddress, BiosOffset);
        if(EFI_ERROR(Status)) { 
            return Status;
        }
        FWCapsuleHdr = (APTIO_FW_CAPSULE_HEADER*)(gBiosGuardFwCapsuleBuffer + gBiosGuardFwCapsuleSize - FWCAPSULE_IMAGE_ALLIGN - SIGNATURE_SIZE);
        if(!CompareGuid((EFI_GUID*)&FWCapsuleHdr->CapHdr.CapsuleGuid, &FWCapsuleGuid)){
            FWCapsuleHdr = (APTIO_FW_CAPSULE_HEADER*)(gBiosGuardFwCapsuleBuffer + gBiosGuardFwCapsuleSize - FWCAPSULE_IMAGE_ALLIGN - FWCAPSULE_IMAGE_ALLIGN);
        }
        CopyMem ((UINT8*)gBiosImageBuffer, FWCapsuleHdr, FWCAPSULE_MAX_HDR_SIZE);
    }
    else{
        Status = AmiBiosGuardReOrgnizeRomImageBios(gBiosGuardFwCapsuleBuffer, gBiosImageBuffer, gBiosGuardFwCapsuleSize, &CurrentBGUPAddress, BiosOffset);
        if(EFI_ERROR(Status)) { 
            return Status;
        }
    }
    
    Status = CapsuleValidate((UINT8**)&(gBiosImageBuffer), &FWCapsuleHdr);
    if(EFI_ERROR(Status)) { 
    // In case of a Capsule update, a physically present user may override a
    // roll-back protection block on the Recovery Setup page after the FW reset on Capsule update flow
        if (Status == EFI_INCOMPATIBLE_VERSION && 
            FlashOpType == FlCapsule)
            Status = EFI_SUCCESS;
    }
    return Status;
}
#endif //#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1

#if defined(SHA256_FULL_IMAGE_WAY) && SHA256_FULL_IMAGE_WAY == 2
/**    
    This function is use to verify whole Image    

    @retval  EFI_SUCCESS - Image is verify pass.
**/
EFI_STATUS 
VerifyBiosGuardImage (VOID)
{
    EFI_STATUS                      Status = EFI_SUCCESS;
    UINT8                           *Pubkey;
    UINT32                          AmiBiosGuardHeaderLength = 0;
    BGUP_HEADER                     *BgupHdr;
    VOID                            *BiosGuardSha256Context;
    UINTN                           BiosGuardHashDataSize = 0;
    UINT8                           BiosGuardHash256Val[64];
    APTIO_FW_CAPSULE_HEADER         *FWCapsuleHdr;
    EFI_GUID                        FWCapsuleGuid = APTIO_FW_CAPSULE_GUID;
    UINT8                           *SingData;

    FWCapsuleHdr = (APTIO_FW_CAPSULE_HEADER*)(gBiosGuardFwCapsuleBuffer + gBiosGuardFwCapsuleSize - FWCAPSULE_IMAGE_ALLIGN);

    AmiBiosGuardHeaderLength = *(UINT32*)gBiosGuardFwCapsuleBuffer;
    BgupHdr = (BGUP_HEADER*)(gBiosGuardFwCapsuleBuffer + AmiBiosGuardHeaderLength);
    AmiBiosGuardHeaderLength += (BgupHdr->ScriptSectionSize + sizeof(BGUP_HEADER) + BgupHdr->DataSectionSize);    
    Pubkey = (UINT8 *)(gBiosGuardFwCapsuleBuffer + AmiBiosGuardHeaderLength + 8);
    
    BiosGuardHashDataSize = Sha256GetContextSize ();    
    Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, BiosGuardHashDataSize, &BiosGuardSha256Context);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR (Status)) {
        return Status;
    }
    
    // Get the hash value of the public key
    Sha256Init (BiosGuardSha256Context);
    Sha256Update (BiosGuardSha256Context, (VOID *)Pubkey, VKEYMOD_SIZE + VKEYEXP_SIZE);
    Sha256Final (BiosGuardSha256Context,  BiosGuardHash256Val);
    
    // Verify BiosGuard public key
    if( CompareMem( BiosGuardHash256Val, BiosGuardPubKeyHash256Val, SHA256_DIGEST_SIZE) ) {
        DEBUG((DEBUG_ERROR, "Error! Invalid key.\n"));
        return EFI_ABORTED;
    }

// verify Capsule Mailbox points to FW_CAPSULE hdr
    if(CompareGuid((EFI_GUID*)&FWCapsuleHdr->CapHdr.CapsuleGuid, &FWCapsuleGuid))
    {
        DEBUG((DEBUG_INFO,"Find FW_CAPSULE HDR\n"));
        Status = HashFwRomMapImage(FWCapsuleHdr, (VOID *)gBiosGuardFwCapsuleBuffer, gBiosGuardFwCapsuleSize - FWCAPSULE_IMAGE_ALLIGN, &gEfiHashAlgorithmSha256Guid, BiosGuardHash256Val);
        if (EFI_ERROR(Status)) return Status;
        SingData = (void*)FWCapsuleHdr->FWCert.SignCert.CertData.Signature;
    } else {
        // Get the hash value of the image
        DEBUG((DEBUG_INFO,"Find SHA256 FullImage Hash\n"));
        Sha256Init (BiosGuardSha256Context);
        Sha256Update (BiosGuardSha256Context, (VOID *)gBiosGuardFwCapsuleBuffer, gBiosGuardFwCapsuleSize - SIGNATURE_SIZE);
        Sha256Final (BiosGuardSha256Context,  BiosGuardHash256Val);

        SingData = (UINT8 *)(gBiosGuardFwCapsuleBuffer + gBiosGuardFwCapsuleSize - SIGNATURE_SIZE);
    }

    // Verify Image
    Status = BIOS_Verify256(Pubkey, VKEYMOD_SIZE, BiosGuardHash256Val, SingData, SIGNATURE_SIZE);
    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_ERROR, "Error! Image verify fail.\n"));
        return EFI_ABORTED;
    }
    
    gSmst->SmmFreePool(BiosGuardSha256Context);
    
    return EFI_SUCCESS;
}
#else
EFI_STATUS 
VerifyBiosGuardImage (VOID)
{
    return EFI_SUCCESS;
}
#endif //#if defined(SHA256_FULL_IMAGE_WAY) && SHA256_FULL_IMAGE_WAY == 2
/**
 * Capsule NVRAM variables are owned by either the runtime Capsule Update service 
 * or by this driver. Each service must not override previously created instances 
 * of the variable and create a new one with n+1 index
    @param VOID

    @retval  CHAR16 
 */
CHAR16* GetLastFwCapsuleVariable()
{
    EFI_STATUS Status = EFI_SUCCESS;
    UINTN Index = 0;
    EFI_PHYSICAL_ADDRESS    IoData=0;
    UINTN                   Size;

    UnicodeSPrint(gCapsuleNameBuffer, sizeof(gCapsuleNameBuffer), L"%s", EFI_CAPSULE_VARIABLE_NAME);
    // get any NVRAM variable of the format L"CapsuleUpdateDataN" where N is an integer
    while(!EFI_ERROR(Status)) {
        if(Index > 0 )
            UnicodeSPrint(gCapsuleNameBuffer, sizeof(gCapsuleNameBuffer), L"%s%d", EFI_CAPSULE_VARIABLE_NAME, Index);
        Size = sizeof(EFI_PHYSICAL_ADDRESS);
        Status = mSmmVariable->SmmGetVariable( gCapsuleNameBuffer, &gEfiCapsuleVendorGuid,
                                    NULL,
                                    &Size, 
                                    &IoData);
        DEBUG((DEBUG_INFO, "Get '%S' %r, %lX\n", gCapsuleNameBuffer, Status, IoData));
        if(!EFI_ERROR(Status) && 
           (IoData == gpFwBiosGuardCapsuleMailbox && 
            !EFI_ERROR(AmiValidateSmramBuffer((VOID*)IoData, gpFwBiosGuardCapsuleMailboxSize)))
        ) {
            break;
        }
        Index++;
    }

    return gCapsuleNameBuffer;
}

/**    
    This function prepares Capsule Update EFI Variable

    @param pSessionBlock

    @retval  EFI_SUCCESS - Set Capsule Update EFI Variable success.
**/
EFI_STATUS 
UpdateCapsule (
    IN FUNC_FLASH_SESSION_BLOCK *pSessionBlock
)
{
    EFI_STATUS                      Status;
    EFI_CAPSULE_BLOCK_DESCRIPTOR    *pCapsuleMailboxPtr;
    UINT32                          Attributes;
    CHAR16                          *EfiFwCapsuleVarName;

    pCapsuleMailboxPtr = (EFI_CAPSULE_BLOCK_DESCRIPTOR*)(UINTN)gpFwBiosGuardCapsuleMailbox;
    
    // Initial gBiosGuardCapsuleHdr
    CopyGuid(&gBiosGuardCapsuleHdr->CapsuleGuid, &BiosGuardCapsuleGuid);
    gBiosGuardCapsuleHdr->HeaderSize = sizeof(EFI_CAPSULE_HEADER);
    gBiosGuardCapsuleHdr->CapsuleImageSize = gBiosGuardFwCapsuleSize + sizeof(EFI_CAPSULE_HEADER);
    gBiosGuardCapsuleHdr->Flags = CAPSULE_FLAGS_PERSIST_ACROSS_RESET;

    pCapsuleMailboxPtr[0].Length = gBiosGuardCapsuleHdr->HeaderSize;
    pCapsuleMailboxPtr[0].Union.DataBlock = (EFI_PHYSICAL_ADDRESS)(UINTN)gBiosGuardCapsuleHdr;
    
    pCapsuleMailboxPtr[1].Length = gBiosGuardFwCapsuleSize;
    pCapsuleMailboxPtr[1].Union.DataBlock = (EFI_PHYSICAL_ADDRESS)(UINTN)gBiosGuardFwCapsuleBuffer;
    
    pCapsuleMailboxPtr[2].Length = 0;
    pCapsuleMailboxPtr[2].Union.DataBlock = 0;

    EfiFwCapsuleVarName = GetLastFwCapsuleVariable();
    Attributes = EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_RUNTIME_ACCESS | EFI_VARIABLE_BOOTSERVICE_ACCESS;

    //Clear old Capsule Update EFI Variable
    mSmmVariable->SmmSetVariable( EfiFwCapsuleVarName, &gEfiCapsuleVendorGuid, 0, 0, NULL);

    //Set Capsule Update EFI Variable
    Status = mSmmVariable->SmmSetVariable( EfiFwCapsuleVarName, 
                                           &gEfiCapsuleVendorGuid, 
                                           Attributes, 
                                           sizeof(EFI_PHYSICAL_ADDRESS), 
                                           (VOID*)&gpFwBiosGuardCapsuleMailbox);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) {
        return Status;
    }

    gApRecoveryAddress.ReoveryMode = BiosGuardCapsuleMode;
    gApRecoveryAddress.ReoveryAddress = (UINT32)gpFwBiosGuardCapsuleMailbox;
    
    return Status;
}

/**    
    This function save update Bios Image to gBiosGuardFwCapsuleBuffer

    @param pFuncBlock

    @retval  EFI_SUCCESS - Load image success.
    @retval  EFI_DEVICE_ERROR - Load image fail.
**/
EFI_STATUS
EFIAPI
LoadBiosGuardFwImage(
    IN OUT FUNC_BLOCK   *pFuncBlock
)
{
    FUNC_BLOCK  FuncBlock;

#if BIOS_GUARD_DEBUG_MODE
    DEBUG((DEBUG_INFO, "LoadBiosGuardFwImage enter\n"));
#endif    
    
    if(gBiosGuardFwCapsuleBuffer == 0 || pFuncBlock == NULL)
        return EFI_DEVICE_ERROR;
    
#if BIOS_GUARD_DEBUG_MODE    
    DEBUG((DEBUG_INFO,"BiosGuard SecSMI. LoadImage at %lX, Size is 0x%X\n",(UINTN)gBiosGuardFwCapsuleBuffer + pFuncBlock->BlockAddr, pFuncBlock->BlockSize));
#endif    
    if(EFI_ERROR(AmiValidateMemoryBuffer(pFuncBlock, sizeof(FUNC_BLOCK))))
        return EFI_DEVICE_ERROR;
    
    CopyMem((VOID*)&FuncBlock, (VOID*)pFuncBlock, sizeof(FUNC_BLOCK));

    // prevent leaking of the SMM code to the external buffer
    if(EFI_ERROR(AmiValidateMemoryBuffer((VOID*)(FuncBlock.BufAddr), FuncBlock.BlockSize)))
        return EFI_DEVICE_ERROR;

    // assuming the address in 0 based offset in new ROM image
    if(((UINT64)FuncBlock.BlockAddr + FuncBlock.BlockSize) > (UINT64)gBiosguardFwCapMaxSize) {
        DEBUG((DEBUG_INFO, "Error : FuncBlock.BlockAddr + FuncBlock.BlockSize > gBiosguardFwCapMaxSize(%lx)\n", gBiosguardFwCapMaxSize));
        return EFI_DEVICE_ERROR;
    }

    CopyMem((VOID*)((UINTN)gBiosGuardFwCapsuleBuffer + FuncBlock.BlockAddr), 
            (VOID*)FuncBlock.BufAddr, FuncBlock.BlockSize);

    FuncBlock.ErrorCode = (UINT8)CompareMem(
        (VOID*)((UINTN)gBiosGuardFwCapsuleBuffer + FuncBlock.BlockAddr), 
        (VOID*)FuncBlock.BufAddr, FuncBlock.BlockSize)==0?0:1;
    
    gBiosGuardFwCapsuleSize += FuncBlock.BlockSize;

    pFuncBlock->ErrorCode = FuncBlock.ErrorCode;
    return (FuncBlock.ErrorCode == 0) ? EFI_SUCCESS : EFI_DEVICE_ERROR;
    
}

/**    
    This function will set FLASH_UPDATE_VAR

    @param pSessionBlock

    @retval EFI_SUCCESS - FLASH_UPDATE_VAR set success.
    @retval EFI_DEVICE_ERROR - FLASH_UPDATE_VAR set fail.
**/
EFI_STATUS SetFlashUpdateVar (
    IN FUNC_FLASH_SESSION_BLOCK    *pSessionBlock
){
    EFI_STATUS                      Status;
    EFI_GUID                        FlashUpdGuid  = FLASH_UPDATE_GUID;
    UINT32                          Attributes;
    UINTN                           Size;
    UINT32                          CounterHi;

    if (pSessionBlock == NULL) return EFI_INVALID_PARAMETER;

    if(pSessionBlock->FlUpdBlock.FlashOpType == FlRecovery &&
        pSessionBlock->FlUpdBlock.FwImage.AmiRomFileName[0] == 0) {
        return EFI_DEVICE_ERROR;
    }
    
    CounterHi = 0;
    Size = sizeof(UINT32);
// MonotonicCounter is a boot time service, hence the variable may have restricted access in runtime
    if(EFI_ERROR(mSmmVariable->SmmGetVariable(L"MonotonicCounter", &gAmiGlobalVariableGuid,
                  NULL, &Size, &CounterHi))
    ){
        CounterHi=0xffffffff;
    }

    pSessionBlock->FlUpdBlock.MonotonicCounter = CounterHi;

    Attributes = EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS | EFI_VARIABLE_NON_VOLATILE;    
    mSmmVariable->SmmSetVariable ( FLASH_UPDATE_VAR, &FlashUpdGuid, 0, 0, NULL);
    Status = mSmmVariable->SmmSetVariable ( FLASH_UPDATE_VAR,
                                            &FlashUpdGuid,
                                            Attributes,
                                            sizeof(AMI_FLASH_UPDATE_BLOCK),
                                            (VOID*) &pSessionBlock->FlUpdBlock );
    if ( EFI_ERROR(Status) ) {
        ASSERT_EFI_ERROR (Status);
        return EFI_DEVICE_ERROR;
    }
    
    return EFI_SUCCESS;
}

/**    
    This function will set FLASH_UPDATE_VAR

    @param pSessionBlock

    @retval EFI_SUCCESS - FLASH_UPDATE_VAR set success.
    @retval EFI_DEVICE_ERROR - FLASH_UPDATE_VAR set fail.
**/
EFI_STATUS SetBiosGuardFlashUpdateVar (
    IN FUNC_FLASH_SESSION_BLOCK    *pSessionBlock
){
    EFI_STATUS                      Status;
    EFI_CAPSULE_BLOCK_DESCRIPTOR    *pCapsuleMailboxPtr;
    
    if (pSessionBlock == NULL) return EFI_INVALID_PARAMETER;

    Status = SetFlashUpdateVar(pSessionBlock);
    if (EFI_ERROR(Status)) {
        return Status;
    }
    
    // Initial gBiosGuardCapsuleHdr
    CopyGuid(&gBiosGuardCapsuleHdr->CapsuleGuid, &BiosGuardRecoveryGuid);
    gBiosGuardCapsuleHdr->HeaderSize = sizeof(EFI_CAPSULE_HEADER);
    gBiosGuardCapsuleHdr->CapsuleImageSize = 0;
    gBiosGuardCapsuleHdr->Flags = 0;
    
    pCapsuleMailboxPtr = (EFI_CAPSULE_BLOCK_DESCRIPTOR*)(UINTN)gpFwBiosGuardCapsuleMailbox;       
    pCapsuleMailboxPtr[0].Length = gBiosGuardCapsuleHdr->HeaderSize;
    pCapsuleMailboxPtr[0].Union.DataBlock = (EFI_PHYSICAL_ADDRESS)(UINTN)gBiosGuardCapsuleHdr;    
    pCapsuleMailboxPtr[1].Length = 0;
    pCapsuleMailboxPtr[1].Union.DataBlock = 0;    
    
    gApRecoveryAddress.ReoveryMode = BiosGuardRecoveryMode;
    gApRecoveryAddress.ReoveryAddress = (UINT32)gpFwBiosGuardCapsuleMailbox;
    
    return EFI_SUCCESS;
}

/**    
    This function check gBiosGuardFwCapsuleBuffer is AMI BIOS GUARD ROM format or not.
    
    @param  VOID  

    @retval  TRUE  - gBiosGuardFwCapsuleBuffer is AMI BIOS GUARD ROM format.
    @retval  FALSE - gBiosGuardFwCapsuleBuffer is not AMI BIOS GUARD ROM format.
**/
BOOLEAN IsAmiBiosGuardRom(VOID)
{
    UINT8   AmiBiosGuardSign[] = "_AMIPFAT";
    
    if ( CompareMem ( (UINT8 *)(gBiosGuardFwCapsuleBuffer + 8), AmiBiosGuardSign, 8 ) ) {
        return FALSE;
    }
    return TRUE;
}

/**    
    This function set BiosGuard flash update mode(capsule or recovery).
    
    @param  pSessionBlock - 

    @retval  EFI_SUCCESS - set BiosGuard flash update method success
    @retval  EFI_DEVICE_ERROR - set BiosGuard flash update method fail
**/
EFI_STATUS
EFIAPI
SetBiosGuardFlUpdMethod(
    IN OUT FUNC_FLASH_SESSION_BLOCK    *pSessionBlock
)
{
    EFI_STATUS          Status;
    APTIO_FW_CAPSULE_HEADER         *FWCapsuleHdr = NULL;
    FUNC_FLASH_SESSION_BLOCK        SessionBlock;
    VOID                            *Memory = NULL;    
    UINT32                          AmiBiosGuardHeaderLength;
#if BIOS_GUARD_DEBUG_MODE    
    DEBUG((DEBUG_INFO, "SetBiosGuardFlUpdMethod enter\n"));
#endif    
    
    Status = EFI_DEVICE_ERROR;
    
    if(EFI_ERROR(AmiValidateMemoryBuffer(pSessionBlock, sizeof(FUNC_FLASH_SESSION_BLOCK))))
        return Status;

    CopyMem((VOID*)&SessionBlock, (VOID*)pSessionBlock, sizeof(FUNC_FLASH_SESSION_BLOCK));

#if BIOS_GUARD_DEBUG_MODE    
    DEBUG((DEBUG_INFO, "SessionBlock.FlUpdBlock.FlashOpType = %x\n", SessionBlock.FlUpdBlock.FlashOpType));
#endif    
    
    switch(SessionBlock.FlUpdBlock.FlashOpType)
    {
        case FlRuntime:           
        case FlCapsule:
            if(gBiosGuardFwCapsuleBuffer == 0 || gBiosGuardFwCapsuleSize == 0)
                break;
            if (IsAmiBiosGuardRom()) {
                // Copy AmiBGHeader data for return BGT status runtime update information.
                AmiBiosGuardHeaderLength = *(UINT32*)gBiosGuardFwCapsuleBuffer;
                if (AmiBiosGuardHeaderLength == 0){
                    if( gpFwBiosGuardHeader ) {
                        gSmst->SmmFreePool((UINT8*)(UINTN)gpFwBiosGuardHeader);
                    }
                    return EFI_DEVICE_ERROR;
                }
                if (gpFwBiosGuardHeader == 0){
                    gpFwBiosGuardHeaderSize = AmiBiosGuardHeaderLength;
                    Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, AmiBiosGuardHeaderLength, (VOID **)&Memory);
                    if (!EFI_ERROR (Status)) {
                        gpFwBiosGuardHeader = (EFI_PHYSICAL_ADDRESS)(UINTN)Memory;    
                        CopyMem((UINT8*)(UINTN)gpFwBiosGuardHeader,(UINT8*)(UINTN)gBiosGuardFwCapsuleBuffer,AmiBiosGuardHeaderLength);
                    }
                }else{
                    if (gpFwBiosGuardHeaderSize >= AmiBiosGuardHeaderLength){
                        CopyMem((UINT8*)(UINTN)gpFwBiosGuardHeader,(UINT8*)(UINTN)gBiosGuardFwCapsuleBuffer,AmiBiosGuardHeaderLength);
                    }else {
                        if( gpFwBiosGuardHeader ) {
                            gSmst->SmmFreePool((UINT8*)(UINTN)gpFwBiosGuardHeader);
                        }
                        gpFwBiosGuardHeader = 0;
                        gpFwBiosGuardHeaderSize = AmiBiosGuardHeaderLength;
                        Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, AmiBiosGuardHeaderLength, (VOID **)&Memory);
                        if (!EFI_ERROR (Status)) {
                            gpFwBiosGuardHeader = (EFI_PHYSICAL_ADDRESS)(UINTN)Memory;    
                            CopyMem((UINT8*)(UINTN)gpFwBiosGuardHeader,(UINT8*)(UINTN)gBiosGuardFwCapsuleBuffer,AmiBiosGuardHeaderLength);
                        }
                    }
                }
                Status = VerifyBiosGuardImage();
#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1
                DEBUG((DEBUG_INFO, "FlCapsule/FlRuntime VerifyBiosGuardImage (%r)\n", Status));
                if (!EFI_ERROR(Status)) {
                    Status = BiosGuardCapsuleValidate(SessionBlock.FlUpdBlock.FlashOpType);
                    DEBUG((DEBUG_INFO, "CapsuleValidate (%r)\n", Status));
                }
#endif //#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1
                if (!EFI_ERROR(Status) && AmiBiosGuardHeaderLength != 0 && gpFwBiosGuardHeader != 0) {
                    if (CompareMem ((UINT8*)(UINTN)gpFwBiosGuardHeader, (UINT8*)(UINTN)gBiosGuardFwCapsuleBuffer, AmiBiosGuardHeaderLength)){
                        if( gpFwBiosGuardHeader ) {
                            gSmst->SmmFreePool((UINT8*)(UINTN)gpFwBiosGuardHeader);
                        }
                        gpFwBiosGuardHeader = 0;
                        gpFwBiosGuardHeaderSize = 0;
                    }
                }else {
                    if( gpFwBiosGuardHeader ) {
                        gSmst->SmmFreePool((UINT8*)(UINTN)gpFwBiosGuardHeader);
                    }
                    gpFwBiosGuardHeader = 0;
                    gpFwBiosGuardHeaderSize = 0;
                }
            } else {
                Status = VerifiyOemBinImage((UINT8 *)gBiosGuardFwCapsuleBuffer, gBiosGuardFwCapsuleSize);
#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1
                DEBUG((DEBUG_INFO, "FlCapsule/FlRuntime VerifyBiosGuardImage (%r)\n", Status));
                if (!EFI_ERROR(Status)) {
                    CopyMem ((UINT8*)(gBiosGuardReOrgImageBuffer), \
                    (UINT8*)(gBiosGuardFwCapsuleBuffer), gBiosGuardFwCapsuleSize );
                    Status = CapsuleValidate((UINT8**)&(gBiosGuardReOrgImageBuffer), &FWCapsuleHdr);
                    DEBUG((DEBUG_INFO, "CapsuleValidate (%r)\n", Status));
                }
#endif //#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1
            }

            if(SessionBlock.FlUpdBlock.FlashOpType == FlRuntime) {
                gBiosGuardFwCapsuleSize = 0;
                break;
            }

            if (EFI_ERROR(Status)) {
                gBiosGuardFwCapsuleSize = 0;
            } else {
                Status = UpdateCapsule(&SessionBlock);
#if BIOS_GUARD_DEBUG_MODE            
                DEBUG((DEBUG_INFO, "UpdateCapsule (%r)\n", Status));
#endif              
                if (!EFI_ERROR(Status)) {
                    Status = SetFlashUpdateVar(&SessionBlock);
                }
            }
              
            break;
        case FlRecovery:
            Status = SetBiosGuardFlashUpdateVar (&SessionBlock);
#if BIOS_GUARD_DEBUG_MODE            
            DEBUG((DEBUG_INFO, "SetBiosGuardFlashUpdateVar (%r)\n", Status));
#endif            
            break;
        default:
            Status = EFI_DEVICE_ERROR;
    }

    
    // Set Error Status
    if (Status != EFI_SUCCESS) { 
        //SessionBlock.FSHandle  = 0;
        //SessionBlock.ErrorCode = 1;
        return EFI_DEVICE_ERROR;
    }
    
    return EFI_SUCCESS;
}

/**
    This is GetBiosGuardOderList.

    @param IN EFI_PHYSICAL_ADDRESS OrgBiosAddress,
    @param IN OUT AMI_BIOS_GUARD_AREA   *pFuncBlock

    @retval EFI_STATUS
**/
EFI_STATUS
GetBiosGuardOderList (
    IN EFI_PHYSICAL_ADDRESS OrgBiosAddress,
    IN OUT AMI_BIOS_GUARD_AREA   *pFuncBlock
)
{
    EFI_STATUS          Status;
    UINT8       AmiBiosGuardSign[] = "_AMIPFAT";
    UINT8       AmiBiosGuardCon[] = "AMI_BIOS_GUARD_FLASH_CONFIGURATIONSII";
    UINT32      AmiBiosGuardHeaderLength;
    UINT32      AmiBiosGuardConLength;
    UINT8       *RecoveryRomAddress = (UINT8*)(UINTN)OrgBiosAddress;
    UINT32      length = 0;
    UINT8       *string;
    UINT8       *FlashFlowData;
    UINT32      i,j;

    // # 
    // # Proccess the Ami_Pfat_Total_Header_Size
    // # 
    // # typedef struct {
    // # 	UINT32                     Ami_Pfat_Total_Header_Size;    // Byte 0x00 - 0x03
    // # 	UINT32                     Ami_Pfat_Digital_Signature;    // Byte 0x04 - 0x07
    // # 	UINT64                     Ami_Pfat_Header_Signature;     // Byte 0x08 - 0x0F
    // # } AmiPfatUnsignedStructure;

    // # typedef struct {
    // #   AmiPfatUnsignedStructure   AmiPfatUnsignedStruct;         // Byte 0x00 - 0x0F
    // # 	UINT8                      Ami_Pfat_Header_Type;         // Byte 0x10
    // # 	UINT8                      Ami_Pfat_Flash_File[0x1000];   // Byte 0x11 - 0x1011
    // # } AmiPfatHeaderStruct;
    DEBUG((DEBUG_INFO,"GetBiosGuardOderList\n"));
    pFuncBlock->FlashFlowSize = 0x0;

    //
    // Verify AMI BIOS GUARD Header.
    //
    if (CompareMem (RecoveryRomAddress + 8, AmiBiosGuardSign, 8)) return EFI_INVALID_PARAMETER;
    AmiBiosGuardHeaderLength = *(UINT32*)RecoveryRomAddress;
    DEBUG((DEBUG_INFO,"AmiBiosGuardHeaderLength:%x\n",AmiBiosGuardHeaderLength));

    //
    // Verify AMI BIOS GUARD CONFIGURATIONII data.
    //
    if (CompareMem (RecoveryRomAddress + 0x11, AmiBiosGuardCon, 37)) return EFI_INVALID_PARAMETER;
    AmiBiosGuardConLength = 0x11 + 37;
    DEBUG((DEBUG_INFO,"AmiBiosGuardConLength:%x\n",AmiBiosGuardConLength));   
    string = (UINT8*)((UINTN)RecoveryRomAddress + AmiBiosGuardConLength);
    while(*(UINT16*)string != 0xa0d) {
        string++;
        length++;
        if (length > AmiBiosGuardHeaderLength){
            return EFI_ABORTED;
        }
    };
    length = length / 2;

    //UINT8      FlashFlowData[512];
    if (length > 512) {
        return EFI_ABORTED;
    }

    FlashFlowData = (UINT8*)AllocateZeroPool (length);
    if (FlashFlowData == NULL) {
      DEBUG((DEBUG_ERROR, "Alloc DefaultStrDataSize fail.\n"));
      return EFI_OUT_OF_RESOURCES;
    }

    //
    // Data format should be as below
    // AMI_BIOS_GUARD_FLASH_CONFIGURATIONSII001000110012000e000f00080009000a000b000c0006000d0000000700010002000300040005    
    // Flag and order, 2 Ascii for Flash 2 Ascii for Order.
    // Example: 0010 - Flag: 0x00 Order:0x10
    // Example: 0011 - Flag: 0x00 Order:0x11
    // TBD for Flag now reserve Flag data.
    // Flag Bit0 to 1 Disable Update
    // Flag Bit1 to 1 Topswap on  need to update.
    // Flag Bit3 to 1 Topswap off don't need to update.
    //
    string = (UINT8*)((UINTN)RecoveryRomAddress + AmiBiosGuardConLength);
    Status = AsciiStrHexToBytes ((CHAR8*)string, 2*length, (UINT8 *)FlashFlowData, length);
    DEBUG((DEBUG_INFO,"AsciiStrHexToBytes:%r\n",Status));
	if(Status == EFI_SUCCESS) {
        //
        // New tool use SMM buffer get the Flash flow
        //
        pFuncBlock->FlashFlowSize = length/2;
        DEBUG((DEBUG_INFO,"sizeof(FlashFlowData):%x \n",pFuncBlock->FlashFlowSize));
        for (i = 1,j = 0; i <length; i=i+2,j++) {
            pFuncBlock->FlashFlowData[j] = FlashFlowData[i];
            DEBUG((DEBUG_INFO,"pFuncBlock->FlashFlowData[%d]:%d\n",j,pFuncBlock->FlashFlowData[j]));
        }
        
        // CopyMem ((UINT8*)&pFuncBlock->FlashFlowData[0] , FlashFlowData, length);
        // DEBUG((DEBUG_INFO,"sizeof(FlashFlowData):%x \n",length));

	}

    return Status;
}

/**    
    This function Update BiosGuard status data.

    @param pFuncBlock

    @retval  EFI_SUCCESS - Load image success.
    @retval  EFI_DEVICE_ERROR - Load image fail.
**/
EFI_STATUS
EFIAPI
BiosGuardStatusInfo(
    IN OUT AMI_BIOS_GUARD_AREA   *pFuncBlock
)
{
    AMI_BIOS_GUARD_AREA  FuncBlock;
#if BIOS_GUARD_DEBUG_MODE
    DEBUG((DEBUG_INFO, "BiosGuardStatusInfo enter\n"));
#endif    
    
    if(pFuncBlock == NULL)
        return EFI_DEVICE_ERROR;

    if(EFI_ERROR(AmiValidateMemoryBuffer(pFuncBlock, sizeof(AMI_BIOS_GUARD_AREA))))
        return EFI_DEVICE_ERROR;
    
    CopyMem((VOID*)&FuncBlock, (VOID*)pFuncBlock, sizeof(AMI_BIOS_GUARD_AREA));

    FuncBlock.AmiBiosGuardFlashWearOutProtection = AmiBGFlashWearOutProtection;
    FuncBlock.AmiBiosGuardEnable = AmiGetBiosGuard();
    FuncBlock.AmiBiosGuardBgtSupportVersion = BIOS_GUARD_BGT_VERSION;
    if (IsAmiBiosGuardRom()) {
        if(gpFwBiosGuardHeader == 0)
            return EFI_SUCCESS;
        GetBiosGuardOderList(gpFwBiosGuardHeader,&FuncBlock);
        #if BIOSGUARD_FLASH_CONTROL_SUPPORT == 1
        UpdateFlashRegionAccess(gpFwBiosGuardHeader, &FuncBlock);
        #endif //#if BIOSGUARD_FLASH_CONTROL_SUPPORT == 1
    }
    CopyMem((VOID*)pFuncBlock, (VOID*)&FuncBlock, sizeof(AMI_BIOS_GUARD_AREA));

    return EFI_SUCCESS;
}


/**    
    This function Write flash through BiosGuard ACM.
    When StatusFlag ==1 will return BiosGuard ACM status.

    @param pFuncBlock

    @retval  EFI_SUCCESS - Load image success.
    @retval  EFI_DEVICE_ERROR - Load image fail.
**/
EFI_STATUS
EFIAPI
BiosGuardWriteFlash(
    IN OUT PUP_SECTIONINFO   *pFuncBlock
)
{
    PUP_SECTIONINFO  FuncBlock;
#if BIOS_GUARD_DEBUG_MODE
    DEBUG((DEBUG_INFO, "BiosGuardWriteFlash enter\n"));
#endif
    
    if(gBiosGuardFwCapsuleBuffer == 0 || pFuncBlock == NULL)
        return EFI_DEVICE_ERROR;

    if(EFI_ERROR(AmiValidateMemoryBuffer(pFuncBlock, sizeof(PUP_SECTIONINFO))))
        return EFI_DEVICE_ERROR;

    CopyMem((VOID*)&FuncBlock, (VOID*)pFuncBlock, sizeof(PUP_SECTIONINFO));
    //
    // When StatusFlag = 1, that only need to return status to Tool.
    //
    if(FuncBlock.StatusFlag == 1){
        FuncBlock.RetStatus = AsmReadMsr64 (BIOS_GUARD_MSR_STATUS);
        pFuncBlock->RetStatus = FuncBlock.RetStatus;
        #if defined(BIOSGUARD_UPDATE_HOOK_SUPPORT) && BIOSGUARD_UPDATE_HOOK_SUPPORT == 1
        BiosGuardFlashUpdateHook(FALSE, gBiosGuardFwCapsuleBuffer, FuncBlock);
        #endif //#if BIOSGUARD_UPDATE_HOOK_SUPPORT == 1
        return EFI_SUCCESS;
    }

    #if defined(BIOSGUARD_UPDATE_HOOK_SUPPORT) && BIOSGUARD_UPDATE_HOOK_SUPPORT == 1
    BiosGuardFlashUpdateHook(TRUE, gBiosGuardFwCapsuleBuffer, FuncBlock);
    #endif //#if BIOSGUARD_UPDATE_HOOK_SUPPORT == 1

    //
    // Moved ScriptSection and DataSection to BiosGuard memory.
    //
    CopyMem((VOID*)BiosGuardInfo.BiosGuardMemAddress, (VOID*)(UINTN)(gBiosGuardFwCapsuleBuffer + FuncBlock.PUP_Offset), FuncBlock.PUP_Size);

    //
    // Moved Certificate Section to BiosGuard Certificate memory.
    //
    CopyMem((VOID*)BiosGuardInfo.BgupCertificate, (VOID*)(UINTN)(gBiosGuardFwCapsuleBuffer + FuncBlock.PUPC_Offset), FuncBlock.PUPC_Size);

    //
    // Trigger BiosGuard update.
    //
    IoWrite8 (BiosGuardInfo.BiosGuardIoTrapAddress, 0);

    return EFI_SUCCESS;
}

/**    
  This function set related variable for BiosGuard capsule/recovery
  and change S5 to S3.

  @param[in] Handle    Handle of the callback
  @param[in] Context   The dispatch context

  @retval EFI_SUCCESS  
**/
EFI_STATUS
EFIAPI
BiosGuardRecoveryS5SmiHandler (
    IN EFI_HANDLE                DispatchHandle,
    IN CONST VOID                *DispatchContext OPTIONAL,
    IN OUT VOID                  *CommBuffer OPTIONAL,
    IN OUT UINTN                 *CommBufferSize OPTIONAL
)
{
    EFI_STATUS                      Status = EFI_SUCCESS;
    EFI_CAPSULE_BLOCK_DESCRIPTOR    *BiosGuardCapsuleBlockDesc;
    EFI_CAPSULE_HEADER              *BiosGuardCapsuleHeader;
    UINTN                           BiosGuardCapsuleAddressVarSize = sizeof(AMI_BIOS_GUARD_RECOVERY);
    EFI_RUNTIME_SERVICES 	        *SmmRuntimeTable = NULL;
    UINT32                          i;
    EFI_GUID                        SmmRsTableGuid = EFI_SMM_RUNTIME_SERVICES_TABLE_GUID;
//    AMI_FLASH_UPDATE_BLOCK          FlashUpdDesc;
//    UINTN                           FlashUpdDescSize = sizeof(AMI_FLASH_UPDATE_BLOCK);
//    EFI_GUID                        FlashUpdGuid  = FLASH_UPDATE_GUID;
    
    DEBUG ((DEBUG_INFO, "BiosGuardRecoveryS5SmiHandler Start\n"));

    DEBUG ((DEBUG_INFO, "gApRecoveryAddress.ReoveryAddress : %x\n", gApRecoveryAddress.ReoveryAddress));
    if ( (gApRecoveryAddress.ReoveryAddress == 0) || (gApRecoveryAddress.ReoveryAddress == 0xFFFFFFF) ) return EFI_SUCCESS;
    
    BiosGuardCapsuleBlockDesc = (EFI_CAPSULE_BLOCK_DESCRIPTOR*)(UINTN)(gApRecoveryAddress.ReoveryAddress);
    DEBUG ((DEBUG_INFO, "Length[0] : %x\n", BiosGuardCapsuleBlockDesc->Length));
    DEBUG ((DEBUG_INFO, "Union[0].DataBlock : %x\n", BiosGuardCapsuleBlockDesc->Union.DataBlock));
    DEBUG ((DEBUG_INFO, "Union[0].ContinuationPointer : %x\n", BiosGuardCapsuleBlockDesc->Union.ContinuationPointer));
    
    BiosGuardCapsuleHeader = (EFI_CAPSULE_HEADER*)((UINTN)BiosGuardCapsuleBlockDesc->Union.DataBlock);
    
    DEBUG ((DEBUG_INFO, "BiosGuardCapsuleHeader->CapsuleGuid : %g\n", &BiosGuardCapsuleHeader->CapsuleGuid));
    DEBUG ((DEBUG_INFO, "BiosGuardCapsuleHeader->HeaderSize : %X\n", BiosGuardCapsuleHeader->HeaderSize));
    DEBUG ((DEBUG_INFO, "BiosGuardCapsuleHeader->Flags : %X\n", BiosGuardCapsuleHeader->Flags));
    DEBUG ((DEBUG_INFO, "BiosGuardCapsuleHeader->CapsuleImageSize : %X\n", BiosGuardCapsuleHeader->CapsuleImageSize));   
    
    if ( CompareGuid (&BiosGuardRecoveryGuid, &BiosGuardCapsuleHeader->CapsuleGuid) ||
         CompareGuid (&BiosGuardCapsuleGuid, &BiosGuardCapsuleHeader->CapsuleGuid) ) {
        DEBUG ((DEBUG_INFO, "Start to do BIOS Guard Capsule\n"));
        
        Status = mSmmVariable->SmmSetVariable ( L"BiosGuardCapsuleVariable",
                                                &BiosGuardCapsuleVariableGuid,
                                                (EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS | EFI_VARIABLE_NON_VOLATILE),
                                                BiosGuardCapsuleAddressVarSize,
                                                &gApRecoveryAddress);
        if ( EFI_ERROR(Status) ) {
            ASSERT_EFI_ERROR (Status);
            return EFI_SUCCESS;
        }

        for (i = 0; i < gSmst->NumberOfTableEntries; ++i) {
            if (CompareGuid(&gSmst->SmmConfigurationTable[i].VendorGuid,&SmmRsTableGuid)) {
                break;
            }
        }
        if (i != gSmst->NumberOfTableEntries) {
            SmmRuntimeTable = gSmst->SmmConfigurationTable[i].VendorTable;
            SmmRuntimeTable->ResetSystem (EfiResetWarm, EFI_SUCCESS, 0, NULL);
        }
        
    }
    
    DEBUG ((DEBUG_INFO, "BiosGuardRecoveryS5SmiHandler End\n"));
    return EFI_SUCCESS;
}


/** 
    SMI Handler to get BiosGuard status to runtime.

    @param   DispatchHandle,
    @param   *Context         OPTIONAL,
    @param   *CommBuffer      OPTIONAL,
    @param   *CommBufferSize  OPTIONAL

    @retval  EFI_STATUS
**/

EFI_STATUS
EFIAPI
GetBiosGuardSmmData (
    IN  EFI_HANDLE  DispatchHandle,
    IN  CONST   VOID    *Context        OPTIONAL,
    IN  OUT     VOID    *CommBuffer     OPTIONAL,
    IN  OUT     UINTN   *CommBufferSize OPTIONAL
  )
{
    EFI_STATUS Status;
    UINTN      BufferSize;
    // If input is invalid, stop processing this SMI
    if (CommBuffer == NULL || CommBufferSize == NULL) {
        return EFI_INVALID_PARAMETER;
    }
    BufferSize = *CommBufferSize;
    if (BufferSize != sizeof(UINT64)) {
        return EFI_INVALID_PARAMETER;
    }

    Status = AmiValidateMemoryBuffer(CommBuffer, BufferSize);
    if (EFI_ERROR (Status))
        return EFI_INVALID_PARAMETER;

    *(UINT64*)CommBuffer = AsmReadMsr64 (BIOS_GUARD_MSR_STATUS);
    
    return EFI_SUCCESS;
}

/** 
    This is the entry point of the BiosGuardSecSMIFlash driver.

    @param ImageHandle
    @param SystemTable

    @retval EFI_STATUS

**/
EFI_STATUS EFIAPI BiosGuardSecSMIFlashDriverEntryPoint (
    IN EFI_HANDLE           ImageHandle,
    IN EFI_SYSTEM_TABLE     *SystemTable
)
{
    EFI_STATUS                      Status;
    EFI_HANDLE                      Handle, SxDispatchHandle;
    VOID                            *Memory = NULL;
    EFI_SMM_SX_DISPATCH2_PROTOCOL   *SxDispatch;
    EFI_SMM_SX_REGISTER_CONTEXT     SxContext = {SxS5, SxEntry};
    BIOSGUARD_HOB                   *BiosGuardHobPtr;
    UINTN                           Size;
	EFI_GUID                        BiosGuardHobGuid = BIOSGUARD_HOB_GUID;
    AMI_BIOS_GUARD_NVS_AREA         mAmiBiosGuardNvsArea;
    EFI_HANDLE                      BiosGuardSmmDataHandle;       
    // UINT32                          BiosGuardReOrgImageSize;             

    DEBUG((DEBUG_INFO, "BiosGuardSecSMIFlashDriverEntryPoint\n"));
    
    if (!AmiGetBiosGuard()){
        DEBUG ((DEBUG_INFO, "BIOS Guard is disabled or not supported \n"));
        return EFI_SUCCESS;
    }
    
    //
    // Get stored BiosGuard public key hash
    //
    BiosGuardHobPtr = GetFirstGuidHob (&BiosGuardHobGuid);
    if (BiosGuardHobPtr == NULL) {
        DEBUG ((DEBUG_ERROR, "Error! Can not get BiosGuard HOB!!!\n"));
        return EFI_NOT_FOUND;
    }

    // Register handler to transfer data from DXE driver to SMM
    Status = gSmst->SmiHandlerRegister (
                      GetBiosGuardSmmData,
                      &gAmiBiosGuardCommunicationGuid,
                      &BiosGuardSmmDataHandle
                      );
    ASSERT_EFI_ERROR(Status);

    Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, SHA256_DIGEST_SIZE, (VOID **)&BiosGuardPubKeyHash256Val);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) return Status;
    
    CopyMem( BiosGuardPubKeyHash256Val, &BiosGuardHobPtr->Bgpdt.PkeySlot0, SHA256_DIGEST_SIZE );
    
    //
    // Reserve memory for BiosGuard Capsule/Recovery
    //
    gBiosguardFwCapMaxSize = BIOSGUARD_RECOVERY_IMAGE_SIZE;    
#if defined (BIOS_GUARD_MEUD_SUPPORT) && (BIOS_GUARD_MEUD_SUPPORT == 1)     
    if (BIOSGUARD_RECOVERY_IMAGE_SIZE < BIOSGUARD_MEUD_RECOVERY_IMAGE_SIZE) {
        gBiosguardFwCapMaxSize = BIOSGUARD_MEUD_RECOVERY_IMAGE_SIZE;
    } 
#endif
    DEBUG((DEBUG_INFO, "gBiosguardFwCapMaxSize = %x\n", gBiosguardFwCapMaxSize));
    
    gBiosGuardFwCapsuleBuffer = 0xFFFFFFFF;
    Status = gBS->AllocatePages(AllocateMaxAddress, EfiReservedMemoryType, EFI_SIZE_TO_PAGES(gBiosguardFwCapMaxSize), &gBiosGuardFwCapsuleBuffer);
    DEBUG((DEBUG_INFO, "Allocate BiosGuardCapsuleBuffer : %r\n",Status));
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) return Status;
    DEBUG((DEBUG_INFO, "Allocate BiosGuardCapsuleBuffer %lX,0x%X\n",gBiosGuardFwCapsuleBuffer, gBiosguardFwCapMaxSize));
    
    SetMem((void*)gBiosGuardFwCapsuleBuffer, gBiosguardFwCapMaxSize, 0 );


    gBiosImageBuffer = 0xFFFFFFFF;
    Status = gBS->AllocatePages(AllocateMaxAddress, EfiReservedMemoryType, EFI_SIZE_TO_PAGES(gBGFwCapMaxSize), &gBiosImageBuffer);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) return Status;
    DEBUG((DEBUG_INFO, "Allocate gBiosImageBuffer %lX,0x%X\n",gBiosImageBuffer, gBGFwCapMaxSize));

    //
    // Install BiosGuard Secure SMI Flash Protocol 
    //
    Handle = NULL;
    Status = gSmst->SmmInstallProtocolInterface(
                 &Handle,
                 &gAmiBiosGuardSecSmiFlashProtocolGuid,
                 EFI_NATIVE_INTERFACE,
                 &BiosGuardSecSmiFlash
             );
    ASSERT_EFI_ERROR(Status);
    
    //
    // Reserve pool in smm runtime memory for capsule's mailbox list
    //
    gpFwBiosGuardCapsuleMailboxSize = 4 * sizeof(EFI_CAPSULE_BLOCK_DESCRIPTOR) + sizeof(EFI_CAPSULE_HEADER); // (4*16)+28
    // Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, gpFwBiosGuardCapsuleMailboxSize, (VOID **)&Memory);
    Status = gBS->AllocatePool(EfiRuntimeServicesData, gpFwBiosGuardCapsuleMailboxSize, (VOID **)&Memory);
    DEBUG((DEBUG_INFO, "Allocate gpFwBiosGuardCapsuleMailbox : %r\n",Status));    
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) return Status;

    gpFwBiosGuardCapsuleMailbox = (EFI_PHYSICAL_ADDRESS)(UINTN)Memory;    
    
    DEBUG((DEBUG_INFO, "Allocate gpFwBiosGuardCapsuleMailbox %lX,0x%X\n", gpFwBiosGuardCapsuleMailbox, gpFwBiosGuardCapsuleMailboxSize));
    SetMem((void*)gpFwBiosGuardCapsuleMailbox, gpFwBiosGuardCapsuleMailboxSize, 0 );
    
    //
    // Reserve pool for BiosGuardCapsuleHeader
    //
    //Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, sizeof(EFI_CAPSULE_HEADER), &gBiosGuardCapsuleHdr);
    Status = gBS->AllocatePool(EfiRuntimeServicesData, sizeof(EFI_CAPSULE_HEADER), (VOID **)&gBiosGuardCapsuleHdr);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) return Status;
    SetMem((void*)gBiosGuardCapsuleHdr, sizeof(EFI_CAPSULE_HEADER), 0 );
    
    //
    // Locate SmmVariableProtocol
    //
    Status = gSmst->SmmLocateProtocol(
                 &gEfiSmmVariableProtocolGuid,
                 NULL,
                 (VOID**)&mSmmVariable
             );
    if ( EFI_ERROR(Status) ) {
        ASSERT_EFI_ERROR (Status);
        return Status;
    }
    
    //
    // Register S5 call back function
    //
    Status = gSmst->SmmLocateProtocol (&gEfiSmmSxDispatch2ProtocolGuid, NULL, (VOID **)&SxDispatch);
    ASSERT_EFI_ERROR (Status);
    if (!EFI_ERROR(Status)) {
        Status  = SxDispatch->Register (SxDispatch, \
                                        BiosGuardRecoveryS5SmiHandler, \
                                        &SxContext, \
                                        &SxDispatchHandle);
        ASSERT_EFI_ERROR (Status);
    }

    Status = gSmst->SmmLocateProtocol(&gAmiSmmDigitalSignatureProtocolGuid, NULL, (VOID **)&gAmiSig);
    DEBUG((DEBUG_INFO,"SmmLocateProtocol(&gAmiSmmDigitalSignatureProtocolGuid, NULL, &gAmiSig):%r \n",Status));
    if (EFI_ERROR(Status) || gAmiSig == NULL) return Status;

    //
    // Allocate space to hold a Hash table for all Flash blocks in SMM
    //
    Size = SEC_FLASH_HASH_TBL_SIZE;
    Status = gSmst->SmmAllocatePool(EfiRuntimeServicesData, Size, (VOID**)&gHashTbl);
    DEBUG ((DEBUG_INFO,"Allocate HashTbl Pool %lx(0x%x) %r\n",gHashTbl, Size, Status));
    if (EFI_ERROR(Status)) return Status;
    SetMem((void*)gHashTbl, Size, 0xdb );
    

// Test if Root Platform Key is available,else - don't install Flash Upd security measures.
#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1
    gpPubKeyHndl.Blob = NULL;
    gpPubKeyHndl.BlobSize = 0;
    Status = gAmiSig->GetKey(gAmiSig, &gpPubKeyHndl, &gPRKeyGuid, gpPubKeyHndl.BlobSize, 0);
    DEBUG ((DEBUG_INFO,"GetKey %r (%X, 0x%lx bytes)\n",Status, gpPubKeyHndl.Blob, gpPubKeyHndl.BlobSize));
    if (EFI_ERROR(Status) || gpPubKeyHndl.Blob == NULL) {
        if(Status == EFI_BUFFER_TOO_SMALL) 
            return EFI_SUCCESS;
    }
#endif //#if defined(SecureMod_SUPPORT) && SecureMod_SUPPORT == 1

    //
    // Get AMI BiosGuard Global Nvs data
    //
    PlatformBiosGuardNvsUpdate(&mAmiBiosGuardNvsArea);

    //
    // Init BiosGuard relating variables.
    //
    BiosGuardInfo.BiosGuardMemAddress = mAmiBiosGuardNvsArea.AmiBiosGuardMemAddress;
    BiosGuardInfo.BiosGuardMemSize = mAmiBiosGuardNvsArea.AmiBiosGuardMemSize << 20;
    BiosGuardInfo.BiosGuardIoTrapAddress = mAmiBiosGuardNvsArea.AmiBiosGuardIoTrapAddress;
    BiosGuardInfo.BgupCertificate = BiosGuardInfo.BiosGuardMemAddress + BiosGuardInfo.BiosGuardMemSize - BGUPC_MEMORY_OFFSET;
    AmiBGFlashWearOutProtection = mAmiBiosGuardNvsArea.AmiBiosGuardFlashWearOutProtection;

    return EFI_SUCCESS;
}

