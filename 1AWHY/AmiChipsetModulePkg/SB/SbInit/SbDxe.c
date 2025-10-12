//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file SbDxe.c
    This file contains code for Southbridge initialization
    in the DXE stage

**/

// Module specific Includes
#include "SbDxe.h"

//---------------------------------------------------------------------------
// Variable and External Declaration(s)
//---------------------------------------------------------------------------
#if SB_PCIE_ERROR_LOG_SUPPORT
DEVICES_AFTER_PCIIO gDevicesTable[] = {
    { 0,    0x1B,    0, NULL },
    { 0,    0x1B,    1, NULL },
    { 0,    0x1B,    2, NULL },
    { 0,    0x1B,    3, NULL },
    { 0,    0x1B,    4, NULL },
    { 0,    0x1B,    5, NULL },
    { 0,    0x1B,    6, NULL },
    { 0,    0x1B,    7, NULL },
    { 0,    0x1C,    0, NULL },
    { 0,    0x1C,    1, NULL },
    { 0,    0x1C,    2, NULL },
    { 0,    0x1C,    3, NULL },
    { 0,    0x1C,    4, NULL },
    { 0,    0x1C,    5, NULL },
    { 0,    0x1C,    6, NULL },
    { 0,    0x1C,    7, NULL },
    { 0,    0x1D,    0, NULL },
    { 0,    0x1D,    1, NULL },
    { 0,    0x1D,    2, NULL },
    { 0,    0x1D,    3, NULL },
    { 0,    0x1D,    4, NULL },
    { 0,    0x1D,    5, NULL },
    { 0,    0x1D,    6, NULL },
    { 0,    0x1D,    7, NULL }
};

UINTN gDevicesTableCount = sizeof(gDevicesTable) / sizeof(DEVICES_AFTER_PCIIO);

BOOLEAN gErrorLoggingFlag = FALSE;
#endif

#if defined SB_WATCHDOG_TIMER_PROTOCOL_SUPPORT && SB_WATCHDOG_TIMER_PROTOCOL_SUPPORT == 1
EFI_EVENT   mWatchdogEvent;
UINT64      mWatchdogPeriod = 0;
EFI_WATCHDOG_TIMER_NOTIFY   mWatchdogNotifyFunction = NULL;
#endif

DEVICES_AFTER_PCIIO gPegBridgesList[] = {
    { PCIEBRN_BUS, PCIEBRN_DEV,      PCIEBRN_FUN,      NULL },
    { PCIEBRN_BUS, PCIEBRN_DEV,      PCIEBRN_FUN1,     NULL },
    { PCIEBRN_BUS, PCIEBRN_DEV,      PCIEBRN_FUN2,     NULL },
    { PCIEBRN_BUS, SA_PEG6_DEV_NUM,  SA_PEG6_FUN_NUM,  NULL }        
};
UINTN gPegBridgesListSize = sizeof(gPegBridgesList) / sizeof(DEVICES_AFTER_PCIIO);

#if defined SB_8259_PROTOCOL_SUPPORT && SB_8259_PROTOCOL_SUPPORT == 1
UINT8       gMasterBase;
UINT8       gSlaveBase;

// Initially in protected mode. (0 = Real, 1 = 32 bit protected)
UINT8       gMode = 1;

// Initially all Real IRQs masked, protected masked
UINT16      gIrqMask[2] = {0xffff, 0xffff};

// Initially all Real IRQs Edge, protected Edge.
UINT16      gIrqTrigger[2] = {0, 0};
#endif

EFI_S3_SAVE_STATE_PROTOCOL      *gBootScript = NULL;
VOID                            *gSbInitNotifyReg = NULL;
VOID                            *gCsmOpromReg = NULL;
VOID                            *gSbSetupNvramUpdatedReg = NULL;
PCH_NVS_AREA_PROTOCOL           *gPchNvsAreaProtocol = NULL;
SB_NVS_AREA_PROTOCOL            gSbNvsAreaProtocol;

#if SB_PCIE_ERROR_LOG_SUPPORT
static SETUP_DATA               gSetupData = {0};
static PCH_SETUP                gPchSetup = {0};
#endif

#if defined(LSIPCIEDEVICE_SUPPORT) && LSIPCIEDEVICE_SUPPORT == 1
VOID                            *gLSINotifyReg = NULL;
EFI_EVENT                       LSIDeviceEvent = NULL;
UINT32                          *PciPcieAddr = NULL;
UINT32                          LSIDeviceLength = 0;
#define LSI_VENDOR_ID  0x1000
#endif

EFI_HANDLE ImageHandleArray[5] = {NULL};
BOOLEAN    LoadedImageDone = FALSE;
BOOLEAN    gSataRstCpuAttachedStorage = FALSE;

// GUID Definition(s)
EFI_GUID gSetupGuid                 = SETUP_GUID;
EFI_GUID GuidListCheckForRaid[]     = { BUS_OVERRIDE_GUIDS_FOR_RAID {0} };
EFI_GUID GuidListCheckForPegNvme[]  = { PLATFORM_OVERRIDE_GUIDS_FOR_PEG_NVME {0} };

#if defined(LSIPCIEDEVICE_SUPPORT) && LSIPCIEDEVICE_SUPPORT == 1
EFI_GUID gAmiLSIPathGuid = {0xC206DDF8, 0xB4D6, 0x4A5D, 0xB1, 0xE3, 0x74, 0x56, 0xEF, 0xB0, 0xB1, 0xF8};
#endif

// Architectural Protocol Definitions
EFI_WATCHDOG_TIMER_ARCH_PROTOCOL mWatchdog = {
    RegisterHandler,
    WatchdogSetTimerPeriod,
    WatchdogGetTimerPeriod
};

#if defined SB_8259_PROTOCOL_SUPPORT && SB_8259_PROTOCOL_SUPPORT == 1
EFI_LEGACY_8259_PROTOCOL gLegacy8259Protocol = {
    SetVectorBase,
    GetMask, 
    SetMask,
    SetMode,
    GetVector,
    EnableIrq, 
    DisableIrq,
    GetInterruptLine,
    EndOfInterrupt
};
#endif

#if (defined(AHCI_SUPPORT) && (AHCI_SUPPORT != 0))
EFI_STATUS
EFIAPI
InstallAhciPlatformPolicy (
  VOID
  );
#endif

EFI_STATUS
UsbDisablePorts (
  IN  UINTN   XhciMmioBase,
  IN  UINT32  Usb2DisabledPorts,
  IN  UINT32  Usb3DisabledPorts
  );

#if RaidDriver_SUPPORT
VOID
InstallPchSataUefiDriver(
  VOID
  );
#endif

UINT16
GetSmbusBaseAddress(
  VOID
  );

UINT32
GetSiliconInitTempMemBaseAddr(
  VOID
  );

EFI_STATUS
EFIAPI
GetPchPcieRpDevFun (
  IN  UINTN   RpNumber,
  OUT UINTN   *RpDev,
  OUT UINTN   *RpFun
  );

//---------------------------------------------------------------------------
#if FORCE_USER_TO_SETUP_IF_CMOS_BAD                                  // [EIP88358] >>
/**
    BIOS force to enter setup if CMOS was bad.

    @param VOID

    @retval VOID
**/
VOID ForceSetupIfCmosBad (VOID)
{
    EFI_STATUS              Status = EFI_SUCCESS;
    CMOS_BAD_HOB            *CmosBadHob;
    UINT32                  BootFlow = BOOT_FLOW_CONDITION_FIRST_BOOT;
    EFI_GUID                guidBootFlow = BOOT_FLOW_VARIABLE_GUID;
    EFI_GUID                ghoblistguid = HOB_LIST_GUID;
    EFI_GUID                CmosBadHobGuid = CMOS_BAD_HOB_GUID;

    CmosBadHob = GetEfiConfigurationTable(    //get hob list
                   pST,
                   &ghoblistguid);

    if(CmosBadHob == NULL) return;

    Status = FindNextHobByGuid (    //the hob exit when cmos is bad and creat hob success.
               &CmosBadHobGuid,
               (VOID **)&CmosBadHob);

    if(!EFI_ERROR(Status)) {
        DEBUG((DEBUG_INFO, "SB: Force to Setup.\n"));
        pRS->SetVariable(
               L"BootFlow",
               &guidBootFlow,
               EFI_VARIABLE_BOOTSERVICE_ACCESS,
               sizeof(BootFlow),
               &BootFlow);
    }
}
#endif                                                               // [EIP88358] <<

#if (ACPI_SUPPORT)
EFI_EVENT               mAcpiEvent;
VOID                    *mAcpiReg;
SB_ASL_BUFFER           *gSbAslBufPtr = NULL;
EFI_ACPI_TABLE_PROTOCOL *gAt;

/**
    This function will create all ACPI components for SB when
    ACPI table protocol is available.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/

VOID 
EFIAPI 
CreateSbAcpiCallback (
    IN EFI_EVENT        Event,
    IN VOID             *Context )
{
    EFI_STATUS  Status;

    // It must be only one instance of such protocol
    Status = pBS->LocateProtocol(&gEfiAcpiTableProtocolGuid, NULL, (VOID **)&gAt);
    DEBUG((DEBUG_INFO, "SbDxe: LocateProtocol(ACPITableProtocol) = %r\n", Status));
    if(EFI_ERROR(Status)) return;

    Status = UpdateDsdtAcpiTable();
    ASSERT_EFI_ERROR(Status);

    // Kill the Event
    pBS->CloseEvent(Event);
}

/**
  Retrieves address of NHLT table from XSDT/RSDT.

  @retval NHLT_ACPI_TABLE*  Pointer to NHLT table if found
  @retval NULL              NHLT could not be found
**/

NHLT_ACPI_TABLE *
LocateNhltAcpiTable (
  VOID
  )
{
  EFI_ACPI_3_0_ROOT_SYSTEM_DESCRIPTION_POINTER  *Rsdp;
  EFI_ACPI_DESCRIPTION_HEADER                   *Xsdt;
  NHLT_ACPI_TABLE                               *Nhlt;
  UINTN                                         Index;
  UINT32                                        Data32;
  EFI_STATUS                                    Status;
  Rsdp  = NULL;
  Nhlt  = NULL;

  ///
  /// Find the AcpiSupport protocol returns RSDP (or RSD PTR) address.
  ///
  DEBUG((DEBUG_INFO, "LocateNhltAcpiTable() Start\n"));

  Status = EfiGetSystemConfigurationTable (&gEfiAcpiTableGuid, (VOID *) &Rsdp);
  if (EFI_ERROR (Status) || (Rsdp == NULL)) {
    DEBUG((DEBUG_ERROR, "EFI_ERROR or Rsdp == NULL\n"));
    return NULL;
  }

  Xsdt = (EFI_ACPI_DESCRIPTION_HEADER *)(UINTN) Rsdp->XsdtAddress;
  if (Xsdt == NULL || Xsdt->Signature != EFI_ACPI_5_0_EXTENDED_SYSTEM_DESCRIPTION_TABLE_SIGNATURE) {
    // If XSDT has not been found, check RSDT
    Xsdt = (EFI_ACPI_DESCRIPTION_HEADER *)(UINTN) Rsdp->RsdtAddress;
    if (Xsdt == NULL || Xsdt->Signature != EFI_ACPI_5_0_ROOT_SYSTEM_DESCRIPTION_TABLE_SIGNATURE) {
      DEBUG((DEBUG_ERROR, "XSDT/RSDT == NULL or wrong signature\n"));
      return NULL;
    }
  }

  for (Index = sizeof (EFI_ACPI_DESCRIPTION_HEADER); Index < Xsdt->Length; Index = Index + sizeof (UINT32)) {
    Data32  = *(UINT32 *) ((UINT8 *) Xsdt + Index);
    Nhlt    = (NHLT_ACPI_TABLE *) (UINT32 *) (UINTN) Data32;
    if (Nhlt->Header.Signature == NHLT_ACPI_TABLE_SIGNATURE) {
      break;
    }
  }

  if (Nhlt == NULL || Nhlt->Header.Signature != NHLT_ACPI_TABLE_SIGNATURE) {
    DEBUG((DEBUG_ERROR, "Nhlt == NULL or wrong signature\n"));
    return NULL;
  }

  DEBUG((DEBUG_INFO, "Found NhltTable, Address = 0x%x\n", Nhlt));

  return Nhlt;
}

/**
  Sets NVS ACPI variables for _DSM accordingly to policy.

**/
VOID
UpdateRcNhltAcpiData (
  VOID
  )
{
  EFI_STATUS          Status;    
  NHLT_ACPI_TABLE     *NhltTable;
  PCH_NVS_AREA        *mPchNvsArea;

  DEBUG((DEBUG_INFO, "UpdateRcNhltAcpiData() Start\n"));

  NhltTable = LocateNhltAcpiTable();

  if (NhltTable != NULL) {
      if(gPchNvsAreaProtocol == NULL) {
         Status = pBS->LocateProtocol (&gPchNvsAreaProtocolGuid, NULL, (VOID **)&gPchNvsAreaProtocol);
         if (EFI_ERROR(Status)) return;
      }
      mPchNvsArea = gPchNvsAreaProtocol->Area;

      DEBUG((DEBUG_INFO, "UpdateRcNhltAcpiData():\n NHLT Address = 0x%08x\n", (UINT32)(UINTN)NhltTable));

      mPchNvsArea->NHLA = (UINT32)(UINTN)NhltTable;
//    mPchNvsAreaProtocol->Area->NHLL = (UINT32)(NhltTable->Header.Length);
  }
  DEBUG((DEBUG_INFO, "UpdateRcNhltAcpiData() End\n"));
}

/**
    Update DSDT ACPI table.

    @param VOID

    @retval EFI_STATUS
**/
EFI_STATUS UpdateDsdtAcpiTable ( VOID )
{
  EFI_STATUS            Status;
  EFI_ACPI_SDT_HEADER   *DsdtPtr = NULL;
  EFI_PHYSICAL_ADDRESS  DsdtAddr;

  // Find DSDT ACPI Table
  Status = LibGetDsdt(&DsdtAddr, EFI_ACPI_TABLE_VERSION_ALL);
  if (EFI_ERROR(Status)) {
      DEBUG((DEBUG_ERROR, "SBDXE: Fail to Get DSDT - returned %r\n", Status));
      ASSERT_EFI_ERROR(Status);
  }
  DsdtPtr = (EFI_ACPI_SDT_HEADER*)(UINTN)DsdtAddr;
  DEBUG((DEBUG_INFO, "SBDXE: Found DSDT Table at 0x%08X\n", DsdtPtr));

  // Update TRAD/ULT DSDT Table.
  // Some PCH doesn't support RP1, so port swap is enabled for an unsupported platform.
  RpFunctionSwapDsdtUpdate ( DsdtPtr );

  return Status;
}
#endif

/**
    This function will Enable/Disable onchip PCI device in SB
    depend on SETUP questions.

    @retval VOID

**/

VOID ConfigPciDevices (
    VOID
    )
{

}

/**
    This function creates all ACPI components supported by SB.

    @param VOID

    @retval VOID
**/

VOID CreateSbAcpiComponent (VOID)
{
#if (ACPI_SUPPORT)
    EFI_STATUS      Status;
    VOID            *ProtocolPointer;

    Status = RegisterProtocolCallback ( 
               &gEfiAcpiTableProtocolGuid,
               CreateSbAcpiCallback,
               NULL,
               &mAcpiEvent,
               &mAcpiReg 
               );
    
    ASSERT_EFI_ERROR(Status);
    
    // If AcpiSupport protocol has been installed we can use it rigth on the way
    Status = pBS->LocateProtocol (
                    &gEfiAcpiTableProtocolGuid,
                    NULL,
                    (VOID **)&ProtocolPointer
                    );
    if (!EFI_ERROR(Status)) pBS->SignalEvent(mAcpiEvent);
#endif
}

