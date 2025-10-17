//**********************************************************************
//**********************************************************************
//**                                                                  **
//**        (C)Copyright 1985-2010, American Megatrends, Inc.         **
//**                                                                  **
//**                       All Rights Reserved.                       **
//**                                                                  **
//**      5555 Oakbrook Parkway, Suite 200, Norcross, GA 30093        **
//**                                                                  **
//**                       Phone: (770)-246-8600                      **
//**                                                                  **
//**********************************************************************
//**********************************************************************

//**********************************************************************
// $Header: /Alaska/Tools/template.c 6     1/13/10 2:13p Felixp $
//
// $Revision: 6 $
//
// $Date: 1/13/10 2:13p $
//**********************************************************************
// Revision History
// ----------------
// $Log: /Alaska/Tools/template.c $
// 
// 6     1/13/10 2:13p Felixp
// 
//**********************************************************************
//<AMI_FHDR_START>
//
// Name:  <This File's Name>
//
// Description:	
//
//<AMI_FHDR_END>
//**********************************************************************
#include <Efi.h>
#include <Token.h>
#include <Setup.h>
#include <AmiPeiLib.h>
#include <AmiDxeLib.h>
#include <AmiCspLib.h>

//EIP138570+>>> ( Hang up when update BIOS by AFUWIN )
extern UINTN
EFIAPI
MicroSecondDelay (
  IN      UINTN                     MicroSeconds
  );
//EIP138570+>>>

EFI_STATUS
OemSendEcCommand (
  UINT8                 PORT,
  UINT8                 Command
  )
{
	EFI_STATUS Status;
	UINTN         Index;
	UINT8         EcStatus;
	UINT8         CommPORT;

	EcStatus = 0;
	Index = 0;

	// Locate CpuIo protocol
	CommPORT = (PORT==0x60) ? C_64_PORT : C_66_PORT ; 
	// Wait for EC to be ready (with a timeout)
	EcStatus = IoRead8(CommPORT);
	while (((EcStatus & OEMEC_IBF) != 0) && (Index < OEMEC_TIME_OUT)) 
	{
		//pBS->Stall(15);
		MicroSecondDelay(15); //EIP138570+
		EcStatus = IoRead8(CommPORT);
		Index++;
	}
	if (Index >= OEMEC_TIME_OUT)
	{
		Status = EFI_DEVICE_ERROR;
		return Status;
	}

	// Send the EC command
	IoWrite8(CommPORT,Command);

	Status = EFI_SUCCESS;
	return Status;
} // OemSendEcCommand

EFI_STATUS
OemSendEcData (
  UINT8                 PORT,
  UINT8                 Data
  )
{
	EFI_STATUS Status;
	UINTN         Index;
	UINT8         EcStatus;
	UINT8         DataPORT;
	UINT8         CommPORT; 

	Index = 0;

	// Locate CpuIo protocol
	DataPORT = (PORT==0x60) ? D_60_PORT : D_62_PORT;
	CommPORT = (PORT==0x60) ? C_64_PORT : C_66_PORT;

	// Wait for EC to be ready (with a timeout)
	EcStatus = IoRead8(CommPORT);
	while (((EcStatus & OEMEC_IBF) != 0) && (Index < OEMEC_TIME_OUT))
	{
		//pBS->Stall(15);
		MicroSecondDelay(15); //EIP138570+
		EcStatus = IoRead8(CommPORT);
		Index++;
	}
	if (Index >= OEMEC_TIME_OUT)
	{
		Status = EFI_DEVICE_ERROR;
		return Status;
	}

	// Send the data and return
	IoWrite8(DataPORT,Data);
	Status = EFI_SUCCESS;
	return Status;
} // OemSendEcData


EFI_STATUS
OemReceiveEcData (
  UINT8   PORT,
  UINT8   *Data
 )
{
	EFI_STATUS Status;
	UINTN         Index;
	UINT8         EcStatus;  
	UINT8         CommPORT;
	UINT8         DataPORT;

	Index = 0;

	// Locate CpuIo protocol
	DataPORT = (PORT==0x60) ? D_60_PORT : D_62_PORT;
	CommPORT = (PORT==0x60) ? C_64_PORT : C_66_PORT;

	// Wait for EC to be ready (with a timeout)
	EcStatus = IoRead8(CommPORT);

	while (((EcStatus & OEMEC_OBF) == 0) && (Index < OEMEC_TIME_OUT))
	{
		//pBS->Stall(15);
		MicroSecondDelay(15); //EIP138570+
		EcStatus = IoRead8(CommPORT);
		Index++;
	}
	if (Index >= OEMEC_TIME_OUT)
	{
		Status = EFI_DEVICE_ERROR;
		return Status;
	}

	// Read EC data and return
	*Data = IoRead8(DataPORT);   
	Status = EFI_SUCCESS;
	return Status;
} // OemReceiveEcData

