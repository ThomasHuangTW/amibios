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
/** @file IT5571DxeInit.c

  1. Port SIO DXE initial table and routine for GenericSio.c
  2. Define SIO BootScripTable table
**/
//----------------------------------------------------------------------
//Include Files
//----------------------------------------------------------------------
#include <Token.h>
#include <AmiDxeLib.h>
#include <AmiGenericSio.h>
#include <Library/AmiSioDxeLib.h>
#include <IT5571InitLib.h>

/**
  This function will clear SIO resource.

  @param  Dev                   Pointer to SIO device private data structure.
**/
VOID IT5571_ClearDevResource(
    IN  SIO_DEV2    *Dev
)
{
    //Enter Configuration Mode

    //Select device
    IoWrite8(IT5571_CONFIG_INDEX, IT5571_LDN_SEL_REGISTER);
    IoWrite8(IT5571_CONFIG_DATA, Dev->DeviceInfo->Ldn);

    //Clear Base Address
    IoWrite8(IT5571_CONFIG_INDEX, IT5571_BASE1_HI_REGISTER);
    IoWrite8(IT5571_CONFIG_DATA, 0);
    IoWrite8(IT5571_CONFIG_INDEX, IT5571_BASE1_LO_REGISTER);
    IoWrite8(IT5571_CONFIG_DATA, 0);
    //Clear Interrupt
    IoWrite8(IT5571_CONFIG_INDEX, IT5571_IRQ1_REGISTER);
    IoWrite8(IT5571_CONFIG_DATA, 0);
    //Exit Configuration Mode

    return;
}

//----------------------------------------------------------------------
// global function declare ; these functions are used for other files.
//----------------------------------------------------------------------

/**
  This function provide COMs initial routine in GenericSio.c

  @param  This                      AMI board initial protocol.
  @param  Function                  AMI sdl SIO initial routine.
  @param  ParameterBlock            SIO component initial routine parameters block...

  @retval  EFI_SUCCESS              Initial step successfully.
  @retval  EFI_INVALID_PARAMETER    Not find the initial step.
**/
EFI_STATUS IT5571_COM_Init(
    IN AMI_BOARD_INIT_PROTOCOL      *This,
    IN UINTN                        *Function,
    IN OUT VOID                     *ParameterBlock
)
{
    //Update Standard parameter block
    AMI_BOARD_INIT_PARAMETER_BLOCK  *Args=(AMI_BOARD_INIT_PARAMETER_BLOCK*)ParameterBlock;
    SIO_INIT_STEP                   InitStep=(SIO_INIT_STEP)Args->InitStep;
    AMI_SIO_PROTOCOL                *AmiSio=(AMI_SIO_PROTOCOL*)Args->Param1;
    EFI_PCI_IO_PROTOCOL             *PciIo=(EFI_PCI_IO_PROTOCOL*)Args->Param2;

    EFI_STATUS                      Status=EFI_SUCCESS;
    SIO_DEV2                        *Dev=(SIO_DEV2*)AmiSio;
    UINT8                           rv; //ComMode Register
    SIO_DEVICE_INIT_DATA            *IT5571_DXE_COM_Mode_Init_Table;
    UINT8                           TableSize;
    
    //Check if parameters passed are VALID and
    if(Args->Signature != AMI_SIO_PARAM_SIG) return EFI_INVALID_PARAMETER;

    switch (InitStep) {
    case isGetSetupData:
        //Clear Device Resource?
        if((!Dev->DeviceInfo->Implemented) || (!Dev->NvData.DevEnable)) {
            IT5571_ClearDevResource(Dev);
        }
        break;

    case isPrsSelect:
        break;

    case isBeforeActivate:
        //Only decode UART1/UART2. More others UART port is decode in PEI
        //Attention! Remove the more COM ports to PEI decode.
        if(Dev->DeviceInfo->Uid < 0x02) {
            //Decode?
            if(Dev->DeviceInfo->Implemented && Dev->NvData.DevEnable) {
                AmiSioLibSetLpcDeviceDecoding(PciIo,Dev->VlData.DevBase1, Dev->DeviceInfo->Uid, Dev->DeviceInfo->Type);
            } else {
                AmiSioLibSetLpcDeviceDecoding(PciIo,0, Dev->DeviceInfo->Uid, Dev->DeviceInfo->Type);
            }
        }
        
        GetSIOInitData(&IT5571_DXE_COM_Mode_Init_Table, &TableSize, SioDxeCOMInitBeforeActivate);    
        //Program COM RS485/RS232 Mode Registers.
        if(IT5571_DXE_COM_Mode_Init_Table[Dev->DeviceInfo->Uid].AndData8 == 0xFF) {
            rv=IT5571_DXE_COM_Mode_Init_Table[Dev->DeviceInfo->Uid].OrData8;
        } else {
            Status=AmiSio->Access(AmiSio, FALSE, FALSE, (UINT8)IT5571_DXE_COM_Mode_Init_Table[Dev->DeviceInfo->Uid].Reg16,&rv);
            ASSERT_EFI_ERROR(Status);
            rv &= IT5571_DXE_COM_Mode_Init_Table[Dev->DeviceInfo->Uid].AndData8;
            rv |= IT5571_DXE_COM_Mode_Init_Table[Dev->DeviceInfo->Uid].OrData8;
        }
        Status=AmiSio->Access(AmiSio,TRUE,FALSE, (UINT8)IT5571_DXE_COM_Mode_Init_Table[Dev->DeviceInfo->Uid].Reg16,&rv);
        ASSERT_EFI_ERROR(Status);
        break;

    case isGetModeData:
        break;

    case isAfterActivate:
        break;

    case isAfterBootScript:
        break;

#if  AMI_SIO_MINOR_VERSION >= 6
    case isAfterSmmBootScript:
        break;
#endif
#if  AMI_SIO_MINOR_VERSION >= 10        
    case isNonStdLogicalDev:
        Dev->StdLogicDev = TRUE;
        break;
#endif          
    default:
        Status = EFI_INVALID_PARAMETER;
    }//switch
    return Status;
}

