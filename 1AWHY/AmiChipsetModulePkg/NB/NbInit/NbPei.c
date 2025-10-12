//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file NbPei.c
    This file contains code for North Bridge initialization
    in the PEI stage

**/
//***********************************************************************

//-----------------------------------------------------------------------
// Include(s)
//-----------------------------------------------------------------------
#include <Efi.h>
#include <Pei.h>
#include <Token.h>
#include <AmiPeiLib.h>
#include <Nb.h>
#include <Sb.h>
#include <NbSetupData.h>
#include <Library/AmiShadowLib.h>
#include <Library/AmiChipsetIoLib.h>
#include <Library/AmiNbMiscLib.h>
#include <Library/NbCspLib.h>
#include <Ppi/PciCfg2.h>
#include <Ppi/CpuIo.h>
#include <Ppi/NbPpi.h>
#include <Ppi/NbCpuOnlyResetPpi.h>
#include <Ppi/MemoryErrorReportPpi.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <Ppi/MemoryDiscovered.h>
#include <Guid/NbChipsetGuid.h>
#include <AmiSetupVariable.h>
#include <CpuHobs.h>
#include <Ppi/BaseMemoryTest.h>

#include <Ppi/Wdt.h>
#include <AmiSaRegsHostBridge.h>
#include <Guid/MemoryTypeInformation.h>
#include <AmiMrcDebugHook.h>
#include <Library/SmbusLib.h>
#include <Library/HobLib.h>
#include <Library/PeiServicesLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/AmiSbMiscLib.h>
#include <IndustryStandard/Pci30.h>
#include <Library/PcdLib.h>
#include <Ppi/EndOfPeiPhase.h>
#include <AmiSaPcieDmiRegs.h>

#ifdef SSA_FLAG
#include <SsaCallbackPeim.h>
#endif

#ifndef INTEL_MMA_SUPPORT
#define INTEL_MMA_SUPPORT 0
#endif

#define PEI_MR_GRAPHICS_MEMORY_2M_NOCACHE   0x00000004
#define PEI_MR_GRAPHICS_MEMORY_2M_CACHE     0x80000004
//----------------------------------------------------------------------------
// Constant, Macro and Type Definition(s)
//----------------------------------------------------------------------------
// Constant Definition(s)

// Macro Definition(s)

// Type Definition(s)

// Function Prototype(s)
#ifdef AMI_PCIE_DYNAMIC_SUPPORT_FLAG
VOID
NBDynamicPcieLengthAdjustment (
    IN CONST EFI_PEI_SERVICES             **PeiServices
);
#endif

EFI_STATUS
EFIAPI
BaseMemoryTest(
    IN EFI_PEI_SERVICES                  **PeiServices,
    IN PEI_BASE_MEMORY_TEST_PPI          *This,
    IN EFI_PHYSICAL_ADDRESS              BeginAddress,
    IN UINT64                            MemoryLength,
    IN PEI_MEMORY_TEST_OP                Operation,
    OUT EFI_PHYSICAL_ADDRESS             *ErrorAddress
);

EFI_STATUS
EFIAPI
NbPeiSiPreMemPolicyPpiNotify(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
);

EFI_STATUS
EFIAPI
NbPeiBeforeMrcPei(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
);

EFI_STATUS
EFIAPI
NbPeiAfterMrcPei (
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
);

VOID
UpdateMiscPeiPreMemConfig(
    VOID
);

EFI_STATUS
EFIAPI
NbPeiEndOfMrcPei(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
);

VOID
NbClearPegCtrlRegVgaEnable (
    VOID
    );

EFI_STATUS
EFIAPI
NbPeiInitAfterSiPolicy(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
);

EFI_STATUS
EFIAPI
ProgramNbRegBeforeEndofPei(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
);

EFI_STATUS
CreateCPUHob (
    IN CONST EFI_PEI_SERVICES       **PeiServices
);

#ifdef SSA_FLAG
MrcStatus
EFIAPI
AmiSsaCallbackPpi(
  struct _SSA_BIOS_CALLBACKS_PPI   *SsaBiosCallBacksPpi,
  MRC_OEM_STATUS_COMMAND           StatusCommand,
  VOID                             *CheckpointData
);
#endif // SSA_FLAG

EFI_STATUS
EFIAPI
MemoryErrorRead(
  IN      EFI_PEI_SERVICES              **PeiServices,
  IN      PEI_MEMORY_ERROR_REPORT_PPI   *This,
  IN OUT  UINT32                        MemErrData
);

