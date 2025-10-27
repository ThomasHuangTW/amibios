//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file NbDxe.c
    This file contains code for North Bridge initialization
    in the DXE stage

**/

//----------------------------------------------------------------------------
// Include(s)
//----------------------------------------------------------------------------
#include "NbDxe.h"
#include <Library/MemoryAllocationLib.h>
#include <AmiPchBdfAssignment.h>

//----------------------------------------------------------------------------
// Constant, Macro and Type Definition(s)
//----------------------------------------------------------------------------
// Constant Definition(s)

// Macro Definition(s)

// Type Definition(s)

//----------------------------------------------------------------------------
// Variable and External Declaration(s)
//----------------------------------------------------------------------------
// Variable Declaration(s)
#if NB_PCIE_ERROR_LOG_SUPPORT
static SETUP_DATA               gSetupData = {0};
#endif // NB_PCIE_ERROR_LOG_SUPPORT
EFI_S3_SAVE_STATE_PROTOCOL      *gBootScript = NULL;
EFI_EVENT                       gEvent;
VOID                            *gAmiConOutStartedProtocolReg = NULL;
VOID                            *gInterface = NULL;
VOID                            *gNbVariableToLockReg = NULL;
NB_PLATFORM_DATA                NbPlatformData = {0};
EDKII_VARIABLE_LOCK_PROTOCOL    *gVariableLockProtocol = NULL;
#if defined AMIUSB_SUPPORT && AMIUSB_SUPPORT == 1
EFI_EVENT                       gEvtUsbHcMemRecordProtocol  = NULL;
VOID                            *gRegUsbHcMemRecordProtocol = NULL;
EFI_GUID 						gAmiUsbHcMemRecordProtocolGuid = AMI_USB_HC_MEM_RECORD_PROTOCOL_GUID;
#endif
BOOLEAN                         gAmiUpdateRmrrUsbAddressFlag = FALSE;
// GUID Definition(s)
EFI_GUID gSetupGuid                         = SETUP_GUID;

//----------------------------------------------------------------------------
//THIS TABLE MUST BE FILLED WITH RESOURCE REGIONS DECODED BY THE NB FOR ITSELF
//!!! NOTE :Use Attributes field == -1 to mark an IO Space Resource.
//          you must provide valid attributes for Memory Mapped IO regions.
//----------------------------------------------------------------------------

CSP_RES_ITEM gNbCspResTable[] = {
//--------------------------------------------------------------------------------
// UINT64 ResBase | UINTN ResLength | GCD_MEMORY_TYPE ResType | UINT64 Attributes
//--------------------------------------------------------------------------------
#ifdef AMI_PCIE_DYNAMIC_SUPPORT_FLAG
//Add PCI Express region
{ 0xC0000000, 0x10000000, EfiGcdMemoryTypeMemoryMappedIo , (EFI_MEMORY_UC | EFI_MEMORY_RUNTIME) },
#else
0
#endif
};

UINTN   gNbCspResCount = sizeof(gNbCspResTable) / sizeof(CSP_RES_ITEM);

DEVICES_AFTER_PCIIO gDevicesTable[] = {
    { PCIEBRN_BUS, PCIEBRN_DEV,     PCIEBRN_FUN,     NULL },
    { PCIEBRN_BUS, PCIEBRN_DEV,     PCIEBRN_FUN1,    NULL },
    { PCIEBRN_BUS, PCIEBRN_DEV,     PCIEBRN_FUN2,    NULL },
    { PCIEBRN_BUS, SA_PEG6_DEV_NUM, SA_PEG6_FUN_NUM, NULL }
};

UINTN gDevicesTableCount = sizeof(gDevicesTable) / sizeof(DEVICES_AFTER_PCIIO);
// Protocol Definition(s)

// External Declaration(s)

// Function Definition(s)
VOID
AmiUpdateRmrrUsbAddress(
    EFI_PHYSICAL_ADDRESS    RmrrUsbBaseBaseAddress,
    EFI_PHYSICAL_ADDRESS    RmrrUsbBaseLimitAddress
);

//----------------------------------------------------------------------------

#if defined AMIUSB_SUPPORT && AMIUSB_SUPPORT == 1
/**
    This callback function is called after USB HcMemRecord Protocol is
    installed.

    @param Event   - Event of callback
    @param Context - Context of callback.

    @retval VOID
**/

VOID
EFIAPI
NbUsbHcMemRecordCallback(
    IN EFI_EVENT                    Event,
    IN VOID                         *Context)
{
    EFI_STATUS                          Status;
    UINTN                               BufferSize = sizeof(EFI_HANDLE);
    EFI_HANDLE                          Handle;
    EFI_PCI_IO_PROTOCOL                 *PciIo;
    UINTN                               PciSeg;
    UINTN                               PciBus;
    UINTN                               PciDev;
    UINTN                               PciFun;
    AMI_USB_HC_MEM_RECORD_PROTOCOL      *AmiUsbHcMemRecordProtocol;

    DEBUG((DEBUG_INFO, "NBDXE: NbUsbHcMemRecordCallback\n"));

    Status = pBS->LocateHandle (ByRegisterNotify,
                                NULL,
                                gRegUsbHcMemRecordProtocol,
                                &BufferSize,
                                &Handle);
    if (EFI_ERROR(Status)) {
      DEBUG((DEBUG_WARN, "NBDXE: No handle for Ami UsbHcMemRecord Protocol\n"));
      return;
    }

    Status = pBS->HandleProtocol (Handle, &gEfiPciIoProtocolGuid, (VOID **)&PciIo);
    ASSERT_EFI_ERROR(Status);

    Status = PciIo->GetLocation (PciIo, &PciSeg, &PciBus, &PciDev, &PciFun);
    ASSERT_EFI_ERROR(Status);

    if ((PciBus == 0) && (PciDev == PCI_DEVICE_NUMBER_PCH_XHCI) && (PciFun == PCI_FUNCTION_NUMBER_PCH_XHCI)) {
      Status = pBS->HandleProtocol (Handle, &gAmiUsbHcMemRecordProtocolGuid, (VOID **)&AmiUsbHcMemRecordProtocol);
      ASSERT_EFI_ERROR(Status);

      AmiUpdateRmrrUsbAddress(AmiUsbHcMemRecordProtocol->HcMemStart,
              AmiUsbHcMemRecordProtocol->HcMemStart + EFI_PAGES_TO_SIZE (AmiUsbHcMemRecordProtocol->MemTotalPages) - 1);

      DEBUG ((DEBUG_INFO, "RMRR Base  address of Intel XHCI %016lX\n", AmiUsbHcMemRecordProtocol->HcMemStart));
      DEBUG ((DEBUG_INFO, "RMRR Limit address of Intel XHCI %016lX\n", AmiUsbHcMemRecordProtocol->HcMemStart + EFI_PAGES_TO_SIZE(AmiUsbHcMemRecordProtocol->MemTotalPages) - 1));

      pBS->CloseEvent(Event);
    }
}
#endif

/**
    This function reports DXE_NB_ERROR code to system during SB
    DXE initialization if needed.

    @param Status - EFI status.

    @retval VOID
**/

