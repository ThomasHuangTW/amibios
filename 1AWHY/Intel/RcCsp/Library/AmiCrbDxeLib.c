//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiCrbDxeLib.c
    Functions for AmiCrbDxeLib

*/

#include <Token.h>
#include <Library/CrbLib.h>
#include <Library/HobLib.h>
#include <Library/PcdLib.h>



EFI_STATUS
AmiUpdateBoardIdHob (
    VOID
    )
{
    AMI_BOARDID_HOB   *AmiBoardIdHob;

    AmiBoardIdHob       = NULL;
    AmiBoardIdHob       = GetFirstGuidHob (&gAmiBoardIdHobGuid);

    PcdSet16S(PcdBoardId, AmiBoardIdHob->AmiBoardId);
    PcdSet32S(PcdEcSmiGpio, AmiBoardIdHob->EcSmiGpio);
    PcdSet32S(PcdEcLowPowerExitGpio, AmiBoardIdHob->EcLowPowerExitGpio);
    PcdSet64S(PcdPciReservedMemAbove4GBBase, AmiBoardIdHob->PciReservedMemAbove4GBBase);
    PcdSet64S(PcdPciReservedMemAbove4GBLimit, AmiBoardIdHob->PciReservedMemAbove4GBLimit);
    PcdSet64S(PcdPciReservedPMemAbove4GBBase, AmiBoardIdHob->PciReservedPMemAbove4GBBase);
    PcdSet64S(PcdPciReservedPMemAbove4GBLimit, AmiBoardIdHob->PciReservedPMemAbove4GBLimit);

    return EFI_SUCCESS; 
}