EFI_STATUS
OemWait4EcObe (
  UINT8   PORT
 )
{
	EFI_STATUS Status;
	UINTN         Index;
	UINT8         EcStatus;  
	UINT8         CommPORT;
	UINT8         DataPORT;
	UINT8         Data;

	Index = 0;

	DataPORT = (PORT==0x60) ? D_60_PORT : D_62_PORT;
	CommPORT = (PORT==0x60) ? C_64_PORT : C_66_PORT;
	
	// Wait for EC Obe empty ready (with a timeout)
	EcStatus = IoRead8(CommPORT);
	while (((EcStatus & OEMEC_OBF) != 0) && (Index < OEMEC_TIME_OUT))
	{
		Data = IoRead8(DataPORT);
		IoWrite8(0x80,Data);
		//pBS->Stall(5*1000);
		MicroSecondDelay(5*1000); //EIP138570+
		EcStatus = IoRead8(CommPORT);
		Index++;
	}
	if (Index >= OEMEC_TIME_OUT)
	{
		Status = EFI_DEVICE_ERROR;
		return Status;
	}

	Status = EFI_SUCCESS;
	return Status;
} // OemWait4EcObe

EFI_STATUS
OemWait4EcIbe (
  UINT8   PORT
 )
{
	EFI_STATUS Status;
	UINTN         Index;
	UINT8         EcStatus;  
	UINT8         CommPORT;

	Index = 0;

	CommPORT = (PORT==0x60) ? C_64_PORT : C_66_PORT ; 

	// Wait for EC Obe empty ready (with a timeout)
	EcStatus = IoRead8(CommPORT);
	while (((EcStatus & OEMEC_IBF) != 0) && (Index < OEMEC_TIME_OUT))
	{
		//pBS->Stall(15);
		MicroSecondDelay(15); //EIP138570+
		EcStatus = IoRead8(CommPORT);
		Index++;
	}

	if (Index >= OEMEC_TIME_OUT)
	{
		Status = EFI_DEVICE_ERROR;
		return Status;
	}

	Status = EFI_SUCCESS;
	return Status;
} // OemWait4EcIbe

//
//; EC command
//; Data to write to EC
EFI_STATUS
OemEcCommandData(
     UINT8   PORT,
     UINT8   Command,
     UINT8   Data
)
{
	EFI_STATUS Status = EFI_SUCCESS;

	Status =  OemWait4EcIbe (PORT);
	if(EFI_ERROR(Status))
		return Status;
     
	OemWait4EcObe (PORT);
	if(EFI_ERROR(Status))
		return Status;
     
	OemSendEcCommand (PORT, Command);
	if(EFI_ERROR(Status))
		return Status;
     
	OemWait4EcIbe (PORT);
	if(EFI_ERROR(Status))
		return Status;
     
	OemSendEcData (PORT, Data);
	if(EFI_ERROR(Status))
		return Status;
	     
	OemWait4EcObe (PORT);
	if(EFI_ERROR(Status))
		return Status;
	     
	 return Status;
} // OemEcCommandData

EFI_STATUS
OemSetECRAM(
  UINT8   PORT,
  UINT8   Address,
  UINT8   Data
)
{
	EFI_STATUS Status = EFI_SUCCESS;
	// Set Common EC RAM Page
	Status = OemEcCommandData(PORT, ITE_SET_INDEX_PAGE, ECNAME_SPACE);
	if(EFI_ERROR(Status))
		return Status;

	Status = OemEcCommandData(PORT, ITE_SET_INDEX_OFFSET, Address);
	if(EFI_ERROR(Status))
		return Status;
	
	Status = OemEcCommandData(PORT, ITE_WRITE_DATA_CMD, Data);
	if(EFI_ERROR(Status))
		return Status;
	
	return Status;
} // OemSetECRAM