VOID
ReportNbDxeError (
    IN EFI_STATUS       Status
    )
{
    if (Status != EFI_SUCCESS) {
        // Report Error code
        ERROR_CODE (DXE_NB_ERROR, EFI_ERROR_MAJOR);
        ASSERT_EFI_ERROR(Status);
    }
}

/**
    This function will lock this NB Variable.

    @param Event Event of callback
    @param Context Context of callback.

    @retval VOID
**/
VOID
EFIAPI
NbVariableToLock(
    IN EFI_EVENT        Event,
    IN VOID             *Context
)
{

    EFI_STATUS          Status;

    //
    // Kill the Event
    //
    if(Event != NULL)
        pBS->CloseEvent(Event);

    if(gVariableLockProtocol == NULL)
        Status = pBS->LocateProtocol (
                          &gEdkiiVariableLockProtocolGuid,
                          NULL,
                          (VOID **) &gVariableLockProtocol
                          );

    if (gVariableLockProtocol != NULL) {
/*  // It's done in Intel\IceLakePlatSamplePkg\Platform\SaveMemoryConfig\Dxe\SaveMemoryConfig.c
        Status = gVariableLockProtocol->RequestToLock (
                                            gVariableLockProtocol,
                                            L"MemoryConfig",
                                            &gMemoryConfigVariableGuid
                                            );
        DEBUG((DEBUG_INFO, "NbDxe: MemoryConfig Variable to Lock. Status = %r.\n", Status));
        ASSERT_EFI_ERROR (Status);
*/
        // Status = gVariableLockProtocol->RequestToLock (
        //                                     gVariableLockProtocol,
        //                                     L"SaPegData",
        //                                     &gPegConfigVariableGuid
        //                                     );
        // DEBUG((DEBUG_INFO, "NbDxe: SaPegData Variable to Lock. Status = %r.\n", Status));
        // ASSERT_EFI_ERROR (Status);
    }
}

/**
    Update GopVersion of Intel GraphicsDxeConfig

    @param VOID


    @retval EFI_SUCCESS
**/
/*
VOID
EFIAPI
UpdateGopVersion (
  VOID
  )
{
  EFI_STATUS                    Status;
  SA_POLICY_PROTOCOL            *SaPolicy;
  GRAPHICS_DXE_CONFIG           *GraphicsDxeConfig;
  CHAR16                        *DriverVersion;
  UINTN                         Index;
  GOP_COMPONENT_NAME2_PROTOCOL  *GopComponentName2Protocol;

  if (NbPlatformData.IGFXGopAvailable == 1) {
    DEBUG((DEBUG_INFO, "NBDXE: UpdateGopVersion"));

    Status = pBS->LocateProtocol (&gSaPolicyProtocolGuid, NULL, (VOID **) &SaPolicy);
    ASSERT_EFI_ERROR (Status);

    Status = GetConfigBlock ((VOID *) SaPolicy, &gGraphicsDxeConfigGuid, (VOID *)&GraphicsDxeConfig);
    ASSERT_EFI_ERROR (Status);

    Status = pBS->LocateProtocol (&gGopComponentName2ProtocolGuid, NULL, (VOID **)&GopComponentName2Protocol);
    if (!EFI_ERROR (Status)) {
      Status = GopComponentName2Protocol->GetDriverVersion (
                                            GopComponentName2Protocol,
                                            "en-US",
                                            &DriverVersion
                                            );
      if (!EFI_ERROR (Status)) {
        for (Index = 0; (DriverVersion[Index] != '\0'); Index++) {
        }
        Index = (Index+1)*2;
        pBS->CopyMem (GraphicsDxeConfig->GopVersion, DriverVersion, Index);
        DEBUG((DEBUG_INFO, "%S\n", GraphicsDxeConfig->GopVersion));
      }
    }
  }
}
*/
/**
  This function handles NbDxeInit task at the end of DXE

  @param[in]  Event
  @param[in]  *Context
**/
VOID
EFIAPI
NbInitEndOfDxe (
    IN EFI_EVENT Event,
    IN VOID      *Context
    )
{

#if NB_ERROR_LOG_SUPPORT && NB_PCIE_ERROR_LOG_SUPPORT
    UINTN       i;
    UINT8       PegBus;
    UINT8       PegDev;
    UINT8       PegFun;
    UINTN       PegAddress;
    UINT8       CapPtr = 0;
    UINT32      Data32;
    EFI_GUID    SetupGuid = SETUP_GUID;
    UINTN       Size = sizeof(SETUP_DATA);
    UINT16      IsBridge;
    EFI_STATUS  Status;
    SA_SETUP    SaSetup;
#endif

    DEBUG((DEBUG_INFO, "NBDXE: NbInitEndOfDxe\n"));

// It's done in RC so we don't do it again
//    UpdateGopVersion ();

#if NB_ERROR_LOG_SUPPORT && NB_PCIE_ERROR_LOG_SUPPORT
    Status = pRS->GetVariable(L"Setup", \
                                &SetupGuid, \
                                NULL,\
                                &Size, \
                                &gSetupData);
    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_ERROR, "NbInitEndOfDxe GetVariable Setup fails, Status : %r\n", Status));
        return;
    }

    if (gSetupData.RtSystemEnable)
    {
      if (gSetupData.RtPciErrorEnable)
      {
        for (i = 0; i < gDevicesTableCount; i++)
        {
             PegBus = gDevicesTable[i].Bus;
             PegDev = gDevicesTable[i].Dev;
             PegFun = gDevicesTable[i].Fun;
             Data32 = READ_PCI32 (PegBus, PegDev, PegFun, PCI_VID);

             // Only if this device exists and the corresponding slot status is set!
             if ((Data32 != 0xFFFFFFFF) && (READ_PCI8 (PegBus, PegDev, PegFun, R_SA_PEG_SLOTSTS_OFFSET) & BIT06))
             {
                  PegAddress = NB_PCIE_CFG_ADDRESS(PegBus, PegDev, PegFun, 0);
                  IsBridge = READ_MEM16(PegAddress + PCI_SCC);

                  //Set SERR/PERR for Root Bridge.
                  if (gSetupData.RtSerrEnable){
                      SET_MEM16_S3(gBootScript, PegAddress + PCI_CMD, BIT8);
                      DEBUG((DEBUG_INFO, "READ Primary PciCmdData (Enable PERR, BIT6)  = %x \n", READ_MEM16 (PegAddress+0x04)));
                  }
                  if (gSetupData.RtPerrEnable){
                      SET_MEM16_S3(gBootScript, PegAddress + PCI_CMD, BIT6);
                      DEBUG((DEBUG_INFO, "READ Primary PciCmdData (Enable PERR, BIT6)  = %x \n", READ_MEM16 (PegAddress+0x04)));
                  }

                  //Check if it's bridge. If it's bridge, set 0x3E Bit0 and Bit 1 for SERR and PERR.
                  if (IsBridge == 0x0604){
                     if (gSetupData.RtSerrEnable){
                         SET_MEM8_S3(gBootScript, PegAddress + PCI_BRIDGE_CNTL, BIT1);
                         DEBUG((DEBUG_INFO, "READ Primary PciCmdData (Enable SERR, BIT1)  = %x \n", READ_MEM16 (PegAddress+0x0E)));
                  }

                     if (gSetupData.RtPerrEnable){
                         SET_MEM8_S3(gBootScript, PegAddress + PCI_BRIDGE_CNTL, BIT0);
                         DEBUG((DEBUG_INFO, "READ Primary PciCmdData (Enable SERR, BIT0)  = %x \n", READ_MEM16 (PegAddress+0x0E)));
                     }
                  }


                  // if enable PCI SERR and PERR
                  if((READ_MEM16(PegAddress + PCI_CMD) & (BIT6 | BIT8)) == (BIT6 | BIT8))
                  {
                      NbPciExpressDeviceInitialize(PegAddress);

                      // Clear Error status
                      WRITE_MEM8_S3(gBootScript, PegAddress + PCI_STS_ERROR, 0xff);
                      WRITE_MEM8_S3(gBootScript, PegAddress + PCI_SECSTATUS_ERROR, 0xff);

                      CapPtr = NbFindCapPtr(PegAddress, PCI_CAP_ID_PCIEXP);

                      if (CapPtr != 0) {
                          // Clear Device Error status
                          WRITE_MEM8_S3(gBootScript, PegAddress + CapPtr + CAP_DSTS, (BIT0 | BIT1 | BIT2));
                          // Enable the error bits of Device Control
                          if (gSetupData.RtCorrectedEnable)
                              SET_MEM8_S3(gBootScript, PegAddress + CapPtr + CAP_DCTL, BIT0);
                          if (gSetupData.RtUnCorrectedEnable)
                              SET_MEM8_S3(gBootScript, PegAddress + CapPtr + CAP_DCTL, BIT1);
                          if (gSetupData.RtFatalErrorEnable)
                              SET_MEM8_S3(gBootScript, PegAddress + CapPtr + CAP_DCTL, BIT2);

                          // Enable the error bits of Root Control
                          if (gSetupData.RtCorrectedEnable)
                              SET_MEM8_S3(gBootScript, PegAddress + CapPtr + CAP_RCTL, BIT0);
                          if (gSetupData.RtUnCorrectedEnable)
                              SET_MEM8_S3(gBootScript, PegAddress + CapPtr + CAP_RCTL, BIT1);
                          if (gSetupData.RtFatalErrorEnable)
                              SET_MEM8_S3(gBootScript, PegAddress + CapPtr + CAP_RCTL, BIT2);
                       }
                  }
              }
          } // (i = 0; gDevicesTable[i].Bus != 0xff; i++)
        }
    }
