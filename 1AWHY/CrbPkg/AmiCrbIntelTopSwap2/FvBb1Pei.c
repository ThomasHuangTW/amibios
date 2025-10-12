//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file FvBb1Pei.c
    FV_BB1 PEIM implementation

*/

#include <PiPei.h>
#include <Token.h>
#include <Library/PeiServicesLib.h>
#include <Ppi/FirmwareVolumeInfo.h>
#include <Library/DebugLib.h>
#include <Library/AmiCspFlashLib.h>
#include <Library/AmiRomLayoutLib.h>
#include <Ppi/EndOfPeiPhase.h>

EFI_STATUS
EFIAPI
ChangeFvDxeAttributes(
    IN CONST EFI_PEI_SERVICES **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDescriptor,
    IN VOID *NullPpi);

static EFI_PEI_NOTIFY_DESCRIPTOR gEndOfPeiNotify[] =
{
    {
        EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST,
        &gEfiEndOfPeiSignalPpiGuid,
        (EFI_PEIM_NOTIFY_ENTRY_POINT)ChangeFvDxeAttributes
    }
};

EFI_STATUS
EFIAPI
ChangeFvDxeAttributes(
    IN CONST EFI_PEI_SERVICES **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDescriptor,
    IN VOID *NullPpi)
{
    AMI_ROM_AREA                *Area;
    EFI_FIRMWARE_VOLUME_HEADER  *FvHeader;
    DEBUG ((DEBUG_INFO, "[ChangeFvDxeAttributes] Entry\n"));
    for(Area = AmiGetFirstRomArea(); Area != NULL; Area = AmiGetNextRomArea(Area)){
        FvHeader = (EFI_FIRMWARE_VOLUME_HEADER*)FV_FSP_S_BACKUP_ADDRESS;
        if((FvHeader->Signature == EFI_FVH_SIGNATURE) && (FvHeader->FvLength == (UINT64)FV_FSP_S_BACKUP_SIZE)) {
            switch (Area->Address) {
                case (UINTN)FV_FSP_S_BACKUP_ADDRESS:
                    Area->Attributes |= (UINT32)(AMI_ROM_AREA_FV_DXE2);
                    DEBUG ((DEBUG_INFO, "[ChangeFvDxeAttributes] Set attribute AMI_ROM_AREA_FV_DXE2 to FSP_S_BACKUP: %p\n", Area->Address));
                    break;
                case (UINTN)FV_BB_AFTER_MEMORY_BACKUP_ADDRESS:
                    Area->Attributes |= (UINT32)(AMI_ROM_AREA_FV_DXE);
                    DEBUG ((DEBUG_INFO, "[ChangeFvDxeAttributes] Set attribute AMI_ROM_AREA_FV_DXE2 to FV_BB_AFTER_MEMORY_BACKUP: %p\n", Area->Address));
                    break;
                case (UINTN)FV_FSP_S_BASE:
                    Area->Attributes &= (UINT32)~(AMI_ROM_AREA_FV_DXE2);
                    DEBUG ((DEBUG_INFO, "[ChangeFvDxeAttributes] Remove attribute AMI_ROM_AREA_FV_DXE2 from FSP_S: %p\n", Area->Address));
                    break;
                case (UINTN)FV_BB_AFTER_MEMORY_BASE:
                    Area->Attributes &= (UINT32)~(AMI_ROM_AREA_FV_DXE);
                    DEBUG ((DEBUG_INFO, "[ChangeFvDxeAttributes] Remove attribute AMI_ROM_AREA_FV_DXE2 from FV_BB_AFTER_MEMORY: %p\n", Area->Address));
                    break;
                default:
                    break;
            }
        }
    }
    DEBUG ((DEBUG_INFO, "[ChangeFvDxeAttributes] Leave\n"));
    return EFI_SUCCESS;
}
/**
    Entry point of the ReportFv Module.
  
    This module provides the interfaces for reporting FVs in Pei.
  
    @param  FileHandle  Handle of the file being invoked.
    @param  PeiServices Describes the list of possible PEI Services.
  
    @retval EFI_SUCESS  The entry point of DXE IPL PEIM executes successfully.
    @retval Others      Some error occurs during the execution of this function.
**/
EFI_STATUS
EFIAPI
FvBb1PeiEntryPoint (
    IN       EFI_PEI_FILE_HANDLE  FileHandle,
    IN CONST EFI_PEI_SERVICES     **PeiServices
    )
{
    AMI_ROM_AREA                *Area;
    EFI_FIRMWARE_VOLUME_HEADER  *FvHeader;
    EFI_STATUS Status;

    for(Area = AmiGetFirstRomArea(); Area != NULL; Area = AmiGetNextRomArea(Area))
    {
        if(!IsTopSwapOn()) {
            switch (Area->Address) {
                case (UINTN)FV_BB_BACKUP_BASE:
                case (UINTN)FV_FSP_T_BACKUP_ADDRESS:
                case (UINTN)FV_FSP_M_T_BACKUP_ADDRESS:
                case (UINTN)FV_FSP_S_BACKUP_ADDRESS:
                case (UINTN)FV_BB_AFTER_MEMORY_BACKUP_ADDRESS:
                    DEBUG((DEBUG_INFO, "Set ROM_AREA_FV_NON_CRITICAL attribute while Area->Address is 0x%x\n", Area->Address));
                    Area->Attributes |= (UINT32)(AMI_ROM_AREA_NON_CRITICAL);
                    break;
                default:
                    break;
            }
        } else {
            FvHeader = (EFI_FIRMWARE_VOLUME_HEADER*)FV_FSP_S_BACKUP_ADDRESS;
            if((FvHeader->Signature == EFI_FVH_SIGNATURE) && (FvHeader->FvLength == (UINT64)FV_FSP_S_BACKUP_SIZE)) {
                switch (Area->Address) {
                    case (UINTN)FV_BB_BASE:
                        DEBUG((DEBUG_INFO, "Clear ROM_AREA_FV_PEI attribute while Area->Address is 0x%x\n", Area->Address));
                        Area->Attributes &= (UINT32)~(AMI_ROM_AREA_FV_PEI);
                        break;
                    case (UINTN)FV_BB_BACKUP_BASE:
                        Area->Attributes |= (UINT32)(AMI_ROM_AREA_FV_PEI | AMI_ROM_AREA_FV_DXE | AMI_ROM_AREA_VITAL);
                        PcdSet32S(PcdFspmBaseAddress, FV_FSP_M_T_BACKUP_ADDRESS);
                        PcdSet32S(PcdFspsBaseAddress, FV_FSP_S_BACKUP_ADDRESS + 0x70);
                        break;
                    default:
                        break;
                }
            } else {
                switch (Area->Address) {
                    case (UINTN)FV_BB_BACKUP_BASE:
                    case (UINTN)FV_FSP_T_BACKUP_ADDRESS:
                    case (UINTN)FV_FSP_M_T_BACKUP_ADDRESS:
                    case (UINTN)FV_FSP_S_BACKUP_ADDRESS:
                    case (UINTN)FV_BB_AFTER_MEMORY_BACKUP_ADDRESS:
                        DEBUG((DEBUG_INFO, "Set ROM_AREA_FV_NON_CRITICAL attribute while Area->Address is 0x%x\n", Area->Address));
                        Area->Attributes |= (UINT32)(AMI_ROM_AREA_NON_CRITICAL);
                        break;
                    default:
                        break;
                }              
            }
        }
    }
    if(IsTopSwapOn()) {
        DEBUG ((DEBUG_INFO, "TopSwap on, register gEndOfPeiNotify: ", __FUNCTION__));
        Status = (*PeiServices)->NotifyPpi(PeiServices, gEndOfPeiNotify);
        DEBUG ((DEBUG_INFO, "%r\n", Status));
    }
    return EFI_SUCCESS;
}