/**
    This function tries to find the specific PCI Express extended
    capabilities ID structure address.

    @param Bus       - The PCI Bus number.
    @param Dev       - The PCI Device number.
    @param Fun       - The PCI Function number.
    @param FindCapId - the specific extended capabilities ID will be
        found.


    @retval EFI_SUCCESS Found the extended capabilities structure
        successfully, the input CapPtr16 will
        have the structure address.
    @retval EFI_NOT_FOUND Not found the extended capabilities
        structure.
**/

EFI_STATUS GetExtCapStrucAddr (
    IN UINT8                Bus,
    IN UINT8                Dev,
    IN UINT8                Fun,
    IN UINT16               FindCapId,
    IN UINT16               *CapPtr16 )
{
    UINT32          Buffer32;

    *CapPtr16 = 0x100;

    Buffer32 = READ_PCI32(Bus, Dev, Fun, *CapPtr16);
    while (Buffer32 != 0xffffffff) {
        if ((UINT16)Buffer32 == FindCapId) return EFI_SUCCESS;
        *CapPtr16 = (UINT16)((Buffer32 >> 20) & 0xfffc);
        if (*CapPtr16 == 0) break;
        Buffer32 = READ_PCI32(Bus, Dev, Fun, *CapPtr16);
    }
    return EFI_NOT_FOUND;
}

#if SB_PCIE_ERROR_LOG_SUPPORT
/**
    Enable the error register of PCI-Express Device.

    @param Address -  PCI Express Config MMIO of device.

    @retval VOID

**/
VOID SbEnablePciDevErr(IN UINT64 Address)
{
  UINT32 DevBaseAddr = (UINT32)Address;
  UINT8  CapPtr;
  UINT8  Data8;
 
  //
  //Enable SERR# NMI and IOCHK# in port 61.
  //
  Data8 = IoRead8(R_PCH_IO_NMI_SC);
  Data8 &= 0xF3;
  IoWrite8(R_PCH_IO_NMI_SC, Data8);

  if (gSetupData.RtSerrEnable){
      SET_MEM16_S3(gBootScript, DevBaseAddr + PCI_CMD, BIT8);
      DEBUG((DEBUG_INFO, "READ PciCmdData (Enable SERR, BIT8)  = %x \n", READ_MEM16 (Address+0x04)));
  }
  if (gSetupData.RtPerrEnable){
      SET_MEM16_S3(gBootScript, DevBaseAddr + PCI_CMD, BIT6);
      DEBUG((DEBUG_INFO, "READ PciCmdData (Enable PERR, BIT6)  = %x \n", READ_MEM16 (Address+0x04)));
  }

  CapPtr = SbFindCapPtr(DevBaseAddr, PCI_CAP_ID_PCIEXP);
  DEBUG((DEBUG_INFO, "CapPtr = %x \n", CapPtr));

  // Enable CEE/NFE/FEE
  // Root?
  //if ((READ_MEM8(DevBaseAddr + CapPtr + CAP_XCAP_PORT_TYPE) & 0xF0) == 0x40){
  if(CapPtr != 0)
  {
     // Clear Device Error Status
     WRITE_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_DSTS, (BIT0 | BIT1 | BIT2));
     DEBUG((DEBUG_INFO, "Clear Error Status (DevBaseAddr + CapPtr + 0x0A) = %x\n", READ_MEM8(DevBaseAddr + CapPtr + 0x0A)));

     if (gSetupData.RtFatalErrorEnable){
         SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_RCTL, BIT2);
         DEBUG((DEBUG_INFO, "Root? Read Capbility 0x1C = %x\n", READ_MEM8(DevBaseAddr + CapPtr + 0x1C)));
     }

     if (gSetupData.RtUnCorrectedEnable){
         SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_RCTL, BIT1);
         DEBUG((DEBUG_INFO, "Root? Read Capbility 0x1C = %x\n", READ_MEM8(DevBaseAddr + CapPtr + 0x1C)));
     }

     if (gSetupData.RtCorrectedEnable){
         SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_RCTL, BIT0);
         DEBUG((DEBUG_INFO, "Root? Read Capbility 0x1C = %x\n", READ_MEM8(DevBaseAddr + CapPtr + 0x1C)));
     }

      // End-Device?
   } //else if ((READ_MEM8(DevBaseAddr + CapPtr + CAP_XCAP_PORT_TYPE) & 0xF0) == 0x00){

   if (READ_MEM16(DevBaseAddr + PCI_SCC) == 0x0604)
   {
       if (gSetupData.RtFatalErrorEnable){
           SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_DCTL, BIT2);
          DEBUG((DEBUG_INFO, "End-Device? Read Capbility 0x08 = %x\n", READ_MEM8(DevBaseAddr + CapPtr + 0x08)));
       }

       if (gSetupData.RtUnCorrectedEnable){
           SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_DCTL, BIT1);
           DEBUG((DEBUG_INFO, "End-Device? Read Capbility 0x08 = %x\n", READ_MEM8(DevBaseAddr + CapPtr + 0x08)));
       }

       if (gSetupData.RtCorrectedEnable){
           SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_DCTL, BIT0);
           DEBUG((DEBUG_INFO, "End-Device? Read Capbility 0x08 = %x\n", READ_MEM8(DevBaseAddr + CapPtr + 0x08)));
       }
    }
}

/**
    Initialize PCI Express Device Error Handle.

    @param Address -  PCI Express Config MMIO of device.

    @retval VOID

**/
VOID SbPciExpressDeviceInitialize(IN UINT64 Address)
{
  UINT8   Dev;
  UINT8   Func;
  UINT8   CurrentBus;
  UINT16  Buffer16;
  UINT64  DevAddress;
  UINT8   PciFun = (Address >> 12) & 0x07;
  UINT8   CapPtr;
  UINT8   Buffer8;

  CapPtr = SbFindCapPtr(Address, PCI_CAP_ID_PCIEXP);
  Buffer8 = READ_MEM8(Address + CapPtr + CAP_DCTL);
  Buffer8 &= 0xF0;

  if (gPchSetup.PcieRootPortURE[PciFun]){
      Buffer8 |= BIT03;
      DEBUG((DEBUG_INFO, "Bi03 Buffer8 = %x\n", Buffer8));
  }

  if (gPchSetup.PcieRootPortFEE[PciFun] || (gSetupData.RtFatalErrorEnable == 0x01)){
      gPchSetup.PcieRootPortFEE[PciFun] = gSetupData.RtFatalErrorEnable;
      Buffer8 |= BIT02;
      DEBUG((DEBUG_INFO, "Bi02 Buffer8 = %x\n", Buffer8));
  }

  if (gPchSetup.PcieRootPortNFE[PciFun] || (gSetupData.RtUnCorrectedEnable == 0x01)){
      gPchSetup.PcieRootPortNFE[PciFun] = gSetupData.RtUnCorrectedEnable ;
      Buffer8 |= BIT01;
      DEBUG((DEBUG_INFO, "Bi01 Buffer8 = %x\n", Buffer8));
  }

  if (gPchSetup.PcieRootPortCEE[PciFun] || (gSetupData.RtCorrectedEnable)){
      gPchSetup.PcieRootPortCEE[PciFun] = gSetupData.RtCorrectedEnable;
      Buffer8 |= BIT00;
      DEBUG((DEBUG_INFO, "Bi00 Buffer8 = %x\n", Buffer8));
  }

  // Clear Status
  WRITE_MEM8_S3(gBootScript, Address + CAP_DSTS, 0xff);

  // Set Status
  WRITE_MEM8_S3( gBootScript, \
                 Address + CapPtr + CAP_DCTL, \
                 Buffer8 );

  CurrentBus = READ_MEM8((UINT32)Address + PCI_SBUS);

  for (Dev = 0; Dev < 32; Dev++)
  {
    for (Func = 0; Func < 8; Func++)
    {
      DevAddress = (UINT64)SB_PCIE_CFG_ADDRESS(CurrentBus, Dev, Func, 0);

      if (READ_MEM16(DevAddress) == 0xFFFF)
          continue;

      SbEnablePciDevErr(DevAddress);

      Buffer16 = READ_MEM16((UINT32)SB_PCIE_CFG_ADDRESS(CurrentBus, Dev, 0, 0) + PCI_SCC);

      if (Buffer16 == 0x0604)
      {
          DevAddress = (UINT64)SB_PCIE_CFG_ADDRESS(CurrentBus, Dev, 0, 0);

          if (gSetupData.RtSerrEnable){
              SET_MEM8_S3(gBootScript, DevAddress + 0x3E, BIT1);
              DEBUG((DEBUG_INFO, "READ BCTRL (Enable SERR, BIT1)  = %x \n", READ_MEM16 (DevAddress+0x0E)));
          }

          if (gSetupData.RtPerrEnable){
              SET_MEM8_S3(gBootScript, DevAddress + 0x3E, BIT0);
              DEBUG((DEBUG_INFO, "READ BCTRL (Enable SERR, BIT0)  = %x \n", READ_MEM16 (DevAddress+0x0E)));
          }

          SbPciExpressDeviceInitialize(DevAddress);

      }
    }
  }
}
#endif

/**
    This callback function is called when a PciEnumerationComplete Protocol is
    installed.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval EFI_SUCCESS
**/

VOID 
EFIAPI 
SbPciEnumerationCompleteCallback (
    IN EFI_EVENT        Event,
    IN VOID             *Context )
{
    EFI_STATUS          Status;
    VOID                *ProtocolPointer;

    Status = pBS->LocateProtocol (&gEfiPciEnumerationCompleteProtocolGuid, NULL, (VOID **) &ProtocolPointer);
    if (EFI_ERROR(Status)) {
      return;
    }
    
    // Intel RC save Io Port Base Address in a global variable "mSmbusIoBase".
    // The value of "mSmbusIoBase" save before PCI enumeration.
    // When RC get the Io Port Base Address , it will check whether "mSmbusIoBase" has value and use it as Io Port Base Address.
    // However, PCI bus will adjust resources when PCI enumeration.
    // Io base address is different between before and after PCI enumeration.
    // It will cause we always get 0xFF as the status value and then return TIMEOUT.
    // So set original Smbus address back to Pci device and PcdSmbusBaseAddress is reserved for chipset.
    // Note: Intel update PcdSmbusBaseAddress in EfiPciHostBridgeEndResourceAllocation phase.    
    if (READ_PCI16_SMBUS (R_SB_SMBUS_DEVID) != 0xFFFF) {
      WRITE_PCI16_SMBUS (R_SB_SMBUS_BASE_ADDR, GetSmbusBaseAddress());
      DEBUG ((DEBUG_INFO, "SbDxe.c: Update SmBus Base Address = %x\n", READ_PCI16_SMBUS (R_SB_SMBUS_BASE_ADDR) & B_SMBUS_CFG_BASE_BAR));
    }
    
    pBS->CloseEvent(Event);        
}

/**
    This callback function is called when a PCI I/O Protocol is
    installed.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval EFI_SUCCESS
**/

VOID 
EFIAPI 
SbInitAfterDeviceInstall (
    IN EFI_EVENT        Event,
    IN VOID             *Context )
{
    EFI_STATUS              Status;
    UINTN                   BufferSize = sizeof(EFI_HANDLE);
    EFI_HANDLE              Handle;
    EFI_PCI_IO_PROTOCOL     *PciIo;
    PCI_STD_DEVICE          Pci;
    UINTN                   PciSeg;
    UINTN                   PciBus;
    UINTN                   PciDev;
    UINTN                   PciFun;
#if defined(SB_I2C_HID_SUPPORT) && (SB_I2C_HID_SUPPORT == 1)        
    static UINTN            gEventCount = 8;  // This value should be the same with function check.
#else   
    static UINTN            gEventCount = 2;  // This value should be the same with function check.
#endif    
    
    Status = pBS->LocateHandle (
                    ByRegisterNotify,
                    NULL,
                    gSbInitNotifyReg,
                    &BufferSize,
                    &Handle 
                    );
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) return;
    
    // Locate PciIo protocol installed on Handle
    Status = pBS->HandleProtocol (Handle, &gEfiPciIoProtocolGuid, (VOID **)&PciIo);
    ASSERT_EFI_ERROR(Status);

    // Get PCI Device Bus/Device/Function Numbers
    Status = PciIo->GetLocation (PciIo, &PciSeg, &PciBus, &PciDev, &PciFun);
    ASSERT_EFI_ERROR(Status);

    DEBUG ((DEBUG_INFO, "PCI Bus, Device, function = %X, %X,%X\n", PciBus, PciDev, PciFun));

    if ((PciBus == SB_SMBUS_BUS) && (PciDev == SB_SMBUS_DEV) && (PciFun == SB_SMBUS_FUN)) {
      if ((READ_PCI32_SMBUS(R_SB_SMBUS_MBASE0_ADDR) & 0xFFFFFFF0) &&        // PCI_BASE_ADDRESSREG_OFFSET
         ((READ_PCI8_SMBUS(PCI_COMMAND_OFFSET) & BIT1) == 0))
        SET_PCI8_SMBUS(PCI_COMMAND_OFFSET, BIT1);       // EFI_PCI_COMMAND_MEMORY_SPACE

      if ((READ_PCI16_SMBUS(R_SMBUS_CFG_BASE) & B_SMBUS_CFG_BASE_BAR) &&
         ((READ_PCI8_SMBUS(PCI_COMMAND_OFFSET) & BIT0) == 0))
        SET_PCI8_SMBUS(PCI_COMMAND_OFFSET, BIT0);       // EFI_PCI_COMMAND_IO_SPACE

      gEventCount -= 1;
    }

#if defined(SB_I2C_HID_SUPPORT) && (SB_I2C_HID_SUPPORT == 1)
    if (((UINT8)PciBus == SB_BUS) && \
        (((UINT8)PciDev == SB_SIO_I2C0_DEV) || ((UINT8)PciDev == SB_SIO_I2C1_DEV) || \
         ((UINT8)PciDev == SB_SIO_I2C2_DEV) || ((UINT8)PciDev == SB_SIO_I2C3_DEV)) && \
        (((UINT8)PciFun == SB_SIO_I2C0_FUN) || ((UINT8)PciFun == SB_SIO_I2C1_FUN) || \
         ((UINT8)PciFun == SB_SIO_I2C2_FUN) || ((UINT8)PciFun == SB_SIO_I2C3_FUN))) {
      WRITE_PCI8(PciBus, PciDev, PciFun, PCI_COMMAND_OFFSET, BIT2|BIT1); //EFI_PCI_COMMAND_BUS_MASTER, EFI_PCI_COMMAND_MEMORY_SPACE
      gEventCount -= 1;
    }

    if (((UINT8)PciBus == SB_BUS) && \
        (((UINT8)PciDev == SB_SIO_I2C4_DEV) || ((UINT8)PciDev == SB_SIO_I2C5_DEV)) && \
        (((UINT8)PciFun == SB_SIO_I2C4_FUN) || ((UINT8)PciFun == SB_SIO_I2C5_FUN))) {
      WRITE_PCI8(PciBus, PciDev, PciFun, PCI_COMMAND_OFFSET, BIT2|BIT1); //EFI_PCI_COMMAND_BUS_MASTER, EFI_PCI_COMMAND_MEMORY_SPACE
      gEventCount -= 1;
    }
#endif

    if ((PciBus == SB_SATA_BUS) && (PciDev == SB_SATA_DEV) && (PciFun == SB_SATA_FUN)) {
      Status = PciIo->Pci.Read (
                            PciIo,
                            EfiPciIoWidthUint32,
                            0,
                            sizeof (Pci) / sizeof (UINT32),
                            &Pci
                            );

      // Check for Onboard Raid controller and if's it's onboard install the Guid on that Handle.
      if (!EFI_ERROR (Status)) {
        if ((Pci.Header.ClassCode[1] == PCI_CL_MASS_STOR_SCL_RAID) &&
            (Pci.Header.VendorId == V_PCH_INTEL_VENDOR_ID)) {
          Status = pBS->InstallProtocolInterface(
                          &Handle,
                          &gAmiOnboardRaidControllerGuid,
                          EFI_NATIVE_INTERFACE,
                          NULL
                          );
          ASSERT_EFI_ERROR(Status);
        }
      }
      gEventCount -= 1;
    }

    // Kill the Event
    if (gEventCount == 0) {
      DEBUG ((DEBUG_INFO, "Close PCI I/O Protocol event\n"));
      pBS->CloseEvent(Event);
    }
}

