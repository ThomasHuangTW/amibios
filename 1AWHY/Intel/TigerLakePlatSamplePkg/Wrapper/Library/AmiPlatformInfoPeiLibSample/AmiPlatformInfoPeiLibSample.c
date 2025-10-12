//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file SbPeiLib.c
    This file contains code for Southbridge initialization library function
    in the PEI stage

**/

//-------------------------------------------------------------------------
// Include(s)
//-------------------------------------------------------------------------
#include <Efi.h>
#include <Pei.h>
#include <Hob.h>
#include <Token.h>
#include <Ppi/CpuIo.h>
#include <Library/AmiPlatformInfoHob.h>
//----------------------------------------------------------------------------
// GUID Definition(s)
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
// Constant, Macro and Type Definition(s)
//----------------------------------------------------------------------------
// Constant Definition(s)

// Macro Definition(s)

// Type Definition(s)

// Function Prototype(s)

/**
    This function determines if the system is Override BoardID
    sleep state.

    @param PeiServices - Pointer to the Pei Services function and data
        structure.
    @param AmiOemPlatformInfo - Pointer to the Ami oem platform info data
        structure.

    @retval TRUE It is Override to PLATFORM INFO
    @retval FALSE It is not Override.
**/

BOOLEAN AmiPlatformInfoPeiOverride (
  IN CONST EFI_PEI_SERVICES  **PeiServices,
  IN AMI_OEM_PLATFORM_INFO   *AmiOemPlatformInfo
)
{
    return FALSE;
}
