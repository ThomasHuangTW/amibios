//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file
  This file contains library functions for fastboot.

**/
#include <Token.h>
#include <Protocol/FastBootProtocol2.h>
#include <Protocol/ConsoleControl.h>
#include <Protocol/DevicePath.h>
#include <Protocol/PciIo.h>
#include <Protocol/PciRootBridgeIo.h>
#include <IndustryStandard/Pci.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DebugLib.h>
#include <AmiMeRegs.h>
#include <Setup.h>
#include <AmiFmpSupportLib.h>

VOID 
InstallConsoleStartedProtocol(
    CHAR16*   ConDevVar, 
    EFI_GUID* ProtocolGuid
);

extern EFI_GUID ConOutStartedProtocolGuid;
extern EFI_GUID ConInStartedProtocolGuid;
EFI_HANDLE  *gCrbRootHandles = NULL;
UINTN       gCrbNumberOfHandles = 0;

/**
   This procedure is executed before elink BDS_CONTROL_FLOW for getting all 
   system handles.
**/

VOID 
EFIAPI 
CrbBeforeBdsFlow(
    VOID
)
{
    gBS->LocateHandleBuffer(AllHandles, NULL, NULL, &gCrbNumberOfHandles, &gCrbRootHandles);
}

/**
   Check whether this handle is bridge handle or not.
   
   @param   Handle  Handle that want to check.
   @retval  TRUE    The input handle is pci root bridge handle.
   @retval  FALSE   The input handle is not pci root bridge handle.
**/

BOOLEAN 
CrbIsRootBridgeHandle (
    EFI_HANDLE   Handle 
)
{
    EFI_STATUS                      Status;
    EFI_DEVICE_PATH_PROTOCOL        *DevicePath;
    EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL  *PciRootBridgeIo;

    Status = gBS->HandleProtocol(
                    Handle,
                    &gEfiDevicePathProtocolGuid,
                    (VOID**)&DevicePath
                    );
    if (EFI_ERROR(Status)) {
        return FALSE;
    }

    Status = gBS->HandleProtocol(
                    Handle,
                    &gEfiPciRootBridgeIoProtocolGuid,
                    (VOID**)&PciRootBridgeIo
                    );
    if (EFI_ERROR(Status)) {
        return FALSE;
    }

    return TRUE;
}

/**
   Check whether we need to skip this Pci device.
   
   @param   Seg     The PCI controller's current PCI segment number.
   @param   Bus     The PCI controller's current PCI bus number.
   @param   Dev     The PCI controller's current PCI device number.
   @param   Func    The PCI controller's current PCI function number.
   @retval  TRUE    Skip this device.
   @retval  FALSE   Don't skip this device.
**/

BOOLEAN 
CrbSkipInternalPciDeviceByLocation(
    UINTN   Seg,
    UINTN   Bus,
    UINTN   Dev,
    UINTN   Func
)
{
    if ((Seg == ME_SEGMENT) && (Bus == ME_BUS) && 
            (Dev == ME_DEVICE_NUMBER) && (Func == HECI3_FUNCTION_NUMBER)) {
        return TRUE;
    }
    return FALSE;
}

/**
    This function connects all PCI handles except PCI devices in 
    FAST_BOOT_PCI_SKIP_LIST or CrbSkipInternalPciDeviceByLocation.
     
**/