/**
    This callback function is called before/after processing all
    PCI optonal ROM.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/

VOID 
EFIAPI 
SbCheckOprom (
    IN EFI_EVENT   Event,
    IN VOID        *Context)
{
    EFI_STATUS                      Status;
    UINTN                           BufferSize = sizeof(EFI_HANDLE);
    EFI_HANDLE                      Handle;
    AMI_CSM_PLATFORM_POLICY_DATA    *CsmPolicyData;
    PCH_SETUP                       PchSetup;
    UINTN                           VariableSize;
    UINTN                           Seg;
    UINTN                           Bus;
    UINTN                           Dev;
    UINTN                           Fun;

    Status = pBS->LocateHandle (ByRegisterNotify, NULL, gCsmOpromReg, &BufferSize, &Handle);
    if (EFI_ERROR(Status)) return;

    Status = pBS->HandleProtocol(Handle, &gOpromStartEndProtocolGuid, (VOID **)&CsmPolicyData);
    if (EFI_ERROR(Status)) return;

    if (CsmPolicyData == NULL) return;  // PostProcessOpRom callback
    if (CsmPolicyData->PciIo == NULL) return;

    VariableSize = sizeof(PCH_SETUP);
    Status = pRS->GetVariable (L"PchSetup", &gPchSetupVariableGuid, NULL, &VariableSize, &PchSetup);
    if (EFI_ERROR(Status)) return;

    if (PchSetup.SataInterfaceMode == SATA_MODE_RAID) {
      Status = CsmPolicyData->PciIo->GetLocation (CsmPolicyData->PciIo, &Seg, &Bus, &Dev, &Fun);
      if (EFI_ERROR(Status)) return;

      if ((Bus == SB_SATA_BUS) && (Dev == SB_SATA_DEV) && (Fun == SB_SATA_FUN)) {
        if (PchSetup.SataLegacyOrom == 1)
          CsmPolicyData->ExecuteThisRom = TRUE;
        else
          CsmPolicyData->ExecuteThisRom = FALSE;

        DEBUG((DEBUG_INFO, "SbCheckOprom: ExecuteThisRom = %x\n", CsmPolicyData->ExecuteThisRom));
      }
    }
    else {
      //Close the event if needed.
      pBS->CloseEvent(Event);
    }
}

//**********************************************************************

BOOT_SCRIPT_SB_PCI_REG_SAVE gPciRegistersSave[] = {
    SB_LPC_REG(R_SB_LPC_GEN1_DEC)         , EfiBootScriptWidthUint32, 0xffffffff, // 0x84
    SB_LPC_REG(R_SB_LPC_GEN2_DEC)         , EfiBootScriptWidthUint32, 0xffffffff, // 0x88
    SB_LPC_REG(R_SB_LPC_GEN3_DEC)         , EfiBootScriptWidthUint32, 0xffffffff, // 0x8C
    SB_LPC_REG(R_SB_LPC_GEN4_DEC)         , EfiBootScriptWidthUint32, 0xffffffff, // 0x90

    SB_SMBUS_REG(R_SB_SMBUS_MBASE0_ADDR) , EfiBootScriptWidthUint32, 0xffffffff, // 0x10
    SB_SMBUS_REG(R_SB_SMBUS_MBASE1_ADDR) , EfiBootScriptWidthUint32, 0xffffffff, // 0x14
    SB_SMBUS_REG(R_SB_SMBUS_BASE_ADDR)   , EfiBootScriptWidthUint32, 0xffffffff, // 0x20
    SB_SMBUS_REG(R_SB_SMBUS_INTR_LN)     , EfiBootScriptWidthUint16, 0xffffffff, // 0x3C
    SB_SMBUS_REG(R_SB_SMBUS_PCICMD)      , EfiBootScriptWidthUint16, 0xffffffff, // 0x04
};

#if (defined(SMBIOS_SUPPORT) && (SMBIOS_SUPPORT == 1))
/**
    Build and fill SmBios type 0x88 for CRID.

    @retval EFI_STATUS EFI_SUCCESS.

**/
VOID
UpdateSmbios136Table (VOID)
{
    EFI_STATUS                        Status;
    EFI_MISC_OEM_TYPE_0x88            Data88;
    AMI_SMBIOS_PROTOCOL               *AmiSmbiosProtocol = NULL;
    PCH_SETUP                         PchSetup;
    UINTN                             VariableSize;

    Status = pBS->LocateProtocol (&gAmiSmbiosProtocolGuid, NULL, (VOID **)&AmiSmbiosProtocol);
    if (EFI_ERROR(Status)) return;

    // Clear all data
    pBS->SetMem (&Data88, sizeof(EFI_MISC_OEM_TYPE_0x88), 0);

    Data88.Header.Type = 0x88;
    Data88.Header.Length = 6;
    Data88.Header.Handle = 0;

    VariableSize = sizeof(PCH_SETUP);
    Status = pRS->GetVariable (L"PchSetup", &gPchSetupVariableGuid, NULL, &VariableSize, &PchSetup);

    if (EFI_ERROR(Status)) return;

    DEBUG((DEBUG_INFO, "SbDxe.c :: PchCrid = %x\n", PchSetup.PchCrid));
    if (PchSetup.PchCrid == 1){
      Data88.OemInfo = 0x5a5a;
    }

    Status = AmiSmbiosProtocol->SmbiosAddStructure((UINT8 *)&Data88, sizeof(EFI_MISC_OEM_TYPE_0x88));
    ASSERT_EFI_ERROR(Status);
}
#endif

VOID
SbUpdateNvsArea (
  VOID
  )
{
  /**
    AmiPxRcConfig[] table contains data for 8259 routing (how PIRQx is mapped to IRQy).
    This information is used by systems which choose to use legacy PIC
    interrupt controller. Only IRQ3-7,9-12,14,15 are valid. Values from this table
    will be programmed into ITSS.PxRC registers.
  **/
  UINT8 AmiPxRcConfig[] = AMI_LEGACY_INTERRUPT_CFG;     
      
  //
  // Update legacy 8259 PIC interrupt mapping (PIRQx -> IRQy)
  //
  CopyMem (
    gSbNvsAreaProtocol.Area->PIR,
    AmiPxRcConfig,
    sizeof (gSbNvsAreaProtocol.Area->PIR)
    );  
}

VOID
PatchSbNvsAreaAddress (
  VOID
  )
{
  EFI_STATUS                            Status;
  UINT32                                Address;
  UINT16                                Length;

  Status = InitializeAslUpdateLib ();
  ASSERT_EFI_ERROR (Status);

  Address = (UINT32) (UINTN)(gSbNvsAreaProtocol.Area);
  Length  = (UINT16) sizeof (SB_NVS_AREA);
  DEBUG ((DEBUG_INFO, "PatchSbNvsAreaAddress: AMI SB NVS Address %x Length %x\n", Address, Length));
  Status  = UpdateNameAslCode (SIGNATURE_32 ('S','N','V','B'), &Address, sizeof (Address));
  ASSERT_EFI_ERROR (Status);
  Status  = UpdateNameAslCode (SIGNATURE_32 ('S','N','V','L'), &Length, sizeof (Length));
  ASSERT_EFI_ERROR (Status);
}

/**

    @param VOID

    @retval VOID
**/
VOID SbMiscProgramBootScript ( VOID )
{
    UINT32        i, Data32;
    EFI_STATUS    Status;    
    EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *PciRootBridgeIo;
#if SB_PCIE_ERROR_LOG_SUPPORT
    UINT8         CapPtr;
    UINTN         PchAddress;
    UINTN         Size;
#endif

    DEBUG((DEBUG_INFO, "SbMiscProgramBootScript - Start\n"));

    Status = pBS->LocateProtocol (
                    &gEfiPciRootBridgeIoProtocolGuid,
                    NULL,
                    (VOID **)&PciRootBridgeIo 
                    );
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) return;
    
    for (i = 0; i < (sizeof(gPciRegistersSave)/sizeof(BOOT_SCRIPT_SB_PCI_REG_SAVE)); ++i) {
        PciRootBridgeIo->Pci.Read (PciRootBridgeIo,
                                   EfiBootScriptWidthUint32,
                                   gPciRegistersSave[i].Address,
                                   1, 
                                   &Data32);
        if (Data32 == 0xFFFFFFFF) continue;

        PciRootBridgeIo->Pci.Read (PciRootBridgeIo,
                                   gPciRegistersSave[i].Width,
                                   gPciRegistersSave[i].Address,
                                   1, 
                                   &Data32);

        Data32 &= gPciRegistersSave[i].Mask;
        BOOT_SCRIPT_S3_PCI_CONFIG_WRITE_MACRO (gBootScript,
                                               gPciRegistersSave[i].Width,
                                               gPciRegistersSave[i].Address,
                                               1, 
                                               &Data32);
    } //  end for loop

#if SB_PCIE_ERROR_LOG_SUPPORT
    Size = sizeof(SETUP_DATA);
    Status = pRS->GetVariable ( 
                    L"Setup",
                    &gSetupGuid,
                    NULL,
                    &Size,
                    &gSetupData 
                    );
    ASSERT_EFI_ERROR(Status);

    Size = sizeof(PCH_SETUP);
    Status = pRS->GetVariable (
                    L"PchSetup",
                    &gPchSetupVariableGuid,
                    NULL,
                    &Size,
                    &gPchSetup
                    );
    if (EFI_ERROR(Status)) return;
    
    if (gSetupData.RtSystemEnable) {
      if (gSetupData.RtPciErrorEnable) {
        for (i = 0; i < gDevicesTableCount; i++) {
           UINT8       PchBus;
           UINT8       PchDev;
           UINT8       PchFun;
           UINT16      IsBridge;
           PchBus = gDevicesTable[i].Bus;
           PchDev = gDevicesTable[i].Dev;
           PchFun = gDevicesTable[i].Fun;
           Data32 = READ_PCI32 (PchBus, PchDev, PchFun, PCI_VID);
           if (Data32 == 0xFFFFFFFF) continue;

           PchAddress = SB_PCIE_CFG_ADDRESS(PchBus, PchDev, PchFun, 0);
           IsBridge = READ_MEM16(PchAddress + PCI_SCC);

           //Clear PCI Error status of PCI status and Secondary status
           WRITE_MEM8_S3(gBootScript, PchAddress + PCI_STS_ERROR, 0xff);
           WRITE_MEM8_S3(gBootScript, PchAddress + PCI_SECSTATUS_ERROR, 0xff);

           //
           //Set SERR/PERR Enable for Root Port.
           //
           if (gSetupData.RtSerrEnable){
               SET_MEM16_S3(gBootScript, PchAddress + PCI_CMD, BIT8);
               DEBUG((DEBUG_INFO, "READ Primary PciCmdData (Enable PERR, BIT6)  = %x \n", READ_MEM16 (PchAddress+0x04)));
           }

           if (gSetupData.RtPerrEnable){
               SET_MEM16_S3(gBootScript, PchAddress + PCI_CMD, BIT6);
               DEBUG((DEBUG_INFO, "READ Primary PciCmdData (Enable PERR, BIT6)  = %x \n", READ_MEM16 (PchAddress+0x04)));
           }

           //Check if it's bridge. If it's bridge, set 0x3E Bit0 and Bit 1 for SERR and PERR.
           if (IsBridge == 0x0604){
              if (gSetupData.RtSerrEnable){
                  SET_MEM8_S3(gBootScript, PchAddress + PCI_BRIDGE_CNTL, BIT1);
                  DEBUG((DEBUG_INFO, "READ Primary PciCmdData (Enable SERR, BIT1)  = %x \n", READ_MEM16 (PchAddress+0x3E)));
              }

              if (gSetupData.RtPerrEnable){
                  SET_MEM8_S3(gBootScript, PchAddress + PCI_BRIDGE_CNTL, BIT0);
                  DEBUG((DEBUG_INFO, "READ Primary PciCmdData (Enable SERR, BIT0)  = %x \n", READ_MEM16 (PchAddress+0x3E)));
              }
           }

           // if enable PCI SERR and PERR
           gErrorLoggingFlag = TRUE;

           SbPciExpressDeviceInitialize(PchAddress);

           CapPtr = SbFindCapPtr(PchAddress, PCI_CAP_ID_PCIEXP);

           if (CapPtr != 0)
           {
               // Clear Device Error status
               WRITE_MEM8_S3(gBootScript, PchAddress + CapPtr + CAP_DSTS, (BIT0 | BIT1 | BIT2));

               // Enable the error bits of Device Control
               if (gSetupData.RtCorrectedEnable){
                  SET_MEM8_S3(gBootScript, PchAddress + CapPtr + CAP_DCTL, (BIT0));
                  DEBUG((DEBUG_INFO, "PchAddress + CapPtr  + 0x08 (BIT0)= %x \n", READ_MEM8(PchAddress + CapPtr + 0x08) ));
               }

               if (gSetupData.RtUnCorrectedEnable){
                   SET_MEM8_S3(gBootScript, PchAddress + CapPtr + CAP_DCTL, (BIT1));
                   DEBUG((DEBUG_INFO, "PchAddress + CapPtr  + 0x08 (BIT1)= %x \n", READ_MEM8(PchAddress + CapPtr + 0x08) ));
               }

               if (gSetupData.RtFatalErrorEnable){
                   SET_MEM8_S3(gBootScript, PchAddress + CapPtr + CAP_DCTL, (BIT2));
                   DEBUG((DEBUG_INFO, "PchAddress + CapPtr  + 0x08 (BIT2)= %x \n", READ_MEM8(PchAddress + CapPtr + 0x08) ));
               }

               //
               // Enable the error bits of Root Control
               //
               if (gSetupData.RtCorrectedEnable){
                   SET_MEM8_S3(gBootScript, PchAddress + CapPtr + CAP_RCTL, (BIT0));
                   DEBUG((DEBUG_INFO, "PchAddress + CapPtr  + 0x1C (BIT0)= %x \n", READ_MEM8(PchAddress + CapPtr + 0x1C) ));
               }

               if (gSetupData.RtUnCorrectedEnable){
                   SET_MEM8_S3(gBootScript, PchAddress + CapPtr + CAP_RCTL, (BIT1));
                   DEBUG((DEBUG_INFO, "PchAddress + CapPtr  + 0x1C (BIT1)= %x \n", READ_MEM8(PchAddress + CapPtr + 0x1C) ));
               }

               if (gSetupData.RtFatalErrorEnable){
                   SET_MEM8_S3(gBootScript, PchAddress + CapPtr + CAP_RCTL, (BIT2));
                   DEBUG((DEBUG_INFO, "PchAddress + CapPtr  + 0x1C (BIT2)= %x \n", READ_MEM8(PchAddress + CapPtr + 0x1C) ));
               }
           }
        }
      }
    }//if (gSetupData.RtPciErrorEnable == 1)
#endif

    DEBUG((DEBUG_INFO, "SbMiscProgramBootScript - End\n"));
}
 
#if defined AMIUSB_SUPPORT && AMIUSB_SUPPORT == 1 && CSM_SUPPORT
/**
  This function handles removing the flag USB_FLAG_CSM_ENABLED from global Usb Data at the end of DXE

  @param[in]  VOID
  
  @retval VOID

**/
VOID
RemoveUSBFlagCSMEnable(
   VOID
){
    EFI_STATUS          Status;    
    SETUP_DATA          mSetupData;
    UINTN               Size = sizeof(SETUP_DATA);
    EFI_USB_PROTOCOL    *gAmiUsbController;
    USB_GLOBAL_DATA     *gUsbData;

    Status = pRS->GetVariable ( 
                        L"Setup",
                        &gSetupGuid,
                        NULL,
                        &Size,
                        &mSetupData 
                        );
    if(!EFI_ERROR(Status) && (mSetupData.CsmSupport == 1)){
        // Find the AMI USB protocol.
        Status = pBS->LocateProtocol(&gEfiUsbProtocolGuid, NULL, (VOID**)&gAmiUsbController);
        if(!EFI_ERROR(Status)){
            DEBUG((DEBUG_INFO, "RemoveUSBFlagCSMEnable is done when CSM support is enabled\n"));
            gUsbData = gAmiUsbController->USBDataPtr;
            gUsbData->UsbStateFlag &= ~(USB_FLAG_CSM_ENABLED);
        }
    }
}
#endif

