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
/** @file OEMInitDataTable.h
    This contains the initialization tables of the Super IO.
**/
#ifndef  _OEMINITDATATABLE_H_
#define  _OEMINITDATATABLE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <Token.h>

/**
 *  SerialPortDecodeTable[]
 *   This table will only initialize the Serial port for debug purpose.
 *   For other registers, please fill PeiDecodeTable[].
 */
IO_DECODE_DATA SerialPortDecodeTable[]=
{
    // -----------------------------
    //|  BaseAdd | UID  | Type |
    // -----------------------------
    {IT5571_CONFIG_INDEX, 2, 0xFF},
    //Below decode is for DEBUG Mode
    {DEBUG_COM_PORT_ADDR, 0x00, dsUART},
};

/**
 *  SerialPortInitTable[]
 *   This table will only initialize the Serial port for debug purpose.
 *   For other registers, please fill PeiInitTable[].
 */
SIO_DEVICE_INIT_DATA SerialPortInitTable[]=
{
    // -----------------------------
    //|  Addr | DataMask  | DataValue |
    // -----------------------------
    //------------------------------------------------------------------
    // Enter Configuration Mode.
    //------------------------------------------------------------------

    //------------------------------------------------------------------
    // Before init all logical devices, program Global register if needed.
    //------------------------------------------------------------------
    {IT5571_CONFIG_INDEX, 0x00, 0x23},
    {IT5571_CONFIG_DATA,  0xFE, 0x01},//[bit0]Enable All Logical device

    //------------------------------------------------------------------
    // Initialize the Serial Port for debug usage. Default is COMA
    //------------------------------------------------------------------
    // Select device
    {IT5571_CONFIG_INDEX, 0x00, IT5571_LDN_SEL_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, DEBUG_LDN_UART},
    // Program Base Addr
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE1_LO_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, (UINT8)(DEBUG_COM_PORT_ADDR & 0xFF)},
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE1_HI_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, (UINT8)(DEBUG_COM_PORT_ADDR >> 8)},
    // Activate Device
    {IT5571_CONFIG_INDEX, 0x00, IT5571_ACTIVATE_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, IT5571_ACTIVATE_VALUE},

    //------------------------------------------------------------------
    // After init all logical devices,  Exit Configuration Mode.
    //------------------------------------------------------------------
};


/**
 *  PeiDecodeTable[]
 *   This Table will be loaded in PeiInit.c
 */
IO_DECODE_DATA PeiDecodeTable[]=
{
    // -----------------------------
    //|  BaseAdd | UID  | Type |
    // -----------------------------
    {IT5571_CONFIG_INDEX, 2, 0xFF},
    //Decode for KBC
#if (IT5571_KEYBOARD_PRESENT)
    {0x60, 0, dsPS2K},                                  // KBC decode
#endif
    //Below decode is for recovery mode
#if (IT5571_RECOVERY_SUPPORT)
#if SerialRecovery_SUPPORT 
    {RECOVERY_COM_PORT_ADDR, 0x00, dsUART},
#endif
#endif
    //Below decode is for SIO generic IO decode
#if defined(IT5571_TOTAL_BASE_ADDRESS) && (IT5571_TOTAL_BASE_ADDRESS != 0)
    {IT5571_TOTAL_BASE_ADDRESS, IT5571_TOTAL_LENGTH, 0xFF},
#endif
    // !!!!Attention!!!!This is necessary
    //OEM_TODO//OEM_TODO//OEM_TODO//OEM_TODO
    // If your COM port number > 2 , you'd add more table for more COM ports.
    // Add more OEM IO decode below.
#if (IT5571_CIR_PORT_PRESENT)
    {0x3E0, 0x10, 0xFF},//for CIR
#endif
};

/**
 *  PeiInitTable[]
 *   This Table will be loaded in PeiInit.c
 */
SIO_DEVICE_INIT_DATA PeiInitTable[]=
{
    // -----------------------------
    //|  Addr | DataMask  | DataValue |
    // -----------------------------

    //------------------------------------------------------------------
    // Enter Configuration Mode.
    //------------------------------------------------------------------

    //------------------------------------------------------------------
    // Before init all logical devices, program Global register if needed.
    //------------------------------------------------------------------
    {IT5571_CONFIG_INDEX, 0x00, 0x23},
    {IT5571_CONFIG_DATA,  0xFE, 0x01},//[bit0]Enable All Logical device
    //------------------------------------------------------------------
    // Initialize KBC if exist
    //------------------------------------------------------------------
#if (IT5571_KEYBOARD_PRESENT)
    // Select device KEYBOARD
    {IT5571_CONFIG_INDEX, 0x00, IT5571_LDN_SEL_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, IT5571_LDN_PS2K},
    // Program Base Addr
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE1_HI_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, 0x00},
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE1_LO_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, 0x60},
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE2_HI_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, 0x00},
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE2_LO_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, 0x64},
    
    // Program Interrupt
    {IT5571_CONFIG_INDEX, 0x00, IT5571_IRQ1_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, 0x01},
    {IT5571_CONFIG_INDEX, 0x00, IT5571_IRQ2_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, 0x0C},
    // Activate Device
    {IT5571_CONFIG_INDEX, 0x00, IT5571_ACTIVATE_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, IT5571_ACTIVATE_VALUE},