//----------------------------------------------------------------------------
// Variable and External Declaration(s)
//----------------------------------------------------------------------------
// Variable Declaration(s)

// GUID Definition(s)
EFI_GUID gSetupGuid                      = SETUP_GUID;

// PPI Definition(s)

// PPI that are installed
static AMI_PEI_NBINIT_POLICY_PPI gAMIPEINBInitPolicyPpi = {
    TRUE
};

static PEI_BASE_MEMORY_TEST_PPI gBaseMemoryTest = {
    BaseMemoryTest
};

#ifdef SSA_FLAG
static SSA_BIOS_CALLBACKS_PPI gAmiSsaCallbackPpi = {
    0,
    AmiSsaCallbackPpi,
    NULL
};
#endif // SSA_FLAG

static PEI_MEMORY_ERROR_REPORT_PPI gPeiMemoryErrorReportPpi = {
    MemoryErrorRead
};

//  Include any additional PPI needed for memory detection in this
//  list and define the functions in this file

static EFI_PEI_PPI_DESCRIPTOR mPpiList[] = {
#ifdef SSA_FLAG
#if defined INTEL_MMA_SUPPORT && INTEL_MMA_SUPPORT == 0
    { EFI_PEI_PPI_DESCRIPTOR_PPI,
      &gSsaBiosCallBacksPpiGuid,
      &gAmiSsaCallbackPpi},
#endif
#endif // SSA_FLAG
    { EFI_PEI_PPI_DESCRIPTOR_PPI,
      &gAmiMemoryErrorReportPpiGuid,
      &gPeiMemoryErrorReportPpi },
    { EFI_PEI_PPI_DESCRIPTOR_PPI,
      &gPeiBaseMemoryTestPpiGuid,
      &gBaseMemoryTest },
    { (EFI_PEI_PPI_DESCRIPTOR_PPI | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
      &gAmiPeiNbInitPolicyGuid,
      &gAMIPEINBInitPolicyPpi }
};

// PPI that are notified

static EFI_PEI_NOTIFY_DESCRIPTOR mNotifyList[] = {
    { EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK,
      &gSiPreMemPolicyReadyPpiGuid,
      NbPeiSiPreMemPolicyPpiNotify
    },
    { EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK,
      &gAmiPeiBeforeMrcGuid,
      NbPeiBeforeMrcPei
    },
    { EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK,
      &gAmiPeiAfterMrcGuid,
      NbPeiAfterMrcPei
    },
    { EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK,
      &gAmiPeiEndOfMemDetectGuid,
      NbPeiEndOfMrcPei
    },
    {EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK,
      &gSiPolicyPpiGuid,
      NbPeiInitAfterSiPolicy
    },
    { EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST,
      &gEfiEndOfPeiSignalPpiGuid,
      ProgramNbRegBeforeEndofPei
    },
};

// External Declaration(s)

// Function Definition(s)
typedef struct {
    UINT8 Bus;
    UINT8 Dev;
    UINT8 Fun;
    UINT8 Reg;
} DEVICES_PCI_LIST;

DEVICES_PCI_LIST gNBPciBridge[] = {
    { PCIEBRN_BUS,     PCIEBRN_DEV,     PCIEBRN_FUN, PCI_VENDOR_ID_OFFSET },
    { PCIEBRN_BUS,     PCIEBRN_DEV,    PCIEBRN_FUN1, PCI_VENDOR_ID_OFFSET },
    { PCIEBRN_BUS,     PCIEBRN_DEV,    PCIEBRN_FUN2, PCI_VENDOR_ID_OFFSET },
    { PCIEBRN_BUS, SA_PEG6_DEV_NUM, SA_PEG6_FUN_NUM, PCI_VENDOR_ID_OFFSET }
};

UINTN gNBPciBridgeCount = sizeof(gNBPciBridge) / sizeof(DEVICES_PCI_LIST);

// Type Definition(s)


//----------------------------------------------------------------------------

#ifdef AMI_PCIE_DYNAMIC_SUPPORT_FLAG
VOID
NBDynamicPcieLengthAdjustment (
    IN CONST EFI_PEI_SERVICES             **PeiServices
    )
{
    NB_SETUP_DATA               NbSetupData = {0};
    UINT32                      PcieValue32;
    UINT8                       PcieLenBits = 0;

    DEBUG((DEBUG_INFO, "Dynamic Pcie Length Adjustment -- START\n"));

    GetNbSetupData (PeiServices, &NbSetupData, TRUE);

    if(NbSetupData.PciExpressLengthAdjustment != 0) {

        PcieLenBits = 0;

        PcieValue32 = READ_PCI32(NB_BUS, NB_DEV, NB_FUN, R_SA_PCIEXBAR) & (~BIT0); // Save value 32

        WRITE_PCI32(NB_BUS, NB_DEV, NB_FUN, R_SA_PCIEXBAR, 0); // 0x60

        switch (NbSetupData.PciExpressLengthAdjustment)
        {
            case 1: // 64MB
                PcieValue32 = 0xF8000004;
                break;

            case 2: // 128MB
                PcieValue32 = 0xF0000002;
                break;

            case 3: // 256MB
                PcieValue32 = 0xE0000000;
                break;

            default: // 256MB
                PcieValue32 = 0xE0000000;
                break;
        }

        // Set pcie base and Pcds values
        WRITE_PCI32(NB_BUS, NB_DEV, NB_FUN, R_SA_PCIEXBAR, PcieValue32); // 0x60
        SET_PCI32(NB_BUS, NB_DEV, NB_FUN, R_SA_PCIEXBAR, BIT0); // Enable PCIE base address.
        PcdSet64S (PcdPciExpressBaseAddress, PCIEX_BASE_ADDRESS);

        PcieLenBits = ((UINT8)PcieValue32) & (BIT1 | BIT2);

        if (PcieLenBits == BIT1) {
           PcdSet32S (PcdPciExpressRegionLength, 0x8000000);  // 128 MB
        } else if (PcieLenBits == BIT2) {
           PcdSet32S (PcdPciExpressRegionLength, 0x4000000);  // 64 MB
        } else {
           PcdSet32S (PcdPciExpressRegionLength, 0x10000000); // 256MB
        }

    }

    DEBUG((DEBUG_INFO, "Dynamic Pcie Length Adjustment -- END\n"));
}
#endif

/**
    This function can be Call NB PEI before Mrc.

    @param PeiServices Pointer to the PEI services table
    @param NotifyDescriptor Pointer to the descriptor for the
        notification event.
    @param InvokePpi Pointer to the PPI that was installed

    @retval EFI_STATUS
**/

EFI_STATUS
EFIAPI
NbPeiBeforeMrcPei(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
)
{
    DEBUG((DEBUG_INFO, "NBPeiBeforeMrc Start.\n"));

    DEBUG((DEBUG_INFO, "NBPeiBeforeMrc end.\n"));

    return  EFI_SUCCESS;
}

/**
    This function can be Call NB PEI after Mrc.

    @param PeiServices Pointer to the PEI services table
    @param NotifyDescriptor Pointer to the descriptor for the
        notification event.
    @param InvokePpi Pointer to the PPI that was installed

    @retval EFI_STATUS
**/

EFI_STATUS
EFIAPI
NbPeiAfterMrcPei(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
)
{
    EFI_STATUS                       Status;
    EFI_BOOT_MODE                    BootMode;
    EFI_PHYSICAL_ADDRESS             LegacyMemClear;

    LegacyMemClear      = 0xE0000;

    DEBUG((DEBUG_INFO, "NBPeiAfterMrc Start.\n"));

    Status = (*PeiServices)->GetBootMode ((CONST EFI_PEI_SERVICES **)PeiServices, &BootMode);
    ASSERT_EFI_ERROR (Status);

    if (BootMode != BOOT_ON_S3_RESUME) {

        DEBUG((DEBUG_INFO, "Clear uninitialized memory E0000 and F0000.\n"));

        NbRuntimeShadowRamWrite(TRUE);
        (*PeiServices)->SetMem ((VOID*)(UINTN)LegacyMemClear, 0x20000, 0);
        NbRuntimeShadowRamWrite(FALSE);

    } else {

        UpdateMiscPeiPreMemConfig();

    }

    DEBUG((DEBUG_INFO, "NBPeiAfterMrc end.\n"));

    return EFI_SUCCESS;
}

/**
    This function can be Call NB PEI after Mrc.

    @param PeiServices Pointer to the PEI services table
    @param NotifyDescriptor Pointer to the descriptor for the
        notification event.
    @param InvokePpi Pointer to the PPI that was installed

    @retval EFI_STATUS
**/

EFI_STATUS
EFIAPI
NbPeiEndOfMrcPei(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
)
{
    EFI_STATUS                      Status;
    EFI_BOOT_MODE                   BootMode;
    EFI_PEI_READ_ONLY_VARIABLE2_PPI *ReadOnlyVariable;
    SA_SETUP                        SaSetup;
    CPU_SETUP                       CpuSetup;
    WDT_PPI                         *WdtPpi;
    UINTN                           VariableSize;

    WdtPpi = NULL;

    DEBUG((DEBUG_INFO, "NBPeiEndOfMrc Start.\n"));

    Status = (*PeiServices)->GetBootMode ((CONST EFI_PEI_SERVICES **)PeiServices, &BootMode);
    if ((!EFI_ERROR (Status)) && (BootMode == BOOT_ON_S3_RESUME)) {
      // Set DRAM Initialization Bit.
      if ((READ_MMIO8(SB_PMC_MMIO_REG(0xA2)) & BIT07) == 0) {
        SET_MMIO8(SB_PMC_MMIO_REG(0xA2), BIT07);
      }
    }

    Status = (*PeiServices)->LocatePpi(
                                 (CONST EFI_PEI_SERVICES **)PeiServices,
                                 &gEfiPeiReadOnlyVariable2PpiGuid,
                                 0,
                                 NULL,
                                 (VOID **)&ReadOnlyVariable
                                 );
    if (!EFI_ERROR (Status)) {
        //
        // Get Cpu/Sa Setup Data variable.
        //
        VariableSize = sizeof (CPU_SETUP);
        Status = ReadOnlyVariable->GetVariable (
                                       ReadOnlyVariable,
                                       L"CpuSetup",
                                       &gCpuSetupVariableGuid,
                                       NULL,
                                       &VariableSize,
                                       &CpuSetup
                                       );
        if (!EFI_ERROR (Status)) {
            //
            // Locate WDT PPI for access to Wdt->Disable() if OverclockingSupport is disabled
            //
            if (CpuSetup.OverclockingSupport == 0x0){
                Status = (*PeiServices)->LocatePpi (
                                             (CONST EFI_PEI_SERVICES **)PeiServices,
                                             &gWdtPpiGuid,
                                             0,
                                             NULL,
                                             (VOID **)&WdtPpi
                                             );
                if (!EFI_ERROR (Status)) {
                    WdtPpi->Disable();
                }
            }
        }

        VariableSize = sizeof (SA_SETUP);
        Status = ReadOnlyVariable->GetVariable (
                                       ReadOnlyVariable,
                                       L"SaSetup",
                                       &gSaSetupVariableGuid,
                                       NULL,
                                       &VariableSize,
                                       &SaSetup
                                       );
        if (!EFI_ERROR (Status)) {
            // if SG and have pGPU
            if (SaSetup.PrimaryDisplay == 4) {
                if (READ_PCI32(0, 2, 0, 0) != 0xffffffff){
                    // Clear PEG 0x3E bit3 for SG mode.
                    NbClearPegCtrlRegVgaEnable();
                }
            }
        }
    }

    DEBUG((DEBUG_INFO, "NBPeiEndOfMrc end.\n"));

    return  Status;
}

/**
    This function can be used to program any NB regisater before
    end of PEI phase.

    @param PeiServices Pointer to the PEI services table
    @param NotifyDescriptor Pointer to the descriptor for the
        notification event.
    @param InvokePpi Pointer to the PPI that was installed

    @retval EFI_STATUS
**/

EFI_STATUS
EFIAPI
ProgramNbRegBeforeEndofPei(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
)
{
    EFI_STATUS                  Status;
    EFI_BOOT_MODE               BootMode;
    UINTN                       PegAddress;
    UINT8                       CapPtr;
    UINT8                       index;
    UINT8                       PrimaryBus;
    UINT8                       SecondaryBus;
    UINT8                       PegBus;
    UINT8                       PegDev;
    UINT8                       PegFun;
    UINT8                       PegReg;

    CapPtr = 0;

    Status = (*PeiServices)->GetBootMode((CONST EFI_PEI_SERVICES **)PeiServices, &BootMode);

    ASSERT_EFI_ERROR(Status);

    if (EFI_ERROR(Status)) {
        return Status;
    }

    if (BootMode == BOOT_ON_S3_RESUME) {
        // Porting if needed.

        for (index = 0; index < gNBPciBridgeCount; index++) {

            PegBus = gNBPciBridge[index].Bus;
            PegDev = gNBPciBridge[index].Dev;
            PegFun = gNBPciBridge[index].Fun;
            PegReg = gNBPciBridge[index].Reg;

            if (READ_PCI32(PegBus, PegDev, PegFun, PegReg) == 0xFFFFFFFF) continue;
            if (!(READ_PCI8(PegBus, PegDev, PegFun, R_SA_PEG_SLOTSTS_OFFSET) & BIT06)) continue;

            PrimaryBus = READ_PCI8(PegBus, PegDev, PegFun, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET + 1);
            SecondaryBus = READ_PCI8(PegBus, PegDev, PegFun, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET + 2);

            for (; PrimaryBus <= SecondaryBus; PrimaryBus++) {
                PegAddress = NB_PCIE_CFG_ADDRESS(PrimaryBus, 0, 0, 0);

                // Network Card.
                if (READ_MEM8(PegAddress + 0x0B) == 0x02) {
                    // Find Cap ID 0x01
                    CapPtr = (UINT8)NbFindCapPtr(PegAddress, 0x01);
                    if(CapPtr != 0) {
                        // Clear PME status
                        SET_MEM16((PegAddress + CapPtr + 0x04), BIT15);
                    }
                }
            }

            // Clear root port PME status
            SET_PCI8(PegBus, PegDev, PegFun, 0xC2, BIT01);

        }

    } else {

#if (defined ENABLE_ABOVE_4G_MEM_DURING_BIOS_POST && (ENABLE_ABOVE_4G_MEM_DURING_BIOS_POST == 0))
       EFI_PEI_HOB_POINTERS    Hob;

       //
       // Get the HOB list for processing
       //
       Hob.Raw = GetHobList ();

       //
       // Collect memory ranges
       //
        while (!END_OF_HOB_LIST (Hob)) {
          if (Hob.Header->HobType == EFI_HOB_TYPE_RESOURCE_DESCRIPTOR) {
             if ((Hob.ResourceDescriptor->PhysicalStart >= BASE_4GB) &&
               (Hob.ResourceDescriptor->ResourceType == EFI_RESOURCE_SYSTEM_MEMORY)) {
            	 Hob.Header->HobType = EFI_HOB_TYPE_UNUSED;
            	 DEBUG((DEBUG_INFO, "NBPEI: Remove memory above 4G!.\n"));
             }
          }
          Hob.Raw = GET_NEXT_HOB (Hob);
        }
#endif

    }

    return  EFI_SUCCESS;
}

//----------------------------------------------------------------------------
// BaseMemoryTest
//----------------------------------------------------------------------------

/**
    This function performs the base memory test.

    @param PeiServices Pointer to the PEI services table
    @param This Pointer to the Base Memory Test PPI
    @param BeginAddress The begin address for test.
    @param MemoryLength The length in byte for test.
    @param Operation The memort test operated policy.
    @param ErrorAddress The error address when test is failed.

        EFI_STATUS
    @retval EFI_DEVICE_ERROR Tge base memory test is failure.
**/

EFI_STATUS
EFIAPI
BaseMemoryTest(
    IN  EFI_PEI_SERVICES            **PeiServices,
    IN  PEI_BASE_MEMORY_TEST_PPI    *This,
    IN  EFI_PHYSICAL_ADDRESS        BeginAddress,
    IN  UINT64                      MemoryLength,
    IN  PEI_MEMORY_TEST_OP          Operation,
    OUT EFI_PHYSICAL_ADDRESS        *ErrorAddress
)
{

#if defined PEI_MRC_BASE_MEMORY_TEST_ENABLE && PEI_MRC_BASE_MEMORY_TEST_ENABLE == 1
  UINT32                                 TestPattern;
  UINT32                                 TestMask;
  UINT32                                 SpanSize;
  EFI_PHYSICAL_ADDRESS                   TempAddress;

#if defined PeiRamBootSupport && PeiRamBootSupport == 1
  if(!CheckPeiFvCopyToRam(PeiServices)) return EFI_SUCCESS;
#endif

  (*PeiServices)->ReportStatusCode (
                      PeiServices,
                      EFI_PROGRESS_CODE,
                      EFI_COMPUTING_UNIT_MEMORY + EFI_CU_MEMORY_PC_TEST,
                      0,
                      NULL,
                      NULL
                      );

  TestPattern = 0x5A5A5A5A;
  TestMask = 0;
  SpanSize = 0;

  //
  // Make sure we don't try and test anything above the max physical address range
  //
  ASSERT_EFI_ERROR ((BeginAddress + MemoryLength < 0xFFFFFFFFFFFFFFFF));

  switch (Operation)
  {
      case Extensive:
          SpanSize = 0x4;
          break;
      case Sparse:
      case Quick:
          SpanSize = 0x40000;
          break;
      case Ignore:
          return EFI_SUCCESS;
  }

  //
  // Write the test pattern into memory range
  //
  TempAddress = BeginAddress;
  while (TempAddress < BeginAddress + MemoryLength) {
      (*(UINT32*)(UINTN)TempAddress) = TestPattern;
      TempAddress += SpanSize;
  }

  //
  // Read pattern from memory and compare it
  //
  TempAddress = BeginAddress;
  while (TempAddress < BeginAddress + MemoryLength) {
      if ((*(UINT32*)(UINTN)TempAddress) != TestPattern) {
          *ErrorAddress = TempAddress;
          (*PeiServices)->ReportStatusCode (
                              PeiServices,
                              EFI_ERROR_CODE + EFI_ERROR_UNRECOVERED,
                              EFI_COMPUTING_UNIT_MEMORY + EFI_CU_MEMORY_EC_UNCORRECTABLE,
                              0,
                              NULL,
                              NULL
                              );
          return EFI_DEVICE_ERROR;
      } else {
          (*(UINT32*)(UINTN)TempAddress)  = 0;
      }
      TempAddress += SpanSize;
  }
#endif

  return EFI_SUCCESS;
}

/**
    Create Cpu Hob and initialize it.

    @param PeiServices

    @retval EFI_STATUS EFI_SUCCESS

**/

EFI_STATUS CreateCPUHob(
  IN CONST EFI_PEI_SERVICES **PeiServices
)
{
    EFI_HOB_CPU                 *pCpu;
    EFI_STATUS                  Status;
    UINT32                      RegEax;

    pCpu = NULL;

    //
    // Refer Skylake Processor EDS - 2.3 System Address Map
    // The processor supports 512 GB (39 bits) of addressable memory space and 64 KB+3 of addressable I/O space.
    //

    Status = (*PeiServices)->CreateHob( PeiServices, \
                                        EFI_HOB_TYPE_CPU, \
                                        sizeof(EFI_HOB_CPU), \
                                        (VOID **)&pCpu );
    if (Status == EFI_SUCCESS) {
      AsmCpuid (0x80000000, &RegEax, NULL, NULL, NULL);
      if (RegEax >= 0x80000008) {
        AsmCpuid (0x80000008, &RegEax, NULL, NULL, NULL);
        pCpu->SizeOfMemorySpace = (UINT8) RegEax;
      } else {
        pCpu->SizeOfMemorySpace = 36;
      }
      pCpu->SizeOfIoSpace = 16;
      MemSet(pCpu->Reserved, 6, 0);
    }

    return EFI_SUCCESS;
}

#ifdef SSA_FLAG
MrcStatus
EFIAPI
AmiSsaCallbackPpi(
    struct _SSA_BIOS_CALLBACKS_PPI   *SsaBiosCallBacksPpi,
    MRC_OEM_STATUS_COMMAND           StatusCommand,
    VOID                             *CheckpointData
)
{
    EFI_STATUS	                    Status;
    PEI_MEMORY_ERROR_REPORT_PPI     *MemoryErrorPpi;
    CONST EFI_PEI_SERVICES          **PeiServices;

    PeiServices = GetPeiServicesTablePointer ();

    // if OEM have reinstall gAmiMemoryErrorReportPpi, it can Locate AmiMemoryError for OEM.
    Status = (*PeiServices)->LocatePpi(
                                 PeiServices,
                                 &gAmiMemoryErrorReportPpiGuid,
                                 0,
                                 NULL,
                                 (VOID **)&MemoryErrorPpi);
    ASSERT_EFI_ERROR(Status);

    if (Status == EFI_SUCCESS)
        MemoryErrorPpi->AmiMemoryErrorRead (PeiServices, MemoryErrorPpi, (UINT32)StatusCommand);

    return StatusCommand;
}
#endif // #ifdef SSA_FLAG

/**
    This function reports the error status after memory training.

    @param PeiServices PEI Services table pointer
    @param This Pointer to the PPI structure
    @param MemErrData Pointer to error data buffer

    @retval
        EFI_STATUS
        EFI_SUCCESS     The function completed successfully.
**/
EFI_STATUS
EFIAPI
MemoryErrorRead(
    IN      EFI_PEI_SERVICES              **PeiServices,
    IN      PEI_MEMORY_ERROR_REPORT_PPI   *This,
    IN OUT  UINT32                        MemErrData
)
{
    EFI_STATUS                    Status = EFI_SUCCESS;

    switch  (MemErrData)
    {
		case 0: //No Error
			break;

        //case XXX
            //PEI_ERROR_CODE(PeiServices, PEI_MEMORY_SPD_READ, EFI_ERROR_MAJOR);
            //break;

        //case XXX
            //PEI_ERROR_CODE(Services, PEI_MEMORY_PRESENCE_DETECT, EFI_ERROR_MAJOR);
            //break;

        case MRC_LPDDR_LATENCY_SET_B_ERROR:
        case MRC_WRITE_TIMING_1D_ERROR:
        case MRC_READ_TIMING_1D_ERROR:
        case MRC_DIMM_ODT_ERROR:
        case MRC_EARLY_WRITE_TIMING_ERROR:
        case MRC_WRITE_DS_ERROR:
        case MRC_WRITE_EQ_ERROR:
        case MRC_EARLY_READ_TIMING_ERROR:
        case MRC_READ_ODT_ERROR:
        case MRC_READ_EQ_ERROR:
        case MRC_READ_AMP_POWER_ERROR:
        case MRC_WRITE_TIMING_2D_ERROR:
        case MRC_READ_TIMING_2D_ERROR:
        case MRC_POST_TRAINING_ERROR:
        case MRC_LATE_COMMAND_ERROR:
        case MRC_ROUND_TRIP_LAT_ERROR:
        case MRC_TURN_AROUND_ERROR:
        case MRC_CMP_OPT_ERROR:
        case MRC_SAVE_MC_VALUES_ERROR:
        case MRC_RESTORE_TRAINING_ERROR:
        case MRC_WRITE_SR_ERROR:
        case MRC_DIMM_RON_ERROR:
        case MRC_RCVEN_TIMING_1D_ERROR:
        case MRC_MR_FILL_ERROR:
        case MRC_PWR_MTR_ERROR:
        case MRC_WRITE_VOLTAGE_1D_ERROR:
        case MRC_EARLY_RDMPR_TIMING_2D_ERROR:
        case MRC_WRITE_LEVELING_ERROR:
        case MRC_COMP_OVERRIDE_ERROR:
        case MRC_MC_ACTIVATE_ERROR:
        case MRC_RH_PREVENTION_ERROR:
        case MRC_GET_MRC_DATA_ERROR:
        case MRC_WRITE_DQ_DQS_ERROR:
        case MRC_TXTCO_COMP_TRAINING_ERROR:
        case MRC_READ_VOLTAGE_1D_ERROR:
        case MRC_RETRAIN_CHECK_ERROR:
        case MRC_SA_GV_SWITCH_ERROR:
        case MRC_SELF_REFRESH_EXIT_ERROR:
        case MRC_THERMAL_CONFIG_ERROR:
        case MRC_DIMM_ODT_CA_ERROR:
        case MRC_ENG_PERF_GAIN_ERROR:
        case MRC_CLKTCO_COMP_TRAINING_ERROR:
        case MRC_PBD_DESKEW_CAL_ERROR:
        case MRC_DCC_FINAL_ERROR:
        case MRC_CMD_SR_ERROR:
        case MRC_CMD_DS_ERROR:
        case MRC_CMD_EQ_ERROR:
        case MRC_VDDQ_ERROR:
        case MRC_VCCDLL_BYPASS_ERROR:
        case MRC_PANIC_VTT_DN_LP_ERROR:
        case MRC_READ_VREF_DECAP_ERROR:
        case MRC_TXDQTCO_COMP_TRAINING_ERROR:
        case MRC_TXDQSTCO_COMP_TRAINING_ERROR:
        case MRC_WEAK_WRITE_TIMING_1D_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_TIMING, EFI_ERROR_MAJOR);
            break;

        case MRC_MC_CONFIG_ERROR:
        case MRC_MC_MEMORY_MAP_ERROR:
        case MRC_DDR4_MAPPING_ERROR:
        case MRC_FILL_BDAT_STRUCTURE_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_CONFIGURING, EFI_ERROR_MAJOR);
            break;

        case MRC_MEM_INIT_DONE_WITH_ERRORS:
        case MRC_ECC_CLEAN_ERROR:
        case MRC_DONE_WITH_ERROR:
        case MRC_ALIAS_CHECK_ERROR:
        case MRC_TXT_ALIAS_CHECK_ERROR:
        case MRC_RMT_TOOL_BIT_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_OPTIMIZING, EFI_ERROR_MAJOR);
            break;

        case MRC_DDRIO_PREINIT_ERROR:
        case MRC_CMD_PLOT_2D_ERROR:
        case MRC_FREQ_LOCK_ERROR:
        case MRC_DDRIO_INIT_ERROR:
        case MRC_DDRCOMP_CAL_PRE_ERROR:
        case MRC_DDRSCOMP_INIT_ERROR:
        case MRC_MEMORY_SS_INIT_ERROR:
        case MRC_DCC_INIT_ERROR:
        case MRC_FAST_BOOT_PERMITTED_ERROR:
        case MRC_RESTORE_NON_TRAINING_ERROR:
        case MRC_PRINT_INPUT_PARAMS_ERROR:
        case MRC_SET_OVERRIDES_PSPD_ERROR:
        case MRC_SET_OVERRIDES_ERROR:
        case MRC_MC_CAPABILITY_ERROR:
        case MRC_PRE_TRAINING_ERROR:
        case MRC_UPDATE_SAVE_MC_VALUES_ERROR:
        case MRC_RESET_RECOVERY_ERROR:
        case MRC_DCC_PDA_ENUMERATE_ERROR:
        case MRC_RMT_TOOL_EVENODD_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_INIT, EFI_ERROR_MAJOR);
            break;

        case MRC_MEMORY_TEST_ERROR:
        case MRC_CPGC_MEMORY_TEST_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_TEST, EFI_ERROR_MAJOR);
            break;

        case MRC_RESET_ERROR:
        case MRC_READ_MPR_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_INVALID_TYPE, EFI_ERROR_MAJOR);
            break;

        case MRC_EARLY_COMMAND_ERROR:
        case MRC_SENSE_AMP_OFFSET_ERROR:
        case MRC_RECEIVE_ENABLE_ERROR:
        case MRC_JEDEC_WRITE_LEVELING_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_INVALID_SPEED, EFI_ERROR_MAJOR);
            break;

        case MRC_SPD_PROCESSING_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_SPD_FAIL, EFI_ERROR_MAJOR);
            break;

        //case XXX
            //PEI_ERROR_CODE(PeiServices, PEI_MEMORY_INVALID_SIZE, EFI_ERROR_MAJOR);
            //break;

        case MRC_MRC_NORMAL_MODE_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_MISMATCH, EFI_ERROR_MAJOR);
            break;

        //case XXX
            //PEI_ERROR_CODE(PeiServices, PEI_MEMORY_S3_RESUME_FAILED, EFI_ERROR_MAJOR);
            //break;

        case MRC_NO_MEMORY_DETECTED:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_NOT_DETECTED, EFI_ERROR_MAJOR);
            break;

        case MRC_CMD_VREF_ERROR:
        case MRC_WRITE_VREF_2D_ERROR:
        case MRC_READ_VREF_2D_ERROR:
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_NONE_USEFUL, EFI_ERROR_MAJOR);
            break;

        default :
            PEI_ERROR_CODE(PeiServices, PEI_MEMORY_ERROR, EFI_ERROR_MAJOR);
            break;
    }

    return Status;
}

