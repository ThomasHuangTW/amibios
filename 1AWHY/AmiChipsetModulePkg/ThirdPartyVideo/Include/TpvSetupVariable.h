//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2019, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

#ifndef _TPV_SETUP_VARIABLE_H_
#define _TPV_SETUP_VARIABLE_H_

#pragma pack(1)
typedef struct {
  UINT8                       TPVInterfaceRtUpdated;    // To indicate TPV variable has been updated during RT 
  UINT8                       SetupDisplayMode;
  UINT8                       PrimaryDisplay; 
  UINTN                       TpvNvsAddress;
} TPV_SETUP_DATA;

//
// Display Mode Flag defination
//
typedef enum {
  iGPU_ONLY = 1,
  dGPU_ONLY,
  MSHybrid,
  Dynamic
} TPV_DISPLAY_MODE_DEFINATION;

#pragma pack()
#endif
