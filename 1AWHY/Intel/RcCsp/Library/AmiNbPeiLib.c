//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiNbPeiLib.c
    Functions for AmiNbPeiLib

*/

#include <Token.h>
#include <Library/PeiServicesTablePointerLib.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <Library/DebugLib.h>
#include <Library/SiPolicyLib.h>
#include <Library/PchInfoLib.h>
#include <Guid/S3MemoryVariable.h>
#include <Library/PeiServicesLib.h>
#include <McAddress.h>
#include <NbSetupData.h>
#include <Nb.h>
#include <Library/NbCspLib.h>
#include <Library/AmiChipsetIoLib.h>
#include <AmiPcieRegs.h>
#include <Register/SaPcieDmiRegs.h>
#include <Library/AmiSbMiscLib.h>
#include <Library/AmiNbMiscLib.h>
#if FixedPcdGet8(PcdFspModeSelection) == 1
#include <FspmUpd.h>
#include <FspsUpd.h>
#endif


typedef struct {
    UINT8  Bus;
    UINT8  Dev;
    UINT8  Fun;
    UINT16 PegBitOffset;
} DEVICES_AFTER_PCIIO;

DEVICES_AFTER_PCIIO gDevicesTable[] = {
    { PCIEBRN_BUS,     PCIEBRN_DEV,     PCIEBRN_FUN2, DEVEN_0_0_0_PCI_D1F2EN_MSK},
    { PCIEBRN_BUS,     PCIEBRN_DEV,     PCIEBRN_FUN1, DEVEN_0_0_0_PCI_D1F1EN_MSK},
    { PCIEBRN_BUS,     PCIEBRN_DEV,      PCIEBRN_FUN, DEVEN_0_0_0_PCI_D1F0EN_MSK}
};

UINTN gDevicesTableCount = sizeof(gDevicesTable) / sizeof(DEVICES_AFTER_PCIIO);