/**
  This function handles SbDxeInit task at the end of DXE

  @param[in]  Event
  @param[in]  *Context
**/
VOID
EFIAPI
SbInitEndOfDxe (
  IN EFI_EVENT Event,
  IN VOID      *Context
  )
{
    DEBUG((DEBUG_INFO, "SBDXE: SbInitEndOfDxe\n"));

    SbUpdateNvsArea ();
    SbMiscProgramBootScript ();

    //
    // Patch SbNvsArea Address
    //
    PatchSbNvsAreaAddress ();

#if defined AMIUSB_SUPPORT && AMIUSB_SUPPORT == 1 && CSM_SUPPORT
    RemoveUSBFlagCSMEnable();
#endif

    pBS->CloseEvent (Event);

    return;
}

/**
    This function can initialize any SB registers before DXE
    stage exiting.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/

VOID 
EFIAPI 
InitSbRegsBeforeBoot (
    IN EFI_EVENT        Event,
    IN VOID             *Context )
{
    DEBUG((DEBUG_INFO, "SBDXE: InitSbRegsBeforeBoot\n"));

#if (defined(SMBIOS_SUPPORT) && (SMBIOS_SUPPORT == 1))
    UpdateSmbios136Table ();
#endif

    // Trigger SWSMI to save bootscript.
    IoWrite8(SW_SMI_IO_ADDRESS, SW_SMI_SCRIPT_TABLE_SAVE);

    pBS->CloseEvent(Event);
}

#if defined AMIUSB_SUPPORT && AMIUSB_SUPPORT == 1
/**
    This callback function is called after USB Protocol is
    installed.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/

VOID
EFIAPI
SbUsbProtocolCallback(
    IN EFI_EVENT    Event,
    IN VOID         *Context
)
{
    EFI_STATUS          Status;
    UINT8               Port;
    UINT8               IndexPort = 0;
    UINT8               SsPortIndex;
    USB_SKIP_LIST       *SkipOemMassTable;
    USB_SKIP_LIST       *PchSkipMassTable;
    PCH_SETUP           PchSetup;
    UINTN               VariableSize;
    PCH_SERIES          PCHSeries;
    EFI_USB_PROTOCOL    *UsbProtocol;
    USB_SKIP_LIST   SkipPchHUSBMassTable[] = {
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 1, 0, 0x8},  // USB_P1
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 2, 0, 0x8},  // USB_P2
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 3, 0, 0x8},  // USB_P3
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 4, 0, 0x8},  // USB_P4
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 5, 0, 0x8},  // USB_P5
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 6, 0, 0x8},  // USB_P6
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 7, 0, 0x8},  // USB_P7
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 8, 0, 0x8},  // USB_P8
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 9, 0, 0x8},  // USB_P9
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 10, 0, 0x8}, // USB_P10
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 11, 0, 0x8}, // USB_P11
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 12, 0, 0x8}, // USB_P12
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 13, 0, 0x8}, // USB_P13
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 14, 0, 0x8}, // USB_P14
            // ToDo: Should check compatible port offset by Chip.
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 17, 0, 0x8}, // USB3_P1
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 18, 0, 0x8}, // USB3_P2
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 19, 0, 0x8}, // USB3_P3
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 20, 0, 0x8}, // USB3_P4
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 21, 0, 0x8}, // USB3_P5
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 22, 0, 0x8}, // USB3_P6
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 23, 0, 0x8}, // USB3_P7
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 24, 0, 0x8}, // USB3_P8
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 25, 0, 0x8}, // USB3_P9
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 26, 0, 0x8}  // USB3_P10
    };

    USB_SKIP_LIST   SkipPchLpUSBMassTable[] = {
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 1, 0, 0x8},  // USB_P1
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 2, 0, 0x8},  // USB_P2
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 3, 0, 0x8},  // USB_P3
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 4, 0, 0x8},  // USB_P4
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 5, 0, 0x8},  // USB_P5
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 6, 0, 0x8},  // USB_P6
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 7, 0, 0x8},  // USB_P7
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 8, 0, 0x8},  // USB_P8
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 9, 0, 0x8},  // USB_P9
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 10, 0, 0x8}, // USB_P10
            // ToDo: Should check compatible port offset by Chip.
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 13, 0, 0x8}, // USB3_P1
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 14, 0, 0x8}, // USB3_P2
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 15, 0, 0x8}, // USB3_P3
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 16, 0, 0x8}, // USB3_P4
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 17, 0, 0x8}, // USB3_P5
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 18, 0, 0x8}  // USB3_P6
    };

    USB_SKIP_LIST   SkipPchNUSBMassTable[] = {
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 1, 0, 0x8},  // USB_P1
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 2, 0, 0x8},  // USB_P2
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 3, 0, 0x8},  // USB_P3
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 4, 0, 0x8},  // USB_P4
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 5, 0, 0x8},  // USB_P5
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 6, 0, 0x8},  // USB_P6
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 7, 0, 0x8},  // USB_P7
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 8, 0, 0x8},  // USB_P8
            // ToDo: Should check compatible port offset by Chip.
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 11, 0, 0x8}, // USB3_P1
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 12, 0, 0x8}, // USB3_P2
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 13, 0, 0x8}, // USB3_P3
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 14, 0, 0x8}, // USB3_P4
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 15, 0, 0x8}, // USB3_P5
            {0, SKIP_FLAG_SKIP_MULTI_LEVEL, 0xA0, 16, 0, 0x8}  // USB3_P6
    };
    UINT8           UsbSkipTableSize;

    Status = pBS->LocateProtocol(&gEfiUsbProtocolGuid, NULL, (VOID **)&UsbProtocol);
    ASSERT_EFI_ERROR(Status);

    if (EFI_ERROR(Status)) {
        return;
    }

    if (PcdGetBool(PcdAmiOemUsbPerPortDisableSupport) == TRUE) {
        //Report the SKIP USB port table for USB per-port disable
        VariableSize = sizeof(PCH_SETUP);
        Status = pRS->GetVariable(L"PchSetup", &gPchSetupVariableGuid, NULL, &VariableSize, &PchSetup);
        ASSERT_EFI_ERROR(Status);

        if(PchSetup.PchUsbPortDisable == 1){
            PCHSeries = PchSeries();
            if (PCHSeries == PCH_H) {
                SkipOemMassTable = MallocZ(sizeof(SkipPchHUSBMassTable) + sizeof (USB_SKIP_LIST));
                PchSkipMassTable = SkipPchHUSBMassTable;
            }
            else if (PCHSeries == PCH_LP) {
                SkipOemMassTable = MallocZ(sizeof(SkipPchLpUSBMassTable) + sizeof (USB_SKIP_LIST));
                PchSkipMassTable = SkipPchLpUSBMassTable;
            }
            else {
                SkipOemMassTable = MallocZ(sizeof(SkipPchNUSBMassTable) + sizeof (USB_SKIP_LIST));
                PchSkipMassTable = SkipPchNUSBMassTable;
            }
            ASSERT(SkipOemMassTable);

            // For USB per-port disable
            for (Port = 0; Port < GetPchUsb2MaxPhysicalPortNum(); Port++) {
                if (PchSetup.PchUsbHsPort[Port] == PCH_DEVICE_DISABLE) {
                    SkipOemMassTable[IndexPort++] = PchSkipMassTable[Port];
                    DEBUG((DEBUG_INFO, "Disable USB Port = %x\n", Port));
                }
            }

            SsPortIndex = GetPchUsb2MaxPhysicalPortNum();

            // For USB3 per-port disable
            for (Port = 0; Port < GetPchXhciMaxUsb3PortNum(); Port++) {
                if (PchSetup.PchUsbSsPort[Port] == PCH_DEVICE_DISABLE) {
                    SkipOemMassTable[IndexPort++] = PchSkipMassTable[Port + SsPortIndex];
                    DEBUG((DEBUG_INFO, "Disable USB3 Port = %x\n", Port));
                }
            }
    
            if (IndexPort != 0) {
                UsbSkipTableSize = IndexPort + 1;
                UsbProtocol->UsbCopySkipTable(SkipOemMassTable, &UsbSkipTableSize, FALSE);
            }
    
            pBS->FreePool(SkipOemMassTable);
        }
    }

    pBS->CloseEvent(Event);
}
#endif

/**
    This callback function is update global NVS area.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/
VOID
EFIAPI
UpdateGlobalNvsAreaCallback(
    IN EFI_EVENT                    Event,
    IN VOID                         *Context
)
{
    EFI_STATUS    Status;
    PLATFORM_NVS_AREA_PROTOCOL  *PlatformNvsAreaProtocol;

    //
    // Locate the Global NVS Protocol.
    //
    Status = pBS->LocateProtocol (
                    &gPlatformNvsAreaProtocolGuid,
                    NULL,
                    (VOID **)&PlatformNvsAreaProtocol
                    );
    ASSERT_EFI_ERROR (Status);

    if (!EFI_ERROR(Status)) {
		//
		// Update PlatformNvsArea.
		//
    }
    pBS->CloseEvent(Event);
}

/**
    This function can disable USB PerPort before OS booting.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/

VOID
EFIAPI
USBPerPortDisableCallback(
    IN EFI_EVENT    Event,
    IN VOID         *Context
)
{
    static BOOLEAN  USBPerPortDisableDone = FALSE;
    EFI_STATUS      Status;
    UINTN           VariableSize;
    PCH_SETUP       PchSetup;
    UINT8           PortNum;
    UINTN           XhciMmioBase;
    UINT16          OrgXhciPciCmd;
    UINT32          Usb2Protocol;
    UINT8           Usb2PortOffset;
    UINT8           Usb2PortCount;
    UINT32          Usb3Protocol;
    UINT8           Usb3PortOffset;
    UINT8           Usb3PortCount;
    UINT32          Usb2DisabledPorts;
    UINT32          Usb3DisabledPorts;
    UINT32          Timeout;
    UINT32          PortStatus;
    UINT32          XhciUsb3PortsMask;
    UINT32          Data32;
    
    //Make sure the processing is performed only once.
    if (USBPerPortDisableDone){
        pBS->CloseEvent(Event);
        return;
    }

    DEBUG((DEBUG_INFO, "OEM_USB_PER_PORT_DISABLE_SUPPORT - Start\n"));

    VariableSize = sizeof(PCH_SETUP);
    Status = pRS->GetVariable (L"PchSetup", &gPchSetupVariableGuid, NULL, &VariableSize, &PchSetup);
    ASSERT_EFI_ERROR(Status);

    // Xhci MMIO address
    XhciMmioBase = (UINTN)MMIO_READ32(SB_XHCI_MMIO_REG(PCI_BASE_ADDRESSREG_OFFSET));
    if (((XhciMmioBase & (BIT1 | BIT2)) == BIT2) && (sizeof(UINTN) == sizeof(UINT64))) {
        XhciMmioBase |= LShiftU64((UINTN)MMIO_READ32(SB_XHCI_MMIO_REG(PCI_BASE_ADDRESSREG_OFFSET + 0x04)), 32);        
    }

    XhciMmioBase &= (~0x0F);

    DEBUG((DEBUG_INFO, "Xhci Bar = %lx\n", XhciMmioBase));

    if (XhciMmioBase == 0) {
        XhciMmioBase = GetSiliconInitTempMemBaseAddr();
        MMIO_WRITE32(SB_XHCI_MMIO_REG(PCI_BASE_ADDRESSREG_OFFSET), (UINT32)XhciMmioBase);
    }

    OrgXhciPciCmd = MMIO_READ16(SB_XHCI_MMIO_REG(PCI_COMMAND_OFFSET));

    DEBUG((DEBUG_INFO, "Xhci PciCmd = %x\n", OrgXhciPciCmd));

    if ((OrgXhciPciCmd & (EFI_PCI_COMMAND_MEMORY_SPACE | EFI_PCI_COMMAND_BUS_MASTER)) !=
            (EFI_PCI_COMMAND_MEMORY_SPACE | EFI_PCI_COMMAND_BUS_MASTER)) {
        MMIO_WRITE16(SB_XHCI_MMIO_REG(PCI_COMMAND_OFFSET), EFI_PCI_COMMAND_MEMORY_SPACE | EFI_PCI_COMMAND_BUS_MASTER);
    }

    Usb2Protocol = MmioRead32(XhciMmioBase + R_XHCI_MEM_XECP_SUPP_USB2_2);
    Usb2PortOffset = (UINT8)(Usb2Protocol & 0x00FF);
    // Change to 0-base.
    Usb2PortOffset--;
    Usb2PortCount = GetPchUsb2MaxPhysicalPortNum();

    Usb3Protocol = MmioRead32(XhciMmioBase + R_XHCI_MEM_XECP_SUPP_USB3_2);
    Usb3PortOffset = (UINT8)(Usb3Protocol & 0x00FF);
    // Change to 0-base.
    Usb3PortOffset--;
    Usb3PortCount = GetPchXhciMaxUsb3PortNum();

    DEBUG((DEBUG_INFO, "Usb2PortCount %d Usb2PortOffset %x\n", Usb2PortCount, Usb2PortOffset));
    DEBUG((DEBUG_INFO, "Usb3PortCount %d Usb3PortOffset %x\n", Usb3PortCount, Usb3PortOffset));

    // For USB2 per-port disable
    Usb2DisabledPorts = 0;
    for (PortNum = 0; PortNum < Usb2PortCount; PortNum++) {
        if (PchSetup.PchUsbHsPort[PortNum] == PCH_DEVICE_DISABLE) {
            DEBUG((DEBUG_INFO, "Disable USB Port = %x\n", PortNum));
            Usb2DisabledPorts |= (BIT0 << PortNum);
        }
    }

    // For USB3 per-port disable
    Usb3DisabledPorts = 0;
    for (PortNum = 0; PortNum < Usb3PortCount; PortNum++) {
        if (PchSetup.PchUsbSsPort[PortNum] == PCH_DEVICE_DISABLE) {
            DEBUG((DEBUG_INFO, "Disable USB3 Port = %x\n", PortNum));
            Usb3DisabledPorts |= (BIT0 << PortNum);
        }
    }

    UsbDisablePorts(XhciMmioBase, Usb2DisabledPorts, Usb3DisabledPorts);

    if (Usb3DisabledPorts != 0x0){
        XhciUsb3PortsMask = (UINT32)((1 << Usb3PortCount) - 1);
        Usb3DisabledPorts &= XhciUsb3PortsMask;
        Data32 = (~Usb3DisabledPorts) & XhciUsb3PortsMask;
    
        MmioAndThenOr32 (
            XhciMmioBase + R_XHCI_MEM_SSPE,
            (UINT32)~(XhciUsb3PortsMask),
            Data32
            );
    }

    for (PortNum = 0; PortNum < Usb2PortCount; PortNum++) {
        if (PchSetup.PchUsbHsPort[PortNum] == PCH_DEVICE_DISABLE) {
            PortStatus = MmioRead32(XhciMmioBase + R_XHCI_MEM_PORTSC_START_OFFSET
                    + Usb2PortOffset + S_XHCI_MEM_PORTSC_PORT_SPACING * PortNum);
            if (PortStatus & B_XHCI_MEM_PORTSCXUSB2_PED) {
                PortStatus = (B_XHCI_MEM_PORTSCXUSB2_PR | B_XHCI_MEM_PORTSCXUSB2_PP);
                MmioWrite32((XhciMmioBase + R_XHCI_MEM_PORTSC_START_OFFSET
                        + Usb2PortOffset + S_XHCI_MEM_PORTSC_PORT_SPACING * PortNum), PortStatus);
            }
        }
    }
    for (PortNum = 0; PortNum < Usb3PortCount; PortNum++) {
        if (PchSetup.PchUsbSsPort[PortNum] == PCH_DEVICE_DISABLE) {
            PortStatus = MmioRead32(XhciMmioBase + R_XHCI_MEM_PORTSC_START_OFFSET
                    + Usb3PortOffset + S_XHCI_MEM_PORTSC_PORT_SPACING * PortNum);
            if (PortStatus & B_XHCI_MEM_PORTSCXUSB3_PED) {
                PortStatus = (B_XHCI_MEM_PORTSCXUSB3_WPR | B_XHCI_MEM_PORTSCXUSB3_PP);
                MmioWrite32((XhciMmioBase + R_XHCI_MEM_PORTSC_START_OFFSET
                        + Usb2PortOffset + S_XHCI_MEM_PORTSC_PORT_SPACING * PortNum), PortStatus);
            }
        }
    }

    for (Timeout = 0; Timeout < OEM_USB_PER_PORT_DISABLE_TIMEOUT_MS; Timeout++) {
        for (PortNum = 0; PortNum < Usb2PortCount; PortNum++) {
            if (PchSetup.PchUsbHsPort[PortNum] == PCH_DEVICE_DISABLE) {
                PortStatus = MmioRead32(XhciMmioBase + R_XHCI_MEM_PORTSC_START_OFFSET
                            + Usb2PortOffset + S_XHCI_MEM_PORTSC_PORT_SPACING * PortNum);
                if (PortStatus & B_XHCI_MEM_PORTSCXUSB2_CCS) {
                    break;
                }
            }
        }
        if (PortNum != Usb2PortCount) {
            pBS->Stall(ONE_MILLISECOND);
            continue;
        }
        for (PortNum = 0; PortNum < Usb3PortCount; PortNum++) {
            if (PchSetup.PchUsbSsPort[PortNum] == PCH_DEVICE_DISABLE) {
                PortStatus = MmioRead32(XhciMmioBase + R_XHCI_MEM_PORTSC_START_OFFSET
                        + Usb3PortOffset + S_XHCI_MEM_PORTSC_PORT_SPACING * PortNum);
                if (PortStatus & B_XHCI_MEM_PORTSCXUSB2_CCS) {
                    break;
                }
            }
        }
        if (PortNum != Usb3PortCount) {
            pBS->Stall(ONE_MILLISECOND);
            continue;
        }
        break;
    }

    if ((OrgXhciPciCmd & (EFI_PCI_COMMAND_MEMORY_SPACE | EFI_PCI_COMMAND_BUS_MASTER)) !=
            (EFI_PCI_COMMAND_MEMORY_SPACE | EFI_PCI_COMMAND_BUS_MASTER)) {
        MMIO_WRITE16(SB_XHCI_MMIO_REG(PCI_COMMAND_OFFSET), OrgXhciPciCmd);
    }

    if (XhciMmioBase == GetSiliconInitTempMemBaseAddr()) {
        MMIO_WRITE32(SB_XHCI_MMIO_REG(R_XHCI_CFG_BAR0), 0);
    }

    USBPerPortDisableDone = TRUE;

    DEBUG((DEBUG_INFO, "OEM_USB_PER_PORT_DISABLE_SUPPORT - End\n"));

    pBS->CloseEvent(Event);
}

/**
    This callback function is called after Setup NVRAM variable
    being updated.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/

VOID 
EFIAPI 
SbSetupNvramUpdatedCallback (
    IN EFI_EVENT                    Event,
    IN VOID                         *Context )
{
#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1)
    EFI_STATUS          Status;
    SETUP_DATA          *SetupData = NULL;
    PCH_SETUP           *PchSetup = NULL;
    UINT32              Attributes = 0;
    UINTN               VarSize = 0;

    Status = GetEfiVariable(L"PchSetup", &gPchSetupVariableGuid, &Attributes, &VarSize, (VOID **)&PchSetup);
    ASSERT_EFI_ERROR(Status);
    
    Status = GetEfiVariable(L"Setup", &gSetupGuid, NULL, &VarSize, (VOID **)&SetupData);
    ASSERT_EFI_ERROR(Status);

    if (!EFI_ERROR(Status)) {
        if ((SetupData->CsmSupport == 0) && (PchSetup->SataLegacyOrom == 1)) {
            DEBUG((DEBUG_INFO, "SB: Set SataLegacyOrom to 0 if CsmSupport is 0.\n"));
            PchSetup->SataLegacyOrom = 0;
            Status = pRS->SetVariable (L"PchSetup", &gPchSetupVariableGuid, Attributes, sizeof(PCH_SETUP), PchSetup);
            ASSERT_EFI_ERROR (Status);
        }
    }
#endif

    pBS->CloseEvent(Event);
}

//----------------------------------------------------------------------------
// USUALLY NO PORTING REQUIRED FOR THE FOLLOWING ROUTINES
//----------------------------------------------------------------------------

/**
    This function resets warm reset variable.

    @param VOID

    @retval VOID
**/

