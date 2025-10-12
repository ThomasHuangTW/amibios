//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************
/** @file SgTpvPEI.c
    This file contains the PEI SG Entry point SgPei_Init.
    The function updates SG Policy settings

*/

#include <Token.h>
#include <Efi.h>
#include <Pei.h>
#include <AmiPeiLib.h>

#include <Ppi/SiPolicy.h>
#include <Library/PchInfoLib.h>
#include <Library/TimerLib.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>

#include <ConfigBlock/HybridGraphics/HybridGraphicsConfig.h>
#include <SbGpioConfigDonePpi.h>
#include <HgInfoHob.h>
#include <Library/HobLib.h>
#include <Library/AmiChipsetIoLib.h>
#include <IndustryStandard/Pci.h>
#include <Library/PchPcieRpLib.h>
#include <CpuRegs.h>

#define NVIDIA_VID              0x10DE
#define AMD_VID                 0x1002
#define PCI_BASE_CLASS_CODE     0x0B

EFI_STATUS
EFIAPI
TpvGpioConfigDoneNotify(
  IN EFI_PEI_SERVICES **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDescriptor,
  IN VOID *NullPpi
  );

EFI_STATUS
EFIAPI
TpvEndOfPeiNotify(
  IN EFI_PEI_SERVICES **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDescriptor,
  IN VOID *NullPpi
  );

