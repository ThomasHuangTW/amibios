//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file BdsPlatform.h
    Header file for BDS Platform specific code
    This file is for AmiPlatformBootManagerLib.
**/

#ifndef _AMI_BDS_PLATFORM_H
#define _AMI_BDS_PLATFORM_H

#define gEndEntire \
  { \
    END_DEVICE_PATH_TYPE, END_ENTIRE_DEVICE_PATH_SUBTYPE, { END_DEVICE_PATH_LENGTH, 0 } \
  }

/**
  This function will change video resolution and text mode
  for internl shell when internal shell is launched.

  @param   None.

  @retval  EFI_SUCCESS  Mode is changed successfully.
  @retval  Others       Mode failed to changed.
**/
EFI_STATUS
EFIAPI
ChangeModeForInternalShell(
  VOID
);

/**
Function to Save the current GOP Mode before launching PBA during TDS flow

@retval EFI_SUCCESS               Save GopMode is successfully done
@retval EFI_UNSUPPORTED           Save GopMode failed
**/
EFI_STATUS
EFIAPI
SaveGopMode (
  VOID
  );

/**
Function to Restore the current GOP Mode after PBA during Ready to Boot

@retval EFI_SUCCESS               Restore GopMode is successfully done
@retval EFI_UNSUPPORTED           Restore GopMode failed
**/
EFI_STATUS
EFIAPI
RestoreGopMode (
  VOID
  );
#endif
