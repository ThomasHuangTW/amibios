//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiNbMiscExtLib.c
    For AmiNbMiscLib in AmiChipsetModulePkg
*/

#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/AmiNbMiscLib.h>
#include <Library/MemoryAddressEncodeLib.h>

/**
    Get the information of the DIMM location indicated by MemoryAddr

    @param MemoryAddr         The system address to convert
    @param NbAddressDecode    Pointer to the buffer used to store NB_ADDRESS_DECODE

    @retval EFI_UNSUPPORTED   This function is not supported
    @retval EFI_SUCCESS       Success to get the information of DIMM location

**/

EFI_STATUS
CspGetDimmLocInfo(
    IN CONST UINTN        MemoryAddr,
    OUT NB_ADDRESS_DECODE *NbAddressDecode
)
{
    EFI_STATUS       Status;
    MRC_DRAM_ADDRESS DramAddress;

    Status = MrcMemoryAddressDecode (
        (UINT64) MemoryAddr,
        &DramAddress
    );
    DEBUG((DEBUG_INFO, "NbGetDimmLocInfo () , MrcMemoryAddressDecode Status = %x\n", Status));

    if (!EFI_ERROR (Status)) {
        NbAddressDecode->ChannelNumber = DramAddress.ChannelNumber;
        NbAddressDecode->DimmNumber    = DramAddress.DimmNumber;
        NbAddressDecode->Rank          = DramAddress.Rank;
        NbAddressDecode->Bank          = DramAddress.Bank;
        NbAddressDecode->Ras           = DramAddress.Ras;
        NbAddressDecode->Cas           = DramAddress.Cas;
    }

    return Status;
}