VOID 
CrbConnectEveryPciHandles(
    VOID
)
{
    EFI_STATUS          Status;
    UINTN               Number;
    EFI_HANDLE          *Handle;    
    UINTN               HandleCounter;
    UINTN               SkipTableCounter;  
    SKIP_PCI_LIST2      *SkipPciList;
    EFI_PCI_IO_PROTOCOL *PciIo;
    UINT8               PciClass[4];
    UINTN               Seg; 
    UINTN               Bus;
    UINTN               Dev;
    UINTN               Func;
    EFI_GUID            FastBootPolicyGuid = FAST_BOOT_POLICY_PROTOCOL2_GUID;
    FAST_BOOT_POLICY2   *FastBootPolicy;
    
    Status = gBS->LocateProtocol(&FastBootPolicyGuid, NULL, (VOID**)&FastBootPolicy);
    
    if (EFI_ERROR(Status)) {
        return;
    }
    
    SkipPciList = FastBootPolicy->SkipPciList;

    Status = gBS->LocateHandleBuffer(
        ByProtocol, &gEfiPciIoProtocolGuid, NULL, &Number, &Handle
    );
    
    if (EFI_ERROR(Status)) {
        return;
    }

    for ( HandleCounter = 0; HandleCounter < Number; HandleCounter++) {
        Status = gBS->HandleProtocol(Handle[HandleCounter], &gEfiPciIoProtocolGuid, (VOID**)&PciIo);
        if (EFI_ERROR(Status)) {
            continue;
        }
        
        Status = PciIo->GetLocation(PciIo, &Seg, &Bus, &Dev, &Func);
        
        if (EFI_ERROR(Status)) {
            continue;
        }
        
        if (CrbSkipInternalPciDeviceByLocation(Seg, Bus, Dev, Func)) {
            continue;
        }
        
        Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint32, PCI_REVISION_ID_OFFSET, 1, &PciClass);
        
        if (EFI_ERROR(Status)) {
            continue;
        }

        ///check skip table
        for (SkipTableCounter = 0; SkipTableCounter < (FastBootPolicy->SkipPciListSize / (sizeof(SKIP_PCI_LIST2))); SkipTableCounter++) {

            if (SkipPciList[SkipTableCounter].SubClass == 0xFF && 
                    PciClass[3] == SkipPciList[SkipTableCounter].Class) { 
                break;
            }
                
            if (PciClass[3] == SkipPciList[SkipTableCounter].Class && 
                    PciClass[2] == SkipPciList[SkipTableCounter].SubClass) {
                break;
            }
        }

        if (SkipTableCounter < (FastBootPolicy->SkipPciListSize / (sizeof(SKIP_PCI_LIST2)))) {
            continue;
        }
                
        ///check fastboot policy
        if (FastBootPolicy->UsbSupport == 0 && 
                PciClass[3] == PCI_CLASS_SERIAL && 
                PciClass[2] == PCI_CLASS_SERIAL_USB) {
            continue; 
        }

        if (PciClass[3] == PCI_CLASS_NETWORK && 
                FastBootPolicy->NetworkStackSupport == 0) {
            gBS->ConnectController(Handle[HandleCounter], NULL, NULL, FALSE);
            continue;
        }
        
        ///all pass, then we connect this controller
        gBS->ConnectController(Handle[HandleCounter], NULL, NULL, TRUE);        
                
    }

    gBS->FreePool(Handle);      
}

/**
    This function connects handles in the system.
**/

VOID  
CrbFbConnectEverything(
    VOID
)
{
    UINTN HandleCounter;
    
    if (gCrbRootHandles != NULL){
        for (HandleCounter = 0; HandleCounter < gCrbNumberOfHandles; HandleCounter++) {
            if (CrbIsRootBridgeHandle(gCrbRootHandles[HandleCounter])) {
                CrbConnectEveryPciHandles();
            } else {
                gBS->ConnectController(gCrbRootHandles[HandleCounter], NULL, NULL, TRUE);
            }
        }
        gBS->FreePool(gCrbRootHandles);
    }

    // Signal it anyway for Consplitter to take care the ConIn/ConOut 
    // after everything is connected
    InstallConsoleStartedProtocol(NULL, &ConOutStartedProtocolGuid);
    InstallConsoleStartedProtocol(NULL, &ConInStartedProtocolGuid);
}

/**
 * This function returns the status of Fast boot setup option.
 *    
 * @param[in]   FbSetupData        Point of SetupData. 
 *
 * @retval      TRUE               Fast boot is enabled.
 * @retval      FALSE              Fast boot is not enabled.
 */

BOOLEAN 
EFIAPI 
IsFastBootFmpSupport (
  IN SETUP_DATA *SetupData 
)
{   
    if(CheckFmpCapsuleHobExist())
    {
        return FALSE;
    }
    return TRUE;
}
