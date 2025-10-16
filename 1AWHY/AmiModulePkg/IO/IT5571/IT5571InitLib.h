//**********************************************************************
//**********************************************************************
//**                                                                  **
//**        (C)Copyright 1985-2019, American Megatrends, Inc.         **
//**                                                                  **
//**                       All Rights Reserved.                       **
//**                                                                  **
//**         5555 Oakbrook Pkwy, Suite 200, Norcross, GA 30093        **
//**                                                                  **
//**                       Phone: (770)-246-8600                      **
//**                                                                  **
//**********************************************************************
//**********************************************************************
/** @file IT5571InitLib.h
    This contains the function definitions of IT5571InitDataLib.
**/
#ifndef  _IT5571INITLIB_H_
#define  _IT5571INITLIB_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
    Enumeration for Stage in GetSIOInitData
**/
enum
{
    SioSerialPortLib,
    SioPeiInit,
    SioDxePmcInitBeforeActivate,
    SioDxeSmfiInitBeforeActivate,
    SioDxeRtctInitBeforeActivate,
    SioDxeCOMInitBeforeActivate
};

/**
    Function Definitions
**/
VOID GetSIODecodeData(IO_DECODE_DATA **IoDecodeTable, UINT8 *Size, UINT8 Stage);
VOID GetSIOInitData(SIO_DEVICE_INIT_DATA **SIOInitTable, UINT8 *Size, UINT8 Stage);

#ifdef __cplusplus
}
#endif
#endif
//**********************************************************************
//**********************************************************************
//**                                                                  **
//**        (C)Copyright 1985-2019, American Megatrends, Inc.         **
//**                                                                  **
//**                       All Rights Reserved.                       **
//**                                                                  **
//**         5555 Oakbrook Pkwy, Suite 200, Norcross, GA 30093        **
//**                                                                  **
//**                       Phone: (770)-246-8600                      **
//**                                                                  **
//**********************************************************************
//**********************************************************************