VOID ClearWarmResetFlag (VOID)
{
    EFI_STATUS          Status;
    EFI_GUID            SbWarmResetGuid = SB_WARM_RESET_GUID;
    CHAR16              SbWarmResetVar[] = SB_WARM_RESET_VARIABLE;
    UINT32              SbWarmResetFlag = 0;
    UINTN               VarSize = sizeof(SbWarmResetFlag);
    static EFI_GUID     guidHob = HOB_LIST_GUID;
    EFI_HOB_HANDOFF_INFO_TABLE *pHit;

    Status = pRS->GetVariable( SbWarmResetVar, \
                               &SbWarmResetGuid, \
                               NULL, \
                               &VarSize, \
                               &SbWarmResetFlag );
    if ((!EFI_ERROR(Status)) && (SbWarmResetFlag == SB_WARM_RESET_TAG)) {
        SbWarmResetFlag ^= 0xffffffff;
        Status = pRS->SetVariable( SbWarmResetVar, \
                                   &SbWarmResetGuid, \
                                   EFI_VARIABLE_NON_VOLATILE | \
                                   EFI_VARIABLE_BOOTSERVICE_ACCESS | \
                                   EFI_VARIABLE_RUNTIME_ACCESS, \
                                   0, \
                                   &SbWarmResetFlag );
        if (EFI_ERROR(Status)){
            DEBUG((DEBUG_ERROR, "SetVariable SbWarmResetVar fails, Status : %r\n", Status));
        }
        
        if(CheckFmpCapsuleHobExist())
            return;
        
        //Get Boot Mode
        pHit = GetEfiConfigurationTable(pST, &guidHob);
        if (pHit && (pHit->BootMode != BOOT_ON_FLASH_UPDATE)) {
            // Reset if boot mode is not BOOT_ON_FLASH_UPDATE
            // and SbWarmResetFlag is SB_WARM_RESET_TAG.
            pRS->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);
        }
    }
}

/**
    This function reports DXE_SB_ERROR code to system during SB
    DXE initialzation if needed.

    @param Status - EFI status.

    @retval VOID
**/

VOID ReportSBDxeError (
    IN EFI_STATUS       Status )
{
    if (Status != EFI_SUCCESS) {
        // Report Error code
        ERROR_CODE (DXE_SB_ERROR, EFI_ERROR_MAJOR);
        ASSERT_EFI_ERROR(Status);
    }
}

#if defined SB_WATCHDOG_TIMER_PROTOCOL_SUPPORT && SB_WATCHDOG_TIMER_PROTOCOL_SUPPORT == 1
/**
    This function is called when the watchdog timer event is
    signalled.  It calls the registered handler and then
    resets the system

    @param Event   - Watchdog event
    @param Context - Context pointer

    @retval VOID

**/

VOID EFIAPI WatchdogHandler (
    IN EFI_EVENT            Event,
    IN VOID                 *Context )
{
    // Call the registered handler if there is one
    if (mWatchdogNotifyFunction != NULL) {
        mWatchdogNotifyFunction (mWatchdogPeriod);
    }

    // Reset the system
    pRS->ResetSystem( EfiResetCold, EFI_TIMEOUT, 0, NULL );
}


/**
    This function registers a handler that is called when the
    Timer event has been signalled

    @param *This          - Pointer to the instance of the Architectural
        Protocol
    @param NotifyFunction - The function to call when the interrupt fires


    @retval EFI_SUCCESS When new handle is registered
    @retval EFI_ALREADY_STARTED If notify function is already
        defined
    @retval EFI_INVALID_PARAMETER If notify function is NULL
**/

EFI_STATUS EFIAPI RegisterHandler (
    IN EFI_WATCHDOG_TIMER_ARCH_PROTOCOL  *This,
    IN EFI_WATCHDOG_TIMER_NOTIFY         NotifyFunction )
{
    // Only register the handler if it is still NULL
    if (NotifyFunction && mWatchdogNotifyFunction)
        return EFI_ALREADY_STARTED;
    if (!NotifyFunction && !mWatchdogNotifyFunction)
        return EFI_INVALID_PARAMETER;

    mWatchdogNotifyFunction = NotifyFunction;

    return EFI_SUCCESS;
}

/**
    This function sets the timer period before the watchdog goes
    off every TimerPeriod number of 100ns intervals, if the
    period is set to 0 the timer event is cancelled

    @param *This       - Pointer to the instance of the Architectural
        Protocol
    @param TimerPeriod - The number of 100ns intervals to which the
        watchdog will be programmed.


    @retval EFI_SUCCESS The event has been set to be
        signaled at the requested time.
    @retval EFI_INVALID_PARAMETER WatchdogEvent or TimerDelayType
        is not valid.
**/

EFI_STATUS EFIAPI WatchdogSetTimerPeriod (
    IN EFI_WATCHDOG_TIMER_ARCH_PROTOCOL  *This,
    IN UINT64                            TimerPeriod )
{
    EFI_TIMER_DELAY     TimerDelayType;

    // Store new timer length
    mWatchdogPeriod = TimerPeriod;

    // Cancel timer event if Timer Period is 0
    TimerDelayType = (TimerPeriod) ? TimerRelative : TimerCancel;

    // Set the timer for the event
    return pBS->SetTimer( mWatchdogEvent, TimerDelayType, mWatchdogPeriod );
}

/**
    This function returns the current watchdog timer period

    @param *This        - Pointer to the instance of the Architectural
        Protocol
    @param *TimerPeriod - Pointer to a memory location to load the
        current Timer period into

    @retval *TimerPeriod - Current Timer Period if function returns
        EFI_SUCCESS
**/

EFI_STATUS EFIAPI WatchdogGetTimerPeriod (
  IN EFI_WATCHDOG_TIMER_ARCH_PROTOCOL  *This,
  IN UINT64                            *TimerPeriod )
{
    // return the current Watchdog period
    *TimerPeriod = mWatchdogPeriod;

    return EFI_SUCCESS;
}

/**
    This function installs the the Watchdog Timer protocol on its
    handle, and initializes the Watchdog timer.

    @retval EFI_SUCCESS The Watchdog Timer protocol was
        installed.
    @retval EFI_OUT_OF_RESOURCES Space for a new handle could not
        be allocated.
    @retval EFI_INVALID_PARAMETER One of the parameters has an
        invalid value.
**/

EFI_STATUS 
WatchdogInit (
        IN EFI_HANDLE                 ImageHandle,
        IN EFI_SYSTEM_TABLE           *SystemTable
)
{
    EFI_STATUS  Status;
    EFI_HANDLE  WatchdogHandle = NULL;

    // Use the Timer event to trigger the Watchdog.  No specific hardware
    // exists for this
    Status = pBS->CreateEvent(
                    EVT_TIMER | EVT_NOTIFY_SIGNAL,
                    TPL_NOTIFY,
                    WatchdogHandler,
                    NULL,
                    &mWatchdogEvent
                    );

    ASSERT_EFI_ERROR(Status);

    // Create a handle for the ArchProtocol and install Watchdog Arch
    // Protocol on the handle
    Status = pBS->InstallProtocolInterface (
                    &WatchdogHandle,
                    &gEfiWatchdogTimerArchProtocolGuid,
                    EFI_NATIVE_INTERFACE,
                    &mWatchdog
                    );

    ASSERT_EFI_ERROR(Status);

    return Status;
}
#endif

#if defined HPET_PROTOCOL_SUPPORT && HPET_PROTOCOL_SUPPORT == 1
VOID TimerInit (VOID)
{
    UINT8       Value;

    // Init default for Timer 1
    IoWrite8 (LEGACY_TIMER_CTRL, 0x36);
    IoWrite8 (LEGACY_TIMER_0_COUNT, 0);
    IoWrite8 (LEGACY_TIMER_0_COUNT, 0);
    // Add boot script programming
    Value = 0x36;
    BOOT_SCRIPT_S3_IO_WRITE_MACRO (gBootScript, EfiBootScriptWidthUint8, LEGACY_TIMER_CTRL, 1, &Value);
    Value = 0x0;
    BOOT_SCRIPT_S3_IO_WRITE_MACRO (gBootScript, EfiBootScriptWidthUint8, LEGACY_TIMER_0_COUNT, 1, &Value);
    BOOT_SCRIPT_S3_IO_WRITE_MACRO (gBootScript, EfiBootScriptWidthUint8, LEGACY_TIMER_0_COUNT, 1, &Value);

    //Program Timer1 to pass certain customer's test
    IoWrite8 (LEGACY_TIMER_CTRL, 0x54);
    IoWrite8 (LEGACY_TIMER_1_COUNT, 0x12);
    //add boot script programming
    Value = 0x54;
    BOOT_SCRIPT_S3_IO_WRITE_MACRO (gBootScript, EfiBootScriptWidthUint8, LEGACY_TIMER_CTRL, 1, &Value);
    Value = 0x12;
    BOOT_SCRIPT_S3_IO_WRITE_MACRO (gBootScript, EfiBootScriptWidthUint8, LEGACY_TIMER_1_COUNT, 1, &Value);
}
#endif

#if defined SB_8259_PROTOCOL_SUPPORT && SB_8259_PROTOCOL_SUPPORT == 1
/**
    Program the Irq Mask and Trigger.

    @param VOID

    @retval VOID

    @note  Here is the control flow of this function:
              1. Program Master Irq Mask.
              2. Program Slave Irq Mask.
              3. Program Trigger Level.
**/

VOID ProgramIrqMaskTrigger (VOID)
{
    IoWrite8(LEGACY_8259_MASK_REGISTER_MASTER, (UINT8)gIrqMask[gMode]);
    IoWrite8(LEGACY_8259_MASK_REGISTER_SLAVE, (UINT8)(gIrqMask[gMode] >> 8));

    // 4d0 can not be accessed as by IoWrite16, we have to split
    IoWrite8(LEGACY_8259_EDGE_LEVEL_TRIGGERED_REGISTER_MASTER, \
                                            (UINT8)gIrqTrigger[gMode]);
    IoWrite8(LEGACY_8259_EDGE_LEVEL_TRIGGERED_REGISTER_SLAVE, \
                                            (UINT8)(gIrqTrigger[gMode] >> 8));
}

/**
    Initializes the interrupt controller and program the Irq
    Master and Slave Vector Base.

    @param *This      - Pointer to this object
    @param MasterBase - IRQ base for the master 8259 controller
    @param SlaveBase  - IRQ base for the slave 8259 controller

    @retval EFI_SUCCESS Interrupt on the interrupt controllers was
        enabled.

    @note  Here is the control flow of this function:
              1. If Master base is changed, initialize master 8259 setting
                  the interrupt offset.
              2. If Slave base is changed, initialize slave 8259 setting
                  the interrupt offset.
              3. Return EFI_SUCCESS.
**/

