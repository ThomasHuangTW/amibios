//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

#include "Efi.h"
#include "Token.h"
#include <AmiLib.h>
#include <AmiDxeLib.h>
#include <Protocol/SmmSwDispatch2.h>
#include <Protocol/SmmBase2.h>
#include <Protocol/SmmCpu.h>
#include <Protocol/SmmIoTrapDispatch2.h>
#include <Protocol/PchSmmIoTrapControl.h>
#include <Library/GpioLib.h>
#include <Library/MmPciLib.h>
#include <AmiSaRegsHostBridge.h>
#include <Register/SaPcieDmiRegs.h>
#include <Library/TimerLib.h>
#include <CpuRegs.h>

#define R_SA_PEG_CFG2_OFFSET           0x250 ///< PEG Config 2

#if defined(NV_DDS_SUPPORT) && (NV_DDS_SUPPORT == 1)
#include <Protocol/SmmVariable.h>
#include <TpvSetupVariable.h>
#include <Library/BaseMemoryLib.h>
#include <TpvAcpiTables.h>
#endif

#if defined(TPV_DSC_SSDT_NVIDIA_SUPPORT) && (TPV_DSC_SSDT_NVIDIA_SUPPORT == 1)
#include <IndustryStandard/Pci.h>
#include <CpuPcieInfo.h>
#if ((NV_GC6v2_SUPPORT == 1) || (NV_GC6v3_SUPPORT == 1))
GLOBAL_REMOVE_IF_UNREFERENCED   PCH_SMM_IO_TRAP_CONTROL_PROTOCOL       *mPchSmmIoTrapControl;
GLOBAL_REMOVE_IF_UNREFERENCED   EFI_HANDLE                             NvIoTrapHandle;
GLOBAL_REMOVE_IF_UNREFERENCED   EFI_SMM_IO_TRAP_REGISTER_CONTEXT       NvIoTrapContext;
GLOBAL_REMOVE_IF_UNREFERENCED   EFI_SMM_IO_TRAP_DISPATCH2_PROTOCOL     *NvIoTrap;

#define NB_PCIE_CFG_ADDR(bus,dev,func,reg) \
  ((UINTN) (PCIEX_BASE_ADDRESS + ((bus) << 20) + ((dev) << 15) + ((func) << 12) + reg))

VOID
PcieGpioWrite(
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

  Status = GpioSetOutputValue(Gpio, (UINT32)Level);
  if (Status != EFI_SUCCESS) {
    return;
  }
}