EFI_STATUS
OemGetECRAM(
  UINT8   PORT,
  UINT8   Address,
  UINT8   *Data
)
{
	EFI_STATUS Status;
	UINTN         Index;
	UINT8         EcStatus;  
	UINT8         CommPORT;
	UINT8         DataPORT;
     
	Index = 0;

	DataPORT = (PORT==0x60) ? D_60_PORT : D_62_PORT;
	CommPORT = (PORT==0x60) ? C_64_PORT : C_66_PORT;

	// Set Common EC RAM Page
	Status = OemEcCommandData(DataPORT, ITE_SET_INDEX_PAGE, ECNAME_SPACE);
	if(EFI_ERROR(Status))
		return Status;
	
	Status = OemEcCommandData(DataPORT, ITE_SET_INDEX_OFFSET, Address);
	if(EFI_ERROR(Status))
		return Status;
	
	Status = OemSendEcCommand (DataPORT, ITE_READ_DATA_CMD);
	if(EFI_ERROR(Status))
		return Status;
	
	
	// Wait for EC to be ready (with a timeout)
	EcStatus = IoRead8(CommPORT);
	while (((EcStatus & OEMEC_OBF) == 0) && (Index < OEMEC_TIME_OUT))
	{
		//pBS->Stall(15);
		MicroSecondDelay(15); //EIP138570+
		EcStatus = IoRead8(CommPORT);
		Index++;
	}
	if (Index >= OEMEC_TIME_OUT)
	{
		Status = EFI_DEVICE_ERROR;
		return Status;
	}

	// Read EC data and return
	*Data = IoRead8(DataPORT);	 
      	 
	Status =  EFI_SUCCESS;
	return Status;
} // OemGetECRAM

//
// Set EC Ram By Page. 
//
EFI_STATUS
OemSetECRAMPage(
  UINT8   PORT,
  UINT8   Page,
  UINT8   Address,
  UINT8   Data
)
{
	EFI_STATUS Status;

	// Set Common EC RAM Page
	Status = OemEcCommandData(PORT, ITE_SET_INDEX_PAGE, Page);
	if(EFI_ERROR(Status))
		return Status;

	Status = OemEcCommandData(PORT, ITE_SET_INDEX_OFFSET, Address);
	if(EFI_ERROR(Status))
		return Status;

	Status = OemEcCommandData(PORT, ITE_WRITE_DATA_CMD, Data);
	if(EFI_ERROR(Status))
		return Status;

	Status = EFI_SUCCESS;
	return Status;
} // OemSetECRAMPage

//
// Get EC Ram By Page
// 
EFI_STATUS
OemGetECRAMPage(
  UINT8   PORT,
  UINT8   Page,
  UINT8   Address,
  UINT8   *Data
)
{
	EFI_STATUS Status;
	UINTN         Index;
	UINT8         EcStatus;  
	UINT8         CommPORT;
	UINT8         DataPORT;
     
	Index = 0;

	DataPORT = (PORT==0x60) ? D_60_PORT : D_62_PORT;
	CommPORT = (PORT==0x60) ? C_64_PORT : C_66_PORT;

	// Set Common EC RAM Page
	Status = OemEcCommandData(DataPORT, ITE_SET_INDEX_PAGE, Page);
	if(EFI_ERROR(Status))
		return Status;

	Status = OemEcCommandData(DataPORT, ITE_SET_INDEX_OFFSET, Address);
	if(EFI_ERROR(Status))
		return Status;

	Status = OemSendEcCommand (DataPORT, ITE_READ_DATA_CMD);
	if(EFI_ERROR(Status))
		return Status;
 
	// Wait for EC to be ready (with a timeout)
	EcStatus = IoRead8(CommPORT);
	while (((EcStatus & OEMEC_OBF) == 0) && (Index < OEMEC_TIME_OUT))
	{
		//pBS->Stall(15);
		MicroSecondDelay(15); //EIP138570+
		EcStatus = IoRead8(CommPORT);
		Index++;
	}
	if (Index >= OEMEC_TIME_OUT)
	{
		Status = EFI_DEVICE_ERROR;
		return Status;
	}

	// Read EC data and return
	*Data = IoRead8(DataPORT);	 
      	 
	Status = EFI_SUCCESS;
	return Status;
} // OemGetECRAMPage

//
// Check it's AIO by EC command SYSTEM_PLATFORM_COMMAND
// 
BOOLEAN IsAIO()
{
#if GIO_TYPE_SUPPORT
    return TRUE;
#else
    UINT8 	RetData=0;

    OemWait4EcIbe (D_62_PORT);
    OemWait4EcObe (D_62_PORT);
		
    OemSendEcCommand(C_66_PORT, SYSTEM_PLATFORM_COMMAND);
    OemWait4EcIbe (D_62_PORT);

    OemReceiveEcData (D_62_PORT, &RetData);

    return (RetData==1 || RetData==2) ? TRUE : FALSE ;
#endif    
}