#else
    // Deactivate Device
    {IT5571_CONFIG_INDEX, 0x00, IT5571_LDN_SEL_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, IT5571_LDN_PS2K},
    {IT5571_CONFIG_INDEX, 0x00, IT5571_ACTIVATE_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, IT5571_DEACTIVATE_VALUE},
#endif //IT5571_KEYBOARD_PRESENT

    //------------------------------------------------------------------
    // Initialize Serial Port and Floppy Controller for Recovery
    //------------------------------------------------------------------
#if (IT5571_RECOVERY_SUPPORT)
    // Select device
    {IT5571_CONFIG_INDEX, 0x00, IT5571_LDN_SEL_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, RECOVERY_LDN_UART},
    // Program Base Addr
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE1_LO_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, (UINT8)(RECOVERY_COM_PORT_ADDR & 0xFF)},
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE1_HI_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, (UINT8)(RECOVERY_COM_PORT_ADDR >> 8)},
    // Activate Device
    {IT5571_CONFIG_INDEX, 0x00, IT5571_ACTIVATE_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, IT5571_ACTIVATE_VALUE},

#endif //IT5571_RECOVERY_SUPPORT
    
#if (IT5571_CIR_PORT_PRESENT)   
    // Select device
    {IT5571_CONFIG_INDEX, 0x00, IT5571_LDN_SEL_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, 0x0A},
    //CIR Enabled
    {IT5571_CONFIG_INDEX, 0x00, 0x30},
    {IT5571_CONFIG_DATA,  0x00, 0x01},
    // Program Base Addr
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE1_LO_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, 0xE0},
    {IT5571_CONFIG_INDEX, 0x00, IT5571_BASE1_HI_REGISTER},
    {IT5571_CONFIG_DATA,  0x00, 0x03},
#endif

    //------------------------------------------------------------------
    // Program and initialize some logical device if needed.
    //------------------------------------------------------------------    

	//Disable some logical device if default is enable when device token is not present.

    //------------------------------------------------------------------
    // After init all logical devices, program Global register if needed.
    //------------------------------------------------------------------

    //------------------------------------------------------------------
    // After init all logical devices,  Exit Configuration Mode.
    //------------------------------------------------------------------
};


///---------------------------------------------------------------------
///This table will be filled when COMs isBeforeActivate.
///---------------------------------------------------------------------
SIO_DEVICE_INIT_DATA   DXE_COM_Init_Table_Before_Active[] = {
    //-----------------------------
    //| Reg8 | AndData8  | OrData8  |
    //-----------------------------
    //OEM_TODO: Base on OEM board.
    //Program High Speed Baud Rate Select Registers.
    {0xF0, 0xFD, 0x00}, //Bits 1: Select the baud rate of UART1 can be up to 230.4K/460.8K baud. 0: Not selected 1:selected
    {0xF0, 0xFD, 0x00}, //Bits 1: Select the baud rate of UART2 can be up to 230.4K/460.8K baud. 0: Not selected 1:selected
};

///---------------------------------------------------------------------
///This table will be filled when PMC2 isBeforeActivate.
///---------------------------------------------------------------------
SIO_DEVICE_INIT_DATA   DXE_PMC_Init_Table_Before_Active[] = {
    // -----------------------------
    //| Reg16 | AndData8  | OrData8  |
    // -----------------------------
    // OEM_TODO: Base on OEM board.
    {0x07, 0x00, IT5571_LDN_PMC2},

};
///---------------------------------------------------------------------
///This table will be filled when SMFI isBeforeActivate.
///---------------------------------------------------------------------
SIO_DEVICE_INIT_DATA   DXE_SMFI_Init_Table_Before_Active[] = {
    //-----------------------------
    //| Reg16 | AndData8  | OrData8  |
    //-----------------------------
    //OEM_TODO: Base on OEM board.
    {0x07, 0x00, IT5571_LDN_SMFI},  //

}; //DXE_SMFI_Init_Table_Before_Active

///---------------------------------------------------------------------
///This table will be filled when RTCT isBeforeActivate.
///---------------------------------------------------------------------
SIO_DEVICE_INIT_DATA   DXE_RTCT_Init_Table_Before_Active[] = {
    //-----------------------------
    //| Reg16 | AndData8  | OrData8  |
    //-----------------------------
    //OEM_TODO: Base on OEM board.
    {0x07, 0x00, IT5571_LDN_RTCT},
}; //DXE_RTCT_Init_Table_Before_Active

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
