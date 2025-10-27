//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiBiosGuardBaseLib.c


*/

#include <Token.h>
#include <Uefi.h>
#include <Base.h>
#include <Uefi/UefiBaseType.h>
#include <Uefi/UefiSpec.h>
#include <Uefi/UefiMultiPhase.h>
#include <Pi/PiMultiPhase.h>

#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/HobLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PciSegmentLib.h>
#include <Library/BaseLib.h>
#include <AmiBiosGuard.h>
#include <Library/AmiBiosGuardMiscLib.h>
#include <Library/AmiBiosGuardBaseLib.h>
#include <AmiBiosGuardHeader.h>

// #define BG_FLASH_DEVICE_BASE        (0xFFFFFFFF - (BIOSGUARD_RECOVERY_IMAGE_SIZE & 0xFFF00000) + 1)
#define BG_FLASH_DEVICE_BASE2        (0xFFFFFFFF - (FULL_BIOS_IMAGE_SIZE) + 1)
#define BG_FLASH_BIOS_BASE2        (0xFFFFFFFF - (FLASH_SIZE) + 1)

UINT32  	BiosGuardFlashBase = BG_FLASH_DEVICE_BASE2;

/**
    This is StringLength.

    @param string
    @param EndHeaderAddr
    @param returnlength

    @retval BOOLEAN
**/
BOOLEAN
StringLengthAdS (
    IN UINT8  *string,
    IN UINT32 EndHeaderAddr,
    OUT UINT32 *returnlength
)
{
    UINT32 length = 0;

    while(*(UINT16*)string != 0xa0d) {
        string++;
        length++;
        if ((UINT32)(UINTN)string > EndHeaderAddr)
            return FALSE;
    };
    *returnlength = length + 2;
    return TRUE;
}

/**
    This is StringLength.

    @param string
    @param EndHeaderAddr
    @param returnlength

    @retval BOOLEAN
**/

BOOLEAN
StringLength20S (
    IN UINT8 *string,
    IN UINT32 EndHeaderAddr,
    OUT UINT32 *returnlength
)
{
    UINT32 length = 0;

    while(*(UINT8*)string != 0x20) {
        string++;
        length++;
        if ((UINT32)(UINTN)string > EndHeaderAddr)
            return FALSE;
    };
    *returnlength = length + 1;
    return TRUE;
}