/**
  This function provide KBC initial routine in GenericSio.c

  @param  This                      AMI board initial protocol.
  @param  Function                  AMI sdl SIO initial routine.
  @param  ParameterBlock            SIO component initial routine parameters block...

  @retval  EFI_SUCCESS              Initial step successfully.
  @retval  EFI_INVALID_PARAMETER    Not find the initial step.
**/
#if IT5571_KEYBOARD_PRESENT
EFI_STATUS IT5571_KBC_Init(
    IN AMI_BOARD_INIT_PROTOCOL      *This,
    IN UINTN                        *Function,
    IN OUT VOID                     *ParameterBlock
)
{
    //Update Standard parameter block
    AMI_BOARD_INIT_PARAMETER_BLOCK  *Args = (AMI_BOARD_INIT_PARAMETER_BLOCK*)ParameterBlock;
    SIO_INIT_STEP                   InitStep = (SIO_INIT_STEP)Args->InitStep;
    AMI_SIO_PROTOCOL                *AmiSio = (AMI_SIO_PROTOCOL*)Args->Param1;
    EFI_PCI_IO_PROTOCOL             *PciIo = (EFI_PCI_IO_PROTOCOL*)Args->Param2;
    SIO_DEV2                        *Dev = (SIO_DEV2*)AmiSio;
    EFI_STATUS                      Status = EFI_SUCCESS;
    
    //Check if parameters passed are VALID and
    if(Args->Signature != AMI_SIO_PARAM_SIG) return EFI_INVALID_PARAMETER;

    switch (InitStep) {
    case isGetSetupData:
    case isPrsSelect:
    case isAfterActivate:
    case isAfterBootScript:
    case isGetModeData:
#if  AMI_SIO_MINOR_VERSION >= 6
    case isAfterSmmBootScript:
#endif
        break;

    case isBeforeActivate:
        //Decode
        AmiSioLibSetLpcDeviceDecoding(PciIo,Dev->VlData.DevBase1, Dev->DeviceInfo->Uid, Dev->DeviceInfo->Type);
        break;
#if  AMI_SIO_MINOR_VERSION >= 10        
    case isNonStdLogicalDev:
        Dev->StdLogicDev = TRUE;
        break;
#endif  
    default:
        Status = EFI_INVALID_PARAMETER;
    } //switch

    return Status;
}
#endif

