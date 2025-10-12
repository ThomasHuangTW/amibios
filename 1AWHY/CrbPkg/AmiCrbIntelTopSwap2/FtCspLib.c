//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file
  This file contains TopSwap Recovery hook

**/
#include <AmiPeiLib.h>
#include <Token.h>

BOOLEAN IsTopSwapOn(VOID);
/**
  This function returns handle of first boot device

  @retval TRUE       System is in recovery mode
  @retval FALSE      System is not in recovery mode

**/
BOOLEAN IsTopSwapRecovery(
    IN EFI_PEI_SERVICES **PeiServices
)
{
    EFI_FIRMWARE_VOLUME_HEADER  *FvHeader;
    
    if(IsTopSwapOn()) {
        FvHeader = (EFI_FIRMWARE_VOLUME_HEADER*)FV_FSP_S_BACKUP_ADDRESS;
        if((FvHeader->Signature == EFI_FVH_SIGNATURE) && (FvHeader->FvLength == (UINT64)FV_FSP_S_BACKUP_SIZE)) {
            return TRUE;
        }
    }

    return FALSE;
}