/**
    This is CreatetheBiosGuardMapS2.
    Without update BiosGuardRecoveryMap.BlockAddress

    @param OriBiosGuardImageAddr
    @param BgAddressBase
    @param *BiosGuardRecoveryMap
    @param *BlockTypeData
    @param Offset

    @retval EFI_STATUS
**/
EFI_STATUS
CreatetheBiosGuardMapS2 (
    IN EFI_PHYSICAL_ADDRESS OriBiosGuardImageAddr,
    IN UINT32  	            BgAddressBase,
    IN BIOS_GUARD_DESC_INFO *BiosGuardRecoveryMap,
    IN UINT8                *BlockTypeData,
    IN UINT32               Offset
)
{
    UINT8       AmiBiosGuardSign[] = "_AMIPFAT", *RecoveryRomAddress = (UINT8*)(UINTN)OriBiosGuardImageAddr;
    UINT32      i, j, AmiBiosGuardHeaderLength, Index;
    UINT32      leng;
    UINT32      k;
    UINT32      bindex = 0;
    VOID        *TempBuffer = NULL;
    BOOLEAN     flag;

    //
    // Verify AMI BIOS GUARD Header.
    //
    if (CompareMem (RecoveryRomAddress + 8, AmiBiosGuardSign, 8)) return EFI_INVALID_PARAMETER;
    AmiBiosGuardHeaderLength = *(UINT32*)RecoveryRomAddress;
    //
    // Search Description Strings in AMI BiosGuard Header
    //
    flag = StringLengthAdS((UINT8*)(UINTN)((UINT32)(UINTN)RecoveryRomAddress + sizeof(UINT32)), (UINT32)(UINTN)RecoveryRomAddress + AmiBiosGuardHeaderLength, &j);
    j = j + sizeof(UINT32);
    if (flag == FALSE){
        DEBUG((DEBUG_INFO," can't find hex data 0xAD at begin address!!\n"));
        return EFI_INVALID_PARAMETER;
    }
    for (i = 0, Index = 0; j < AmiBiosGuardHeaderLength; i++) {
        if (i >= AmiBiosGuardMapSize){
            DEBUG((DEBUG_INFO," That AmiBiosGuardMap size bigger then deafult AmiBiosGuardMapSize:%x \n",AmiBiosGuardMapSize));
            return EFI_INVALID_PARAMETER;
        }
#if BIOS_GUARD_DEBUG_MODE
        // if (j == StringLength(RecoveryRomAddress + sizeof(UINT32))){
            DEBUG ((DEBUG_INFO, "Current data = %X ", *(RecoveryRomAddress + j) ));
            DEBUG ((DEBUG_INFO, "Offset = %X ", j ));
            DEBUG ((DEBUG_INFO, "i = %X ", i ));
            // DEBUG ((DEBUG_INFO, "Name = %a ", BiosGuardRecoveryMap[i].Name ));
        // }
#endif

        // skip the Type for the FV, should be 0=ME, 1=BIOS, 2=EC
        // 30 20    Type for the FV.
        // 2F 44 45 53 43 20  sample /DESC <== below j should be here (j + 2)
        // 31 20    Blocknumber sample : 1
        // 3B 44 65 73 63 72 69 70 74 6F 72 52 65 67 69 6F 6E 2E 62 69 6E 0D 0A
        // ;DescriptorRegion.bin
        BiosGuardRecoveryMap[i].Type = (UINT8)AsciiStrDecimalToUintn((char*)(RecoveryRomAddress + j));
        DEBUG ((DEBUG_INFO, "\n BiosGuardRecoveryMap[%d].Type = %X ", i, BiosGuardRecoveryMap[i].Type));
        j = j + 2;
        flag = StringLength20S((UINT8*)(UINTN)((UINT32)(UINTN)RecoveryRomAddress + j),(UINT32)(UINTN)RecoveryRomAddress + AmiBiosGuardHeaderLength, &leng);
        if (flag == FALSE){
            DEBUG((DEBUG_INFO," can't find hex data 0x20!!\n"));
            return EFI_INVALID_PARAMETER;
        }

        TempBuffer = (VOID*)AllocateZeroPool (leng);
        if (TempBuffer != NULL){
            if (j >= AmiBiosGuardHeaderLength){
                DEBUG((DEBUG_INFO," Error that index bigger than AmiBiosGuardHeaderLength\n"));
                return EFI_INVALID_PARAMETER;
            }
            CopyMem(TempBuffer, (VOID*)(RecoveryRomAddress + j), (leng - 1));
            BiosGuardRecoveryMap[i].Name = TempBuffer;
            DEBUG ((DEBUG_INFO, "Name = %a ", BiosGuardRecoveryMap[i].Name ));
        }else{
            DEBUG((DEBUG_INFO,"AllocateZeroPool size:%x status:EFI_OUT_OF_RESOURCES\n",leng));
            return EFI_OUT_OF_RESOURCES;
        }

        // Skip space char.
        // 32 20 30 20    Type for the FV.
        // 2F 45 43 20 20 sample /EC skip the 2 0x20 find
        // 31 20 Blocknumber sample : 1       <== Below j should be here
        // 3B 45 43 52 65 67 69 6F 6E 2E 62 69 6E 0D 0A
        // ;ECRegion.bin
        for (j += (UINT32)leng; *(RecoveryRomAddress + j) == 0x20; j++) {
            if (j >= AmiBiosGuardHeaderLength) {
                DEBUG((DEBUG_INFO," Error2 that index bigger than AmiBiosGuardHeaderLength\n"));
                return EFI_INVALID_PARAMETER;
            }
        }
#if BIOS_GUARD_DEBUG_MODE
            DEBUG ((DEBUG_INFO, "\n*Final = %X  Index=%x\n", *(RecoveryRomAddress + j), Index ));
#endif

        // Record each block information.
        BiosGuardRecoveryMap[i].BlockIndex = (UINT8)Index;
        BiosGuardRecoveryMap[i].NumOfBlocks = (UINT8)AsciiStrDecimalToUintn((char*)(RecoveryRomAddress + j));

        for (k = 0; k<BiosGuardRecoveryMap[i].NumOfBlocks;k++){
            if (bindex >= AmiBiosGuardBlockTypeSize) {
                DEBUG((DEBUG_INFO," That BlockTypeData size bigger then deafult AmiBiosGuardBlockTypeSize:%x \n",AmiBiosGuardBlockTypeSize));
                return EFI_INVALID_PARAMETER;
            }
            BlockTypeData[bindex] = BiosGuardRecoveryMap[i].Type;
            bindex++;
        }
#if BIOS_GUARD_DEBUG_MODE
        DEBUG ((DEBUG_INFO, "BiosGuardRecoveryMap[%d].NumOfBlocks = %d \n", i , BiosGuardRecoveryMap[i].NumOfBlocks));
#endif

        if(BiosGuardRecoveryMap[i].NumOfBlocks == 0) {
            DEBUG((DEBUG_INFO,"For the NumOfBlocks is zero Index still need to + 1 \n"));
            Index = Index + 1;
        }
        Index += BiosGuardRecoveryMap[i].NumOfBlocks;
        // 32 20 30 20    Type for the FV.
        // 2F 45 43 20 20 sample /EC skip the 2 0x20 find
        // 31 20 Blocknumber sample : 1       <== Now j in here
        // 3B 45 43 52 65 67 69 6F 6E 2E 62 69 6E 0D 0A
        // ;ECRegion.bin
        flag = StringLength20S((UINT8*)(UINTN)((UINT32)(UINTN)RecoveryRomAddress + j),(UINT32)(UINTN)RecoveryRomAddress + AmiBiosGuardHeaderLength, &leng);// Add the Blocknumber leng
        if (flag == FALSE) {
            DEBUG((DEBUG_INFO," can't find hex data 0x20 !!\n"));
            return EFI_INVALID_PARAMETER;
        }
        j = j + leng;

        flag = StringLengthAdS((UINT8*)(UINTN)((UINT32)(UINTN)RecoveryRomAddress + j), (UINT32)(UINTN)RecoveryRomAddress + AmiBiosGuardHeaderLength, &leng); // Add the FV bin file name leng
        if (flag == FALSE) {
            DEBUG((DEBUG_INFO," can't find hex data 0xAD !!\n"));
            return EFI_INVALID_PARAMETER;
        }

        j = j + leng;
    }

    return EFI_SUCCESS;
}