/**
  This function provide Shared Memory/Flash Interface initial routine in GenericSio.c

  @param  This                      AMI board initial protocol.
  @param  Function                  AMI sdl SIO initial routine.
  @param  ParameterBlock            SIO component initial routine parameters block...

  @retval  EFI_SUCCESS              Initial step successfully.
  @retval  EFI_INVALID_PARAMETER    Not find the initial step.
**/
#if IT5571_SMFI_PRESENT
EFI_STATUS IT5571_SMFI_Init(
    IN AMI_BOARD_INIT_PROTOCOL      *This,
    IN UINTN                        *Function,
    IN OUT VOID                     *ParameterBlock )
{
    //Update Standard parameter block
    AMI_BOARD_INIT_PARAMETER_BLOCK  *Args = (AMI_BOARD_INIT_PARAMETER_BLOCK*)ParameterBlock;
    SIO_INIT_STEP                   InitStep = (SIO_INIT_STEP)Args->InitStep;
    AMI_SIO_PROTOCOL                *AmiSio = (AMI_SIO_PROTOCOL*)Args->Param1;
    EFI_PCI_IO_PROTOCOL             *PciIo = (EFI_PCI_IO_PROTOCOL*)Args->Param2;
    SIO_DEV2                        *Dev = (SIO_DEV2*)AmiSio;
    EFI_STATUS                      Status = EFI_SUCCESS;
    UINT8                           RegValue;
    SIO_DEVICE_INIT_DATA            *IT5571_DXE_SMFI_Init_Table;
    UINT8                           TableSize;
    //Check if parameters passed are VALID and
    if(Args->Signature != AMI_SIO_PARAM_SIG) return EFI_INVALID_PARAMETER;

    switch (InitStep) {
    case isGetSetupData:
        //Clear Device Resource?
        if((!Dev->DeviceInfo->Implemented) || (!Dev->NvData.DevEnable)) {
            IT5571_ClearDevResource(Dev);
        }
        break;

    case isPrsSelect:
        break;

    case isBeforeActivate:

        GetSIOInitData(&IT5571_DXE_SMFI_Init_Table, &TableSize, SioDxeSmfiInitBeforeActivate);    
        //Program COM RS485/RS232 Mode Registers.
        if(IT5571_DXE_SMFI_Init_Table[Dev->DeviceInfo->Uid].AndData8 == 0xFF) {
            RegValue = IT5571_DXE_SMFI_Init_Table[Dev->DeviceInfo->Uid].OrData8;
        } else {
            Status = AmiSio->Access(AmiSio, FALSE, FALSE, (UINT8)IT5571_DXE_SMFI_Init_Table[Dev->DeviceInfo->Uid].Reg16, &RegValue);
            ASSERT_EFI_ERROR(Status);
            RegValue &= IT5571_DXE_SMFI_Init_Table[Dev->DeviceInfo->Uid].AndData8;
            RegValue |= IT5571_DXE_SMFI_Init_Table[Dev->DeviceInfo->Uid].OrData8;
        }
        Status = AmiSio->Access(AmiSio, TRUE, FALSE, (UINT8)IT5571_DXE_SMFI_Init_Table[Dev->DeviceInfo->Uid].Reg16, &RegValue);
        ASSERT_EFI_ERROR(Status);
        break;
    case isGetModeData:
        break;

    case isAfterActivate:
        break;

    case isAfterBootScript:
        break;

#if  AMI_SIO_MINOR_VERSION >= 6
    case isAfterSmmBootScript:
        break;
#endif 
#if  AMI_SIO_MINOR_VERSION >= 10        
    case isNonStdLogicalDev:
        Dev->StdLogicDev = TRUE;
        break;
#endif  
    default:
        Status = EFI_INVALID_PARAMETER;
    } //switch

    return Status;
}
#endif