#endif

#if NB_ERROR_LOG_SUPPORT && NB_ECC_ERROR_LOG_SUPPORT
    if (gSetupData.RtSystemEnable)
    {
      //
      // Get the Setup Data.
      //
      Size = sizeof (SA_SETUP);
      Status = pRS->GetVariable (
                        L"SaSetup",
                        &gSaSetupVariableGuid,
                        NULL,
                        &Size,
                        &SaSetup
                        );
      if((SaSetup.EccSupport) && (gSetupData.RtEccEnable))
      {
        if (((READ_MEM32_MCH(0x5004) & (BIT12 | BIT13)) != 0) ||
           ((READ_MEM32_MCH(0x5008) & (BIT12 | BIT13)) != 0))
        {
             RW_MEM32_MCH(0x4034, 0, (BIT14 | BIT16 | BIT17));
             RW_MEM32_MCH(0x4434, 0, (BIT14 | BIT16 | BIT17));

             // Disable Error and SCI Commands
             RW_PCI16_NB(0xCA, 0, (BIT00 | BIT01));
             RW_PCI16_NB(0xCE, 0, (BIT00 | BIT01));

             // Enable SMI Command
             // SET_PCI8_NB(0xC8, BIT00);
             RW_PCI16_NB(0xCC, (BIT00 | BIT01), 0);
        }
      }
    }
#endif

    pBS->CloseEvent (Event);

    return;
}

/**
    This function can initialize any NB registers before DXE
    stage exiting.

    @param Event Event of callback
    @param Context Context of callback.

    @retval VOID
**/
VOID
EFIAPI
InitNbRegsBeforeBoot(
    IN EFI_EVENT        Event,
    IN VOID             *Context
)
{
    DEBUG((DEBUG_INFO, "NBDXE: InitNbRegsBeforeBoot.\n"));

    //Kill the Event
    pBS->CloseEvent(Event);

    if (gAmiUpdateRmrrUsbAddressFlag == FALSE) {

        EFI_STATUS              Status;
        UINTN                   VariableSize;
        EFI_GUID                AmiNbSetupGuid = AMI_NB_SETUP_GUID;
        AMI_NB_SETUP            AmiNbSetup;
        EFI_PHYSICAL_ADDRESS    RmrrUsbAddress;
        UINTN                   RmrrUsbSize;

        VariableSize = sizeof(AMI_NB_SETUP);

        Status = pRS->GetVariable(AMI_NB_SETUP_NAME, &AmiNbSetupGuid,
                NULL, &VariableSize, &AmiNbSetup);

        if (AmiNbSetup.EnableVtd == 1) {
            RmrrUsbSize = EFI_SIZE_TO_PAGES(AMI_SA_VTD_RMRR_USB_LENGTH);
            RmrrUsbAddress = 0xFFFFFFFF;

            Status = pBS->AllocatePages(
                           AllocateMaxAddress,
                           EfiReservedMemoryType,
                           RmrrUsbSize,
                           &RmrrUsbAddress
                          );
            ASSERT_EFI_ERROR(Status);
            if (!EFI_ERROR(Status)) {
                AmiUpdateRmrrUsbAddress(RmrrUsbAddress, RmrrUsbAddress + AMI_SA_VTD_RMRR_USB_LENGTH - 1);
            }

        }
    }

#if (defined ENABLE_ABOVE_4G_MEM_DURING_BIOS_POST && (ENABLE_ABOVE_4G_MEM_DURING_BIOS_POST == 0))
    {
        EFI_HOB_RESOURCE_DESCRIPTOR        *ResourceHob = NULL;
        DXE_SERVICES                 *DxeServices = NULL;
        EFI_STATUS                         Status;

        //
        // Get the HOB list for processing
        ResourceHob = GetEfiConfigurationTable(pST,&gEfiHobListGuid);
        if (!ResourceHob) return;

        Status = LibGetDxeSvcTbl(&DxeServices);
        if (EFI_ERROR(Status)) return;

        while (!EFI_ERROR (Status = FindNextHobByType (EFI_HOB_TYPE_UNUSED, &ResourceHob))) {
            if ((ResourceHob->PhysicalStart >= BASE_4GB) &&
              (ResourceHob->ResourceType == EFI_RESOURCE_SYSTEM_MEMORY)) {
              ResourceHob->Header.HobType = EFI_HOB_TYPE_RESOURCE_DESCRIPTOR;
              Status = DxeServices->AddMemorySpace( EfiGcdMemoryTypeSystemMemory,
                                            ResourceHob->PhysicalStart,
                                            ResourceHob->ResourceLength,
                                              (EFI_MEMORY_UC | EFI_MEMORY_WC | EFI_MEMORY_WT | EFI_MEMORY_WB));
            }
        }

        DEBUG((DEBUG_INFO, "NBDXE: Added memory above 4G!.\n"));
    }
#endif

}