/**
    This function is the entry point for this PEI.
    it must be ported to do NB specific programming needed
    at power-on, both in wakeup path as well as power-on path.

    @param FfsHeader   Pointer to the FFS file header
        PeiServices Pointer to the PEI services table

    @retval Return Status based on errors that occurred while waiting for
        time to expire.

    @note  This function should initialize North Bridge before memory
              detection.
              Install AMI_PEI_NBINIT_POLICY_PPI to indicate that NB Init
              PEIM is installed
**/

EFI_STATUS
EFIAPI
NbPeiInit (
    IN       EFI_PEI_FILE_HANDLE  FileHandle,
    IN CONST EFI_PEI_SERVICES     **PeiServices
    )
{
    EFI_STATUS                  Status;

    PEI_PROGRESS_CODE (PeiServices, PEI_CAR_NB_INIT);

    //
    // Create CPU HOB (It's done in Edk2Platforms\Platform\Intel\MinPlatformPkg\PlatformInit\PlatformInitPei\PlatformInitPreMem.c)
    //
#ifdef AMI_FSP_API_MODE_ENABLE_FLAG
    CreateCPUHob(PeiServices);
#endif

    //
    // For PCIE Length dymanic adjustment (If this feature supported)
    //
#ifdef AMI_PCIE_DYNAMIC_SUPPORT_FLAG
    NBDynamicPcieLengthAdjustment(PeiServices);
#endif

    // Install the NB Init Policy PPI
    Status = (*PeiServices)->InstallPpi(PeiServices, &mPpiList[0] );
    ASSERT_EFI_ERROR (Status);

    // Set up necessary PPI notifications
    Status = (*PeiServices)->NotifyPpi( PeiServices, &mNotifyList[0] );
    ASSERT_EFI_ERROR (Status);

    return EFI_SUCCESS;
}
