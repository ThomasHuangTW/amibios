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
/** @file IT5571PeiInit.c
  Porting for PEI phase.Just for necessary devices porting.
**/

//----------------------------------------------------------------------
// Include Files
//----------------------------------------------------------------------
#include <Token.h>
#include <AmiPeiLib.h>
#include <Library/AmiSioPeiLib.h>
#include <IT5571InitLib.h>

/**
  This function provide PEI phase SIO initialization

  @param  FileHandle     Handle of the file being invoked.
  @param  PeiServices   Describes the list of possible PEI Services.

  @retval  EFI_SUCESS       The entry point of IT5571PeiInit executes successfully.
  @retval  Others           Some error occurs during the execution of this function. 
**/
EFI_STATUS IT5571PeiInitEntryPoint(
    IN       EFI_PEI_FILE_HANDLE  FileHandle,
    IN CONST EFI_PEI_SERVICES     **PeiServices
)
{
    UINT8                   Index;
    UINT8                   TableSize;
    EFI_STATUS              Status = EFI_SUCCESS;
    IO_DECODE_DATA          *IT5571PeiDecodeTable;
    SIO_DEVICE_INIT_DATA    *IT5571PeiInitTable;

    /**
     *  Get the IO Decode Table and call AmiSioLibSetLpcDeviceDecoding to decode it.
     */
    GetSIODecodeData(&IT5571PeiDecodeTable, &TableSize, SioPeiInit);

    for(Index = 0; Index < TableSize; Index++) {
        
#if IO_DECODE_RANGE_TABLE_SUPPORT    
        if(IsIoDecodeRangeSupport(IT5571PeiDecodeTable[Index])) {
            Status = CheckIoDecodeRange(IT5571PeiDecodeTable[Index]);            
            if(EFI_ERROR(Status)) {
                if(Status == EFI_OUT_OF_RESOURCES || Status == EFI_INVALID_PARAMETER)
                    continue;
                return Status;
            }            
        }
        else 
#endif
        {
            AmiSioLibSetLpcDeviceDecoding(NULL, IT5571PeiDecodeTable[Index].BaseAdd, IT5571PeiDecodeTable[Index].UID, IT5571PeiDecodeTable[Index].Type);
        }
    }
    
    /**
     *  Get the Initialization Table and call ProgramRtRegisterTable to program the registers.
     */
    GetSIOInitData(&IT5571PeiInitTable, &TableSize, SioPeiInit);
    ProgramRtRegisterTable(0, IT5571PeiInitTable, TableSize);

    return EFI_SUCCESS;    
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