/**
    This routine is called to get the 16-bit offset of a
    structure which can be located using the PCI Extended
    Capabilities Pointer mechanism.

    @param Bus The PCI bus number of the PCI device.
    @param Dev The PCI device number of the PCI device.
    @param Fun The PCI function number of the PCI device.
    @param FindCapNo The Extended Capability ID to be found.
    @param CapPtr16 The offset address of desired structure

        EFI_STATUS
    @retval EFI_NOT_FOUND The desired structure is not found.
**/

EFI_STATUS
GetExtCapStrucAddr (
    IN  UINT8             Bus,
    IN  UINT8             Dev,
    IN  UINT8             Fun,
    IN  UINT16            FindCapNo,
    OUT UINT16            *CapPtr16
    )
{
    UINT32          Buffer32;

    *CapPtr16 = 0x100;

    Buffer32 = READ_PCI32(Bus, Dev, Fun, *CapPtr16);
    while (Buffer32 != 0xffffffff) {
        if ((UINT16)Buffer32 == FindCapNo) return EFI_SUCCESS;
        *CapPtr16 = (UINT16)((Buffer32 >> 20) & 0xfffc);
        if (*CapPtr16 == 0) break;
        Buffer32 = READ_PCI32(Bus, Dev, Fun, *CapPtr16);
    }

    return EFI_NOT_FOUND;
}

/**
    This routine is called to get the 16-bit offset of a
    structure which can be located using the PCI Legacy
    Capabilities Pointer mechanism.

    @param Bus The PCI bus number of the PCI device.
    @param Dev The PCI device number of the PCI device.
    @param Fun The PCI function number of the PCI device.
    @param FindCapNo The Legacy Capability ID to be found.
    @param CapPtr16 The offset address of desired structure

        EFI_STATUS
    @retval EFI_NOT_FOUND The desired structure is not found.
**/

EFI_STATUS
GetLegCapStrucAddr (
    IN  UINT8             Bus,
    IN  UINT8             Dev,
    IN  UINT8             Fun,
    IN  UINT8             FindCapNo,
    OUT UINT16            *CapPtr16
    )
{
    UINT8           Buffer8;

    if (READ_PCI32(Bus, Dev, Fun, PCI_VENDOR_ID_OFFSET) != 0xffffffff) {
        if (READ_PCI16(Bus, Dev, Fun, 6) & 0x10) {
            *CapPtr16 = ((READ_PCI8(Bus, Dev, Fun, 14) & 0x7f) == 2) ? 0x14 : 0x34;
            *CapPtr16 = (UINT16)READ_PCI8(Bus, Dev, Fun, *CapPtr16);
            if (*CapPtr16 == 0) return EFI_NOT_FOUND;
            Buffer8 = READ_PCI8(Bus, Dev, Fun, *CapPtr16);
            while (Buffer8 != 0) {
                if (Buffer8 == FindCapNo) return EFI_SUCCESS;
                Buffer8 = (UINT8)(*CapPtr16) + 1;
                *CapPtr16 = (UINT16)(READ_PCI8(Bus, Dev, Fun, Buffer8));
                if (*CapPtr16 == 0) break;
                Buffer8 = READ_PCI8(Bus, Dev, Fun, *CapPtr16);
            }
        }
    }

    return EFI_NOT_FOUND;
}
/*
//<AMI_PHDR_START>
//----------------------------------------------------------------------------
//
// Procedure:   FindPciGraphicAdapter
//
// Description: This routine tries to find any PCI graphic adapter on the
//              PCI bus.
//
// Input:       None
//
// Output:      EFI_STATUS
//              EFI_NOT_FOUND - No PCI Graphic Adapter to be found.
//----------------------------------------------------------------------------
//<AMI_PHDR_END>

EFI_STATUS FindPciGraphicAdapter (VOID)
{
    UINT8                   StartBus;
    UINT8                   EndBus;
    UINT8                   Bus;
    UINT8                   Dev;
    UINT8                   Fun;
    UINT8                   EndFun;
    UINT8                   Buffer8;
    UINT32                  Vid32;

    StartBus = READ_PCI8(PCIBR_BUS, PCIBR_DEV, PCIBR_FUN, PCIBR_REG_SBUSN);
    EndBus = READ_PCI8(PCIBR_BUS, PCIBR_DEV, PCIBR_FUN, PCIBR_REG_SUBUSN);

    for (Bus = StartBus; Bus <= EndBus; Bus++) {
        for (Dev = 0; Dev <= PCI_MAX_DEVICE; Dev++) {
            Vid32 = READ_PCI32(Bus, Dev, 0, PCI_VID);
            if (Vid32 != 0xffffffff) {
                Buffer8 = READ_PCI8(Bus, Dev, 0, PCI_HDR);
                EndFun = (Buffer8 & 0x80) ? 8 : 1;
                for (Fun = 0; Fun < EndFun; Fun++) {
                    Vid32 = READ_PCI32(Bus, Dev, Fun, PCI_VID);
                    if (Vid32 != 0xffffffff) {
                        Buffer8=READ_PCI8(Bus, Dev, Fun, PCI_BCC);
                        if (Buffer8 == 3) return EFI_SUCCESS;
                    }
                }
            }
        }
    }

    return EFI_NOT_FOUND;
}
*/

#if NB_PCIE_ERROR_LOG_SUPPORT
/**
    Enable the error register of PCI-Express Device.

    @param Address PCIE devices Address

    @retval VOID

**/
VOID NbEnablePciDevErr(
     IN UINT64 Address
)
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
      DEBUG((DEBUG_INFO, "READ PciCmdData (Enable SERR, BIT8)  = %x \n", READ_MEM16 (Address+0x08)));
  }
  if (gSetupData.RtPerrEnable){
      SET_MEM16_S3(gBootScript, DevBaseAddr + PCI_CMD, BIT6);
      DEBUG((DEBUG_INFO, "READ PciCmdData (Enable PERR, BIT6)  = %x \n", READ_MEM16 (Address+0x04)));
  }

  // Clear Error Status
  WRITE_MEM8_S3(gBootScript, DevBaseAddr + PCI_STS_ERROR, 0xff);//(BIT0 | BIT1 | BIT2 | BIT3));

  CapPtr = NbFindCapPtr(DevBaseAddr, PCI_CAP_ID_PCIEXP);
  if(CapPtr != 0)
  {
     // Clear Device Error Status
     WRITE_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_DSTS, (BIT0 | BIT1 | BIT2));
     // Enable the error bits of Device Control
     if (gSetupData.RtCorrectedEnable)
         SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_DCTL, BIT0);
     if (gSetupData.RtUnCorrectedEnable)
         SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_DCTL, BIT1);
     if (gSetupData.RtFatalErrorEnable)
         SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_DCTL, BIT2);
  }

  // Root?
  //  if ((READ_MEM8(DevBaseAddr + CapPtr + 0x02) & 0xF0) == 0x40)
  // if device is bridge
  if (READ_MEM16(DevBaseAddr + PCI_SCC) == 0x0604)
  {
      WRITE_MEM8_S3(gBootScript, DevBaseAddr + PCI_SECSTATUS_ERROR, 0xff);//(BIT0 | BIT1 | BIT2 | BIT3));
      if(CapPtr != 0){
         if (gSetupData.RtCorrectedEnable)
             SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_RCTL, BIT0);
         if (gSetupData.RtUnCorrectedEnable)
             SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_RCTL, BIT1);
         if (gSetupData.RtFatalErrorEnable)
             SET_MEM8_S3(gBootScript, DevBaseAddr + CapPtr + CAP_RCTL, BIT2);
      }
  }
}

