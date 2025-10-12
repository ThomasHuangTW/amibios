//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file MultipleVBiosVbtLib.c
    This file provides to support multiple VBIOS and VBT library functions

*/

#include <Token.h>
#include <PlatformBoardId.h>
#include <Library/PcdLib.h>
#include <Library/DebugLib.h>
#include <Library/AmiBoardInfoLib.h>

/**
    This function is updated PcdIntelGraphicsVBiosFileGuid and
    PcdIntelGraphicsVbtFileGuid to support multiple VBIOS and
    VBT configurations.

    The function will update PcdIntelGraphicsVBiosFileGuid
    or PcdIntelGraphicsVbtFileGuid according to the BoardId
    if the input parameter is NullGuid.

    @param VbiosFileGuid - The GUID of the FFS which contains VBIOS
    @param VbtFileGuid - The GUID of the FFS which contains VBT

    @retval VOID
**/

EFI_STATUS
UpdatePcdIntelVBiosVbtFileGuid (
  IN EFI_GUID   VbiosFileGuid,
  IN EFI_GUID   VbtFileGuid
)
{
#if defined(MULTIPLE_VBIOS_AND_VBT_SUPPORT) && MULTIPLE_VBIOS_AND_VBT_SUPPORT == 1
    EFI_STATUS  Status;
    UINT16      BoardId;
    UINTN       Size;
    EFI_GUID    VbtImageGuid;
    EFI_GUID    DefaultVbtFileGuid = {0xDCB132E7, 0x27D2, 0x40FF, 0x9C, 0x3F, 0x9F, 0x28, 0x0B, 0x3D, 0x10, 0xF5};
#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1)
    EFI_GUID    VbiosImageGuid;
    EFI_GUID    DefaultVbiosFileGuid = {0x76646656, 0x48F0, 0x4814, 0xB9, 0x88, 0x6B, 0x74, 0xB3, 0xD8, 0x14, 0xA6};

    VbiosImageGuid = DefaultVbiosFileGuid;
#endif
    VbtImageGuid = DefaultVbtFileGuid;

    Status = AmiGetBoardInfo(&BoardId);

    if (!EFI_ERROR (Status)) {
        switch (BoardId) {
            //
            // TigerLake Board Id
            //
            case BoardIdTglUDdr4:
            case BoardIdTglUDdr4Sv:
            case BoardIdTglULp4Type4:
            case BoardIdTglULp5Type4:
            case BoardIdTglUDdr4Erb:
            case BoardIdTglULp4Aep:
            case BoardIdTglYLp4Type4Crb:
            case BoardIdTglYLp4Type4:
            case BoardIdTglYExsLp4Type4:
            case BoardIdTglYLp4Aep:
            case BoardIdTglYLp5Type4:
#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1)
                VbiosImageGuid = DefaultVbiosFileGuid;
#endif
                VbtImageGuid = DefaultVbtFileGuid;
                break;
            default:
                DEBUG((DEBUG_ERROR, "UpdatePcdIntelVBiosVbtFileGuid: No Match BoardId[%x] for VBIOS and Porting.\n", BoardId));
                break;
        }
    }

#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1)
    if (VbiosFileGuid.Data1 != 0) {
        VbiosImageGuid = VbiosFileGuid;
    }
#endif

    if (VbtFileGuid.Data1 != 0) {
        VbtImageGuid = VbtFileGuid;
    }

    Size = sizeof(EFI_GUID);

#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1)
    PcdSetPtrS(PcdIntelGraphicsVBiosFileGuid, &Size, &VbiosImageGuid);
#endif
    PcdSetPtrS(PcdIntelGraphicsVbtFileGuid, &Size, &VbtImageGuid);

    return EFI_SUCCESS;
#else
    return EFI_UNSUPPORTED;
#endif
}

