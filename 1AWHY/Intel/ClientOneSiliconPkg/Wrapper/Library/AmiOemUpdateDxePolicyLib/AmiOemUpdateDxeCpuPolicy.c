//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiOemUpdateDxeCpuPolicy.c
    AmiOemUpdateDxeCpuPolicy library to update Cpu policy during Dxe.

**/

#include <Protocol/CpuPolicyProtocol.h>

/**
    Oem hook library to update Cpu policy during Dxe

    @param DxeCpuPolicy The pointer to get CPU Policy protocol instance
    @param BoardId      An unsigned integer represent the board id.
    @retval EFI_SUCCESS Update complete.

**/

EFI_STATUS
EFIAPI
AmiOemUpdateDxeCpuPolicy(
    IN OUT  DXE_CPU_POLICY_PROTOCOL *DxeCpuPolicy,
    IN UINT16                       BoardId
)
{
    return EFI_SUCCESS;
}