/**
    Init NB Pcie devices error register

    @param Address PCIE devices Address

    @retval VOID

**/
VOID NbPciExpressDeviceInitialize(
     IN UINT64 Address
)
{
  UINT8   Dev;
  UINT8   Func;
  UINT8   CurrentBus;
  UINT16  Buffer16;
  UINT64  DevAddress;
  UINT8   CapPtr;
  UINT8   Buffer8;

  CapPtr = NbFindCapPtr(Address, PCI_CAP_ID_PCIEXP);
  Buffer8 = READ_MEM8(Address + CapPtr + CAP_DCTL);
  Buffer8 &= 0xF0;

  //Buffer8 |= BIT03;

  if (gSetupData.RtCorrectedEnable)
      Buffer8 |= BIT00;
  if (gSetupData.RtUnCorrectedEnable)
      Buffer8 |= BIT01;
  if (gSetupData.RtFatalErrorEnable)
      Buffer8 |= BIT02;

  WRITE_MEM8_S3( gBootScript, \
                 Address + CapPtr + CAP_DCTL, \
                 Buffer8 );

  CurrentBus = READ_MEM8((UINT32)Address + PCIEBRN_REG_SBUSN);

  for (Dev = 0; Dev < 32; Dev++)
  {
    for (Func = 0; Func < 8; Func++)
    {
      DevAddress = (UINT64)NB_PCIE_CFG_ADDRESS(CurrentBus, Dev, Func, 0);

      if (READ_MEM16(DevAddress) == 0xFFFF)
          continue;

      DEBUG((DEBUG_INFO, "Bus = %x Dev = %x Func = %x\n", CurrentBus, Dev, Func));
      NbEnablePciDevErr(DevAddress);

      Buffer16 = READ_MEM16((UINT32)NB_PCIE_CFG_ADDRESS(CurrentBus, Dev, 0, 0) + PCI_SCC);
      if (Buffer16 == 0x0604)
      {
          DEBUG((DEBUG_INFO, "Bus = %x Dev = %x Func = %x\n", CurrentBus, Dev, Func));
          DevAddress = (UINT64)NB_PCIE_CFG_ADDRESS(CurrentBus, Dev, 0, 0);

          if (gSetupData.RtSerrEnable){
              SET_MEM8_S3(gBootScript, DevAddress + PCI_BRIDGE_CNTL, BIT1);
              DEBUG((DEBUG_INFO, "READ BCTRL (Enable SERR, BIT1)  = %x \n", READ_MEM16 (DevAddress+0x3E)));
          }

          if (gSetupData.RtPerrEnable){
              SET_MEM8_S3(gBootScript, DevAddress + PCI_BRIDGE_CNTL, BIT0);
              DEBUG((DEBUG_INFO, "READ BCTRL (Enable SERR, BIT0)  = %x \n", READ_MEM16 (DevAddress+0x3E)));
          }
          NbPciExpressDeviceInitialize(DevAddress);
      }
    }
  }
}
#endif

BOOLEAN
NbExecuteUefiRom (
    IN UINT8        BaseClassCode
    )
{
    EFI_STATUS Status;
    AMI_OPROM_POLICY_PROTOCOL *AmiOpromPolicyProtocol;

    Status = pBS->LocateProtocol(
                      &gAmiOpromPolicyProtocolGuid,
                      NULL,
                      (VOID**)&AmiOpromPolicyProtocol
                      );
    if(EFI_ERROR(Status)) {
        //
        // if CSM OptOut is disabled we should always launch UEFI OpROM.
        //
        return TRUE;
    }

    Status = AmiOpromPolicyProtocol->CheckUefiOpromPolicy(
                                         AmiOpromPolicyProtocol,
                                         BaseClassCode
                                         );
    return (EFI_ERROR(Status)) ? FALSE : TRUE;

}

#if defined(ENABLE_CLEAR_IGFX_FRAME_BUFFER) && (ENABLE_CLEAR_IGFX_FRAME_BUFFER == 1)
VOID NbClearFrameBufferForIGFX (
  VOID
)
{
    volatile UINT64               *FrameBufferPtr;
    UINT64                        i;
    UINT32                        HiGTBaseAddress;
    UINT32                        LoGTBaseAddress;
    UINT64                        FrameBufferAddress;
    EFI_EDID_ACTIVE_PROTOCOL      *EdidActiveInterface;
    EFI_STATUS                    Status;
    UINT8                         *EdidDataPtr = NULL;
    UINT16                        HorizontalActive = 0;
    UINT16                        VerticalActive = 0;
    UINT8                         PixelsData = 0;
    UINTN                         ClearedFrameBufferSize = 0;


    Status = pBS->LocateProtocol (&gEfiEdidActiveProtocolGuid, NULL, (VOID**)&EdidActiveInterface);
    DEBUG((DEBUG_INFO, "Locate gEfiEdidActiveProtocolGuid Status = %r.\n", Status));
    if (EFI_ERROR (Status)) {
      return;
    }

    EdidDataPtr = EdidActiveInterface->Edid;
    DEBUG((DEBUG_INFO, "EdidDataPtr = 0x%x.\n", EdidDataPtr));
    DEBUG((DEBUG_INFO, "Edid Size = %d.\n", EdidActiveInterface->SizeOfEdid));
    //
    // This pointer is NULL if no EDID information is available for the video output
    // device. The minimum size of a valid Edid buffer is 128 bytes.
    //
    if ((EdidDataPtr == NULL) || (EdidActiveInterface->SizeOfEdid < MIN_EDID_BUFFER_SIZE)) {
      return;
    }

    //
    // The purpose is to get the horizontal and the verical of the monitor, based on EDID spec,
    // the horizontal of the monitor is defined at offset 0x38 and the upper 4 bits of offset 0x3A and
    // the vertical of the monitor is defined at offset 0x3B and the upper 4 bits of offset 0x3D.
    //
    PixelsData = *(EdidDataPtr + HORIZONTAL_ACTIVE_OFFSET_3A);
    HorizontalActive = (PixelsData >> 4) << 8;
    HorizontalActive |= *(EdidDataPtr + HORIZONTAL_ACTIVE_OFFSET_38);

    PixelsData = *(EdidDataPtr + HORIZONTAL_ACTIVE_OFFSET_3D);
    VerticalActive = (PixelsData >> 4) << 8;
    VerticalActive |= *(EdidDataPtr + HORIZONTAL_ACTIVE_OFFSET_3B);

    //
    // The total size of frame buffer shall be cleaned.
    //
    ClearedFrameBufferSize = HorizontalActive * VerticalActive * RGB_32_BIT;

    DEBUG((DEBUG_INFO, "HorizontalActive = %d.\n", HorizontalActive));
    DEBUG((DEBUG_INFO, "VerticalActive = %d.\n", VerticalActive));
    DEBUG((DEBUG_INFO, "ClearedFrameBufferSize = 0x%x.\n", ClearedFrameBufferSize));

    //
    // The garbage of the screen only display on 1080p above monitor so if the resolution of the monitor
    // is less than or equal to 1080p, the frame buffer will not be cleaned.
    //
    if (VerticalActive <= 1080) {
      DEBUG((DEBUG_INFO, "The resolution of the monitor is less than or equal to 1080p so there is no action\n"));
      return;
    }

    if(READ_PCI16_IGD (R_PCI_SCC_OFFSET) == 0x0300) {
      if (!NbExecuteUefiRom(0x03)) {
          LoGTBaseAddress = READ_PCI32_IGD (R_SA_IGD_GMADR) & (~0x000000FF);
          HiGTBaseAddress = READ_PCI32_IGD (R_SA_IGD_GMADR + 4);
          FrameBufferAddress = LShiftU64(HiGTBaseAddress, 32);
          FrameBufferAddress |= LoGTBaseAddress;
          if(FrameBufferAddress != 0 && (READ_PCI8_IGD (PCI_COMMAND_OFFSET) != 0)) {
             FrameBufferPtr = (volatile UINT64*)FrameBufferAddress;
             for (i = 0; i < ClearedFrameBufferSize; i += sizeof(UINT64)) {
                *FrameBufferPtr = 0;
                FrameBufferPtr++;
             }
          }
      }
    }
}
#endif

