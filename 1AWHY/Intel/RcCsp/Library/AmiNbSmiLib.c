//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiNbSmiLib.c
    Functions for AmiNbSmiLib

*/

#include <Token.h>
#include <Library/DebugLib.h>
#ifdef AMI_CRB_EC_SUPPORT_FLAG
#include <PlatformBoardId.h>
#include <Library/PcdLib.h>
#endif


/**
    Get PcdDDISelection value.

    @param None 

    @retval UINT8    PcdDDISelection value

**/
UINT8
GetDdiSelection(
    VOID
)
{
    return PcdGet8 (PcdDDISelection);
}
