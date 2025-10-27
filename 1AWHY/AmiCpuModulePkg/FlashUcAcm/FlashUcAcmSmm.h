//***********************************************************************
//*                                                                     *
//*                  Copyright (c) 1985-2021, AMI.                      *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file FlashUcAcmSmm
    This file contains the Includes, Definitions, typedefs,
    Variable and External Declarations, Structure and
    function prototypes needed for the FlashUcAcmSmm Component

**/

#ifndef _FLASHUCACMSMM_H_
#define _FLASHUCACMSMM_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <Token.h>
#include <Protocol/SmmCpu.h>
#include <Protocol/SmmBase2.h>
#include <Protocol/SmmSwDispatch2.h>
#include <Library/FlashUcAcmLib.h>
#include <Library/SmmServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/AmiBufferValidationLib.h>
#include <Library/AmiFlashLib.h>
#include <Library/HobLib.h>
#include <Library/CpuCspLib.h>
#include <Register/Intel/Microcode.h>
#include <Protocol/FirmwareManagement.h>
#include <Protocol/SmmVariable.h>
#include <Library/AmiCspFlashLib.h>
#include <Protocol/VariableLock.h>
#include <Library/BaseCryptLib.h>
#include <Library/BootGuardLib.h>
#include <CpuRegs.h>
#include <Protocol/SmmCommunication.h>

/**
  This function searches microcode or ACM capsules

  @param[out] IsPayloadAmiBiosGuardRom  Payload is Ami Bios guard image

  @retval TRUE       microcode or ACM capsule was found
  @retval FALSE      microcode and ACM capsule was not found
**/
BOOLEAN
EFIAPI
GetCapsuleInMemory (
    OUT BOOLEAN     *IsPayloadAmiBiosGuardRom
);

/**
  Helper function to safely retrieve the FMP header from
  within an EFI_FIRMWARE_IMAGE_AUTHENTICATION structure.

  @param[in]   Image        Pointer to the image.
  @param[in]   ImageSize    Size of the image.
  @param[out]  PayloadSize

  @retval  !NULL  Valid pointer to the header.
  @retval  NULL   Structure is bad and pointer cannot be found.

**/
VOID *
GetFmpHeader (
  IN  CONST EFI_FIRMWARE_IMAGE_AUTHENTICATION  *Image,
  IN  CONST UINTN                              ImageSize,
  OUT UINTN                                    *PayloadSize
  );

/****** DO NOT WRITE BELOW THIS LINE *******/
#ifdef __cplusplus
}
#endif

#endif  // _FLASHUCACMSMM_H_

