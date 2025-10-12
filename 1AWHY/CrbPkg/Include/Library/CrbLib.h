//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2019, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************


//*************************************************************************
// $Header: $
//
// $Revision: $
//
// $Date: $
//*************************************************************************

#ifndef __CRBLIB_H__
#define __CRBLIB_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  EFI_HOB_GUID_TYPE     EfiHobGuidType;
  UINT16                AmiBoardId;
  UINT32                EcSmiGpio;
  UINT32                EcLowPowerExitGpio;
  UINT64                PciReservedMemAbove4GBBase;
  UINT64                PciReservedMemAbove4GBLimit;
  UINT64                PciReservedPMemAbove4GBBase;
  UINT64                PciReservedPMemAbove4GBLimit;
  UINT8                 Reserved[128];
} AMI_BOARDID_HOB;


#ifdef __cplusplus
}
#endif
#endif