VOID
EFIAPI
NvIoTrapCallback (
  IN EFI_HANDLE                             DispatchHandle,
  IN CONST VOID                             *CallbackContext,
  IN OUT VOID                               *CommBuffer,
  IN OUT UINTN                              *CommBufferSize
  )
{
  UINTN                  PegBaseAddress;
  UINT32                 EndpointBus;
  UINT32                 RootPortDev;
  UINT32                 RootPortFun;
  UINT16                 DeviceId;

  DEBUG ((DEBUG_INFO, "===================NvIoTrapCallback Enter==============\n"));
  IoWrite8(0x80, 0xCA);

  RootPortDev = SG_H_PORT_DEV;
  RootPortFun = SG_H_PORT_FUNC;
  EndpointBus = MmioRead8 (MmPciBase (0, RootPortDev, RootPortFun) + 0x19) ;
  DeviceId = MmioRead16 (MmPciBase (EndpointBus, 0, 0) + PCI_DEVICE_ID_OFFSET) ;

  if ((DeviceId >> 8) <= 0x1D) { // if N17
  //
  // 1.Enable PEX Link between root port and GPU
  //   (It should be Link Disable bit in Link Control register of root port.)
  //
  PegBaseAddress = MmPciBase (SA_PEG_BUS_NUM, SA_PEG0_DEV_NUM, SA_PEG0_FUN_NUM);
  DEBUG ((DEBUG_INFO, "NvIoTrapCallback:: PegBaseAddress = %x\n",PegBaseAddress));
  MmioAnd8 (PegBaseAddress + R_SA_PEG_LCTL_OFFSET, (UINT8) ~(BIT4));

  //
  // 2.Toggle GPU_EVENT to LOW
  //   GPU_EVENT is a PCH GPIO assigned by H/W.
  //   It might be different from project to project.
  //   Please fill in your GPU_EVENT value in the Token "GPIO_GPU_EVENT".
  //   Token value "ACTIVE_GPU_EVENT" need to set to '0' which means low active.
  //
  PcieGpioWrite (EXPANDER_GPU_EVENT,
		 GPIO_GPU_EVENT,
		 ACTIVE_GPU_EVENT,
                 1
                 );

  //
  // 3.Wait 20ms
  //
  MicroSecondDelay ((20) * STALL_ONE_MILLI_SECOND);

  //
  // 4.Toggle GPU_EVENT to HIGH
  //
  PcieGpioWrite (EXPANDER_GPU_EVENT,
		 GPIO_GPU_EVENT,
		 ACTIVE_GPU_EVENT,
		 0
                 );

  //
  // 5.Touch the following registers on root port to enable PEX Link Bundle power.
  //   This is required for SKL-H and KBL-H for GC6 exit.
  //   a.Root port PCIE register 0xC20[5:4] = 00b
  //   b.Root port PCIE Register 0xC38[3] = 00b
  //
  PegBaseAddress = NB_PCIE_CFG_ADDR(SA_PEG_BUS_NUM,SA_PEG0_DEV_NUM,SA_PEG0_FUN_NUM,0);
  MmioAnd8 (PegBaseAddress + R_SA_PEG_AFEOVR_OFFSET, (UINT8) ~(BIT5 | BIT4));
  MmioAnd8 (PegBaseAddress + R_SA_PEG_CMNSPARE_OFFSET, (UINT8) ~(BIT3));
//#else
  } else {
  //
  // 1.De-assert PEX_RST
  //
  PcieGpioWrite (EXPANDER_GPU_EVENT,
                 GPIO_GPU_EVENT,
                 ACTIVE_GPU_EVENT,
                 0
                 );

  //
  // 2.Set \_SB.PCI0.Q0L0 = 1
  //
  PegBaseAddress = MmPciBase (SA_PEG_BUS_NUM, SA_PEG0_DEV_NUM, SA_PEG0_FUN_NUM);
  DEBUG ((DEBUG_INFO, "NvIoTrapCallback:: PegBaseAddress = %x\n",PegBaseAddress));
  MmioOr8 (PegBaseAddress + R_SA_PEG_CFG2_OFFSET, BIT0);

  //
  // 3.Wait 20ms
  //
  MicroSecondDelay ((20) * STALL_ONE_MILLI_SECOND);

//#endif
  }
  DEBUG ((DEBUG_INFO, "===================NvIoTrapCallback Exit==============\n"));
  return;
}

EFI_STATUS
EFIAPI
JtEnableIoTrap (
  IN EFI_HANDLE       DispatchHandle,
  IN CONST VOID       *DispatchContext OPTIONAL,
  IN OUT VOID         *CommBuffer OPTIONAL,
  IN OUT UINTN        *CommBufferSize OPTIONAL)
{
  EFI_STATUS Status;
  IoWrite8(0x80, 0xAA);
  //
  // 1.Enable I/O trap.
  //
  Status = mPchSmmIoTrapControl->Resume (
                        mPchSmmIoTrapControl,
                        NvIoTrapHandle
                        );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "JtEnableIoTrap:: mPchSmmIoTrapControl->Resume returned %r\n", Status));
    return Status;
  }
  //
  // 2.Clear IO cycle of root port command register
  //
  MmioWrite8(NB_PCIE_CFG_ADDR(SA_PEG_BUS_NUM,SA_PEG0_DEV_NUM,SA_PEG0_FUN_NUM,0x4),0x06);
  return EFI_SUCCESS;
}

EFI_STATUS
EFIAPI
JtDisableIoTrap (
  IN EFI_HANDLE       DispatchHandle,
  IN CONST VOID       *DispatchContext OPTIONAL,
  IN OUT VOID         *CommBuffer OPTIONAL,
  IN OUT UINTN        *CommBufferSize OPTIONAL)
{
  EFI_STATUS Status;
  IoWrite8(0x80, 0xBB);
  //
  // 1.Disable I/O trap.
  //
  Status = mPchSmmIoTrapControl->Pause (
                        mPchSmmIoTrapControl,
                        NvIoTrapHandle
                        );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "JtDisableIoTrap:: mPchSmmIoTrapControl->Pause returned %r\n", Status));
    return Status;
  }
  //
  // In some PCH ES sample chip, it need delay after pause IO trap. Otherwise the function of pause IO trap can not work.
  // Please modify the TOKEN value "NV_DELAY_AFTER_PAUSE_JT_IO_TRAP" to add delay.
  //
  MicroSecondDelay (NV_DELAY_AFTER_PAUSE_JT_IO_TRAP);

  //
  // 2.Enable IO cycle of root port command register
  //
  MmioWrite8(NB_PCIE_CFG_ADDR(SA_PEG_BUS_NUM,SA_PEG0_DEV_NUM,SA_PEG0_FUN_NUM,0x4),0x07);
  return EFI_SUCCESS;
}
#endif

