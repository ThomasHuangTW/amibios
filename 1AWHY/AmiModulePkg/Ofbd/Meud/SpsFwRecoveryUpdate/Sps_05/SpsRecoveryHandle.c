//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file SpsRecoveryHandle.c

    Functions are used in Meud.c.
*/

#include <SpsRecoveryHandle.h>

//Flash Regions for the Afu
FLASH_REGIONS_DESCRIPTOR
FlashRegionsDescriptor[] =
{
    { FDT_BLK, "FDR" },
    { BIOS_BLK, "BIOS" },
    { GBE_BLK, "GBER" },
    { PDR_BLK, "PDR" },
    { DER_BLK, "DER" },
    { BIOS_2ND_BLK, "BIOS" },
    { REG7_BLK, "REG7" },
    { REG8_BLK, "BMC" },
    { REG9_BLK, "DER2" },
    { REGA_BLK, "IE" },
    { REGB_BLK, "GBEA" },
    { REGC_BLK, "REGC" },
    { REGD_BLK, "REGD" },
    { PFR_BLK, "PFR" },
    { REGF_BLK, "PTT" },
    { ME_BLK, "MER" },
    { MAX_BLK, "" }
};

/**
    Handle ME Process, we are in the SPS recovery process, just return function.

    @param MEProcessStructPtr

    @retval VOID

**/
VOID
MEProcessHandler(
    IN  OUT OFBD_TC_55_ME_PROCESS_STRUCT    **MEProcessStructPtr
)
{
    return;
}

/**
    Report ME Base address and Length to AFU, we are in the SPS recovery process, just return EFI_SUCCESS.

    @param Func_Num
    @param BASE_Address
    @param Length

    @retval EFI_STATUS
**/

EFI_STATUS
CspReportMeInfo(
    IN      UINT8   Func_Num,
    IN  OUT UINT32  *BASE_Address,
    IN  OUT UINT32  *Length
)
{
    return EFI_SUCCESS;
}

/**
    CspMeudReportFirmwareType reports AFU on-board firmware version, and trigger
    AFU new process flow by setting ReturnStatus with 1.

    @param MeVersionStructPtr

    @retval VOID

**/
VOID
CspMeudReportFirmwareType(
    IN  OFBD_TC_55_ME_VERSION_STRUCT    *MeVersionStructPtr
)
{
    MeVersionStructPtr->FwType = MEUD_FIRMWARE_SPS;
#if defined(OEM_REGION_ORDER) && (OEM_REGION_ORDER == 1)
    MeVersionStructPtr->FwType = MEUD_FIRMWARE_OEM; //Ask Afu tool to upload entire binary
#endif     
    MeVersionStructPtr->MeudVersion = Meud_Module_Version;
    MeVersionStructPtr->MeStructVersion = 1;
    //Return 0x01 to indicate AFU use new process
    MeVersionStructPtr->ReturnStatus = 0x01;

    return;
}

/**
    Smm function for SPS recovery update, please porting this if needed.

    @param  VOID

    @retval VOID

**/
VOID
SpsRecoveryInSmm(
    VOID
)
{
    return;
}
