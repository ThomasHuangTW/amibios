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
/** @file IT5571InitDataLib.c
    This contains the get table functions of the Super IO.
**/
#include <Token.h>
#include <Library\AmiSioDxeLib.h>
#include <IT5571InitLib.h>
#include <IT5571InitDataTableFile.h>

/**
    Get IO Decode Data table.

    @param  **IODecodeTable  Pointer to the decode table.
    @param  *Size            Pointer to the table size.

    @retval None
**/
VOID GetSIODecodeData(IO_DECODE_DATA **IODecodeTable, UINT8 *Size, UINT8 Stage)
{
    switch(Stage)
    {
        case SioSerialPortLib:
            *IODecodeTable = SerialPortDecodeTable;
            *Size = sizeof(SerialPortDecodeTable)/sizeof(IO_DECODE_DATA);
            break;

        case SioPeiInit:
            *IODecodeTable = PeiDecodeTable;
            *Size = sizeof(PeiDecodeTable)/sizeof(IO_DECODE_DATA);
            break;
    }
}

/**
    Get SIO Initialization Data table.

    @param  **SIOInitTable  Pointer to the initialization table.
    @param  *Size           Pointer to the table size.

    @retval None
**/
VOID GetSIOInitData(SIO_DEVICE_INIT_DATA **SIOInitTable, UINT8 *Size, UINT8 Stage)
{
    switch(Stage)
    {
        case SioSerialPortLib:
            *SIOInitTable = SerialPortInitTable;
            *Size = sizeof(SerialPortInitTable)/sizeof(SIO_DEVICE_INIT_DATA);
            break;
            
        case SioPeiInit:
            *SIOInitTable = PeiInitTable;
            *Size = sizeof(PeiInitTable)/sizeof(SIO_DEVICE_INIT_DATA);
            break;
            
        case SioDxePmcInitBeforeActivate:
              *SIOInitTable = DXE_PMC_Init_Table_Before_Active;
              *Size = sizeof(DXE_PMC_Init_Table_Before_Active)/sizeof(SIO_DEVICE_INIT_DATA);
              break;
              
        case SioDxeSmfiInitBeforeActivate:
            *SIOInitTable = DXE_SMFI_Init_Table_Before_Active;
            *Size = sizeof(DXE_SMFI_Init_Table_Before_Active)/sizeof(SIO_DEVICE_INIT_DATA);
            break;

        case SioDxeRtctInitBeforeActivate:
            *SIOInitTable = DXE_RTCT_Init_Table_Before_Active;
            *Size = sizeof(DXE_RTCT_Init_Table_Before_Active)/sizeof(SIO_DEVICE_INIT_DATA);
            break;

        case SioDxeCOMInitBeforeActivate:
            *SIOInitTable = DXE_COM_Init_Table_Before_Active;
            *Size = sizeof(DXE_COM_Init_Table_Before_Active)/sizeof(SIO_DEVICE_INIT_DATA);
            break;
            
    }
}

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