/**
    This is CreatetheBiosGuardMapS.

    @param OriBiosGuardImageAddr
    @param BgAddressBase
    @param *BiosGuardRecoveryMap
    @param *BlockTypeData
    @param Offset

    @retval EFI_STATUS
**/
EFI_STATUS
CreatetheBiosGuardMapS (
    IN EFI_PHYSICAL_ADDRESS OriBiosGuardImageAddr,
    IN UINT32  	            BgAddressBase,
    IN BIOS_GUARD_DESC_INFO *BiosGuardRecoveryMap,
    IN UINT8                *BlockTypeData,
    IN UINT32               Offset
)
{
    UINT8       AmiBiosGuardSign[] = "_AMIPFAT", *RecoveryRomAddress = (UINT8*)(UINTN)OriBiosGuardImageAddr;
    UINT32      i, j, AmiBiosGuardHeaderLength, Index, Source;
    UINT32      BiosGuardBiosStartRomAddress = 0;
    UINT32      leng;
    UINT32      k;
    UINT32      bindex = 0;
    VOID        *TempBuffer = NULL;
    BOOLEAN     flag;

    BiosGuardBiosStartRomAddress = AmiGetBiosGuardStartAddress();

    BiosGuardBiosStartRomAddress = 0xFFFFFFFF - FULL_BIOS_IMAGE_SIZE + BiosGuardBiosStartRomAddress;
    DEBUG((DEBUG_INFO, "BiosGuardBiosStartRomAddress = %x\n", BiosGuardBiosStartRomAddress));

    //
    // Verify AMI BIOS GUARD Header.
    //
    if (CompareMem (RecoveryRomAddress + 8, AmiBiosGuardSign, 8)) return EFI_INVALID_PARAMETER;
    AmiBiosGuardHeaderLength = *(UINT32*)RecoveryRomAddress;
    //
    // Search Description Strings in AMI BiosGuard Header
    //
    flag = StringLengthAdS((UINT8*)(UINTN)((UINT32)(UINTN)RecoveryRomAddress + sizeof(UINT32)), (UINT32)(UINTN)RecoveryRomAddress + AmiBiosGuardHeaderLength, &j);
    j = j + sizeof(UINT32);
    if (flag == FALSE){
        DEBUG((DEBUG_INFO," can't find hex data 0xAD at begin address!!\n"));
        return EFI_INVALID_PARAMETER;
    }
    for (i = 0, Index = 0; j < AmiBiosGuardHeaderLength; i++) {
        if (i >= AmiBiosGuardMapSize){
            DEBUG((DEBUG_INFO," That AmiBiosGuardMap size bigger then deafult AmiBiosGuardMapSize:%x \n",AmiBiosGuardMapSize));
            return EFI_INVALID_PARAMETER;
        }
#if BIOS_GUARD_DEBUG_MODE
        // if (j == StringLength(RecoveryRomAddress + sizeof(UINT32))){
            DEBUG ((DEBUG_INFO, "Current data = %X ", *(RecoveryRomAddress + j) ));
            DEBUG ((DEBUG_INFO, "Offset = %X ", j ));
            DEBUG ((DEBUG_INFO, "i = %X ", i ));
            // DEBUG ((DEBUG_INFO, "Name = %a ", BiosGuardRecoveryMap[i].Name ));
        // }
#endif

        // skip the Type for the FV, should be 0=ME, 1=BIOS, 2=EC
        // 30 20    Type for the FV.
        // 2F 44 45 53 43 20  sample /DESC <== below j should be here (j + 2)
        // 31 20    Blocknumber sample : 1
        // 3B 44 65 73 63 72 69 70 74 6F 72 52 65 67 69 6F 6E 2E 62 69 6E 0D 0A
        // ;DescriptorRegion.bin
        BiosGuardRecoveryMap[i].Type = (UINT8)AsciiStrDecimalToUintn((char*)(RecoveryRomAddress + j));
        DEBUG ((DEBUG_INFO, "\n BiosGuardRecoveryMap[%d].Type = %X ", i, BiosGuardRecoveryMap[i].Type));
        j = j + 2;
        flag = StringLength20S((UINT8*)(UINTN)((UINT32)(UINTN)RecoveryRomAddress + j),(UINT32)(UINTN)RecoveryRomAddress + AmiBiosGuardHeaderLength, &leng);
        if (flag == FALSE){
            DEBUG((DEBUG_INFO," can't find hex data 0x20!!\n"));
            return EFI_INVALID_PARAMETER;
        }

        TempBuffer = (VOID*)AllocateZeroPool (leng);
        if (TempBuffer != NULL){
            if (j >= AmiBiosGuardHeaderLength){
                DEBUG((DEBUG_INFO," Error that index bigger than AmiBiosGuardHeaderLength\n"));
                return EFI_INVALID_PARAMETER;
            }
            CopyMem(TempBuffer, (VOID*)(RecoveryRomAddress + j), (leng - 1));
            BiosGuardRecoveryMap[i].Name = TempBuffer;
            DEBUG ((DEBUG_INFO, "Name = %a ", BiosGuardRecoveryMap[i].Name ));
        }else{
            DEBUG((DEBUG_INFO,"AllocateZeroPool size:%x status:EFI_OUT_OF_RESOURCES\n",leng));
            return EFI_OUT_OF_RESOURCES;
        }

        // Skip space char.
        // 32 20 30 20    Type for the FV.
        // 2F 45 43 20 20 sample /EC skip the 2 0x20 find
        // 31 20 Blocknumber sample : 1       <== Below j should be here
        // 3B 45 43 52 65 67 69 6F 6E 2E 62 69 6E 0D 0A
        // ;ECRegion.bin
        for (j += (UINT32)leng; *(RecoveryRomAddress + j) == 0x20; j++) {
            if (j >= AmiBiosGuardHeaderLength) {
                DEBUG((DEBUG_INFO," Error2 that index bigger than AmiBiosGuardHeaderLength\n"));
                return EFI_INVALID_PARAMETER;
            }
        }
#if BIOS_GUARD_DEBUG_MODE
            DEBUG ((DEBUG_INFO, "\n*Final = %X  Index=%x\n", *(RecoveryRomAddress + j), Index ));
#endif

        // Record each block information.
        BiosGuardRecoveryMap[i].BlockIndex = (UINT8)Index;
        BiosGuardRecoveryMap[i].NumOfBlocks = (UINT8)AsciiStrDecimalToUintn((char*)(RecoveryRomAddress + j));

        for (k = 0; k<BiosGuardRecoveryMap[i].NumOfBlocks;k++){
            if (bindex >= AmiBiosGuardBlockTypeSize) {
                DEBUG((DEBUG_INFO," That BlockTypeData size bigger then deafult AmiBiosGuardBlockTypeSize:%x \n",AmiBiosGuardBlockTypeSize));
                return EFI_INVALID_PARAMETER;
            }
            BlockTypeData[bindex] = BiosGuardRecoveryMap[i].Type;
            bindex++;
        }
#if BIOS_GUARD_DEBUG_MODE
        DEBUG ((DEBUG_INFO, "BiosGuardRecoveryMap[%d].NumOfBlocks = %d \n", i , BiosGuardRecoveryMap[i].NumOfBlocks));
#endif
        GetBiosGuardBlockAddress ((EFI_PHYSICAL_ADDRESS)OriBiosGuardImageAddr, BgAddressBase, (UINT8)Index, BlockTypeData ,(UINT32*)&BiosGuardRecoveryMap[i].BlockAddress, (UINT32*)&Source);
        BiosGuardRecoveryMap[i].BlockAddress = BiosGuardRecoveryMap[i].BlockAddress - BgAddressBase;
        //
        // usuall offset should be zero.
        // When get 32MB image that offset need to update to get BIOSBLOCK offset value.
        //
        if (BiosGuardRecoveryMap[i].BlockAddress >= Offset)
            BiosGuardRecoveryMap[i].BlockAddress = BiosGuardRecoveryMap[i].BlockAddress - Offset;
        // if ((BiosGuardRecoveryMap[i].BlockAddress > BiosGuardBiosStartRomAddress) && (BiosGuardFlashAddressBase < BiosGuardBiosStartRomAddress)) {
        //    DEBUG ((DEBUG_INFO, "ORG BiosGuardRecoveryMap[%d].BlockAddress = %X \n", i , BiosGuardRecoveryMap[i].BlockAddress));
        //     BiosGuardRecoveryMap[i].BlockAddress = BG_FLASH_BIOS_BASE + (BiosGuardRecoveryMap[i].BlockAddress - BiosGuardBiosStartRomAddress - 1);
        // }
#if BIOS_GUARD_DEBUG_MODE
        // DEBUG ((DEBUG_INFO, "Index = %d \n", Index));
        DEBUG ((DEBUG_INFO, "BiosGuardRecoveryMap[%d].BlockAddress = %X \n\n", i , BiosGuardRecoveryMap[i].BlockAddress));
#endif
        if(BiosGuardRecoveryMap[i].NumOfBlocks == 0) {
            DEBUG((DEBUG_INFO,"For the NumOfBlocks is zero Index still need to + 1 \n"));
            Index = Index + 1;
        }
        Index += BiosGuardRecoveryMap[i].NumOfBlocks;
        // 32 20 30 20    Type for the FV.
        // 2F 45 43 20 20 sample /EC skip the 2 0x20 find
        // 31 20 Blocknumber sample : 1       <== Now j in here
        // 3B 45 43 52 65 67 69 6F 6E 2E 62 69 6E 0D 0A
        // ;ECRegion.bin
        flag = StringLength20S((UINT8*)(UINTN)((UINT32)(UINTN)RecoveryRomAddress + j),(UINT32)(UINTN)RecoveryRomAddress + AmiBiosGuardHeaderLength, &leng);// Add the Blocknumber leng
        if (flag == FALSE) {
            DEBUG((DEBUG_INFO," can't find hex data 0x20 !!\n"));
            return EFI_INVALID_PARAMETER;
        }
        j = j + leng;

        flag = StringLengthAdS((UINT8*)(UINTN)((UINT32)(UINTN)RecoveryRomAddress + j), (UINT32)(UINTN)RecoveryRomAddress + AmiBiosGuardHeaderLength, &leng); // Add the FV bin file name leng
        if (flag == FALSE) {
            DEBUG((DEBUG_INFO," can't find hex data 0xAD !!\n"));
            return EFI_INVALID_PARAMETER;
        }

        j = j + leng;
    }

    return EFI_SUCCESS;
}

