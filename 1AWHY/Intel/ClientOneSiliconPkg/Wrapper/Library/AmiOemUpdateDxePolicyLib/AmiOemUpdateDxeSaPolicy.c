//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiOemUpdateDxeSaPolicy.c
    AmiOemUpdateDxeSaPolicy library to update Sa policy during Dxe.

**/

#include <Protocol/SaPolicy.h>

/**
    Oem hook library to update Sa policy during Dxe

    @param SaPolicy     The pointer to get SA Policy protocol instance
    @param BoardId      An unsigned integer represent the board id.
    @retval EFI_SUCCESS Update complete.

**/

EFI_STATUS
EFIAPI
AmiOemUpdateDxeSaPolicy(
    IN OUT  SA_POLICY_PROTOCOL  *SaPolicy,
    IN UINT16                   BoardId
)
{
    return EFI_SUCCESS;
}
