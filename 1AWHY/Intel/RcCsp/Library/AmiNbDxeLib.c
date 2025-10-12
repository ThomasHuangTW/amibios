//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiNbDxeLib.c
    Functions for AmiNbDxeLib

*/

#include <Token.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/AcpiTable.h>
#include <DmaRemappingTable.h>
#include <Library/DebugLib.h>
#include <Library/AslUpdateLib.h>
#include <PchBdfAssignment.h>



extern BOOLEAN  gAmiUpdateRmrrUsbAddressFlag;


/**
    Update RmrrUsbAddress to ACPI table

    @param RmrrUsbBaseBaseAddress   - RMRR Base Address for Usb.
    @param RmrrUsbBaseLimitAddress  - RMRR Limit Address for Usb.

    @retval VOID
**/
VOID
AmiUpdateRmrrUsbAddress(
    EFI_PHYSICAL_ADDRESS    RmrrUsbBaseBaseAddress,
    EFI_PHYSICAL_ADDRESS    RmrrUsbBaseLimitAddress
)
{
    EFI_ACPI_TABLE_PROTOCOL         *AcpiTable;
    EFI_STATUS                      Status;
    UINTN                           Handle;
    EFI_ACPI_DMAR_TABLE             *DmarTable;
    EFI_ACPI_DESCRIPTION_HEADER     *VtdAcpiTable;
    EFI_ACPI_DMAR_STRUCTURE_HEADER  *DmarHeader;
    UINTN                           TableSize;
    UINTN                           Offset;
    EFI_ACPI_DMAR_RMRR_HEADER       *RmrrHeader;
    EFI_ACPI_DEV_SCOPE_STRUCTURE    *DevScope;
    
    Handle        = 0;
    DmarTable     = NULL;
    VtdAcpiTable  = NULL;
    AcpiTable     = NULL;
    
    DEBUG((DEBUG_INFO, "AmiUpdateRmrrUsbAddress\n"));
    
    gAmiUpdateRmrrUsbAddressFlag = TRUE;
    
    DEBUG((DEBUG_INFO, "RmrrUsbBaseBaseAddress %016lX\n", RmrrUsbBaseBaseAddress));
    DEBUG((DEBUG_INFO, "RmrrUsbBaseLimitAddress %016lX\n", RmrrUsbBaseLimitAddress));

    //
    // Locate ACPI Table Protocol
    //
    Status = gBS->LocateProtocol(&gEfiAcpiTableProtocolGuid, NULL, (VOID **) &AcpiTable);
    if (EFI_ERROR (Status)) {
        DEBUG((DEBUG_ERROR, "Failed to locate Acpi Protocol\n"));
        return;
    }
    
    //
    // Initialize ASL manipulation library
    //
    Status = InitializeAslUpdateLib();
    if (EFI_ERROR (Status)) {
        DEBUG((DEBUG_ERROR, "Failed to Initialize ASL manipulation library\n"));
        return;
    }
    
    //
    // Locate the DMAR Table
    //
    Status = LocateAcpiTableBySignature(
               EFI_ACPI_VTD_DMAR_TABLE_SIGNATURE,
               &VtdAcpiTable,
               &Handle
               );
    
    if (EFI_ERROR (Status) || (VtdAcpiTable == NULL)) {
        DEBUG((DEBUG_ERROR, "Error updating the DMAR ACPI table\n"));
        return;
    }

    DEBUG((DEBUG_INFO, "DMAR ACPI Table: Address = 0x%x\n", VtdAcpiTable));

    //
    // Update the DMAR table structure
    //
    DmarTable   = (EFI_ACPI_DMAR_TABLE *) VtdAcpiTable;
    
    //
    // Find USB RMRR structure
    //
    TableSize = DmarTable->DmarHeader.Header.Length;    
    Offset = sizeof(EFI_ACPI_DMAR_HEADER);    
    while(Offset < TableSize) {
        DmarHeader = (EFI_ACPI_DMAR_STRUCTURE_HEADER *)((UINT8 *)DmarTable + Offset);        
        
        // Check if type is RMRR
        if (DmarHeader->Type == EFI_ACPI_DMAR_TYPE_RMRR) {
            DevScope = (EFI_ACPI_DEV_SCOPE_STRUCTURE *) ((UINT8 *)DmarTable + Offset + sizeof(EFI_ACPI_DMAR_RMRR_HEADER));
            
            // Check Device Scope is xHCI controller
            if (DevScope->PciPath.Device == PCI_DEVICE_NUMBER_PCH_XHCI && 
                    DevScope->DeviceScopeStructureHeader.StartBusNumber == 0 ) {
                
                RmrrHeader = (EFI_ACPI_DMAR_RMRR_HEADER *)((UINT8 *)DmarTable + Offset);
                RmrrHeader->ReservedMemoryRegionBaseAddress = RmrrUsbBaseBaseAddress;
                RmrrHeader->ReservedMemoryRegionLimitAddress = RmrrUsbBaseLimitAddress;
                
                DEBUG((DEBUG_INFO, "Update xHCI RMRR successfully.\n"));
                break;
            }            
        }        
        Offset += DmarHeader->Length;
    }    

    if (Offset >= TableSize) {
        DEBUG((DEBUG_ERROR, "Fail to update xHCI RMRR successfully.\n"));
        ASSERT (TRUE);
        return;
    }
    
    //
    // Update the DMAR ACPI table
    //
    if (Handle != 0) {
        Status = AcpiTable->UninstallAcpiTable(
                            AcpiTable,
                            Handle
                            );
        if (EFI_ERROR(Status)) {
            DEBUG((DEBUG_ERROR, "Failed to uninstall DMAR ACPI table\n"));
            return;
        }
    }
    
    Handle = 0;

    //
    // Update the Acpi Vtd table
    //
    Status = AcpiTable->InstallAcpiTable(
                          AcpiTable,
                          VtdAcpiTable,
                          VtdAcpiTable->Length,
                          &Handle
                          );
    gBS->FreePool(VtdAcpiTable);
    if (!EFI_ERROR(Status)) {
        DEBUG((DEBUG_INFO, "DMAR ACPI table was successfully updated\n"));
    } else {
        DEBUG((DEBUG_ERROR, "Error updating the DMAR ACPI table\n"));
    }
    return;
}
