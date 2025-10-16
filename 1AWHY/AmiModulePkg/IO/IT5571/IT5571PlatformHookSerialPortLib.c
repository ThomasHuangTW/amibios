//**********************************************************************
//**********************************************************************
//**                                                                  **
//**        (C)Copyright 1985-2019, American Megatrends, Inc.         **
//**                                                                  **
//**                       All Rights Reserved.                       **
//**                                                                  **
//**      5555 Oakbrook Parkway, Suite 200, Norcross, GA 30093        **
//**                                                                  **
//**                       Phone: (770)-246-8600                      **
//**                                                                  **
//**********************************************************************
//**********************************************************************
/** @file IT5571PlatformHookSerialPortLib.c
  The file initialize the serial port for PlatformHookLib.
**/

//----------------------------------------------------------------------
// Include Files
//----------------------------------------------------------------------
#include <Token.h>
#include <Library/AmiSioPeiLib.h>
#include <IT5571InitLib.h>

/**
  Performs platform specific initialization required for the CPU to access
  the hardware associated with a SerialPortLib instance.  This function does
  not initialize the serial port hardware itself.  Instead, it initializes
  hardware devices that are required for the CPU to access the serial port
  hardware.  This function may be called more than once.

  @retval  RETURN_SUCCESS    The platform specific initialization succeeded.
  @retval  Others            The platform specific initialization could not be completed.
**/
RETURN_STATUS
EFIAPI
PlatformHookSerialPortInitialize (VOID)
{
    UINT8                Index;
    UINT8                TableSize;
    IO_DECODE_DATA       *IT5571SerialPortDebugDecodeTable;
    SIO_DEVICE_INIT_DATA *IT5571SerialPortDebugInitTable;
    
    /**
     *  Get the IO Decode Table and call AmiSioLibSetLpcDeviceDecoding to decode it.
     */
    GetSIODecodeData(&IT5571SerialPortDebugDecodeTable, &TableSize, SioSerialPortLib);
    for(Index = 0;Index < TableSize;Index++)
        AmiSioLibSetLpcDeviceDecoding(NULL, \
                                      IT5571SerialPortDebugDecodeTable[Index].BaseAdd, \
                                      IT5571SerialPortDebugDecodeTable[Index].UID, \
                                      IT5571SerialPortDebugDecodeTable[Index].Type);
    
    /**
     *  Get the Initialization Table and call ProgramRtRegisterTable to program the registers.
     */
    GetSIOInitData(&IT5571SerialPortDebugInitTable, &TableSize, SioSerialPortLib);
    ProgramRtRegisterTable(0x00, IT5571SerialPortDebugInitTable, TableSize);

    return  RETURN_SUCCESS;
}

//**********************************************************************
//**********************************************************************
//**                                                                  **
//**        (C)Copyright 1985-2019, American Megatrends, Inc.         **
//**                                                                  **
//**                       All Rights Reserved.                       **
//**                                                                  **
//**      5555 Oakbrook Parkway, Suite 200, Norcross, GA 30093        **
//**                                                                  **
//**                       Phone: (770)-246-8600                      **
//**                                                                  **
//**********************************************************************
//**********************************************************************