#if defined(NV_DDS_SUPPORT) && (NV_DDS_SUPPORT == 1)
EFI_STATUS
DDSSetNVVariable (
  IN EFI_HANDLE       DispatchHandle,
  IN CONST VOID       *DispatchContext OPTIONAL,
  IN OUT VOID         *CommBuffer OPTIONAL,
  IN OUT UINTN        *CommBufferSize OPTIONAL)
{
  EFI_STATUS                  Status;
  EFI_SMM_VARIABLE_PROTOCOL   *SmmVariable;
  TPV_SETUP_DATA              *TpvSetupVariable = NULL;
  UINTN                       TpvVariableSize;
  EFI_GUID                    TpvSetupVariableGuid = TPV_SETUP_VARIABLE_GUID;
  UINT32                      TpvSetupAttributes = EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS;

  DEBUG ((DEBUG_INFO, "DDSSetNVVariable start\n"));

  Status = pSmst->SmmLocateProtocol(
                    &gEfiSmmVariableProtocolGuid,
                    NULL,
                    (VOID**)&SmmVariable
                    );

  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "LocateProtocol gEfiSmmVariableProtocol failed, Status = %r\n", Status));
    ASSERT_EFI_ERROR (Status);
    return Status;
  }
  
  TpvVariableSize  = sizeof (TPV_SETUP_DATA);
  Status = pSmst->SmmAllocatePool (
                    EfiRuntimeServicesData,
                    TpvVariableSize,
                    (VOID**)&TpvSetupVariable
                    );

  if (EFI_ERROR(Status)) {
    DEBUG ((DEBUG_ERROR, "SmmAllocatePool failed, Status = %r\n", Status));
    ASSERT_EFI_ERROR (Status);
    return Status;
  }

  SetMem((void*)TpvSetupVariable, TpvVariableSize, 0 );

  Status = SmmVariable->SmmGetVariable(L"TpvSetup", &TpvSetupVariableGuid, NULL, &TpvVariableSize, TpvSetupVariable);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "SmmGetTpvSetupVariable failed, Status = %r\n", Status));
    ASSERT_EFI_ERROR (Status);
    return Status;
  }
  
  DEBUG ((DEBUG_INFO, "SetDisplayModeFlag = %x\n", ((TPV_NVS_AREA*)TpvSetupVariable->TpvNvsAddress)->SetDisplayModeFlag));
  switch (((TPV_NVS_AREA*)TpvSetupVariable->TpvNvsAddress)->SetDisplayModeFlag){
  
  case iGPU_ONLY:
    if (TpvSetupVariable->TPVInterfaceRtUpdated == 0) {
      if (TpvSetupVariable->SetupDisplayMode == 1) {
        // SBIOS is igfx originally.
        return EFI_SUCCESS;	    
      }
      TpvSetupVariable->TPVInterfaceRtUpdated = 1;
    } else {
      //
      // User repeatly set SetDisplayModeFlag but not restart before.
      //
      if (TpvSetupVariable->SetupDisplayMode == 1) {
        // SBIOS is igfx originally.
        TpvSetupVariable->TPVInterfaceRtUpdated = 0;
      }
    }
    TpvSetupVariable->PrimaryDisplay = 0;
    TpvSetupVariable->SetupDisplayMode = 1;   
    break;

  case dGPU_ONLY:
    if (TpvSetupVariable->TPVInterfaceRtUpdated == 0) {
      if (TpvSetupVariable->SetupDisplayMode == 2) {
        // SBIOS is PEG originally.
        return EFI_SUCCESS;	    
      } 
      TpvSetupVariable->TPVInterfaceRtUpdated = 1;
    } else {
      //
      // User repeatly set SetDisplayModeFlag but not restart before.
      //
      if (TpvSetupVariable->SetupDisplayMode == 2) {
        // SBIOS is PEG originally.
        TpvSetupVariable->TPVInterfaceRtUpdated = 0;
      }
    }  
    TpvSetupVariable->PrimaryDisplay = 1;
    TpvSetupVariable->SetupDisplayMode = 2;   
    break;

  case MSHybrid:
    if (TpvSetupVariable->TPVInterfaceRtUpdated == 0) {
      if (TpvSetupVariable->SetupDisplayMode == 3) {
        // SBIOS is SG originally.
        return EFI_SUCCESS;	    
      }
      TpvSetupVariable->TPVInterfaceRtUpdated = 1;
    } else {
      //
      // User repeatly set SetDisplayModeFlag but not restart before.
      //
      if (TpvSetupVariable->SetupDisplayMode == 3) {
        // SBIOS is SG originally.
        TpvSetupVariable->TPVInterfaceRtUpdated = 0;
      }
    }
    TpvSetupVariable->PrimaryDisplay = 4;
    TpvSetupVariable->SetupDisplayMode = 3;   
    break;

  case Dynamic:    
    if (TpvSetupVariable->TPVInterfaceRtUpdated == 0) {
      if (TpvSetupVariable->SetupDisplayMode == 4) {
        // SBIOS is Dynamic originally.
        return EFI_SUCCESS;	    
      } 
      TpvSetupVariable->TPVInterfaceRtUpdated = 1;
    } else {
      //
      // User repeatly set SetDisplayModeFlag but not restart before.
      //
      if (TpvSetupVariable->SetupDisplayMode == 4) {
        // SBIOS is Dynamic originally.
        TpvSetupVariable->TPVInterfaceRtUpdated = 0;
      } 
    }
    // Set Tpv.PrimaryDisplay to SG But DisplayMode to Dynamic 
    TpvSetupVariable->PrimaryDisplay = 4;
    TpvSetupVariable->SetupDisplayMode = 4;   
    break;
  }

  Status = SmmVariable->SmmSetVariable (L"TpvSetup", &TpvSetupVariableGuid, TpvSetupAttributes, TpvVariableSize, TpvSetupVariable);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "SmmSetVariable failed, Status = %r\n", Status));
    ASSERT_EFI_ERROR (Status);
    return Status;
  }

  Status = SmmVariable->SmmGetVariable(L"TpvSetup", &TpvSetupVariableGuid, NULL, &TpvVariableSize, TpvSetupVariable);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "SmmGetVariable failed after Set Tpv.PrimparyDisaply, Status = %r\n", Status));
    ASSERT_EFI_ERROR (Status);
    return Status;
  }

  DEBUG ((DEBUG_INFO, "After SetVariable, Tpv.PrimaryDisplay = %x\n", TpvSetupVariable->PrimaryDisplay));
  DEBUG ((DEBUG_INFO, "After SetVariable, Tpv.PrimaryDisplay = %x\n", TpvSetupVariable->SetupDisplayMode));
  return Status;
}
#endif
#endif

