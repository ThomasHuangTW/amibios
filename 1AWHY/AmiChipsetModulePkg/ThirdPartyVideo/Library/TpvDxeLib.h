//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2019, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

#ifndef _TPV_DXE_LIB_H_
#define _TPV_DXE_LIB_H_

EFI_STATUS
DxeScanEndpointBusDevFunc(
  IN       UINT8    SecBus,
  IN       UINT8    SubBus,
  OUT      UINT32   *EndpointBus,
  OUT      UINT32   *EndpointDev,
  OUT      UINT32   *EndpointFunc,
  OUT      UINT8    *IsBridgeDevice
  );
#endif

