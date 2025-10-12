//*************************************************************************
//**                                                                     **
//**   Copyright (c) 1985-2019, American Megatrends International LLC.   **
//**                                                                     **
//**      All rights reserved. Subject to AMI licensing agreement.       **
//**                                                                     **
//*************************************************************************

#include <Library/DebugLib.h>
#include <IndustryStandard/Pci22.h>
#include <Library/MmPciLib.h>
#include <Library/IoLib.h>

#define NVIDIA_VID              0x10DE
#define AMD_VID                 0x1002
#define PCI_BASE_CLASS_CODE     0x0B

EFI_STATUS
DxeScanEndpointBusDevFunc(
  IN       UINT8    SecBus,
  IN       UINT8    SubBus,
  OUT      UINT32   *EndpointBus,
  OUT      UINT32   *EndpointDev,
  OUT      UINT32   *EndpointFunc,
  OUT      UINT8    *IsBridgeDevice
)
{
  UINT8       ClassCode = 0;
  UINT8       Bus = 0;
  UINT8       Device = 0; 
  UINT8       Function = 0;
  UINT8       HeaderType; 
  BOOLEAN     MultiFunc = FALSE;  
  UINT16      VendorID = 0;
  UINT8       NextBusNum = 0;  
  UINT32      TmpBus = 0;
  UINT32      TmpDev = 0;
  UINT32      TmpFunc = 0;
  EFI_STATUS  Status = EFI_SUCCESS; 
  
  DEBUG ((DEBUG_INFO, "TpvDxeLib.c:: DxeScanEndpointBusDevFunc() start\n"));
  
  for (Bus = SecBus; Bus <= SubBus; Bus++) {
    for (Device; Device <= PCI_MAX_DEVICE; Device++) {
      for (Function; Function <= PCI_MAX_FUNC; Function++) {
        DEBUG((DEBUG_INFO ,"Enumerating Bus:%x Dev:%x Func:%x\n", Bus, Device, Function));
	    HeaderType = MmioRead8(MmPciBase((UINT32)Bus, (UINT32)Device, (UINT32)Function) + PCI_HEADER_TYPE_OFFSET);

	    if (Function == 0) {
          if (HeaderType & HEADER_TYPE_MULTI_FUNCTION) {
            MultiFunc = TRUE;
          }
        }

        HeaderType &= 3;
	
	    switch(HeaderType) {
        
	    case HEADER_TYPE_DEVICE:               
          	
          DEBUG ((DEBUG_INFO, "HeaderType is Device type\n"));
	  
          //Check VGA Class code	    
          ClassCode = MmioRead8(MmPciBase((UINT32)Bus, (UINT32)Device, (UINT32)Function) + PCI_BASE_CLASS_CODE);
          if (ClassCode == PCI_CLASS_DISPLAY) {
              VendorID = MmioRead16(MmPciBase((UINT32)Bus, (UINT32)Device, (UINT32)Function) + PCI_VENDOR_ID_OFFSET);
              if ((VendorID == NVIDIA_VID) || (VendorID == AMD_VID)) {
                DEBUG ((DEBUG_INFO, "TPV card VID = %x\n", VendorID));
                *EndpointBus = (UINT32)Bus;
                *EndpointDev = (UINT32)Device;
                *EndpointFunc = (UINT32)Function;
                return EFI_SUCCESS;
              }

              DEBUG ((DEBUG_INFO, "It is a special gfx card, VID = %x\n", VendorID));    
              return EFI_NOT_FOUND;              
	      }
          
          break;
          
        case HEADER_TYPE_PCI_TO_PCI_BRIDGE : 
 
          DEBUG ((DEBUG_INFO, "HeaderType is Bridge type\n"));  
          *IsBridgeDevice = TRUE;       
          //find next bus 
          NextBusNum = Bus+1;
          Status = DxeScanEndpointBusDevFunc(NextBusNum, SubBus, &TmpBus, &TmpDev, &TmpFunc, IsBridgeDevice); 
          *EndpointBus = TmpBus;
          *EndpointDev = TmpDev;
          *EndpointFunc = TmpFunc;
          DEBUG((DEBUG_INFO ,"After DxeScanEndpointBusDevFunc() EndpointBus:%x EndpointDev:%x EndpointFunc:%x , IsBridgeDevice = %d, Status = %r\n", *EndpointBus, *EndpointDev, *EndpointFunc, *IsBridgeDevice, Status));
          return Status;
          
        default:
          break;          
	    }      

        // Continue if PCI is multi functional device
        if ((Function == 0) && !MultiFunc) {        
          DEBUG ((DEBUG_INFO, "It is not a multi-function  PCIe device & not a gfx card\n"));    
          return EFI_NOT_FOUND;
        } else if ((Function == 0) && MultiFunc) {
          DEBUG ((DEBUG_INFO, "It is a multi-function PCIe device\n"));    
          MultiFunc = FALSE;
          continue;
        } else {
          DEBUG ((DEBUG_INFO, "There is no extra gfx card\n"));    
          return EFI_NOT_FOUND;
        }
      }
    }
  }
  
  DEBUG ((DEBUG_INFO, "TpvDxeLib.c:: DxeScanEndpointBusDevFunc() End\n"));
  return EFI_SUCCESS;
}