EFI_STATUS
EFIAPI
SetVectorBase(
    IN EFI_LEGACY_8259_PROTOCOL *This,
    IN UINT8                    MasterBase,
    IN UINT8                    SlaveBase
)
{
    // 8259 Master
    if (MasterBase != gMasterBase) {
        // Start 8259 Master Initialization.
        IoWrite8(LEGACY_8259_CONTROL_REGISTER_MASTER, ICW1); // 0x20
        // Set Interrupt Offset
        IoWrite8(LEGACY_8259_MASK_REGISTER_MASTER, MasterBase); // 0x21
        // Set Slave IRQ.
        IoWrite8(LEGACY_8259_MASK_REGISTER_MASTER, ICW3_M); // 0x21
        // Set 8259 mode. See ICW4 comments with #define.
        IoWrite8(LEGACY_8259_MASK_REGISTER_MASTER, ICW4); // 0x21
        gMasterBase = MasterBase;
    }

    // 8259 Slave
    if (SlaveBase != gSlaveBase) {
        // Start 8259 Slave  Initialization.
        IoWrite8(LEGACY_8259_CONTROL_REGISTER_SLAVE, ICW1); // 0xA0
        // Set Interrupt Offset
        IoWrite8(LEGACY_8259_MASK_REGISTER_SLAVE, SlaveBase); // 0xA1
        // Set Slave IRQ.
        IoWrite8(LEGACY_8259_MASK_REGISTER_SLAVE, ICW3_S); // 0xA1
        // Set 8259 mode. See ICW4 comments with #define.
        IoWrite8(LEGACY_8259_MASK_REGISTER_SLAVE, ICW4); // 0xA1
        gSlaveBase = SlaveBase;
    }

    return EFI_SUCCESS;
}

/**
    Get the Master/Slave Irq Mask, Irq Level for Legacy real
    mode and protected mode.

    @param *This               - Pointer to this object
    @param *LegacyMask         - Legacy mode interrupt mask
    @param *LegacyEdgeLevel    - Legacy mode edge/level trigger value
    @param *ProtectedMask      - Protected mode interrupt mask
    @param *ProtectedEdgeLevel - Protected mode edge/level trigger value

    @retval EFI_SUCCESS Returned irq mask/level.

    @note  Here is the control flow of this function:
              1. If *LegacyMask not NULL, get legacy Mask.
              2. If *LegacyEdgeLevel not NULL, get legacy Trigger Level.
              3. If *ProtectedMask not NULL, get protected Mask.
              4. If *ProtectedEdgeLevel not NULL, get protected trigger
                 level.
              5. Return EFI_SUCCESS.
**/

EFI_STATUS
EFIAPI
GetMask(
    IN EFI_LEGACY_8259_PROTOCOL *This,
    OUT UINT16                  *LegacyMask         OPTIONAL,
    OUT UINT16                  *LegacyEdgeLevel    OPTIONAL,
    OUT UINT16                  *ProtectedMask      OPTIONAL,
    OUT UINT16                  *ProtectedEdgeLevel OPTIONAL
)
{
    if (LegacyMask)         *LegacyMask         = gIrqMask[0];
    if (LegacyEdgeLevel)    *LegacyEdgeLevel    = gIrqTrigger[0];
    if (ProtectedMask)      *ProtectedMask      = gIrqMask[1];
    if (ProtectedEdgeLevel) *ProtectedEdgeLevel = gIrqTrigger[1];

    return EFI_SUCCESS;
}

/**
    Set the Master/Slave Irq Mask, Irq Level for Legacy real mode
    and protected mode.

    @param *This               - Pointer to this object
    @param *LegacyMask         - Legacy mode interrupt mask
    @param *LegacyEdgeLevel    - Legacy mode edge/level trigger value
    @param *ProtectedMask      - Protected mode interrupt mask
    @param *ProtectedEdgeLevel - Protected mode edge/level trigger value

    @retval EFI_SUCCESS Set irq mask/level.

    @note  Here is the control flow of this function:
              1. If *LegacyMask not NULL, set legacy mask variable.
              2. If *LegacyEdgeLevel not NULL, set legacy Trigger Level
                 variable.
              3. If *ProtectedMask not NULL, set protected mask variable.
              4. If *ProtectedEdgeLevel not NULL, set protected trigger
                 level variable.
              5. Call function to program 8259 with mask/trigger of
                 current mode.
              6. Return EFI_SUCCESS.
**/

EFI_STATUS
EFIAPI
SetMask(
    IN EFI_LEGACY_8259_PROTOCOL *This,
    IN UINT16                   *LegacyMask         OPTIONAL,
    IN UINT16                   *LegacyEdgeLevel    OPTIONAL,
    IN UINT16                   *ProtectedMask      OPTIONAL,
    IN UINT16                   *ProtectedEdgeLevel OPTIONAL
)
{
    if (LegacyMask)         gIrqMask[0]    = *LegacyMask;
    if (LegacyEdgeLevel)    gIrqTrigger[0] = *LegacyEdgeLevel;
    if (ProtectedMask)      gIrqMask[1]    = *ProtectedMask;
    if (ProtectedEdgeLevel) gIrqTrigger[1] = *ProtectedEdgeLevel;

    ProgramIrqMaskTrigger();

    return EFI_SUCCESS;
}

/**
    Sets the interrupt mode operation to legacy or protected.
    New mask and edge/level status can be provided as input

    @param *This      - Pointer to this object
    @param Mode       - Interrupt mode setting
    @param *Mask      - New interrupt mask for this mode
    @param *EdgeLevel - New edge/level trigger value for this mode

    @retval EFI_SUCCESS Set mode was successful

    @note  Here is the control flow of this function:
              1. If invalid mode, return EFI_INVALID_PARAMETER.
              2. If *Mask not NULL, set mode mask variable.
              3. If *EdgeLevel not NULL, set mode trigger level variable.
              4. Call function to program 8259 with mask/trigger of
                 current mode.
              5. Return EFI_SUCCESS.
**/

EFI_STATUS
EFIAPI
SetMode(
    IN EFI_LEGACY_8259_PROTOCOL *This,
    IN EFI_8259_MODE            Mode,
    IN UINT16                   *Mask       OPTIONAL,
    IN UINT16                   *EdgeLevel  OPTIONAL
)
{
    if (Mode >= Efi8259MaxMode) return EFI_INVALID_PARAMETER;

    gMode = Mode;
    if (Mask) gIrqMask[Mode] = *Mask;
    if (EdgeLevel) gIrqTrigger[Mode] = *EdgeLevel;

    ProgramIrqMaskTrigger();

    return EFI_SUCCESS;
}

/**
    Returns the vector number for the requested IRQ

    @param This   - Legacy8259 protocol object
    @param Irq    - IRQ number for which vector is needed
    @param Vector - Vector value is returned in this pointer


    @retval EFI_INVALID_PARAMETER Invalid IRQ.
    @retval EFI_SUCCESS Get Irq Vector for IRQ.

    @note  Here is the control flow of this function:
              1. If invalid IRQ, return EFI_INVALID_PARAMETER.
              2. If Set *Vector to Irq base + interrupt offset.
              3. Return EFI_SUCCESS.
**/

EFI_STATUS
EFIAPI
GetVector(
    IN EFI_LEGACY_8259_PROTOCOL *This,
    IN EFI_8259_IRQ             Irq,
    OUT UINT8                   *Vector
)
{
    if ((UINT8)Irq >= (UINT8)Efi8259IrqMax) return EFI_INVALID_PARAMETER;
    *Vector = (Irq <= Efi8259Irq7) ? (gMasterBase + (UINT8)Irq) : (gSlaveBase + (UINT8)Irq - 8);

    return EFI_SUCCESS;
}

/**
    Enable the Interrupt controllers to respond in a specific IRQ.

    @param This           - Legacy8259 protocol object
    @param Irq            - IRQ that has to be enabled
    @param LevelTriggered - Trigger mechanism (level or edge) for this
        IRQ


    @retval EFI_SUCCESS Interrupt on the interrupt
        controllers was enabled.
    @retval EFI_INVALID_PARAMETER Interrupt not existent.
        The 8259 master/slave supports
        IRQ 0-15.

    @note  Here is the control flow of this function:
              1. Check if IRQ is valid. If not, return EFI_INVALID_PARAMETER
              2. Clear interrupt mask bit in variable of current mode.
              3. Set/Clear bit of trigger level variable of current mode.
              4. Program mask/trigger.
              5. Return EFI_SUCCESS.
**/

EFI_STATUS
EFIAPI
EnableIrq(
    IN EFI_LEGACY_8259_PROTOCOL *This,
    IN EFI_8259_IRQ             Irq,
    IN BOOLEAN                  LevelTriggered
)
{
    if ((UINT8)Irq > (UINT8)15) return EFI_INVALID_PARAMETER;

    gIrqMask[gMode] &= (UINT16)(~(1 << Irq)); // Clear mask for the Irq.

    gIrqTrigger[gMode] &= (UINT16)(~(1 << Irq)); // Mask Irq to change.

    // Change irq bit, 0 = edge, 1 = level.
    if (LevelTriggered) gIrqTrigger[gMode] |= (1 << Irq);

    ProgramIrqMaskTrigger();

    return EFI_SUCCESS;
}

/**
    Disable the Interrupt controllers to stop responding to
    a specific IRQ.

    @param This - Legacy8259 protocol object
    @param Irq  - IRQ that has to be disabled


    @retval EFI_SUCCESS Interrupt on the interrupt
        controllers was enabled.
    @retval EFI_INVALID_PARAMETER Interrupt not existent.
        The 8259 master/slave supports
        IRQ 0-15.

    @note  Here is the control flow of this function:
              1. Check if IRQ is valid. If not, return EFI_INVALID_PARAMETER
              2. Set interrupt mask bit in variable of current mode.
              3. Program mask/trigger.
              4. Return EFI_SUCCESS.
**/

EFI_STATUS
EFIAPI
DisableIrq(
    IN EFI_LEGACY_8259_PROTOCOL *This,
    IN EFI_8259_IRQ             Irq
)
{
    if ((UINT8)Irq > (UINT8)15) return EFI_INVALID_PARAMETER;

    gIrqMask[gMode] |= (1 << Irq);  // Set mask for the IRQ.

    ProgramIrqMaskTrigger();

    return EFI_SUCCESS;
}

/**
    Get IRQ vector asigned to PCI card.

    @param This      - Pointer to this object
    @param PciHandle - PCI handle for this device
    @param Vector    - Interrupt vector this device


    @retval EFI_SUCCESS Vector returned.
    @retval EFI_INVALID_PARAMETER Invalid PciHandle.

    @note  Here is the control flow of this function:
              1. Get Handle of PciIo installed on PciHandle.
              2. If PciIo not installed, return EFI_INVALID_DEVICE.
              3. Set *vector to Irq vector programmed into card.
              4. Return EFI_SUCCESS.
**/

EFI_STATUS
EFIAPI
GetInterruptLine(
    IN EFI_LEGACY_8259_PROTOCOL *This,
    IN EFI_HANDLE               PciHandle,
    OUT UINT8                   *Vector
)
{
    EFI_STATUS              Status;
    EFI_PCI_IO_PROTOCOL     *PciIo;

    Status = pBS->HandleProtocol( PciHandle, \
                                  &gEfiPciIoProtocolGuid, \
                                  (VOID **)&PciIo );
    if (EFI_ERROR(Status)) return EFI_INVALID_PARAMETER;

    // Read vector from card.
    PciIo->Pci.Read( PciIo, \
                     EfiPciIoWidthUint8, \
                     PCI_INTLINE, \
                     1, \
                     Vector );

    return EFI_SUCCESS;
}

/**
    Send end of interrupt command to interrupt controller(s).

    @param This - Pointer to this object
    @param Irq  - IRQ number for this EOI has to be sent


    @retval EFI_SUCCESS EOI command sent to controller(s)
    @retval EFI_INVALID_PARAMETER Interrupt not existent. The 8259
        master/slave supports IRQ 0-15.

    @note  Here is the control flow of this function:
              1. Check if IRQ is valid. If not, return EFI_INVALID_PARAMETER
              2. If Irq >= 8, then Send EOI to slave controller.
              3. Send EOI to master controller. (This is for both master /
                 slave IRQs)
              4. Return EFI_SUCCESS.
**/

EFI_STATUS
EFIAPI
EndOfInterrupt(
    IN EFI_LEGACY_8259_PROTOCOL     *This,
    IN EFI_8259_IRQ                 Irq
)
{
    if (Irq > 15) return EFI_INVALID_PARAMETER;

    if (Irq >= 8) {                     // If Slave, send EOI to slave first.
        // Send Slave EOI
        IoWrite8 (LEGACY_8259_CONTROL_REGISTER_SLAVE, EOI_COMMAND);
    }
    // Send Master EOI
    IoWrite8 (LEGACY_8259_CONTROL_REGISTER_MASTER, EOI_COMMAND);

    return EFI_SUCCESS;
}

/**
    Initialize 8259 Interrupt Controller.
    
    @param ImageHandle - Image handle for this driver    

    @retval EFI_SUCCESS The legacy 8259 Protocols were
        installed.
    @retval EFI_ALREADY_STARTED The legacy 8259 Protocol was passed
        in that is already present in the
        handle database.
    @retval EFI_OUT_OF_RESOURCES There was not enought memory in
        pool to install all the protocols.

    @note  Here is the control flow of this function:
              1. Initialize the Cpu setting vector bases.
              2. Set Cpu Mode, mask, and trigger level.
              3. Install Legacy 8259 Interface.
**/

EFI_STATUS Initialize8259 (
    IN EFI_HANDLE        ImageHandle
    )
{
    EFI_STATUS  Status;
    UINT16      Mask = 0xffff;      // Mask all interrupts.
    UINT16      EdgeLevel = 0x00;   // Set all edge.
    BOOLEAN     IntState = CPULib_GetInterruptState();

    CPULib_DisableInterrupt();

    // Set the protected mode vectors for MASTER and SLAVE PICs
    SetVectorBase (0, MASTER_INTERRUPT_BASE, SLAVE_INTERRUPT_BASE);
    SetMode (0, Efi8259ProtectedMode, &Mask, &EdgeLevel);

    // Install the Legacy8259Protocol
    Status = pBS->InstallProtocolInterface(
                    &ImageHandle,
                    &gEfiLegacy8259ProtocolGuid,
                    EFI_NATIVE_INTERFACE,
                    &gLegacy8259Protocol
                    );
    ASSERT_EFI_ERROR (Status);

    if (IntState) CPULib_EnableInterrupt();

    return Status;
}
#endif