/**
  This function provide Power Management I/F Channel 2 initial routine in GenericSio.c

  @param  This                      AMI board initial protocol.
  @param  Function                  AMI sdl SIO initial routine.
  @param  ParameterBlock            SIO component initial routine parameters block...

  @retval  EFI_SUCCESS              Initial step successfully.
  @retval  EFI_INVALID_PARAMETER    Not find the initial step.
**/
#if IT5571_PMC2_PRESENT
EFI_STATUS IT5571_PMC_Init(
    IN AMI_BOARD_INIT_PROTOCOL      *This,
    IN UINTN                        *Function,
    IN OUT VOID                     *ParameterBlock )
{
    //Update Standard parameter block
    AMI_BOARD_INIT_PARAMETER_BLOCK  *Args = (AMI_BOARD_INIT_PARAMETER_BLOCK*)ParameterBlock;
    SIO_INIT_STEP                   InitStep = (SIO_INIT_STEP)Args->InitStep;
    AMI_SIO_PROTOCOL                *AmiSio = (AMI_SIO_PROTOCOL*)Args->Param1;
    EFI_PCI_IO_PROTOCOL             *PciIo = (EFI_PCI_IO_PROTOCOL*)Args->Param2;
    SIO_DEV2                        *Dev = (SIO_DEV2*)AmiSio;
    EFI_STATUS                      Status = EFI_SUCCESS;
    UINT8                           RegValue;
    SIO_DEVICE_INIT_DATA            *IT5571_DXE_PMC_Init_Table;
    UINT8                           TableSize;

    //Check if parameters passed are VALID and
    if(Args->Signature != AMI_SIO_PARAM_SIG) return EFI_INVALID_PARAMETER;

    switch (InitStep) {
    case isGetSetupData:
        //Clear Device Resource?
        if((!Dev->DeviceInfo->Implemented) || (!Dev->NvData.DevEnable)) {
            IT5571_ClearDevResource(Dev);
        }
        break;

    case isPrsSelect:
        break;

    case isBeforeActivate:
        GetSIOInitData(&IT5571_DXE_PMC_Init_Table, &TableSize, SioDxePmcInitBeforeActivate);    
        //Program COM RS485/RS232 Mode Registers.
        if(IT5571_DXE_PMC_Init_Table[Dev->DeviceInfo->Uid].AndData8 == 0xFF) {
            RegValue = IT5571_DXE_PMC_Init_Table[Dev->DeviceInfo->Uid].OrData8;
        } else {
            Status = AmiSio->Access(AmiSio, FALSE, FALSE, (UINT8)IT5571_DXE_PMC_Init_Table[Dev->DeviceInfo->Uid].Reg16, &RegValue);
            ASSERT_EFI_ERROR(Status);
            RegValue &= IT5571_DXE_PMC_Init_Table[Dev->DeviceInfo->Uid].AndData8;
            RegValue |= IT5571_DXE_PMC_Init_Table[Dev->DeviceInfo->Uid].OrData8;
        }
        Status = AmiSio->Access(AmiSio, TRUE, FALSE, (UINT8)IT5571_DXE_PMC_Init_Table[Dev->DeviceInfo->Uid].Reg16, &RegValue);
        ASSERT_EFI_ERROR(Status);
        break;
    case isGetModeData:
        break;

    case isAfterActivate:
        break;

    case isAfterBootScript:
        break;

#if  AMI_SIO_MINOR_VERSION >= 6
    case isAfterSmmBootScript:
        break;
#endif 
#if  AMI_SIO_MINOR_VERSION >= 10        
    case isNonStdLogicalDev:
        Dev->StdLogicDev = TRUE;
        break;
#endif  
    default:
        Status = EFI_INVALID_PARAMETER;
    } //switch

    return Status;
}
#endif