/**
    This function is used to Free BIOS_GUARD_DESC_INFO name memory.
    After Call CreatetheBiosGuardMapS or CreatetheBiosGuardMapS2.
    That can Free the mamoery by this function.

    @param *BiosGuardRecoveryMap
    @retval VOID
**/
VOID FreeBiosGuardRecoveryMapName(
    IN  BIOS_GUARD_DESC_INFO *BiosGuardRecoveryMap
){
    UINT8  index;
    if (BiosGuardRecoveryMap == NULL)
        return;
    for (index = 0; index < AmiBiosGuardMapSize ; index++) {
        if (BiosGuardRecoveryMap[index].Name != NULL) {
            FreePool(BiosGuardRecoveryMap[index].Name);
            BiosGuardRecoveryMap[index].Name = NULL;
        }
    }
}

/**
    This function is used to re-organize original pure Bios image.

    @param OriBiosGuardImageAddr - Original BiosGuard image address.
    @param ReOrgImageAddr        - Address to put image after organization.
    @param ImageSize             - Size of BiosGuard image.
    @param CurrentBGUPAddress    - Pointer to the end of image(Equal to the size of ReOrgImage).
    @param Offset                - Bios offset

    @retval EFI_STATUS
**/
EFI_STATUS
AmiBiosGuardReOrgnizeRomImageBios(
  EFI_PHYSICAL_ADDRESS     OriBiosGuardImageAddr,
  EFI_PHYSICAL_ADDRESS     ReOrgImageAddr,
  UINT32                   ImageSize,
  UINT32                   *CurrentBGUPAddress,
  UINT32                   Offset
)
{
    UINT32               AmiBiosGuardHeaderLength = 0;
    BGUP_HEADER          *BgupHdr;
    BIOS_GUARD_DESC_INFO BiosGuardRecoveryMap[AmiBiosGuardMapSize];
    UINT8                BlockTypeData[AmiBiosGuardBlockTypeSize];
    UINT32               index=0;
    EFI_STATUS           Status;

    // error LNK2001: unresolved external symbol _memset
    // The following C constructs lead to usage of compiler intrinsics in 32-bit(IA32,x86) and 64-bit(x64) mode
    // - Structure assignment
    // - Array initialization with a single value. For example: UINT32 x[50] = { 0 }
    // - memcpy-like and memset-like loops. For example
    // for(i=0; i<sizeof(x); i++) x[i] = i[i]; // compiler recognizes that the loop implements memcpy operation and replaces it with memcpy call
    // To prevent generation of code with intrinsics, it is recommended to use CopyMem and SetMem functions from BaseMemoryLib.

    SetMem(BlockTypeData, AmiBiosGuardBlockTypeSize, 0);
    SetMem(BiosGuardRecoveryMap, AmiBiosGuardMapSize*sizeof(BIOS_GUARD_DESC_INFO), 0);

    AmiBiosGuardHeaderLength = *(UINT32*)(UINTN)OriBiosGuardImageAddr;
    BgupHdr = (BGUP_HEADER*)(UINTN)(OriBiosGuardImageAddr + AmiBiosGuardHeaderLength);
    DEBUG((DEBUG_INFO,"AmiBiosGuardHeaderLength:%x \n",AmiBiosGuardHeaderLength));
    DEBUG((DEBUG_INFO,"BgupHdr:%x \n",BgupHdr));
    Status = CreatetheBiosGuardMapS(OriBiosGuardImageAddr, BiosGuardFlashBase, BiosGuardRecoveryMap, BlockTypeData, Offset);
    DEBUG((DEBUG_INFO,"CreatetheBiosGuardMapS:%r\n",Status));
    if ( EFI_ERROR(Status) ) {
        return Status;
    }    
    // 
    // Clear BiosGuardRecoveryMap name memory.
    // 
    FreeBiosGuardRecoveryMapName(BiosGuardRecoveryMap);

    index = 0;
    do {
        if ( BgupHdr->ScriptSectionSize == 0xFFFFFFFF ) break;

        //
        // Skip ScriptSection and BGUP Header
        //
        AmiBiosGuardHeaderLength += (BgupHdr->ScriptSectionSize + sizeof(BGUP_HEADER));
        DEBUG((DEBUG_INFO,"After skip ScriptSection and BGUP hader AmiBiosGuardHeaderLength:%x \n",AmiBiosGuardHeaderLength));
        // 
        // Avoid that BiosGuardImage point big than ImageSize.
        // 
        // DEBUG((DEBUG_INFO,"AmiBiosGuardHeaderLength + BgupHdr->DataSectionSize:%x \n",(AmiBiosGuardHeaderLength + BgupHdr->DataSectionSize)));
        if ((AmiBiosGuardHeaderLength + BgupHdr->DataSectionSize ) > ImageSize) {
            DEBUG((DEBUG_INFO," Error AmiBiosGuardHeaderLength big than ImageSize!!! \n"));
            return EFI_INVALID_PARAMETER;
        }

        //
        // Collect DataSection only to buffer.
        //
        DEBUG((DEBUG_INFO,"copy the date to (UINT8*)(ReOrgImageAddr + *(CurrentBGUPAddress)):%x \n",(UINT8*)(ReOrgImageAddr + *(CurrentBGUPAddress))));
        DEBUG((DEBUG_INFO,"BgupHdr->DataSectionSize:%x \n",BgupHdr->DataSectionSize));
        if(BlockTypeData[index] == AmiBiosGuardType1){
            // 
            // Avoid the copy overfolw allocate memory.
            // 
            // DEBUG((DEBUG_INFO,"*CurrentBGUPAddress + BgupHdr->DataSectionSize:%x \n",*CurrentBGUPAddress + BgupHdr->DataSectionSize));
            if (*CurrentBGUPAddress + BgupHdr->DataSectionSize > ImageSize){
                DEBUG((DEBUG_INFO," Error copy OutPut Image size big than ImageSize!!! \n"));
                return EFI_INVALID_PARAMETER;
            }

            CopyMem ((UINT8*)(UINTN)(ReOrgImageAddr + *(CurrentBGUPAddress)), (UINT8*)(UINTN)OriBiosGuardImageAddr + AmiBiosGuardHeaderLength, BgupHdr->DataSectionSize);
            DEBUG ((DEBUG_INFO, "ROM Address : %X \n", *CurrentBGUPAddress));
            *CurrentBGUPAddress += BgupHdr->DataSectionSize;
        }
        else
        {
            DEBUG((DEBUG_INFO,"Skip the block area \n"));
            /* code */
        }
        index ++;

// #if BIOS_GUARD_DEBUG_MODE
        // DEBUG ((DEBUG_INFO, "ROM Address : %X \n", *CurrentBGUPAddress));
        // DEBUG ((DEBUG_INFO, "ROM Length  : %X \n\n", BgupHdr->DataSectionSize));
// #endif

        //
        // Pointer to next BGUP block.
        //
        AmiBiosGuardHeaderLength += (BgupHdr->DataSectionSize + BIOSGUARD_PACKAGE_CERT);
        // *CurrentBGUPAddress += BgupHdr->DataSectionSize;
        DEBUG((DEBUG_INFO,"Pointer to next BGUP block.AmiBiosGuardHeaderLength:%x \n",AmiBiosGuardHeaderLength));
        DEBUG((DEBUG_INFO,"*CurrentBGUPAddress:%x \n\n",*CurrentBGUPAddress));

        BgupHdr = (BGUP_HEADER*)(UINTN)(OriBiosGuardImageAddr + AmiBiosGuardHeaderLength);

    } while ( AmiBiosGuardHeaderLength < ImageSize );

    return EFI_SUCCESS;
}