// PPI that are notified
static EFI_PEI_NOTIFY_DESCRIPTOR gNotifyList[] = {
  {
    (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK),
//EIP503347: [TGL] EDK2 build with enabled TPV_SUPPORT will assert >>>
#if FixedPcdGetBool(PcdFspModeSelection) == 0
      &gSiPreMemPolicyReadyPpiGuid,
#else
      &gAmiSbGpioConfigDonePpiGuid,
#endif
//EIP503347: [TGL] EDK2 build with enabled TPV_SUPPORT will assert <<<
      TpvGpioConfigDoneNotify
  },
  { (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
      &gEfiEndOfPeiSignalPpiGuid,
      TpvEndOfPeiNotify
  },
};

EFI_STATUS
ScanEndpointBusDevFunc(
  IN       UINT8  Bus	
)
{
  UINT8       ClassCode = 0;
  UINT8       Device = 0;
  UINT8       Function = 0;
  UINT8       NextBusNum = 0;
  BOOLEAN     MultiFunc = FALSE;
  UINT8       HeaderType;
  EFI_STATUS  Status = EFI_SUCCESS;
  UINT16      VendorID = 0;


  DEBUG ((DEBUG_INFO, "TpvPei.c:: ScanEndpointBusDevFunc() start\n"));

  for (Device; Device <= PCI_MAX_DEVICE; Device++) {
    for (Function; Function <= PCI_MAX_FUNC; Function++) {	  
      DEBUG((DEBUG_INFO ,"Enumerating Bus:%x Dev:%x Func:%x\n", Bus, Device, Function));
      HeaderType = READ_PCI8 (Bus, Device, Function, PCI_HEADER_TYPE_OFFSET);
        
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
          ClassCode = READ_PCI8 (Bus, Device, Function, PCI_BASE_CLASS_CODE);
          if (ClassCode == PCI_CLASS_DISPLAY) {
            //Found GPU
	        VendorID = READ_PCI16 (Bus, Device, Function, PCI_VENDOR_ID_OFFSET);
	        if ((VendorID == NVIDIA_VID) || (VendorID == AMD_VID)) {
              DEBUG ((DEBUG_INFO, "TPV card VID = %x\n", VendorID));
	          return EFI_SUCCESS;
	        }

            DEBUG ((DEBUG_INFO, "It is a special gfx card, VID = %x\n", VendorID));    
            return EFI_NOT_FOUND;
          }
            
	      break;

        case HEADER_TYPE_PCI_TO_PCI_BRIDGE : 

          //Enumerate bus	  
          DEBUG ((DEBUG_INFO, "HeaderType is Bridge type\n"));             
	      NextBusNum = Bus + 1;
          WRITE_PCI8 (Bus, Device, Function, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET, Bus);	  
          WRITE_PCI8 (Bus, Device, Function, PCI_BRIDGE_SECONDARY_BUS_REGISTER_OFFSET, NextBusNum);	  
          WRITE_PCI8 (Bus, Device, Function, PCI_BRIDGE_SUBORDINATE_BUS_REGISTER_OFFSET, 0xFF);
          Status = ScanEndpointBusDevFunc(NextBusNum);        

	      //Free assigned temp bus/Dev/Func Number	   
          DEBUG ((DEBUG_INFO, "Free Assigned temp Bus = %x, Device = %x, Function = %x\n", Bus, Device, Function));    
          WRITE_PCI8 (Bus, Device, Function, PCI_BRIDGE_SECONDARY_BUS_REGISTER_OFFSET, 0);	  
          WRITE_PCI8 (Bus, Device, Function, PCI_BRIDGE_SUBORDINATE_BUS_REGISTER_OFFSET, 0);
            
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

  DEBUG ((DEBUG_INFO, "TpvPei.c:: ScanEndpointBusDevFunc() End\n"));
  return EFI_SUCCESS;
}

VOID
PcieGpioWrite(
  IN       UINT8                        GpioSupport,
  IN       UINT8                        Expander,
  IN       UINT32                       Gpio,
  IN       BOOLEAN                      Active,
  IN       BOOLEAN                      Level
)
{
  EFI_STATUS  Status;

  if (Active == 0) {
    Level = (~Level) & 0x1;
  }

  if (GpioSupport == PchGpio) {
    Status = GpioSetOutputValue(Gpio, (UINT32)Level);
      if (Status != EFI_SUCCESS) {
        return;
      }
  }
    ///
    ///
}

VOID
TpvPowerSequence (
  IN EFI_PEI_SERVICES          **PeiServices,
  IN BOOLEAN                   SgTpvGpioSupport
)
{
   DEBUG ((DEBUG_INFO,  "TpvPowerSequence Start.\n"));
  ///
  ///  Drive DGPU HOLD RST Enable to make sure we hold reset
  ///
  PcieGpioWrite (SgTpvGpioSupport,
  	         EXPANDER_dGPU_HOLD_RST,
  	         GPIO_dGPU_HOLD_RST,
  	         ACTIVE_dGPU_HOLD_RST,
                 GP_ENABLE
                 );
  ///
  /// wait SG_DELAY_AFTER_HOLD_RESET ms
  ///
  MicroSecondDelay ((SG_DELAY_AFTER_HOLD_RESET) * STALL_ONE_MILLI_SECOND);
  ///
  /// Drive DGPU PWR EN to Power On MXM
  ///
  PcieGpioWrite (SgTpvGpioSupport,
  	         EXPANDER_dGPU_PWR_EN,
  	         GPIO_dGPU_PWR_EN,
  	         ACTIVE_dGPU_PWR_EN,
                 GP_ENABLE
                 );
  ///
  /// wait SG_DELAY_AFTER_POWER_ENABLE ms
  ///
  MicroSecondDelay ((SG_DELAY_AFTER_POWER_ENABLE) * STALL_ONE_MILLI_SECOND);
  ///
  /// Drive DGPU HOLD RST Disabled to remove reset
  ///
  PcieGpioWrite (SgTpvGpioSupport,
	         EXPANDER_dGPU_HOLD_RST,
	         GPIO_dGPU_HOLD_RST,
	         ACTIVE_dGPU_HOLD_RST,
                 GP_DISABLE
                 );
  ///
  /// wait SG_DELAY_AFTER_HOLD_RESET ms
  ///
  MicroSecondDelay ((SG_DELAY_AFTER_HOLD_RESET) * STALL_ONE_MILLI_SECOND);

}

EFI_STATUS
EFIAPI
TpvGpioConfigDoneNotify (
  IN EFI_PEI_SERVICES **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDescriptor,
  IN VOID *NullPpi
  )
{
  EFI_STATUS            Status;
#if FixedPcdGetBool(PcdFspModeSelection) == 0
  SI_PREMEM_POLICY_PPI            *SiPreMemPolicyPpi;
  HYBRID_GRAPHICS_CONFIG          *HgGpioData;
#endif
  DEBUG ((DEBUG_INFO, " TpvGpioConfigDoneNotify Start.\n"));

  Status = (*PeiServices)->LocatePpi (
                             (CONST EFI_PEI_SERVICES **)PeiServices,
                             &gAmiSbGpioConfigDonePpiGuid,
                             0,
                             NULL,
                             NULL
                             );
  if ( EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "TpvGpioConfigDoneNotify::LocatePpi gAmiSbGpioConfigDonePpiGuid == %r\n",Status));
  } else {
#if FixedPcdGetBool(PcdFspModeSelection) == 0
    Status =  (*PeiServices)->LocatePpi  (
                                (CONST EFI_PEI_SERVICES **)PeiServices,
                                &gSiPreMemPolicyPpiGuid,
                                0,
                                NULL,
                                (VOID **) &SiPreMemPolicyPpi
                                );
    ASSERT_EFI_ERROR(Status);

    Status = GetConfigBlock ((VOID *) SiPreMemPolicyPpi, &gHybridGraphicsConfigGuid, (VOID *) &HgGpioData);
    ASSERT_EFI_ERROR (Status);

    DEBUG ((DEBUG_INFO, "TpvGpioConfigDoneNotify::HgGpioData->SgMode == %x\n",HgGpioData->HgMode));
    if ((HgGpioData->HgMode == HgModeMuxless) ||
        (HgGpioData->HgMode == HgModeDgpu)) {
      DEBUG ((DEBUG_INFO, "TpvGpioConfigDoneNotify::Configure GPIOs for driving the dGPU.\n"));

      if (HgGpioData->HgSlot) {
        if (SG_PCIE0_GPIO_SUPPORT) {
          TpvPowerSequence(PeiServices, SG_PCIE0_GPIO_SUPPORT);
        }else if (SG_PCIE1_GPIO_SUPPORT) {
          TpvPowerSequence(PeiServices, SG_PCIE1_GPIO_SUPPORT);
        }else if (SG_PCIE2_GPIO_SUPPORT) {
          TpvPowerSequence(PeiServices, SG_PCIE2_GPIO_SUPPORT);
        }
      } else {
        if (SG_PCIE0_GPIO_SUPPORT) {
          TpvPowerSequence(PeiServices, SG_PCIE0_GPIO_SUPPORT);
        }
      }
    }
#endif
  }
  return EFI_SUCCESS;
}


EFI_STATUS
EFIAPI
TpvEndOfPeiNotify (
  IN EFI_PEI_SERVICES **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDescriptor,
  IN VOID *NullPpi
  )
{
  EFI_STATUS                    Status;
  HG_INFO_HOB                   *HgInfoHob;
  UINT8                         RootPortDev;
  UINT8                         RootPortFun;
  UINTN                         RpDev;
  UINTN                         RpFun;
  UINT32                        OrgPrimaryBusRegister;

  HgInfoHob = (HG_INFO_HOB *) GetFirstGuidHob (&gHybridGraphicsInfoHobGuid);
  if (HgInfoHob == NULL) return EFI_NOT_FOUND; 

  if (HgInfoHob->HgInfo.HgSlot) {
    RootPortDev = SG_H_PORT_DEV;
    RootPortFun = SG_H_PORT_FUNC;   
  } else {
    RootPortDev = SG_ULT_PORT_DEV;
    RootPortFun = SG_ULT_PORT_FUNC;
  }

  DEBUG ((DEBUG_INFO, " TpvEndOfPeiNotify::dGPU Rootport info[B/D/F] : [0x00/0x%x/0x%x]\n", RootPortDev, RootPortFun));

  Status = GetPchPcieRpDevFun(SG_ROOT_PORT_INDEX, &RpDev, &RpFun);
  DEBUG ((DEBUG_INFO, " TpvEndOfPeiNotify:: RpDev = %x, RpFun = %x\n", RpDev, RpFun));   
  if ((RootPortDev == 0x1c) && (RootPortFun != (UINT8)RpFun)){
    HgInfoHob->HgInfo.RootPortIndex = (UINT8)RpFun;
  }else if ((RootPortDev == 0x1d) && (RootPortFun != (UINT8)RpFun)){
    HgInfoHob->HgInfo.RootPortIndex = (UINT8)RpFun + 8;
  }else {
    HgInfoHob->HgInfo.RootPortIndex = SG_ROOT_PORT_INDEX;
  }

  DEBUG ((DEBUG_INFO, " TpvEndOfPeiNotify:: Update RootPortIndex = %x\n",HgInfoHob->HgInfo.RootPortIndex));   

  OrgPrimaryBusRegister = READ_PCI32(0, RootPortDev, RootPortFun, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET);
  WRITE_PCI32 (0, RootPortDev, RootPortFun, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET, 0x00FF0100);

  Status = ScanEndpointBusDevFunc(1);   
  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_INFO, " TpvEndOfPeiNotify::nV or ATI dGPU device doesn't exist,disable HG mode..\n"));
    HgInfoHob->HgInfo.HgMode = HgModeDisabled;
  }

  WRITE_PCI32 (0, RootPortDev, RootPortFun, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET, OrgPrimaryBusRegister);
  return EFI_SUCCESS;
}

//<AMI_PHDR_START>
//----------------------------------------------------------------------------
// Procedure:   TpvPeiInit
//
// Description: This function is the entry point for this PEI.
//
// Input:		FfsHeader	Pointer to the FFS file header
//	    		PeiServices	Pointer to the PEI services table
//
// Output:      Return Status based on errors that occurred while waiting for
//              time to expire.
//----------------------------------------------------------------------------
//<AMI_PHDR_END>
EFI_STATUS
EFIAPI
TpvPeiInit (
  IN       EFI_PEI_FILE_HANDLE  FileHandle,
  IN CONST EFI_PEI_SERVICES     **PeiServices
)
{
  EFI_STATUS                            Status;

  DEBUG ((DEBUG_INFO, " SgTpvPeiInit start.\n"));

  //
  // Set up necessary PPI notifications
  //
  Status = (*PeiServices)->NotifyPpi(PeiServices, gNotifyList);
  ASSERT_EFI_ERROR ( Status );

  return Status;
}

