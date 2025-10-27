//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiBiosGuardBaseLib.h
  
*/

#ifndef __AMI_BIOSGUARD_BASE_LIB_H__
#define __AMI_BIOSGUARD_BASE_LIB_H__

/**    
    This function is used to re-organize original Bios image.

    @param OriBiosGuardImageAddr - Original BiosGuard image address.
    @param ReOrgImageAddr        - Address to put image after organization.
    @param ImageSize             - Size of BiosGuard image.
    @param CurrentBGUPAddress    - Pointer to the end of image(Equal to the size of ReOrgImage).
    @param Offset                - Bios offset

    @retval EFI_STATUS
**/
EFI_STATUS
AmiBiosGuardReOrgnizeRomImageBios(
  EFI_PHYSICAL_ADDRESS     OriBiosGuardImageAddr,
  EFI_PHYSICAL_ADDRESS     ReOrgImageAddr,
  UINT32                   ImageSize,
  UINT32                   *CurrentBGUPAddress,
  UINT32                   Offset
);

/**    
    This function is used to re-organize original Bios image.

    @param OriBiosGuardImageAddr - Original BiosGuard image address.
    @param ReOrgImageAddr        - Address to put image after organization.
    @param ImageSize             - Size of BiosGuard image.
    @param CurrentBGUPAddress    - Pointer to the end of image(Equal to the size of ReOrgImage).
    @param Offset                - Bios offset

    @retval EFI_STATUS
**/
EFI_STATUS
AmiBiosGuardReOrgnizeRomImageS(
  EFI_PHYSICAL_ADDRESS     OriBiosGuardImageAddr,
  EFI_PHYSICAL_ADDRESS     ReOrgImageAddr,
  UINT32                   ImageSize,
  UINT32                   *CurrentBGUPAddress,
  UINT32                   Offset
);

/** 
    This is CreatetheBiosGuardMapS.

    @param IN EFI_PHYSICAL_ADDRESS OriBiosGuardImageAddr

    @retval EFI_STATUS
**/
EFI_STATUS
CreatetheBiosGuardMapS (
    IN EFI_PHYSICAL_ADDRESS OriBiosGuardImageAddr,
    IN UINT32  	            BgAddressBase,
    IN BIOS_GUARD_DESC_INFO *BiosGuardRecoveryMap,
    IN UINT8                *BlockTypeData,
    IN UINT32               offset
);


/** 
    This is CreatetheBiosGuardMapS2.
    Without update BiosGuardRecoveryMap.BlockAddress

    @param IN EFI_PHYSICAL_ADDRESS OriBiosGuardImageAddr

    @retval EFI_STATUS
**/
EFI_STATUS
CreatetheBiosGuardMapS2 (
    IN EFI_PHYSICAL_ADDRESS OriBiosGuardImageAddr,
    IN UINT32  	            BgAddressBase,
    IN BIOS_GUARD_DESC_INFO *BiosGuardRecoveryMap,
    IN UINT8                *BlockTypeData,
    IN UINT32               offset
);

/**
    This function is used to Free BIOS_GUARD_DESC_INFO name memory.
    After Call CreatetheBiosGuardMapS or CreatetheBiosGuardMapS2.
    That can Free the mamoery by this function.

    @param *BiosGuardRecoveryMap
    @retval VOID
**/
VOID FreeBiosGuardRecoveryMapName(
    IN  BIOS_GUARD_DESC_INFO *BiosGuardRecoveryMap
);


#endif