/**
    This function is used to re-organize original Bios image.

    @param OriBiosGuardImageAddr - Original BiosGuard image address.
    @param ReOrgImageAddr        - Address to put image after organization.
    @param ImageSize             - Size of BiosGuard image.
    @param CurrentBGUPAddress    - Pointer to the end of image(Equal to the size of ReOrgImage).
    @param Offset                - Bios offset

    @retval EFI_STATUS
**/
EFI_STATUS
AmiBiosGuardReOrgnizeRomImageS(
  EFI_PHYSICAL_ADDRESS     OriBiosGuardImageAddr,
  EFI_PHYSICAL_ADDRESS     ReOrgImageAddr,
  UINT32                   ImageSize,
  UINT32                   *CurrentBGUPAddress,
  UINT32                   Offset
)
{
    UINT32               AmiBiosGuardHeaderLength = 0;
    BGUP_HEADER          *BgupHdr;
    BIOS_GUARD_DESC_INFO BiosGuardRecoveryMap[AmiBiosGuardMapSize];
    UINT8                BlockTypeData[AmiBiosGuardBlockTypeSize];
    UINT32               index=0;
    EFI_STATUS           Status;

    // error LNK2001: unresolved external symbol _memset
    // The following C constructs lead to usage of compiler intrinsics in 32-bit(IA32,x86) and 64-bit(x64) mode
    // - Structure assignment
    // - Array initialization with a single value. For example: UINT32 x[50] = { 0 }
    // - memcpy-like and memset-like loops. For example
    // for(i=0; i<sizeof(x); i++) x[i] = i[i]; // compiler recognizes that the loop implements memcpy operation and replaces it with memcpy call
    // To prevent generation of code with intrinsics, it is recommended to use CopyMem and SetMem functions from BaseMemoryLib.

    SetMem(BlockTypeData, AmiBiosGuardBlockTypeSize, 0);
    SetMem(BiosGuardRecoveryMap, AmiBiosGuardMapSize*sizeof(BIOS_GUARD_DESC_INFO), 0);

    AmiBiosGuardHeaderLength = *(UINT32*)(UINTN)OriBiosGuardImageAddr;
    BgupHdr = (BGUP_HEADER*)(UINTN)(OriBiosGuardImageAddr + AmiBiosGuardHeaderLength);
    DEBUG((DEBUG_INFO,"AmiBiosGuardHeaderLength:%x \n",AmiBiosGuardHeaderLength));
    DEBUG((DEBUG_INFO,"BgupHdr:%x \n",BgupHdr));
    Status = CreatetheBiosGuardMapS(OriBiosGuardImageAddr, BiosGuardFlashBase, BiosGuardRecoveryMap, BlockTypeData, Offset);
    DEBUG((DEBUG_INFO,"CreatetheBiosGuardMapS:%r\n",Status));
    if ( EFI_ERROR(Status) ) {
        return Status;
    }    
    // 
    // Clear BiosGuardRecoveryMap name memory.
    // 
    FreeBiosGuardRecoveryMapName(BiosGuardRecoveryMap);

    index = 0;
    do {
        if ( BgupHdr->ScriptSectionSize == 0xFFFFFFFF ) break;

        //
        // Skip ScriptSection and BGUP Header
        //
        AmiBiosGuardHeaderLength += (BgupHdr->ScriptSectionSize + sizeof(BGUP_HEADER));
        DEBUG((DEBUG_INFO,"After skip ScriptSection and BGUP hader AmiBiosGuardHeaderLength:%x \n",AmiBiosGuardHeaderLength));
        // 
        // Avoid that BiosGuardImage point big than ImageSize.
        // 
        // DEBUG((DEBUG_INFO,"AmiBiosGuardHeaderLength + BgupHdr->DataSectionSize:%x \n",(AmiBiosGuardHeaderLength + BgupHdr->DataSectionSize)));
        if ((AmiBiosGuardHeaderLength + BgupHdr->DataSectionSize ) > ImageSize) {
            DEBUG((DEBUG_INFO," Error AmiBiosGuardHeaderLength big than ImageSize!!! \n"));
            return EFI_INVALID_PARAMETER;
        }

        //
        // Collect DataSection only to buffer.
        //
        DEBUG((DEBUG_INFO,"copy the date to (UINT8*)(ReOrgImageAddr + *(CurrentBGUPAddress)):%x \n",(UINT8*)(ReOrgImageAddr + *(CurrentBGUPAddress))));
        DEBUG((DEBUG_INFO,"BgupHdr->DataSectionSize:%x \n",BgupHdr->DataSectionSize));
        DEBUG((DEBUG_INFO,"ImageSize:%x \n",ImageSize));
        if(BlockTypeData[index] != AmiBiosGuardType9){
            // 
            // Avoid the copy overfolw allocate memory.
            // 
            // DEBUG((DEBUG_INFO,"*CurrentBGUPAddress + BgupHdr->DataSectionSize:%x \n",*CurrentBGUPAddress + BgupHdr->DataSectionSize));
            if (*CurrentBGUPAddress + BgupHdr->DataSectionSize > ImageSize){
                DEBUG((DEBUG_INFO," Error copy OutPut Image size big than ImageSize!!! \n"));
                return EFI_INVALID_PARAMETER;
            }
            CopyMem ((UINT8*)(UINTN)(ReOrgImageAddr + *(CurrentBGUPAddress)), (UINT8*)(UINTN)OriBiosGuardImageAddr + AmiBiosGuardHeaderLength, BgupHdr->DataSectionSize);
            DEBUG ((DEBUG_INFO, "ROM Address : %X \n", *CurrentBGUPAddress));
            *CurrentBGUPAddress += BgupHdr->DataSectionSize;
        }
        else
        {
            DEBUG((DEBUG_INFO,"Skip the block area \n"));
            /* code */
        }
        index ++;

// #if BIOS_GUARD_DEBUG_MODE
        // DEBUG ((DEBUG_INFO, "ROM Address : %X \n", *CurrentBGUPAddress));
        // DEBUG ((DEBUG_INFO, "ROM Length  : %X \n\n", BgupHdr->DataSectionSize));
// #endif

        //
        // Pointer to next BGUP block.
        //
        AmiBiosGuardHeaderLength += (BgupHdr->DataSectionSize + BIOSGUARD_PACKAGE_CERT);
        // *CurrentBGUPAddress += BgupHdr->DataSectionSize;
        DEBUG((DEBUG_INFO,"Pointer to next BGUP block.AmiBiosGuardHeaderLength:%x \n",AmiBiosGuardHeaderLength));
        DEBUG((DEBUG_INFO,"*CurrentBGUPAddress:%x \n\n",*CurrentBGUPAddress));

        BgupHdr = (BGUP_HEADER*)(UINTN)(OriBiosGuardImageAddr + AmiBiosGuardHeaderLength);

    } while ( AmiBiosGuardHeaderLength < ImageSize );

    return EFI_SUCCESS;
}
