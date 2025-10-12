//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file SbWdt.c
    SB Invokes Intel PCH Watch Dog Timer PPI/Protocol.

**/

#include <Library/DebugLib.h>
#include <AmiWdtCommonLib.h>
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

// GUID Definition(s)

// Protocol/Ppi Definition(s)

// Function Definition(s)

// Function Prototype(s)

// External Declaration(s)

//---------------------------------------------------------------------------

/**
    This function invokes WdtReloadAndStart()

    @param *Services         - Pointer to PeiServices or BootServices
        structure  
    @param TimeoutValue      - Time in seconds before WDT times out.
        Supported range = 1 - 1024.
    @param Pei               - Pei flag. If TRUE we are in PEI phase

    @retval VOID

    @note  PORTING REQUIRED
**/
EFI_STATUS AmiWdtReloadAndStart
(
    IN  VOID    *Services,
    IN  UINT32  TimeoutValue,
    IN  BOOLEAN Pei
)
{
    return WdtReloadAndStart (TimeoutValue);
}

/**
    This function invokes WdtCheckStatus()

    @param *Services         - Pointer to PeiServices or BootServices
        structure  
    @param Pei               - Pei flag. If TRUE we are in PEI phase

    @retval VOID

    @note  PORTING REQUIRED
**/
UINT8 AmiWdtCheckStatus
(
    IN     VOID       *Services,
    IN     BOOLEAN    Pei,
    IN OUT EFI_STATUS *Status
)
{
    return WdtCheckStatus();
}

/**
    This function invokes WdtDisable()

    @param *Services         - Pointer to PeiServices or BootServices
        structure  
    @param Pei               - Pei flag. If TRUE we are in PEI phase

    @retval VOID

    @note  PORTING REQUIRED
**/
EFI_STATUS AmiWdtDisable
(
    IN  VOID    *Services,
    IN  BOOLEAN Pei
)
{
    WdtDisable();
    return EFI_SUCCESS;
}

/**
    This function invokes WdtAllowKnownReset()

    @param *Services         - Pointer to PeiServices or BootServices
        structure  
    @param Pei               - Pei flag. If TRUE we are in PEI phase

    @retval VOID

    @note  PORTING REQUIRED
**/
EFI_STATUS AmiWdtAllowKnownReset
(
    IN  VOID    *Services,
    IN  BOOLEAN Pei
)
{
    WdtAllowKnownReset();
    return EFI_SUCCESS;
}

/**
    This function invokes IsWdtRequired()

    @param *Services         - Pointer to PeiServices or BootServices
        structure  
    @param Pei               - Pei flag. If TRUE we are in PEI phase

    @retval VOID

    @note  PORTING REQUIRED
**/
UINT8 AmiIsWdtRequired
(
    IN      VOID       *Services,
    IN      BOOLEAN    Pei,
    IN  OUT EFI_STATUS *Status
)
{
    return IsWdtRequired();
}

/**
    This function invokes IsWdtEnabled()

    @param *Services         - Pointer to PeiServices or BootServices
        structure  
    @param Pei               - Pei flag. If TRUE we are in PEI phase

    @retval VOID

    @note  PORTING REQUIRED
**/
UINT8 AmiIsWdtEnabled (
    IN      VOID       *Services,
    IN      BOOLEAN    Pei,
    IN  OUT EFI_STATUS *Status
)
{
    return IsWdtEnabled();
}