//<AMI_PHDR_START>
//----------------------------------------------------------------------------
// Procedure: InSmmFunction
//
// Description: InSmmFunction
//
// Input:
//
// Output:
//
// Modified:
//
// Referrals:
//
// Notes:
//----------------------------------------------------------------------------
//<AMI_PHDR_END>
EFI_STATUS InSmmFunction (EFI_HANDLE ImageHandle,EFI_SYSTEM_TABLE *SystemTable )
{
#if defined(TPV_DSC_SSDT_NVIDIA_SUPPORT) && (TPV_DSC_SSDT_NVIDIA_SUPPORT == 1)    
#if ((NV_GC6v2_SUPPORT == 1) || (NV_GC6v3_SUPPORT == 1) || (NV_DDS_SUPPORT == 1))
    EFI_STATUS Status;  
    EFI_HANDLE                          SwHandle;
    EFI_SMM_BASE2_PROTOCOL              *gSmmBase2;
    EFI_SMM_SW_DISPATCH2_PROTOCOL       *gSwDispatch = NULL;	
#endif
#if ((NV_GC6v2_SUPPORT == 1) || (NV_GC6v3_SUPPORT == 1))
    EFI_SMM_SW_REGISTER_CONTEXT         JtSwSmiContext = {SWSMI_JT_IO_TRAP_EN};
    EFI_SMM_SW_REGISTER_CONTEXT         JtSwSmiContext1 = {SWSMI_JT_IO_TRAP_DIS};
#endif 
    
#if defined(NV_DDS_SUPPORT) && (NV_DDS_SUPPORT == 1) 
    EFI_SMM_SW_REGISTER_CONTEXT         NVDDSSwSmiContext = {SWSMI_NV_DDS};
#endif
#if ((NV_GC6v2_SUPPORT == 1) || (NV_GC6v3_SUPPORT == 1) || (NV_DDS_SUPPORT == 1))
    Status = pBS->LocateProtocol(&gEfiSmmBase2ProtocolGuid, NULL, &gSmmBase2);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "JtIoTrap:: LocateProtocol gEfiSmmBase2ProtocolGuid failed. \n", Status));
      ASSERT_EFI_ERROR (Status);
      return Status;
    }

    Status = pSmmBase->GetSmstLocation (gSmmBase2, &pSmst);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "JtIoTrap:: GetSmstLocation failed. \n", Status));
      ASSERT_EFI_ERROR (Status);
      return Status;
    }

    Status = pSmst->SmmLocateProtocol(&gEfiSmmSwDispatch2ProtocolGuid, NULL, &gSwDispatch);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "JtIoTrap:: LocateProtocol gEfiSmmSwDispatch2ProtocolGuid failed. \n", Status));
      ASSERT_EFI_ERROR (Status);
      return Status;
    } 