#if defined(ENABLE_CLEAR_IGFX_FRAME_BUFFER) && (ENABLE_CLEAR_IGFX_FRAME_BUFFER == 1)
/**
    Callback function when gAmiConOutStartedProtocolGuid Protocol Installed.

    @param Event Event of callback
    @param Context Context of callback.

    @retval VOID
**/

VOID
EFIAPI
NbAmiConOutStartedProtocolCallback(
    IN EFI_EVENT        Event,
    IN VOID             *Context
    )
{
    NbClearFrameBufferForIGFX ();
    pBS->CloseEvent(Event);
}
#endif

//----------------------------------------------------------------------------
// #if (ACPI_SUPPORT)

// UINT8       ACPI_OEM_ID[7]     = ACPI_OEM_ID_MAK;
// UINT8       ACPI_OEM_TBL_ID[9] = ACPI_OEM_TBL_ID_MAK;
// UINTN       mMcfgTblHandle     = 0;
// EFI_EVENT   mAcpiEvent;
// VOID        *mAcpiReg;

// /**
//     This function will create all ACPI components for NB when
//     ACPI support protocol is available.

//     @param Event Event of callback
//     @param Context Context of callback.

//     @retval VOID
// **/

// VOID
// EFIAPI
// CreateNbAcpiCallback (
//     IN EFI_EVENT        Event,
//     IN VOID             *Context
//     )
// {
//     EFI_STATUS                  Status;
//     MCFG_20                     *mcfg;
//     EFI_ACPI_TABLE_PROTOCOL     *At;
//     UINT8                       i;
//     UINTN                       TableKey;

//     // It must be only one instance of such protocol
//     Status = pBS->LocateProtocol(
//                       &gEfiAcpiTableProtocolGuid,
//                       NULL,
//                       (VOID **)&At
//                       );
//     DEBUG((DEBUG_INFO, "PciHostCSHooks: LocateProtocol(ACPITableProtocol) = %r\n", Status));
//     if(EFI_ERROR(Status)) return;

// //--------------------------------
//   //it must be only one instance of such protocol
//     mcfg = AllocateZeroPool(sizeof(MCFG_20));
//     ASSERT(mcfg);
//     if(!mcfg) return;

//     //Fill Table header;
//     mcfg->Header.Signature = MCFG_SIG;
//     mcfg->Header.Length    = sizeof(MCFG_20);
//     mcfg->Header.Revision  = 1;
//     mcfg->Header.Checksum  = 0;
//     for (i=0 ; i<6 ; i++) {
//       mcfg->Header.OemId[i] = ACPI_OEM_ID[i];
//     }

//     for (i=0;i<8;i++) {
//       mcfg->Header.OemTblId[i]=ACPI_OEM_TBL_ID[i];
//     }
//     mcfg->Header.OemRev     = ACPI_OEM_REV;
//     mcfg->Header.CreatorId  = 0x5446534d;  // "MSFT" 4D 53 46 54
//     mcfg->Header.CreatorRev = 0x97;

//     //fill MCFG Fields
//     mcfg->BaseAddr = PCIEX_BASE_ADDRESS;                // Base address of 256MB extended config space
//     mcfg->PciSeg   = 0;                                 // Segment # of PCI Bus
//     mcfg->StartBus = 0;                                 // Start bus number of PCI segment
//     mcfg->EndBus   = (UINT8)((PCIEX_LENGTH >> 20) - 1); // End bus number of PCI segment

//     // Add table
//     Status = At->InstallAcpiTable(
//                      At,
//                      mcfg,
//                      sizeof(MCFG_20), &TableKey
//                      );
//     DEBUG((DEBUG_INFO, "PciHostCSHooks: ACPITable->InstallAcpiTable(MCFG)=%r\n",Status));
//     ASSERT_EFI_ERROR(Status);

// #if ACPI_MODULE_VER < 170
//     //free memory used for table image
//     pBS->FreePool(mcfg);
// #endif

//     //Kill the Event
//     pBS->CloseEvent(Event);

// }

// #endif

/**
    This function creates all ACPI components supported by NB.

    @param VOID

    @retval VOID
**/

EFI_STATUS
CreateNbAcpiComponent (
  IN VOID
  )
{
    EFI_STATUS      Status;

// #if (ACPI_SUPPORT)
//     Status = RegisterProtocolCallback(
//                  &gEfiAcpiTableProtocolGuid,
//                  CreateNbAcpiCallback,
//                  NULL,
//                  &mAcpiEvent,
//                  &mAcpiReg
//                  );
//     ASSERT_EFI_ERROR(Status);
//     // If System Description Table Protocol has been installed we can use
//     // it right on the way
//     pBS->SignalEvent(mAcpiEvent);
// #else
    Status = EFI_SUCCESS;
//     DEBUG((DEBUG_INFO, "CreateNbAcpiComponent: Unsupportd.\n"));
// #endif

    return Status;
}

/**
    For setting PAM0\PAM5\PAM6 to "Disable", "Read Only", "Write Only", or "R/W Enable"
    under not using legacy.

    @param EFI_HANDLE
        EFI_SYSTEM_TABL

    @retval VOID
**/