static EFI_PEI_PPI_DESCRIPTOR gAmiPeiBeforeMrcDesc[] = {
    { (EFI_PEI_PPI_DESCRIPTOR_PPI | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
      &gAmiPeiBeforeMrcGuid,
      NULL
    }
};


/**
    This function can be Call NB PEI after SaPolicy Ppi Installed.

    @param PeiServices Pointer to the PEI services table
    @param NotifyDescriptor Pointer to the descriptor for the
        notification event.
    @param InvokePpi Pointer to the PPI that was installed

    @retval EFI_STATUS
**/

EFI_STATUS
EFIAPI
NbPeiSiPreMemPolicyPpiNotify(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
)
{
    EFI_STATUS                  Status = EFI_SUCCESS;
    NB_SETUP_DATA               NbSetupData = {0};
    SI_PREMEM_POLICY_PPI        *SiPreMemPolicyPpi;
    CPU_PCIE_RP_PREMEM_CONFIG   *CpuPcieRpPreMemConfig;
    VOID                        *FspmUpd;
    NB_PEG_INFO_HOB             *NbPegInfoHob = NULL;
#if defined (NB_SETUP_SUPPORT) && NB_SETUP_SUPPORT == 1
#if (defined RC_PEG_0) && RC_PEG_0 == 1
    PCH_SERIES                  PCHSeries;
#endif
#endif
    
    SiPreMemPolicyPpi = NULL;
    CpuPcieRpPreMemConfig = NULL;

#if FixedPcdGet8(PcdFspModeSelection) == 1
    FspmUpd = (FSPM_UPD *) PcdGet32 (PcdFspmUpdDataAddress);
    ASSERT (FspmUpd != NULL);
#else
    // cppcheck-suppress unreadVariable
    FspmUpd = NULL;

    Status = (*PeiServices)->LocatePpi (
                                 (CONST EFI_PEI_SERVICES **)PeiServices,
                                 &gSiPreMemPolicyPpiGuid,
                                 0,
                                 NULL,
                                 (VOID **) &SiPreMemPolicyPpi
                                 );
    ASSERT_EFI_ERROR (Status);

    Status = GetConfigBlock ((VOID *)SiPreMemPolicyPpi, &gCpuPciePeiPreMemConfigGuid, (VOID *)&CpuPcieRpPreMemConfig);
    ASSERT_EFI_ERROR (Status);
#endif
    //
    // Get Nb setup data variable.
    //
    GetNbSetupData( PeiServices, &NbSetupData, TRUE );

    DEBUG((DEBUG_INFO, "NBPeiSiPreMemPolicyPpiNotify - START!\n"));

#if defined (NB_SETUP_SUPPORT) && NB_SETUP_SUPPORT == 1
    DEBUG((DEBUG_INFO, " PrimaryPeg         : 0x%X\n", NbSetupData.PrimaryPeg));
    DEBUG((DEBUG_INFO, " PrimaryPcie        : 0x%X\n", NbSetupData.PrimaryPcie));
    DEBUG((DEBUG_INFO, " DetectNonComplaint : 0x%X\n", NbSetupData.DetectNonComplaint));
#if (defined RC_PEG_0) && RC_PEG_0 == 1
    PCHSeries = PchSeries();
    if (NbSetupData.DetectNonComplaint == 1 && !((PCHSeries == PCH_LP) | (PCHSeries == PCH_N))) {
        Status = PeiServicesCreateHob (
                   EFI_HOB_TYPE_GUID_EXTENSION,
                   sizeof(NB_PEG_INFO_HOB),
                   (VOID **)&NbPegInfoHob
                   );
        if (EFI_ERROR (Status)) {
            return Status;
        }

        NbPegInfoHob->Header.Name = gAmiNbPegInfoGuid;
#if FixedPcdGet8(PcdFspModeSelection) == 1
        // Intel RC PortIndex = 0 always corresponds to PEG 060 in BIOS
        NbPegInfoHob->PegXMaxLinkSpeed[0] = ((FSPM_UPD *) FspmUpd)->FspmConfig.CpuPcieRpPcieSpeed[3];
        NbPegInfoHob->PegXMaxLinkSpeed[1] = ((FSPM_UPD *) FspmUpd)->FspmConfig.CpuPcieRpPcieSpeed[2];
        NbPegInfoHob->PegXMaxLinkSpeed[2] = ((FSPM_UPD *) FspmUpd)->FspmConfig.CpuPcieRpPcieSpeed[1];
#else
        NbPegInfoHob->PegXMaxLinkSpeed[0] = CpuPcieRpPreMemConfig->PcieSpeed[3];
        NbPegInfoHob->PegXMaxLinkSpeed[1] = CpuPcieRpPreMemConfig->PcieSpeed[2];
        NbPegInfoHob->PegXMaxLinkSpeed[2] = CpuPcieRpPreMemConfig->PcieSpeed[1];
#endif
        // 
        // Set PEG MaxLinkSpeed to Gen1, ensure that the PciExpressInit is successful.
        // Intel RC PciExpressInit() already set TLS to gen1.
        //
    }
#endif
#endif

#if FixedPcdGetBool(PcdFspModeSelection) == 0
    Status = PeiServicesInstallPpi(&gAmiPeiBeforeMrcDesc[0]);
    DEBUG((DEBUG_INFO, "Install Ami Before Mrc Ppi.\n"));
    ASSERT_EFI_ERROR (Status);
#endif

    DEBUG((DEBUG_INFO, "NBPeiSiPreMemPolicyPpiNotify - END!\n"));

    return Status;
}

/**
    Updates MiscPeiPreMemConfig.

    @param None 

    @retval None

**/
VOID
UpdateMiscPeiPreMemConfig(
    VOID
)
{
#if FixedPcdGetBool(PcdFspModeSelection) == 0
    EFI_STATUS                        Status;
    UINTN                             VariableSize;
    EFI_PEI_READ_ONLY_VARIABLE2_PPI   *ReadOnlyVariable;
    S3_MEMORY_VARIABLE                S3MemVariable;
    SI_PREMEM_POLICY_PPI              *SiPreMemPolicyPpi;
    SA_MISC_PEI_PREMEM_CONFIG         *MiscPeiPreMemConfig;
    CONST EFI_PEI_SERVICES            **PeiServices;

    VariableSize        = sizeof(UINT32);
    MiscPeiPreMemConfig = NULL;
    SiPreMemPolicyPpi   = NULL;

    PeiServices = GetPeiServicesTablePointer ();

    Status = (*PeiServices)->LocatePpi(
                                 (CONST EFI_PEI_SERVICES **)PeiServices,
                                 &gEfiPeiReadOnlyVariable2PpiGuid,
                                 0,
                                 NULL,
                                 (VOID **)&ReadOnlyVariable
                                 );
    ASSERT_EFI_ERROR(Status);
    
    Status = (*PeiServices)->LocatePpi (
                                 (CONST EFI_PEI_SERVICES **)PeiServices,
                                 &gSiPreMemPolicyPpiGuid,
                                 0,
                                 NULL,
                                 (VOID **) &SiPreMemPolicyPpi
                                 );
    ASSERT_EFI_ERROR(Status);
    
    Status = GetConfigBlock((VOID *)SiPreMemPolicyPpi, &gSaMiscPeiPreMemConfigGuid, (VOID *)&MiscPeiPreMemConfig);
    ASSERT_EFI_ERROR(Status);
    
    VariableSize = sizeof (S3_MEMORY_VARIABLE);
    Status = ReadOnlyVariable->GetVariable(
                                   ReadOnlyVariable,
                                   S3_MEMORY_VARIABLE_NAME,
                                   &gS3MemoryVariableGuid,
                                   NULL,
                                   &VariableSize,
                                   &S3MemVariable );
    ASSERT_EFI_ERROR(Status);
    
    MiscPeiPreMemConfig->AcpiReservedMemoryBase = (UINT64)S3MemVariable.AcpiReservedMemoryBase;
    MiscPeiPreMemConfig->AcpiReservedMemorySize = S3MemVariable.AcpiReservedMemorySize;
    MiscPeiPreMemConfig->SystemMemoryLength = S3MemVariable.SystemMemoryLength;
    
    DEBUG((DEBUG_INFO, "AcpiMemoryBase is 0x%8x\n", MiscPeiPreMemConfig->AcpiReservedMemoryBase));
    DEBUG((DEBUG_INFO, "AcpiMemorySize is 0x%8x\n", MiscPeiPreMemConfig->AcpiReservedMemorySize));
    DEBUG((DEBUG_INFO, "SystemMemoryLength is 0x%8x\n", MiscPeiPreMemConfig->SystemMemoryLength));
#endif
}

/**
    This function is Clear PEG 0x3E bit3 for 3D card.

    @param PeiServices Pointer to the PEI services table
        NB_SETUP_DATA    - NbSetupData - NB Setup data stored in NVRAM

    @retval VOID

**/
VOID
NbClearPegCtrlRegVgaEnable (
    VOID
    )
{
    UINT16  i;
    UINT8   PegBus;
    UINT8   PegDev;
    UINT8   PegFun;

    for (i = 0; i < gDevicesTableCount; i++)
    {
        PegBus = gDevicesTable[i].Bus;
        PegDev = gDevicesTable[i].Dev;
        PegFun = gDevicesTable[i].Fun;
        if (READ_PCI32(PegBus, PegDev, PegFun, 0) == 0xffffffff) continue;
        if ((READ_PCI8 (PegBus, PegDev, PegFun, R_SA_PEG_SLOTSTS_OFFSET) & BIT6) == 0) continue; // 0xBA

        WRITE_PCI32 (PegBus, PegDev, PegFun, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET, 0x00010100);
        WRITE_PCI16 (1, 0, 0, PCI_VENDOR_ID_OFFSET, 0);

        // Clear Peg VgaEnable
        RESET_PCI8(PegBus, PegDev, PegFun, PCI_BRIDGE_CONTROL_REGISTER_OFFSET, BIT3);
        WRITE_PCI32 (PegBus, PegDev, PegFun, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET, 0x00000000);
    }
}

/**
    This function is Adjust Peg Device Link Speed,
    If the command is 0, just execute device retrain.

    @param
    @retval VOID

**/
VOID AdjustPegDeviceLinkSpeed (
    IN UINT8  PegBus,
    IN UINT8  PegDev,
    IN UINT8  PegFun,
    IN UINT8  CapId,
    IN UINT16 Command
)
{
    ///
    /// Link Disable
    ///
    WRITE_PCI16(PegBus, PegDev, PegFun, CapId + R_PCIE_LCTL_OFFSET, B_PCIE_LCTL_LD);
    CountTime(50 * 4000, PM_BASE_ADDRESS); // delay 200ms
    
    ///
    /// Adjust Link Speed (TLS), If the command is 0 then do nothing.
    ///
    if(Command) {
      RW_PCI16(PegBus, PegDev, PegFun, CapId + R_PCIE_LCTL2_OFFSET, (UINT16)(Command), B_PCIE_LCTL2_TLS);
      CountTime(50 * 4000, PM_BASE_ADDRESS); // delay 200ms
    }
    
    ///
    /// Retrain Link
    ///
    WRITE_PCI16(PegBus, PegDev, PegFun, CapId + R_PCIE_LCTL_OFFSET, B_PCIE_LCTL_RL);
    CountTime(50 * 8000, PM_BASE_ADDRESS); // delay 400ms
}

/**
    This function is Detect peg NonComplaint devices.

    @param PeiServices Pointer to the PEI services table
        NB_SETUP_DATA    - NbSetupData - NB Setup data stored in NVRAM

    @retval VOID

**/
#if (defined RC_PEG_0) && (RC_PEG_0 == 1)
VOID
NbPegDetectNonComplaint (
    IN EFI_PEI_SERVICES             **PeiServices
    )
{
    UINT16                  index;
    UINT8                   PegBus;
    UINT8                   PegDev;
    UINT8                   PegFun;
    NB_PEG_INFO_HOB         *NbPegInfoHob;
    UINT8                   CapId;
    UINT16                  Command;
    UINT32                  PegAddress;
    UINT8                   PegDisableMask;

    DEBUG((DEBUG_INFO, "NbPegDetectNonComplaint - START!\n"));

    CapId = 0;

    NbPegInfoHob = (NB_PEG_INFO_HOB *)GetFirstGuidHob(&gAmiNbPegInfoGuid);

    //
    // Bit 0 : Indicate B0/D1/F0 shall be disabled if Bit0 is set
    // Bit 1 : Indicate B0/D1/F1 shall be disabled if Bit1 is set
    // Bit 2 : Indicate B0/D1/F2 shall be disabled if Bit2 is set
    //
    PegDisableMask = 0;

    for (index = 0; index < gDevicesTableCount; index++) {
        PegBus = gDevicesTable[index].Bus;
        PegDev = gDevicesTable[index].Dev;
        PegFun = gDevicesTable[index].Fun;

        if (NbPegInfoHob->PegXMaxLinkSpeed[index] != 0x0) continue;

        if (READ_PCI32(PegBus, PegDev, PegFun, 0) == 0xffffffff) continue;

        PegAddress = NB_PCIE_CFG_ADDRESS(PegBus, PegDev, PegFun, 0);

        ///
        ///
        /// Set PEG PortBus = 1 to Read Endpoint (Assign temp bus)
        /// (Bus Numbers)  Primary(18)    Secondary(19)   Subordinate(1A)
        /// --------------------------------------------------------------
        ///                        00               01                01
        ///
        WRITE_PCI32 (PegBus, PegDev, PegFun, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET, 0x00010100);

        ///
        /// A config write is required in order for the device to re-capture the Bus number,
        /// according to PCI Express Base Specification, 2.2.6.2
        /// Write to a read-only register VendorID to not cause any side effects.
        ///
        WRITE_PCI16 (1, 0, 0, PCI_VENDOR_ID_OFFSET, 0x0);

        CountTime(50 * 8000, PM_BASE_ADDRESS); // delay 400ms

        ///
        /// Find the PCIe Capability ID
        ///
        CapId = (UINT8)NbFindCapPtr(PegAddress, EFI_PCI_CAPABILITY_ID_PCIEXP);

        ///
        /// Try to speed to Gen3 (TLS to Gen 3)
        ///
        DEBUG((DEBUG_INFO, "Set Speed to Gen3 frist.\n"));
        Command = V_PCIE_LCTL2_TLS_GEN3;
        AdjustPegDeviceLinkSpeed (PegBus, PegDev, PegFun, CapId, Command);

        if (READ_PCI16(1, 0, 0, PCI_VENDOR_ID_OFFSET) == 0xFFFF) {

            DEBUG((DEBUG_INFO, " Can't find Device... Retrain device.\n"));

            ///
            /// Retrain device
            ///
            Command = 0;
            AdjustPegDeviceLinkSpeed (PegBus, PegDev, PegFun, CapId, Command);

            if (READ_PCI16(1, 0, 0, PCI_VENDOR_ID_OFFSET) == 0xFFFF) {

                DEBUG((DEBUG_INFO, "  Can't find Device in Gen3 Speed...\n  Set Speed to Gen2 and delay 1000 ms.\n"));

                ///
                /// Set Speed to Gen2 (TLS to Gen 2)
                ///
                Command = V_PCIE_LCTL2_TLS_GEN2;
                AdjustPegDeviceLinkSpeed (PegBus, PegDev, PegFun, CapId, Command);

                if (READ_PCI16(1, 0, 0, PCI_VENDOR_ID_OFFSET) == 0xFFFF) {

                    DEBUG((DEBUG_INFO, "   Still can't find Device in Gen2 Speed...\n   Set Speed to Gen1 and delay 1000 ms.\n"));

                    ///
                    /// Set Speed to Gen1 (TLS to Gen 1)
                    ///
                    Command = V_PCIE_LCTL2_TLS_GEN1;
                    AdjustPegDeviceLinkSpeed (PegBus, PegDev, PegFun, CapId, Command);

                    if (READ_PCI16(1, 0, 0, PCI_VENDOR_ID_OFFSET) == 0xFFFF) {

                        DEBUG((DEBUG_INFO, "    Still can't find Device in Gen1 Speed...\n    Retrain device again !!!\n"));

                        ///
                        /// Retrain device again
                        ///
                        Command = 0;
                        AdjustPegDeviceLinkSpeed (PegBus, PegDev, PegFun, CapId, Command);

                        if (READ_PCI16(1, 0, 0, PCI_VENDOR_ID_OFFSET) == 0xFFFF) {

                            ///
                            /// PDS - Presence Detect State: Slot Empty
                            ///
                            if ((READ_PCI8 (PegBus, PegDev, PegFun, R_SA_PEG_SLOTSTS_OFFSET) & BIT6) == 0) {
                                DEBUG((DEBUG_INFO, "Presence Detect State: 0x%X.\n", (READ_PCI8 (PegBus, PegDev, PegFun, R_SA_PEG_SLOTSTS_OFFSET) & BIT06) ));

                                if (PegDev == PCIEBRN_DEV) {
                                    PegDisableMask |= (BIT0 << PegFun);
                                    //
                                    // Here is to prevent PEG10(root port) from disabling when PEG11 or PEG12 is existed.
                                    //
                                    if (((PegDisableMask >> PCIEBRN_FUN2) & 0x01) == 0 || ((PegDisableMask >> PCIEBRN_FUN1) & 0x01) == 0) {
                                        PegDisableMask &= ~BIT0;
                                    }
                                }

                                if ((PegDev == PCIEBRN_DEV) && ((PegDisableMask >> PegFun) & 0x01)) {
                                    ///
                                    /// Link Disable
                                    ///
                                    WRITE_PCI16(PegBus, PegDev, PegFun, CapId + R_PCIE_LCTL_OFFSET, B_PCIE_LCTL_LD);

                                    ///
                                    /// Clear D0.F0.R 054h (DEVEN) enable bit.
                                    ///
                                    RESET_PCI8_NB (DEVEN_0_0_0_PCI_REG, gDevicesTable[index].PegBitOffset);
                                }
                            }
                         } else { // Always set device to Gen1
                             DEBUG((DEBUG_INFO, "VID on PEG: 0x%X.\n", READ_PCI16 (1, 0, 0, PCI_VENDOR_ID_OFFSET)));
                             DEBUG((DEBUG_INFO, "Force device to Gen1.\n"));
                         }
                    } else { // Find the device in Gen1
                         DEBUG((DEBUG_INFO, "VID on PEG: 0x%X.\n", READ_PCI16 (1, 0, 0, PCI_VENDOR_ID_OFFSET)));
                    }

                } else { // Find the device in Gen2
                     DEBUG((DEBUG_INFO, "VID on PEG: 0x%X.\n", READ_PCI16 (1, 0, 0, PCI_VENDOR_ID_OFFSET)));
                }
            } else { // Find the device in Gen3
                DEBUG((DEBUG_INFO, "VID on PEG: 0x%X.\n", READ_PCI16 (1, 0, 0, PCI_VENDOR_ID_OFFSET)));
            }
        }
        WRITE_PCI32 (PegBus, PegDev, PegFun, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET, 0x00000000);
    }

    DEBUG((DEBUG_INFO, "NbPegDetectNonComplaint - END!\n"));
}
#endif

/**
    This function can be used to program any NB register after
    SiPolicyPpiGuid is installed.

    @param PeiServices Pointer to the PEI services table
    @param NotifyDescriptor Pointer to the descriptor for the
        notification event.
    @param InvokePpi Pointer to the PPI that was installed

    @retval EFI_STATUS
**/

EFI_STATUS
EFIAPI
NbPeiInitAfterSiPolicy(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
)
{
#if (defined RC_PEG_0) && (RC_PEG_0 == 1)
    NB_SETUP_DATA   NbSetupData = {0};
    PCH_SERIES      PchSku;
#endif

#if (defined RC_PEG_0) && (RC_PEG_0 == 1)
    PchSku = PchSeries();
    if (!((PchSku == PCH_LP) || (PchSku == PCH_N))){
        GetNbSetupData(PeiServices, &NbSetupData, TRUE);
        if (NbSetupData.DetectNonComplaint == 1) {
            // Peg Detect NonComplaint devices.
            NbPegDetectNonComplaint(PeiServices);
        }
    }
#endif

    return EFI_SUCCESS;
}