#endif

#if ((NV_GC6v2_SUPPORT == 1) || (NV_GC6v3_SUPPORT == 1))
    Status = gSwDispatch->Register( gSwDispatch, JtEnableIoTrap, &JtSwSmiContext, &SwHandle);
    DEBUG ((DEBUG_INFO, "Nv JtEnableIoTrap returned %r\n", Status));
    Status = gSwDispatch->Register( gSwDispatch, JtDisableIoTrap, &JtSwSmiContext1, &SwHandle);
    DEBUG ((DEBUG_INFO, "Nv JtDisableIoTrap returned %r\n", Status));

    //
    // Locate the protocol for pause and resume
    //
    Status = pSmst->SmmLocateProtocol (&gPchSmmIoTrapControlGuid, NULL, (VOID **) &mPchSmmIoTrapControl);
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "JtIoTrap:: LocateProtocol gPchSmmIoTrapControlGuid failed. \n", Status));
      ASSERT_EFI_ERROR (Status);
      return Status;
    }
    ///
    /// Locate the PCH IO TRAP Dispatch protocol
    ///
    NvIoTrapHandle = NULL;
    Status = pSmst->SmmLocateProtocol(&gEfiSmmIoTrapDispatch2ProtocolGuid, NULL, &NvIoTrap);
    ASSERT_EFI_ERROR (Status);
    if (!EFI_ERROR(Status)) {
      ///
      /// Register IO Trap SMI handler
      ///
      NvIoTrapContext.Type         = ReadTrap;
      NvIoTrapContext.Length       = 4;
      NvIoTrapContext.Address      = 0x3C8;
      Status = NvIoTrap->Register (
                              NvIoTrap,
                              (EFI_SMM_HANDLER_ENTRY_POINT2)NvIoTrapCallback,
                              &NvIoTrapContext,
                              &NvIoTrapHandle );
      DEBUG ((DEBUG_INFO, "Nv Register IoTrap returned %r\n", Status));
      DEBUG ((DEBUG_INFO, "NvIoTrapContext.Address = %x\n", NvIoTrapContext.Address));
      if (EFI_ERROR(Status)) return Status;
    }
    Status = mPchSmmIoTrapControl->Pause (
                                     mPchSmmIoTrapControl,
                                     NvIoTrapHandle
                                     );
    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Jt:: mPchSmmIoTrapControl->Pause returned %r\n", Status));
      return Status;
    }
#endif

#if defined(NV_DDS_SUPPORT) && (NV_DDS_SUPPORT == 1)    
    Status = gSwDispatch->Register( gSwDispatch, DDSSetNVVariable, &NVDDSSwSmiContext, &SwHandle);
    DEBUG ((DEBUG_INFO, "Nv NVDDSSwSmiContext returned %r\n", Status));
#endif
#endif
    return EFI_SUCCESS;
}
//<AMI_PHDR_START>
//----------------------------------------------------------------------------
// Procedure: TpvSmmEntry
//
// Description: TpvSmmEntry
//
// Input:       EFI_HANDLE           ImageHandle,
//              EFI_SYSTEM_TABLE     *SystemTable
//
// Output:
//
// Modified:
//
// Referrals:
//
// Notes:
//----------------------------------------------------------------------------
//<AMI_PHDR_END>
EFI_STATUS TpvSmmEntry (
        IN EFI_HANDLE           ImageHandle,
        IN EFI_SYSTEM_TABLE      *SystemTable )
{
#if ((NV_GC6v2_SUPPORT == 1) || (NV_GC6v3_SUPPORT == 1) || (NV_DDS_SUPPORT == 1))
    InitAmiSmmLib(ImageHandle,SystemTable);

    return InitSmmHandler( ImageHandle, SystemTable, InSmmFunction, NULL );
#else
    return EFI_SUCCESS;
#endif    
}

