//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************
/** @file SpsRecoveryLib.h

*/
#ifndef _EFI_SpsRecoveryLib_H_
#define _EFI_SpsRecoveryLib_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <Token.h>

//{ 598b8756-fdf9-4fe3-ba0f-c107c7f1fc75}
#define SPS_RECOVERY_REGION_VARIABLE_GUID \
    { 0x598B8756, 0xFDF9, 0x4FE3, 0xBA, 0x0F, 0xC1, 0x07, 0xC7, 0xF1, 0xFC, 0x75 }

UINT32
ComponentDensity(
    UINT8  ComponentDen
);

UINT32
GetFlashCapacity(
    VOID
);

EFI_STATUS
GetRegionOffset(
    UINT8   Region,
    UINT32  *Offset,
    UINT32  *Length
);

UINT8
RegionMapping(
    UINT8   AmiRegDef
);
/****** DO NOT WRITE BELOW THIS LINE *******/
#ifdef __cplusplus
}
#endif
#endif