/**
  This function provide RTC-like Timer initial routine in GenericSio.c

  @param  This                      AMI board initial protocol.
  @param  Function                  AMI sdl SIO initial routine.
  @param  ParameterBlock            SIO component initial routine parameters block...

  @retval  EFI_SUCCESS              Initial step successfully.
  @retval  EFI_INVALID_PARAMETER    Not find the initial step.
**/
#if IT5571_RTCT_PRESENT
EFI_STATUS IT5571_RTCT_Init(
    IN AMI_BOARD_INIT_PROTOCOL      *This,
    IN UINTN                        *Function,
    IN OUT VOID                     *ParameterBlock )
{
    //Update Standard parameter block
    AMI_BOARD_INIT_PARAMETER_BLOCK  *Args = (AMI_BOARD_INIT_PARAMETER_BLOCK*)ParameterBlock;
    SIO_INIT_STEP                   InitStep = (SIO_INIT_STEP)Args->InitStep;
    AMI_SIO_PROTOCOL                *AmiSio = (AMI_SIO_PROTOCOL*)Args->Param1;
    EFI_PCI_IO_PROTOCOL             *PciIo = (EFI_PCI_IO_PROTOCOL*)Args->Param2;
    SIO_DEV2                        *Dev = (SIO_DEV2*)AmiSio;
    EFI_STATUS                      Status = EFI_SUCCESS;
    UINT8                           RegValue;
    SIO_DEVICE_INIT_DATA            *IT5571_DXE_RTCT_Init_Table;
    UINT8                           TableSize;

    //Check if parameters passed are VALID and
    if(Args->Signature != AMI_SIO_PARAM_SIG) return EFI_INVALID_PARAMETER;

    switch (InitStep) {
    case isGetSetupData:
        //Clear Device Resource?
        if((!Dev->DeviceInfo->Implemented) || (!Dev->NvData.DevEnable)) {
            IT5571_ClearDevResource(Dev);
        }
        break;

    case isPrsSelect:
        break;

    case isBeforeActivate:        
        GetSIOInitData(&IT5571_DXE_RTCT_Init_Table, &TableSize, SioDxeRtctInitBeforeActivate);    
        //Program COM RS485/RS232 Mode Registers.
        if(IT5571_DXE_RTCT_Init_Table[Dev->DeviceInfo->Uid].AndData8 == 0xFF) {
            RegValue = IT5571_DXE_RTCT_Init_Table[Dev->DeviceInfo->Uid].OrData8;
        } else {
            Status = AmiSio->Access(AmiSio, FALSE, FALSE, (UINT8)IT5571_DXE_RTCT_Init_Table[Dev->DeviceInfo->Uid].Reg16, &RegValue);
            ASSERT_EFI_ERROR(Status);
            RegValue &= IT5571_DXE_RTCT_Init_Table[Dev->DeviceInfo->Uid].AndData8;
            RegValue |= IT5571_DXE_RTCT_Init_Table[Dev->DeviceInfo->Uid].OrData8;
        }
        Status = AmiSio->Access(AmiSio, TRUE, FALSE, (UINT8)IT5571_DXE_RTCT_Init_Table[Dev->DeviceInfo->Uid].Reg16, &RegValue);
        ASSERT_EFI_ERROR(Status);
        break;
    case isGetModeData:
        break;

    case isAfterActivate:
        break;

    case isAfterBootScript:
        break;

#if  AMI_SIO_MINOR_VERSION >= 6
    case isAfterSmmBootScript:
        break;
#endif 
#if  AMI_SIO_MINOR_VERSION >= 10        
    case isNonStdLogicalDev:
        Dev->StdLogicDev = TRUE;
        break;
#endif  
    default:
        Status = EFI_INVALID_PARAMETER;
    } //switch

    return Status;
}
#endif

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
