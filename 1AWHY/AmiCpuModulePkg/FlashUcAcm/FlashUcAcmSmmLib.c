//***********************************************************************
//*                                                                     *
//*                  Copyright (c) 1985-2021, AMI.                      *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file FlashUcAcmSmmLib.c
    Provide library functions for updating microcode/Acm

**/

#include <Token.h>
#include <Library/AmiFlashLib.h>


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
)
{
    BOOLEAN FlashStatus;

    AmiFlashDeviceWriteEnable();
    
    FlashStatus = AmiFlashErase( Address, Length, TRUE );

    AmiFlashDeviceWriteDisable();

    return FlashStatus ? EFI_SUCCESS : EFI_DEVICE_ERROR;
}

/**
    This function writes a block of Flash.

    @param Buffer           Pointer to a buffer containing data to write.
    @param Address          Address of the block to write.
    @param NumberOfBytes    The number of bytes to write

    @retval EFI_SUCCESS Return Status based on errors that occurred while writing.

**/
EFI_STATUS 
EFIAPI
FlashWithWrite(
    IN VOID     *Address,
    IN VOID     *Data, 
    IN UINT32   Length
)
{
    BOOLEAN  FlashStatus;

    AmiFlashDeviceWriteEnable();

    FlashStatus = AmiFlashWrite( Address, Data, Length, TRUE );

    AmiFlashDeviceWriteDisable();

    return FlashStatus ? EFI_SUCCESS : EFI_DEVICE_ERROR;
}
