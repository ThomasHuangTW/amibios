//**********************************************************************
//**********************************************************************
//**                                                                  **
//**        (C)Copyright 1985-2019, American Megatrends, Inc.         **
//**                                                                  **
//**                       All Rights Reserved.                       **
//**                                                                  **
//**         5555 Oakbrook Pkwy, Suite 200, Norcross, GA 30093        **
//**                                                                  **
//**                       Phone: (770)-246-8600                      **
//**                                                                  **
//**********************************************************************
//**********************************************************************
/** @file IT5571AmiSioLib.c
    This contains the get table functions of the Super IO.
**/
#include <Token.h>
#include <Protocol/AmiSio.h>

/**
    Select Logical Device with Logical Device Number(LDN).

    @param  Ldn  Logical Device Configure Area will be switched with this value.

    @retval None
**/
VOID IT5571SelectLdn(UINT8 Ldn)
{
    IoWrite8(IT5571_CONFIG_INDEX, IT5571_LDN_SEL_REGISTER);
    IoWrite8(IT5571_CONFIG_DATA, Ldn);
}

//**********************************************************************
//**********************************************************************
//**                                                                  **
//**        (C)Copyright 1985-2019, American Megatrends, Inc.         **
//**                                                                  **
//**                       All Rights Reserved.                       **
//**                                                                  **
//**         5555 Oakbrook Pkwy, Suite 200, Norcross, GA 30093        **
//**                                                                  **
//**                       Phone: (770)-246-8600                      **
//**                                                                  **
//**********************************************************************
//**********************************************************************