/**
  Retrieves the image handle of the platform override driver for onboard Raid controller in the system.

  @param  This                  A pointer to the EFI_PLATFORM_DRIVER_OVERRIDE_
                                PROTOCOL instance.
  @param  ControllerHandle      The device handle of the controller to check if a driver override
                                exists.
  @param  DriverImageHandle     On input, a pointer to the previous driver image handle returned
                                by GetDriver(). On output, a pointer to the next driver
                                image handle.

  @retval EFI_SUCCESS           The driver override for ControllerHandle was returned in
                                DriverImageHandle.
  @retval EFI_NOT_FOUND         A driver override for ControllerHandle was not found.
  @retval EFI_INVALID_PARAMETER The handle specified by ControllerHandle is NULL.
  @retval EFI_INVALID_PARAMETER DriverImageHandle is not a handle that was returned on a
                                previous call to GetDriver().

**/
EFI_STATUS
EFIAPI
RaidGetDriver(
    IN EFI_PLATFORM_DRIVER_OVERRIDE_PROTOCOL *This,
    IN EFI_HANDLE                            ControllerHandle,
    IN OUT EFI_HANDLE                        *DriverImageHandle
)
{
    UINTN                       HandleCount;
    EFI_HANDLE                  *HandleBuffer = NULL;
    UINTN                       Index;
    EFI_LOADED_IMAGE_PROTOCOL   *LoadedImage;
    EFI_DRIVER_BINDING_PROTOCOL *DriverBindingProtocol=NULL;
    static UINT8                GuidCount = 0;
    EFI_STATUS                  Status;
    EFI_PCI_IO_PROTOCOL         *PciIo;
    UINTN                       PciSeg;
    UINTN                       PciBus;
    UINTN                       PciDev;
    UINTN                       PciFun;
    PCI_STD_DEVICE              Pci;
    EFI_DEVICE_PATH_PROTOCOL    *DevicePath;
    EFI_DEVICE_PATH_PROTOCOL    *RootbridgeDevPath;
    EFI_HANDLE                  RootbridgeHandle;
    UINTN                       RootbridgeDevPathLength;
    BOOLEAN                     IsPegBridgeDevice = FALSE;

    //
    // Validate the the Input parameters
    //
    if (This == NULL || DriverImageHandle == NULL || ControllerHandle == NULL) {
        return EFI_INVALID_PARAMETER;
    }

    Status = pBS->HandleProtocol(ControllerHandle, &gEfiPciIoProtocolGuid, (VOID **)&PciIo);
    
    if (EFI_ERROR(Status)) {
        return EFI_NOT_FOUND;
    }
    
    // Get PCI Device Bus/Device/Function Numbers
    Status = PciIo->GetLocation(PciIo, &PciSeg, &PciBus, &PciDev, &PciFun);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) {
        return EFI_NOT_FOUND;
    }
    
    Status = PciIo->Pci.Read(
                            PciIo,
                            EfiPciIoWidthUint32,
                            0,
                            sizeof(Pci) / sizeof(UINT32),
                            &Pci
                            );
    // Check for Onboard Raid controller and if's it's onboard install the Guid on that Handle.
    if (EFI_ERROR(Status)) {
        return EFI_NOT_FOUND;
    }
    if (Pci.Header.VendorId != V_PCH_INTEL_VENDOR_ID) {
        return EFI_NOT_FOUND;
    }
    if ( (Pci.Header.ClassCode[1] != PCI_CL_MASS_STOR_SCL_RAID) && (Pci.Header.ClassCode[1] != PCI_CLASS_MASS_STORAGE_SOLID_STATE) ) {
        return EFI_NOT_FOUND;
    }
    if (Pci.Header.ClassCode[1] == PCI_CL_MASS_STOR_SCL_RAID) {
        if ((PciBus != SB_SATA_BUS) || (PciDev != SB_SATA_DEV) || (PciFun != SB_SATA_FUN))
            return EFI_NOT_FOUND;
    }
    if (Pci.Header.ClassCode[1] == PCI_CLASS_MASS_STORAGE_SOLID_STATE) {
        if (gSataRstCpuAttachedStorage) {
            return EFI_NOT_FOUND;
        } else {
            Status = pBS->HandleProtocol (ControllerHandle, &gEfiDevicePathProtocolGuid, (VOID **)&DevicePath);
            if (!EFI_ERROR(Status)) {
                RootbridgeDevPathLength = sizeof(ACPI_HID_DEVICE_PATH) + sizeof(PCI_DEVICE_PATH) + sizeof(EFI_DEVICE_PATH_PROTOCOL);
                while (DPLength(DevicePath) > RootbridgeDevPathLength){
                    DevicePath = DPCut(DevicePath);
                    RootbridgeDevPath = DevicePath;
                    Status = pBS->LocateDevicePath (
                                    &gEfiPciIoProtocolGuid,
                                    &RootbridgeDevPath,
                                    &RootbridgeHandle );
                    if (!EFI_ERROR (Status)){
                        Status = pBS->HandleProtocol (RootbridgeHandle, &gEfiPciIoProtocolGuid, (VOID **)&PciIo);
                        ASSERT_EFI_ERROR(Status);
                        Status = PciIo->GetLocation(PciIo, &PciSeg, &PciBus, &PciDev, &PciFun);
                        ASSERT_EFI_ERROR(Status);
                        for(Index = 0; Index <gPegBridgesListSize; Index++){
                            if((PciBus == gPegBridgesList[Index].Bus) && (PciDev == gPegBridgesList[Index].Dev) && (PciFun == gPegBridgesList[Index].Fun)){
                                IsPegBridgeDevice = TRUE;
                            }
                        }
                    }
                }
            }
            if(!IsPegBridgeDevice){
                return EFI_NOT_FOUND;
            }
        }
    }

    //
    // If already Found all the images,proceed to return the data
    //
    if (!LoadedImageDone) {

        LoadedImageDone = TRUE;

        //
        // Locate all the driver binding protocols
        //
        Status = pBS->LocateHandleBuffer (
                                      ByProtocol,
                                      &gEfiDriverBindingProtocolGuid,
                                      NULL,
                                      &HandleCount,
                                      &HandleBuffer
                                      );

        if (EFI_ERROR(Status)) {
            return Status;
        }

        for (Index = 0; Index < HandleCount; Index++) {

            //
            // Get the Driver Binding Protocol Interface
            //
            Status = pBS->HandleProtocol( HandleBuffer[Index],
                                          &gEfiDriverBindingProtocolGuid,
                                          (VOID **)&DriverBindingProtocol );

            if (EFI_ERROR(Status) || DriverBindingProtocol == NULL) {
                continue;
            }

            //
            // Get the LoadedImage Protocol from ImageHandle
            //
            Status = pBS->HandleProtocol(DriverBindingProtocol->ImageHandle,
                                          &gEfiLoadedImageProtocolGuid,
                                          (VOID **)&LoadedImage);

            if (EFI_ERROR(Status)){
                continue;
            }

            //
            //Compare the File guid with driver's needs to launched first
            //
            if(IsPegBridgeDevice){
                if (guidcmp(&(((MEDIA_FW_VOL_FILEPATH_DEVICE_PATH*)(LoadedImage->FilePath))->FvFileName), \
                    &GuidListCheckForPegNvme[GuidCount]) != 0) {
                    continue;
                }
            } else {
                if (guidcmp(&(((MEDIA_FW_VOL_FILEPATH_DEVICE_PATH*)(LoadedImage->FilePath))->FvFileName), \
                    &GuidListCheckForRaid[GuidCount]) != 0) {
                    continue;
                }
            }
            //
            // Driver Image handle found. Add it in the Array
            //
            ImageHandleArray[GuidCount] = DriverBindingProtocol->ImageHandle;
            GuidCount++;

            //
            // Start from the begining
            //
            Index = (UINTN)-1;

            //
            // Check All the Guid's are found. If found break the loop
            //
            if (GuidCount >= (sizeof(GuidListCheckForRaid) / sizeof(EFI_GUID) -1)) {
                break;
            }

        }

        //
        // Free the HandleBuffer Memory.
        //
        if (HandleBuffer) {
            pBS->FreePool(HandleBuffer);
        }

    }

    if (GuidCount == 0) {
        //
        // Image handle not found
        //
        return EFI_NOT_FOUND;
    }

    //
    //If the *DriverImageHandle is NULL , return the first Imagehandle
    //
    if (*DriverImageHandle == NULL) {
        if (ImageHandleArray[0] != NULL) {
            *DriverImageHandle = ImageHandleArray[0];
            return EFI_SUCCESS;
        }
    } else {
        //
        // If *DriverImageHandle not NULL , return the next Imagehandle
        // from the available image handle list
        //
        for (Index = 0; Index < 4; Index++) {
            if (*DriverImageHandle == ImageHandleArray[Index] && (ImageHandleArray[Index + 1] != NULL)) {
                *DriverImageHandle = ImageHandleArray[Index + 1];
                return EFI_SUCCESS;
            }
            if (*DriverImageHandle == ImageHandleArray[Index] && (ImageHandleArray[Index + 1] == NULL)) {
                ZeroMem (&ImageHandleArray, sizeof (ImageHandleArray));
                LoadedImageDone = FALSE;
                GuidCount = 0;
                return EFI_NOT_FOUND;
            }
        }
    }

    //
    // No more Image handle found to handle the controller.
    //
    return EFI_INVALID_PARAMETER;
}

/**
  Retrieves the device path of the platform override driver for Onboard Raid controller in the system.

  @param  This                  A pointer to the EFI_PLATFORM_DRIVER_OVERRIDE_PROTOCOL instance.
  @param  ControllerHandle      The device handle of the controller to check if a driver override
                                exists.
  @param  DriverImagePath       On input, a pointer to the previous driver device path returned by
                                GetDriverPath(). On output, a pointer to the next driver
                                device path. Passing in a pointer to NULL will return the first
                                driver device path for ControllerHandle.

  @retval EFI_SUCCESS           The driver override for ControllerHandle was returned in
                                DriverImageHandle.
  @retval EFI_UNSUPPORTED       The operation is not supported.
  @retval EFI_NOT_FOUND         A driver override for ControllerHandle was not found.
  @retval EFI_INVALID_PARAMETER The handle specified by ControllerHandle is NULL.
  @retval EFI_INVALID_PARAMETER DriverImagePath is not a device path that was returned on a
                                previous call to GetDriverPath().

**/

EFI_STATUS
EFIAPI
RaidGetDriverPath(
    IN EFI_PLATFORM_DRIVER_OVERRIDE_PROTOCOL *This,
    IN EFI_HANDLE                            ControllerHandle,
    IN OUT EFI_DEVICE_PATH_PROTOCOL          **DriverImagePath
)
{
    return EFI_UNSUPPORTED;
}

/**
  Used to associate a driver image handle with a device path that was returned on a prior call to the
  GetDriverPath() service. This driver image handle will then be available through the
  GetDriver() service.

  @param  This                  A pointer to the EFI_PLATFORM_DRIVER_OVERRIDE_
                                PROTOCOL instance.
  @param  ControllerHandle      The device handle of the controller.
  @param  DriverImagePath       A pointer to the driver device path that was returned in a prior
                                call to GetDriverPath().
  @param  DriverImageHandle     The driver image handle that was returned by LoadImage()
                                when the driver specified by DriverImagePath was loaded
                                into memory.

  @retval EFI_SUCCESS           The association between DriverImagePath and
                                DriverImageHandle was established for the controller specified
                                by ControllerHandle.
  @retval EFI_UNSUPPORTED       The operation is not supported.
  @retval EFI_NOT_FOUND         DriverImagePath is not a device path that was returned on a prior
                                call to GetDriverPath() for the controller specified by
                                ControllerHandle.
  @retval EFI_INVALID_PARAMETER ControllerHandle is NULL.
  @retval EFI_INVALID_PARAMETER DriverImagePath is not a valid device path.
  @retval EFI_INVALID_PARAMETER DriverImageHandle is not a valid image handle.

**/

EFI_STATUS
EFIAPI
RaidDriverLoaded(
    IN EFI_PLATFORM_DRIVER_OVERRIDE_PROTOCOL *This,
    IN EFI_HANDLE                            ControllerHandle,
    IN EFI_DEVICE_PATH_PROTOCOL              *DriverImagePath,
    IN EFI_HANDLE                            DriverImageHandle
)
{
    return EFI_UNSUPPORTED;
}

/**
    Update the TRAD(PCH-H) ot ULT(PCH-LP) DSDT table

    @param DsdtTable   - The table points to DSDT table.

    @retval VOID

**/
VOID
RpFunctionSwapDsdtUpdate (
  IN EFI_ACPI_SDT_HEADER   *DsdtPtr
  )
{
  EFI_STATUS  Status;
  UINT8       PchMaxPciePortNum;
  UINT8       Index;
  UINTN       RpDev;
  UINTN       RpFun;
  UINT8       RPFN[PCH_MAX_PCIE_ROOT_PORTS];
  UINT32      PcieDeviceName[PCH_MAX_PCIE_ROOT_PORTS];
  UINT8       AslRpNum;
  UINT8       UpdateNum;
  UINT8       *CurrPtr;
  UINT8       *DsdtPointer;
  UINT32      *Signature;

  //
  // Update ASL PCIE port address according to root port device and function
  //
  PchMaxPciePortNum = GetPchMaxPciePortNum();

  for (Index = 0; Index < PchMaxPciePortNum; Index++) {
    Status = GetPchPcieRpDevFun (Index, &RpDev, &RpFun);
    ASSERT_EFI_ERROR (Status);

    // Root port physical number. (0-based)
    RPFN[Index] = (UINT8)RpFun;

    // ASL PCIE port number. (1-based)
    AslRpNum = Index + 1;
    PcieDeviceName[Index] = EFI_SIGNATURE_32 ('R', 'P', '0', '0') | (EFI_SIGNATURE_16 ((AslRpNum / 10), (AslRpNum % 10)) << 16);
  }

  UpdateNum = 0;

  CurrPtr = (UINT8 *) DsdtPtr;
  for (DsdtPointer = CurrPtr;
       DsdtPointer < (CurrPtr + ((EFI_ACPI_COMMON_HEADER *) CurrPtr)->Length);
       DsdtPointer++)
  {
    Signature = (UINT32 *) DsdtPointer;

    // Compare Signature with ASL PCIE port number.
    for (Index = 0; Index < PchMaxPciePortNum; Index++) {
      if (*Signature == PcieDeviceName[Index]) {
        DsdtPointer = DsdtPointer + 5;
        Signature = (UINT32 *) DsdtPointer;
        if (*Signature == EFI_SIGNATURE_32 ('_', 'A', 'D', 'R')) {
          DsdtPointer = DsdtPointer + 5;
          *DsdtPointer = RPFN[Index];
          DEBUG((DEBUG_INFO, "SB: Update ASL PCIE port address to 0x%x for RP%02d\n", *(UINT32 *) DsdtPointer, (Index + 1)));

          UpdateNum++;
          break;
        }
      }
    }

    if (UpdateNum >= PchMaxPciePortNum) {
      break;
    }
  }

  if (UpdateNum < PchMaxPciePortNum) {
    DEBUG((DEBUG_ERROR, "SB: the number of PCIE devices in Sb.sdl is %d that does not match with the max Pcie port number.\n", UpdateNum));
    ASSERT (FALSE);
  }
}

/**
    This function can initialize any SB registers before legacy
    OS booting.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/

VOID
EFIAPI
InitSbRegsBeforeLegacyBoot(
    IN EFI_EVENT        Event,
    IN VOID             *Context
)
{
    UpdateRcNhltAcpiData ();

    if (PcdGetBool(PcdAmiOemUsbPerPortDisableSupport) == TRUE) {
        USBPerPortDisableCallback(Event, Context);
    }

    pBS->CloseEvent(Event);
}

/**
    This function can initialize any SB registers before Exit
    Boot Services.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/
VOID
EFIAPI
SbInExitBootServices (
  IN EFI_EVENT    Event,
  IN VOID         *Context
  )
{
#if defined CMOS_CONTROL_TRACEHUB_MESSAGE && CMOS_CONTROL_TRACEHUB_MESSAGE == 1
    WriteCmos (TRACE_HUB_ENABLE_REG, 0);
#endif

    UpdateRcNhltAcpiData ();

    pBS->CloseEvent (Event);
}

VOID InitVariable (VOID)
{
    EFI_STATUS                  Status;
    EFI_GUID                    SbWarmResetGuid = SB_WARM_RESET_GUID;
    CHAR16                      SbWarmResetVar[] = SB_WARM_RESET_VARIABLE;
    UINT32                      SbWarmResetFlag = 0;
    UINTN                       VarSize = sizeof(SbWarmResetFlag);
    static EFI_GUID             guidHob = HOB_LIST_GUID;
    EFI_HOB_HANDOFF_INFO_TABLE  *pHit;

    Status = pRS->GetVariable( SbWarmResetVar, \
                               &SbWarmResetGuid, \
                               NULL, \
                               &VarSize, \
                               &SbWarmResetFlag );
    if (EFI_ERROR(Status)) {
        SbWarmResetFlag = 0;
        pRS->SetVariable( SbWarmResetVar, \
                                   &SbWarmResetGuid, \
                                   EFI_VARIABLE_NON_VOLATILE | \
                                   EFI_VARIABLE_BOOTSERVICE_ACCESS | \
                                   EFI_VARIABLE_RUNTIME_ACCESS, \
                                   VarSize, \
                                   &SbWarmResetFlag );

    } else if (SbWarmResetFlag == SB_WARM_RESET_TAG) {
        SbWarmResetFlag = 0;
        Status = pRS->SetVariable( SbWarmResetVar, \
                                   &SbWarmResetGuid, \
                                   EFI_VARIABLE_NON_VOLATILE | \
                                   EFI_VARIABLE_BOOTSERVICE_ACCESS | \
                                   EFI_VARIABLE_RUNTIME_ACCESS, \
                                   VarSize, \
                                   &SbWarmResetFlag );

        if (EFI_ERROR(Status)) {
            DEBUG((DEBUG_ERROR, "SetVariable SbWarmResetVar fails, Status : %r\n", Status));
        }
        
        if(CheckFmpCapsuleHobExist())
            return;
        
        //Get Boot Mode
        pHit = GetEfiConfigurationTable(pST, &guidHob);
        if (pHit && (pHit->BootMode != BOOT_ON_FLASH_UPDATE)) {
            // Reset if boot mode is not BOOT_ON_FLASH_UPDATE
            // and SbWarmResetFlag is SB_WARM_RESET_TAG.
            pRS->ResetSystem(EfiResetCold, EFI_SUCCESS, 0, NULL);
        }
    }
}

#if defined(LSIPCIEDEVICE_SUPPORT) && LSIPCIEDEVICE_SUPPORT == 1
/**
    StoreLSI All Device Path event when system is in ready-to-boot phase.

    @param [in]  EFI_EVENT
    @param [in]  VOID
    @retval None.

**/
VOID
EFIAPI
StoreLSIDevicePath(
    IN EFI_EVENT    Event,
    IN VOID         *Context
)
{
	EFI_STATUS               Status;
	UINT32                 	 Attributes;
	UINT32                 	 PathData = 0;
	UINTN                  	 DataSize = sizeof(UINT32);
	UINTN                  	 AddrTotalSize;
	UINT32                   *AddrPointer = NULL;
	UINT32 i;
	if(*(PciPcieAddr) != 0x0){
		AddrTotalSize = ((LSIDeviceLength + 1) * sizeof(UINT32));
		Status = pBS->AllocatePool (EfiReservedMemoryType, AddrTotalSize, (VOID**)&AddrPointer);
		ASSERT_EFI_ERROR(Status);

		MemSet(AddrPointer, AddrTotalSize, 0);
		MemCpy(AddrPointer, PciPcieAddr, AddrTotalSize);

		*(AddrPointer + LSIDeviceLength) = 0xFF; // Use to judge if this is final information.
		
		PathData = (UINT32) AddrPointer;
		Attributes = EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS;
		Status = pRS->SetVariable(L"LSIDevice", &gAmiLSIPathGuid, Attributes, DataSize, &PathData);
		ASSERT_EFI_ERROR(Status);
        	for(i = 0x0; i < LSIDeviceLength ; i++){
        		DEBUG((-1, "AddrPointer[%x] : %x\n",i, *(AddrPointer + i)));
        	}
	}
	// Free memory used
	pBS->FreePool(PciPcieAddr);

	// Kill the Event
	pBS->CloseEvent(LSIDeviceEvent);
	pBS->CloseEvent(Event);
}
#endif

