//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file CrbSmmLib.c
    This file contains Chipset Reference Board related code that
    is needed for both SMM stage. 

**/

//---------------------------------------------------------------------------
// Include(s)
//---------------------------------------------------------------------------

#include <Token.h>
#include <Protocol/AmiSmiFlash.h>

// Produced Protocols

// Consumed Protocols

//---------------------------------------------------------------------------
// Constant, Macro and Type Definition(s)
//---------------------------------------------------------------------------
// Constant Definition(s)

// Macro Definition(s)

// Type Definition(s)

// Function Prototype(s)

//---------------------------------------------------------------------------
// Variable and External Declaration(s)
//---------------------------------------------------------------------------
// Variable Declaration(s)

// GUID Definition(s)

// Protocol Definition(s)

// External Declaration(s)

// Function Definition(s)

//---------------------------------------------------------------------------

#define FLASH_DEVICE_BASE_ADDRESS                       (0xFFFFFFFF - FLASH_SIZE + 1)
#define FV_BB_AFTER_MEMORY_BLOCK_ADDRESS                (FV_BB_AFTER_MEMORY_BASE - FLASH_DEVICE_BASE_ADDRESS)
#if defined(FSP_WRAPPER_ENABLE) && (FSP_WRAPPER_ENABLE == 1)
#define FV_BB_AFTER_MEMORY_BLOCK_END                    (FV_BB_AFTER_MEMORY_BLOCK_ADDRESS + FV_BB_AFTER_MEMORY_SIZE + FV_FSP_SIZE)
#else
#define FV_BB_AFTER_MEMORY_BLOCK_END                    (FV_BB_AFTER_MEMORY_BLOCK_ADDRESS + FV_BB_AFTER_MEMORY_SIZE)
#endif
#if AMI_CRB_INTEL_TOP_SWAP2_SUPPORT
#define FV_BB1_BLOCK_BACKUP_ADDRESS                     (FV_BB1_BACKUP_BASE - FLASH_DEVICE_BASE_ADDRESS)
#define FV_BB1_BLOCK_BACKUP_END                         (FV_BB1_BLOCK_BACKUP_ADDRESS + FV_BB1_BACKUP_SIZE)
#define FV_DATA_BLOCK_BACKUP_ADDRESS                    (FV_DATA_BACKUP_BASE - FLASH_DEVICE_BASE_ADDRESS)
#define FV_DATA_BLOCK_BACKUP_END                        (FV_DATA_BLOCK_BACKUP_ADDRESS + FV_DATA_BACKUP_SIZE)
#endif
#if 0
#define FV_BB_AFTER_MEMORY_BLOCK_BACKUP_ADDRESS         (FV_BB_AFTER_MEMORY_BACKUP_BASE - FLASH_DEVICE_BASE_ADDRESS)
#define FV_BB_AFTER_MEMORY_BLOCK_BACKUP_END             (FV_BB_AFTER_MEMORY_BLOCK_BACKUP_ADDRESS + FV_BB_AFTER_MEMORY_SIZE + FV_FSP_SIZE + FV_BB_SIZE)
#endif 

/**
	the CRB function link to SMIFlashPreUpdateList

**/
VOID CrbSmiFlashPreUpdate(VOID)
{
// Porting is required.
}

/**
	the CRB function link to SMIFlashEndUpdateList

**/
VOID CrbSmiFlashEndUpdate (VOID)
{
// Porting is required.
}

/**
    This function is SW SMI hook that sets Flash Block Description
    type for AMI AFU utility.

    @param 
        SwSmiNum    - SW SMI value number
        Buffer      - Flash descriptor address

    @retval VOID

**/

VOID
AppendFvBBAfterMemoryToAFU(
    IN UINT8  SwSmiNum,
    IN UINT64 Buffer
)
{
    AMI_SMI_FLASH_BLOCK_DESC  *BlockDesc;
    UINTN       Index;

    // return if SW SMI value is not "Get Flash Info"
    if (SwSmiNum != AMI_SMI_FLASH_GET_FLASH_INFO_SMI) {
        return;
    }

    BlockDesc = ((AMI_SMI_FLASH_BLOCK_DESC*) & ((AMI_SMI_FLASH_INFO_BLOCK*)Buffer)->Blocks);

    for (Index = 0; Index < ((AMI_SMI_FLASH_INFO_BLOCK*)Buffer)->TotalBlocks; Index++) {
        if ( (BlockDesc[Index].StartAddress >= FV_BB_AFTER_MEMORY_BLOCK_ADDRESS) && (BlockDesc[Index].StartAddress < FV_BB_AFTER_MEMORY_BLOCK_END) ) {
            BlockDesc[Index].Type = AMI_SMI_FLASH_BOOT_BLOCK;
        }
#if AMI_CRB_INTEL_TOP_SWAP2_SUPPORT
        if ( (BlockDesc[Index].StartAddress >= FV_BB1_BLOCK_BACKUP_ADDRESS) && (BlockDesc[Index].StartAddress < FV_BB1_BLOCK_BACKUP_END) ) {
            BlockDesc[Index].Type = AMI_SMI_FLASH_BOOT_BACKUP_BLOCK;
        }
        if ( (BlockDesc[Index].StartAddress >= FV_DATA_BLOCK_BACKUP_ADDRESS) && (BlockDesc[Index].StartAddress < FV_DATA_BLOCK_BACKUP_END) ) {
            BlockDesc[Index].Type = AMI_SMI_FLASH_BOOT_BACKUP_BLOCK; 
        }
#endif
#if 0
        if ( (BlockDesc[Index].StartAddress >= FV_BB_AFTER_MEMORY_BLOCK_BACKUP_ADDRESS) && (BlockDesc[Index].StartAddress < FV_BB_AFTER_MEMORY_BLOCK_BACKUP_END) ) {
            BlockDesc[Index].Type = AMI_SMI_FLASH_BOOT_BACKUP_BLOCK;
        }
#endif
    }
}