EFI_STATUS
NbDxeShadowRam (
    VOID
)
{
    EFI_STATUS         Status       = EFI_SUCCESS;
    UINT8              Default_PAM0 = (UINT8) (NB_F0000_PAM0 << 4);
    UINT8              Default_PAM5 = (UINT8)((NB_E0000_PAM5 << 4) | NB_E0000_PAM5);
    UINT8              Default_PAM6 = (UINT8)((NB_E8000_PAM6 << 4) | NB_E8000_PAM6);

    //
    // Set "Disable", "Read Only", "Write Only", or "R/W Enable" as Token value into PAM0\PAM5\PAM6.
    //
    WRITE_PCI8_NB (0x80, Default_PAM0);
    WRITE_PCI8_NB (0x85, Default_PAM5);
    WRITE_PCI8_NB (0x86, Default_PAM6);

    return Status;
}

/**
    This function collects information and creates a structure
    use for other DXE drivers.

    @param Event Event of callback
    @param Context Context of callback.

    @retval EFI_SUCCESS
**/

EFI_STATUS
CreateNbPlatformInfo (
    VOID
    )
{
    EFI_STATUS        Status;
    //UINT16            McDeviceId;
    UINT32            RegEax, RegEbx, RegEcx, RegEdx;
#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1)
    SETUP_DATA        SetupData;
    UINTN             Size;
    UINT8             SecData = 0;
#endif

    //
    // Initialize NbPlatformData variable
    //
    NbPlatformData.PegAvailable = (PchSeries() == PCH_LP) ? FALSE : TRUE;
    NbPlatformData.IGFXCapability = (READ_PCI32_NB (R_SA_MC_CAPID0_A_OFFSET) & BIT11) ? FALSE : TRUE;
    NbPlatformData.IGFXAvailable = (READ_PCI32_IGD (PCI_VENDOR_ID_OFFSET) != 0xFFFFFFFF) ? TRUE : FALSE;
    NbPlatformData.VTdAvailable = (READ_PCI32_NB(0xe4) & BIT23) ? 0 : 1;
    // Read MC device ID
    //McDeviceId = READ_PCI16_NB(R_SA_MC_DEVICE_ID);
    // Mobile - 0; Desktop - 2; UpServer - 3; FlavorWorkStation - 4;
    if(IsMobileSku()) {
        NbPlatformData.UserBoard = FlavorMobile;
    }
    else if(IsDesktopSku() | IsServerSku()) {
        if (IsPchServerSku ()) {
            NbPlatformData.UserBoard = FlavorUpServer;
        } else {
            NbPlatformData.UserBoard = FlavorDesktop;
        }
    }
    else {
         NbPlatformData.UserBoard = FlavorDesktop;
    }

    if (NbPlatformData.IGFXAvailable == TRUE) {
#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1)
      Size = sizeof(UINT8);
      Status = pRS->GetVariable (L"SecureBoot", &gEfiGlobalVariableGuid, NULL, &Size, &SecData);

      if (!EFI_ERROR(Status) && (SecData != 0)) {
        // No CSM in secure boot mode
        NbPlatformData.IGFXGopAvailable = 1;
      }
      else {
        Size = sizeof(SETUP_DATA);
        Status = pRS->GetVariable (L"Setup", &gSetupGuid, NULL, &Size, &SetupData);
        if (!EFI_ERROR(Status)) {
          if ((SetupData.CsmSupport == 0) || (SetupData.VideoOpRom == 1))
            NbPlatformData.IGFXGopAvailable = 1;
        }
      }
#else
      NbPlatformData.IGFXGopAvailable = 1;
#endif // CSM_SUPPORT
    }

    //
    // Set CpuFamilyModel, CpuExtendedFamilyModel and CpuStepping
    //
    CPULib_CpuID(1, &RegEax, &RegEbx, &RegEcx, &RegEdx);
    NbPlatformData.CpuFamilyModel = (UINT16) RegEax & 0x3FF0; // CPU_FM_SKL
    NbPlatformData.CpuExtendedFamilyModel = (UINT16) ((RegEax >> 16) & 0x0FFF);
    NbPlatformData.CpuStepping = (UINT8) (RegEax & CPUID_FULL_STEPPING);

    Status = pRS->SetVariable (
                      L"NBPlatformData",
                      &gSetupGuid,
                      EFI_VARIABLE_BOOTSERVICE_ACCESS,
                      sizeof (NB_PLATFORM_DATA),
                      &NbPlatformData
                      );
    ASSERT_EFI_ERROR (Status);

    return EFI_SUCCESS;
}

/**
    This function locks the PAM register as part of the SA Security requirements.

    @param Event     - A pointer to the Event that triggered the callback.
    @param Context   - A pointer to private data registered with the callback function.

**/

VOID
EFIAPI
SaPamLock(
    EFI_EVENT Event,
    VOID      *Context
)
{
    UINT32 MchBar;

    MchBar = PciSegmentRead32(PCI_SEGMENT_LIB_ADDRESS (SA_SEG_NUM, SA_MC_BUS, 0, 0, 0) + R_SA_MCHBAR) & ~BIT0;

    MmioAnd64 (MchBar + R_SA_MCHBAR_PAM_W_PG_WAC, (UINT64) ~(B_SA_MCHBAR_PAM_W_PG_HOSTIA_POSTBOOT_SAI));
    MmioAnd64 (MchBar + R_SA_MCHBAR_PAM_W_PG_CP, (UINT64) ~(B_SA_MCHBAR_PAM_W_PG_HOSTIA_POSTBOOT_SAI));

    pBS->CloseEvent(Event);
    return;
}