#if defined(LSIPCIEDEVICE_SUPPORT) && LSIPCIEDEVICE_SUPPORT == 1
/**
    This callback function is called when a PCI I/O Protocol is
    installed.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval EFI_SUCCESS
**/
VOID
EFIAPI
GetStorageLSIAllDevicePath(
    IN EFI_EVENT                    Event,
    IN VOID                         *Context
)
{
	EFI_STATUS                  Status;
	EFI_HANDLE                  Handle;
	UINTN                       BufferSize = 20 * sizeof(EFI_HANDLE);
	UINT32                      Count = 0x1;
	UINTN                       PciSeg, PciBus, PciDev, PciFun;
	EFI_PCI_IO_PROTOCOL         *PciIo;
	UINT16					    VendorId;
	EFI_DEVICE_PATH_PROTOCOL    *DevicePath;
	EFI_DEVICE_PATH_PROTOCOL    *CurrentDevPath;
	UINTN                       RootbridgeDevPathLength;

	Status = pBS->LocateHandle( ByRegisterNotify, \
			NULL, \
			gLSINotifyReg, \
			&BufferSize, \
			&Handle );
	ASSERT_EFI_ERROR(Status);
	if (EFI_ERROR(Status)) return;
	//
	// Locate PciIo protocol installed on Handle
	//
	Status = pBS->HandleProtocol( Handle, &gEfiPciIoProtocolGuid, (VOID **)&PciIo );
	ASSERT_EFI_ERROR(Status);
	if (EFI_ERROR(Status)) return;

	// Get PCI Device Bus/Device/Function Numbers
	Status = PciIo->GetLocation( PciIo, &PciSeg, &PciBus, &PciDev, &PciFun );
	ASSERT_EFI_ERROR(Status);
	if (EFI_ERROR(Status)) return;

	if (PciBus != 0){
		DEBUG((-1, "Current Device SegNum :  %x, BusNum :  %x, DevNum :  %x, FunNum :  %x\n",PciSeg, PciBus, PciDev, PciFun));

		//Check if it is LSI's VendorID 0x1000
		Status = PciIo->Pci.Read(PciIo, EfiPciIoWidthUint16, 0, 1, &VendorId);
		if ((!EFI_ERROR(Status)) && (VendorId == LSI_VENDOR_ID)){

			// PciPcieAddr Structure for one LSI Device :  (_1_) (_2_) ... (_N_)
			// (1) Device Path Length
			// (2) LSI Device (Bus/Dev/Fun)
			//   :
			// (N) Parent Bridge (Bus/Dev/Fun)
			*(PciPcieAddr + (LSIDeviceLength +Count)) =(UINT32) ((PciBus << 16) + (PciDev << 8) + PciFun);

			Status = pBS->HandleProtocol (Handle, &gEfiDevicePathProtocolGuid, (VOID **)&DevicePath);

			//Find handle of the second bridge or more bridge from Device Path and Get its path (Bus Dev Fun)
			RootbridgeDevPathLength = sizeof(ACPI_HID_DEVICE_PATH) + sizeof(PCI_DEVICE_PATH) + sizeof(EFI_DEVICE_PATH_PROTOCOL);
			while (DPLength(DevicePath) > RootbridgeDevPathLength)
			{
				DevicePath = DPCut(DevicePath);
				CurrentDevPath = DevicePath;

				Status = pBS->LocateDevicePath (
					&gEfiPciIoProtocolGuid,
					&CurrentDevPath,
					&Handle );
				if (!EFI_ERROR (Status)){
					Count++;
					Status = pBS->HandleProtocol (Handle, &gEfiPciIoProtocolGuid, (VOID**)&PciIo);
					ASSERT_EFI_ERROR(Status);
					Status = PciIo->GetLocation(PciIo, &PciSeg, &PciBus, &PciDev, &PciFun);
					ASSERT_EFI_ERROR(Status);
					DEBUG((-1, "%xth BusNum : %x DevNum : %x FunNum : %x\n", (Count-1), PciBus, PciDev, PciFun));
					*(PciPcieAddr + (LSIDeviceLength + Count)) =(UINT32) ((PciBus << 16) + (PciDev << 8) + PciFun);
					DEBUG((-1, "PciPcieAddr[%x] : %x\n", Count, *(PciPcieAddr + (LSIDeviceLength + Count))));
				}
			}
			*(PciPcieAddr + LSIDeviceLength) = ++Count;
			DEBUG((-1, "LSIDeviceLength : %x Count : %x\n", LSIDeviceLength, Count));
			LSIDeviceLength = LSIDeviceLength + *(PciPcieAddr + LSIDeviceLength);
			DEBUG((-1, "Total LSIDeviceLength : %x\n", LSIDeviceLength));
		}
	}
}
#endif

/**
    This function is the entry point for this DXE. This function
    initializes the chipset SB

    @param ImageHandle Image handle
    @param SystemTable Pointer to the system table

    @retval Return Status based on errors that occurred while waiting for
        time to expire.

**/
EFI_STATUS EFIAPI SbDxeInit(
    IN EFI_HANDLE           ImageHandle,
    IN EFI_SYSTEM_TABLE     *SystemTable )
{
    EFI_STATUS              Status;
    EFI_EVENT               Event;
    EFI_EVENT               SbExitBootServicesEvent;
    EFI_EVENT               EndOfDxeEvent;
    EFI_EVENT               BeforeBootEvent;
#if CSM_SUPPORT
    EFI_EVENT               LegacyBootEvent;
#endif
    EFI_EVENT               ReadyToBoot;
    EFI_HANDLE              Handle;
    EFI_PHYSICAL_ADDRESS    Address;
    UINTN                   Pages;
    VOID                    *Registration = NULL;
#if HOTPLUG_SUPPORT
    PCI_HOST_BRG_DATA       *hb = NULL;
#endif
#if defined(LSIPCIEDEVICE_SUPPORT) && LSIPCIEDEVICE_SUPPORT == 1
    UINTN                   PciPcieAddrSize;
#endif
#if defined AMIUSB_SUPPORT && AMIUSB_SUPPORT == 1
    EFI_EVENT               EvtUsbProtocol;
    VOID                    *RegUsbProtocol;
#endif
    AMI_CSP_GLOBALNVS_AREA_PROTOCOL     *AmiCspGlobalNvsAreaProtocol;

    InitAmiLib(ImageHandle, SystemTable);

    PROGRESS_CODE (DXE_SB_INIT);

#if defined RESERVE_SBWARMRESETVAR && RESERVE_SBWARMRESETVAR == 1
    InitVariable();
#else
    ClearWarmResetFlag ();
#endif

    Status = pBS->LocateProtocol (
                    &gEfiS3SaveStateProtocolGuid,
                    NULL,
                    (VOID **)&gBootScript 
                    );
    ReportSBDxeError(Status);

#if defined SB_8259_PROTOCOL_SUPPORT && SB_8259_PROTOCOL_SUPPORT == 1
    // Install 8259 services
    Initialize8259 (ImageHandle);
#endif

#if defined SB_WATCHDOG_TIMER_PROTOCOL_SUPPORT && SB_WATCHDOG_TIMER_PROTOCOL_SUPPORT == 1
    // Install watchdog timer services
    WatchdogInit(ImageHandle, SystemTable);
#endif

#if defined HPET_PROTOCOL_SUPPORT && HPET_PROTOCOL_SUPPORT == 1
    TimerInit ();
#endif

    //
    // Enable or Disable the Devices depending upon the Setup.
    //
    PROGRESS_CODE (DXE_SB_DEVICES_INIT);

    ConfigPciDevices ();

    CreateSbAcpiComponent();

#if RaidDriver_SUPPORT
    InstallPchSataUefiDriver();
#endif

#if (defined(AHCI_SUPPORT) && (AHCI_SUPPORT != 0))
    Status = InstallAhciPlatformPolicy();
    ReportSBDxeError(Status);
#endif

#if FORCE_USER_TO_SETUP_IF_CMOS_BAD
    ForceSetupIfCmosBad();
#endif

#if HOTPLUG_SUPPORT
    Status = HpcInstallHpProtocol (hb);
    ReportSBDxeError(Status);
#endif

    // Set NotifyTpl to TPL_NOTIFY to run callback ASAP.
    EfiCreateProtocolNotifyEvent (
      &gEfiPciEnumerationCompleteProtocolGuid,
      TPL_NOTIFY,
      SbPciEnumerationCompleteCallback,
      NULL,
      &Registration
      );

    Status = RegisterProtocolCallback (
               &gEfiPciIoProtocolGuid,
               SbInitAfterDeviceInstall,
               NULL,
               &Event,
               &gSbInitNotifyReg
               );
    ReportSBDxeError( Status );

    Status = RegisterProtocolCallback (
               &gOpromStartEndProtocolGuid,
               SbCheckOprom,
               NULL,
               &Event,
               &gCsmOpromReg
               );
    ReportSBDxeError( Status );

    Status = RegisterProtocolCallback (
               &gAmiTseNVRAMUpdateGuid,
               SbSetupNvramUpdatedCallback,
               NULL,
               &Event,
               &gSbSetupNvramUpdatedReg
               );
    ReportSBDxeError( Status );

#if defined AMIUSB_SUPPORT && AMIUSB_SUPPORT == 1
    Status = RegisterProtocolCallback (
               &gEfiUsbProtocolGuid,
               SbUsbProtocolCallback,
               NULL,
               &EvtUsbProtocol,
               &RegUsbProtocol
               );
    ReportSBDxeError(Status);
    if (!EFI_ERROR(Status)) {
        pBS->SignalEvent(EvtUsbProtocol);
    }
#endif

    ///
    /// Install SB Global NVS protocol
    ///
    DEBUG ((DEBUG_INFO, "SbDxeInit:: Install SB GNVS protocol\n")); 
    Pages = EFI_SIZE_TO_PAGES (sizeof (SB_NVS_AREA));
    Address = 0xffffffff; // allocate address below 4G.

    Status  = pBS->AllocatePages (
                     AllocateMaxAddress,
                     EfiACPIMemoryNVS,
                     Pages,
                     &Address
                     );
    ASSERT_EFI_ERROR (Status);
    gSbNvsAreaProtocol.Area = (VOID *) (UINTN) Address;
    SetMem (gSbNvsAreaProtocol.Area, sizeof (SB_NVS_AREA), 0);

    Handle = NULL;
    Status = pBS->InstallMultipleProtocolInterfaces (
                    &Handle,
                    &gAmiSbNvsAreaProtocolGuid,
                    &gSbNvsAreaProtocol,
                    NULL
                    );
    ASSERT_EFI_ERROR (Status);

    Status = pBS->CreateEventEx (
                    EVT_NOTIFY_SIGNAL,
                    TPL_CALLBACK,
                    SbInitEndOfDxe,
                    NULL,
                    &gEfiEndOfDxeEventGroupGuid,
                    &EndOfDxeEvent
                    );
    ReportSBDxeError(Status);

    Status = CreateReadyToBootEvent(
               TPL_NOTIFY,
               InitSbRegsBeforeBoot,
               NULL,
               &BeforeBootEvent
               );
    ReportSBDxeError(Status);

#if CSM_SUPPORT
    Status = CreateLegacyBootEvent (
               TPL_CALLBACK,
               InitSbRegsBeforeLegacyBoot,
               NULL,
               &LegacyBootEvent
               );
    ReportSBDxeError(Status);
#endif

    Status = pBS->CreateEvent (
                    EVT_SIGNAL_EXIT_BOOT_SERVICES,
                    TPL_CALLBACK,
                    SbInExitBootServices,
                    NULL,
                    &SbExitBootServicesEvent
                    );
    ReportSBDxeError(Status);

    if (PcdGetBool(PcdAmiOemUsbPerPortDisableSupport) == TRUE) {
        Status = EfiCreateEventReadyToBootEx(
                   TPL_NOTIFY,
                   USBPerPortDisableCallback,
                   NULL, 
                   &ReadyToBoot);
        ReportSBDxeError(Status);
    }

    Status = RegisterProtocolCallback(
               &gPlatformNvsAreaProtocolGuid,
               UpdateGlobalNvsAreaCallback,
               NULL,
               &Event,
               &Registration
               );
    ReportSBDxeError(Status);

#if defined(LSIPCIEDEVICE_SUPPORT) && LSIPCIEDEVICE_SUPPORT == 1
    PciPcieAddrSize = 100 * sizeof(UINT32);
    Status = pBS->AllocatePool(EfiReservedMemoryType, PciPcieAddrSize,  (VOID **)&PciPcieAddr);
    ReportSBDxeError(Status);

    if (EFI_ERROR(Status)) {
        return Status;
    }
    MemSet(PciPcieAddr, PciPcieAddrSize, 0);

    RegisterProtocolCallback(
		    &gEfiPciIoProtocolGuid,
		    GetStorageLSIAllDevicePath,
		    NULL, &LSIDeviceEvent, &gLSINotifyReg);

    Status = EfiCreateEventReadyToBootEx (
	        TPL_NOTIFY,
	        (EFI_EVENT_NOTIFY)StoreLSIDevicePath,
	        NULL,
	        &Event);
	ReportSBDxeError(Status);
#endif
    
    Status = pBS->LocateProtocol(
                    &gAmiCspGlobalNvsAreaProtocolGuid,
                    NULL,
                    (VOID **)&AmiCspGlobalNvsAreaProtocol
                    );
    if (!EFI_ERROR(Status)) {
        AmiCspGlobalNvsAreaProtocol->Area->NotifyPowerBtn = PcdGet8(AmiPcdCspNvsNtpb);
    } else {
        ReportSBDxeError(Status);
    }

    return EFI_SUCCESS;
}