/**
    This function is the entry point for this DXE. This function
    initializes the chipset NB before PCI Bus enumeration.

    @param ImageHandle Image handle
    @param SystemTable Pointer to the system table

    @retval Return Status based on errors that occurred while waiting for
        time to expire.
**/
EFI_STATUS
EFIAPI
NbDxeInit (
    IN EFI_HANDLE           ImageHandle,
    IN EFI_SYSTEM_TABLE     *SystemTable
    )
{
    EFI_STATUS          Status;
    SA_SETUP            SaSetup;
    UINTN               VariableSize;
    EFI_EVENT           Event;
#if NB_ERROR_LOG_SUPPORT
    EFI_EVENT           EndOfDxeEvent;
#endif
    CHAR16              MemoryCeilingVariable[] = L"MemCeil.";
    UINT32              MemoryCeiling = 0; // Init to 0
    UINTN               DataSize = sizeof(UINT32);
    UINT32              MmioSize;
    VOID                *NotifyReg;

    InitAmiLib(ImageHandle, SystemTable);

    PROGRESS_CODE (DXE_NB_INIT);

    Status = pBS->LocateProtocol (
                      &gEfiS3SaveStateProtocolGuid,
                      NULL,
                      (VOID **)&gBootScript
                      );
    ReportNbDxeError(Status);

    //
    // Get the Setup Data.
    //
    VariableSize = sizeof (SA_SETUP);
    Status = pRS->GetVariable (
                      L"SaSetup",
                      &gSaSetupVariableGuid,
                      NULL,
                      &VariableSize,
                      &SaSetup
                      );
    ReportNbDxeError(Status);

    if (SaSetup.MaxTolud == 0) {
        //
        // Delete Variable of org memory ceiling variable.
        //
        Status = pRS->SetVariable(
                          MemoryCeilingVariable,
                          &gAmiChipsetVariableGuid,
                          0,
                          0,
                          NULL );
    }
    else {
        MmioSize = 0x400;

        switch (SaSetup.MaxTolud)
        {
          case MAX_TOLUD_0_5G:
            MmioSize = 0xE00;
            break;
          case MAX_TOLUD_0_75G:
            MmioSize = 0xD00;
            break;
          case MAX_TOLUD_1G:
            MmioSize = 0xC00;
            break;
          case MAX_TOLUD_1_25G:
            MmioSize = 0xB00;
            break;
          case MAX_TOLUD_1_5G:
            MmioSize = 0xA00;
            break;
          case MAX_TOLUD_1_75G:
            MmioSize = 0x900;
            break;
          case MAX_TOLUD_2G:
            MmioSize = 0x800;
            break;
          case MAX_TOLUD_2_25G:
            MmioSize = 0x700;
            break;
          case MAX_TOLUD_2_5G:
            MmioSize = 0x600;
            break;
          case MAX_TOLUD_2_75G:
            MmioSize = 0x500;
            break;
          case MAX_TOLUD_3G:
            MmioSize = 0x400;
            break;
          case MAX_TOLUD_3_25G:
            MmioSize = 0x300;
            break;
          //
          // To Avoid System will hang up when set Memory Max TOLUD 3.5GB and PCI express size is 256 MB.
          //
          case MAX_TOLUD_3_5G:
            MmioSize = (PCIEX_BASE_ADDRESS != 0xE0000000) ? 0x200 : 0x300;
            break;
        }

        DataSize = sizeof(UINT32);
        Status = pRS->GetVariable (
                          MemoryCeilingVariable,
                          &gAmiChipsetVariableGuid,
                          NULL,
                          &DataSize,
                          &MemoryCeiling
                          );
        if (EFI_ERROR(Status)) {
            MemoryCeiling = 0xffffffff - ((UINT32)Shl64(MmioSize, 20)) + 1;
            if (MemoryCeiling > PCIEX_BASE_ADDRESS) MemoryCeiling = PCIEX_BASE_ADDRESS;

            Status = pRS->SetVariable(
                              MemoryCeilingVariable,
                              &gAmiChipsetVariableGuid,
                              EFI_VARIABLE_NON_VOLATILE |
                              EFI_VARIABLE_BOOTSERVICE_ACCESS,
                              sizeof (UINT32),
                              &MemoryCeiling
                              );
            DEBUG((DEBUG_INFO, "NBDXE: MemoryCeiling = %X\n", MemoryCeiling));
        }
    }

    Status = NbDxeBoardInit(ImageHandle, SystemTable);
    ReportNbDxeError(Status);

    //
    // Detect if CSM is exist. If it's not, the shadow ram can be set.
    //
    Status = pBS->LocateProtocol (
                      &gEfiLegacyBiosPlatformProtocolGuid,
                      NULL,
                      (VOID **)&gInterface
                      );
    if(EFI_ERROR(Status)) {
        Status = NbDxeShadowRam();
        ReportNbDxeError(Status);
    }

    Status = CreateNbAcpiComponent();
    ReportNbDxeError(Status);

#if defined(ENABLE_CLEAR_IGFX_FRAME_BUFFER) && (ENABLE_CLEAR_IGFX_FRAME_BUFFER == 1)
    Status = RegisterProtocolCallback (
                 &gAmiConOutStartedProtocolGuid,
                 NbAmiConOutStartedProtocolCallback,
                 NULL,
                 &gEvent,
                 &gAmiConOutStartedProtocolReg
                 );
    ReportNbDxeError(Status);
#endif

#if NB_ERROR_LOG_SUPPORT
    Status = pBS->CreateEventEx (
                      EVT_NOTIFY_SIGNAL,
                      TPL_NOTIFY,
                      NbInitEndOfDxe,
                      NULL,
                      &gEfiEndOfDxeEventGroupGuid,
                      &EndOfDxeEvent
                      );
    ReportNbDxeError(Status);
#endif

    Status = CreateReadyToBootEvent (
                 TPL_NOTIFY,
                 InitNbRegsBeforeBoot,
                 NULL,
                 &gEvent
                 );
    ReportNbDxeError(Status);

    CreateNbPlatformInfo ();

#ifdef AMI_PCIE_DYNAMIC_SUPPORT_FLAG
    gNbCspResTable->ResBase   = PCIEX_BASE_ADDRESS;
    gNbCspResTable->ResLength = PCIEX_LENGTH;
    Status = LibAllocCspResource (
                 gNbCspResTable,
                 gNbCspResCount,
                 ImageHandle,
                 SystemTable
                 );
    ReportNbDxeError(Status);
#endif

#if defined AMIUSB_SUPPORT && AMIUSB_SUPPORT == 1
    Status = RegisterProtocolCallback(&gAmiUsbHcMemRecordProtocolGuid,
                                      NbUsbHcMemRecordCallback,
                                       NULL,
                                       &gEvtUsbHcMemRecordProtocol,
                                       &gRegUsbHcMemRecordProtocol);
    ASSERT_EFI_ERROR(Status);
#endif

    //
    // Nb Variable to locks.
    //
    Status = pBS->LocateProtocol (
                      &gEdkiiVariableLockProtocolGuid,
                      NULL,
                      (VOID **) &gVariableLockProtocol
                      );
    if (!EFI_ERROR (Status)) {
        NbVariableToLock(NULL, NULL);
    } else {
        Status = RegisterProtocolCallback(
                     &gEdkiiVariableLockProtocolGuid,
                     NbVariableToLock,
                     NULL,
                     &Event,
                     &gNbVariableToLockReg
                     );
        ReportNbDxeError(Status);
    }

#if defined NB_SMM_ACCESS2_PROTOCOL_SUPPORT && NB_SMM_ACCESS2_PROTOCOL_SUPPORT == 1
    Status = NbSmmInit(ImageHandle, SystemTable);
    ReportNbDxeError(Status);
#endif

    Status = pBS->CreateEvent(
                    EVT_SIGNAL_EXIT_BOOT_SERVICES,
                    TPL_CALLBACK,
                    SaPamLock,
                    NULL,
                    &Event
                    );

    ASSERT_EFI_ERROR(Status);

    Status = pBS->CreateEvent(
                    EVT_NOTIFY_SIGNAL,
                    TPL_CALLBACK,
                    SaPamLock,
                    NULL,
                    &Event
                    );
    ASSERT_EFI_ERROR(Status);

    Status = pBS->RegisterProtocolNotify(
                    &gAmiLegacyBootProtocolGuid,
                    Event,
                    &NotifyReg
                    );

    ASSERT_EFI_ERROR(Status);

    return EFI_SUCCESS;
}

