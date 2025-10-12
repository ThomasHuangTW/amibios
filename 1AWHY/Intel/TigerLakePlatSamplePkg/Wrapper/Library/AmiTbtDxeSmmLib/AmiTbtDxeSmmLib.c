//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiTbtDxeSmmLib.c
  Provide function to resource adjustment and update PCI_DEV_INFO after PCI Bus assigning resource.

  The resource assigned by PCI bus should be adjusted to meet Thunderbolt spec. requirement.
  After adjusted, PCI_DEV_INFO should be updated for other drivers/modules reference.

**/

#define PCI_DEVICE_MAX_BAR PCI_MAX_BAR
#define PCI_BRIDGE_MAX_BAR 2

#include <Token.h>
#include <IndustryStandard/Pci.h>
#include <PciBus.h>
#include <Library/DebugLib.h>
#include <Guid/HobList.h>
#include <Library/IoLib.h>
#include <Library/HobLib.h>
#include <Library/UefiLib.h>
#include <Library/AmiChipsetIoLib.h>
#include <Library/AmiTbtDxeSmmLib.h>
#include <Library/PchPcieRpLib.h>
#include <Protocol/ITbtNvsArea.h>
#include <Library/MmPciLib.h>
#include <Library/TimerLib.h>
#include <PlatformNvRamHookLib.h>
#include <Library/ItbtPcieRpLib.h>
#include <ITbtInfoHob.h>
#include <Register/ItbtPcieRegs.h>
#include <Library/DxeTbtDisBmeLib.h>

///**
//  Is host router present before sleep
//
//  @Retval     true      if everything's OK
//**/
//BOOLEAN
//IsHostRouterPresentBeforeSleep (
//  IN  UINT8        Controller
//  )
//{
//  UINT8 SavedState;
//
//  SavedState = (UINT8) GetTbtHostRouterStatus ();
//  return ((SavedState & (DTBT_SAVE_STATE_OFFSET << Controller)) == (DTBT_SAVE_STATE_OFFSET << Controller));
//}

UINT64
SbdfToBase (
  IN SBDF Sbdf
  );

PCI_DEV_TYPE
GetDeviceType (
  IN SBDF Sbdf
  );

BOOLEAN
HasChildBus (
  IN  SBDF   Sbdf,
  OUT SBDF   *ChildSbdf
  );

BOOLEAN
FindNextPcieChild (
  IN      PCI_DEV_TYPE  ParentDevType,
  IN OUT  SBDF          *Sbdf
  );

/**
  Search and return the offset of desired Pci Express Capability ID
  CAPID list:
    0x0001 = Advanced Error Reporting Capability
    0x0002 = Virtual Channel Capability
    0x0003 = Device Serial Number Capability
    0x0004 = Power Budgeting Capability

  @param[in,out] Sbdf           On entry: location returned previously from this function
                                          Dev:Func value of 0x1F:0x07 means search should start from the beginning
                                On exit:  if PCIe device was found, its SBDF coordinates are returned
                                          otherwise, Dev:Func are initialized to 0x1F:0x07 for convenience
  @param[in] CapId                Extended CAPID to search for

  @retval 0                       CAPID not found
  @retval Other                   CAPID found, Offset of desired CAPID
**/

UINT16
AmiPcieFindExtendedCapId (
  IN SBDF    Sbdf,
  IN UINT16  CapId
  )
{
  UINT16  CapHeaderOffset;
  UINT16  CapHeaderId;
  UINT64  DeviceBase;

  DeviceBase = PCI_SEGMENT_LIB_ADDRESS (Sbdf.Seg, Sbdf.Bus, Sbdf.Dev, Sbdf.Func, 0);

  ///
  /// Start to search at Offset 0x100
  /// Get Capability Header, A pointer value of 00h is used to indicate the last capability in the list.
  ///
  CapHeaderId     = 0;
  CapHeaderOffset = 0x100;
  while (CapHeaderOffset != 0 && CapHeaderId != 0xFFFF) {
    CapHeaderId = PciSegmentRead16 (DeviceBase + CapHeaderOffset);
    if (CapHeaderId == CapId) {
      return CapHeaderOffset;
    }
    ///
    /// Each capability must be DWORD aligned.
    /// The bottom two bits of all pointers are reserved and must be implemented as 00b
    /// although software must mask them to allow for future uses of these bits.
    ///
    CapHeaderOffset = (PciSegmentRead16 (DeviceBase + CapHeaderOffset + 2) >> 4) & ((UINT16) ~(BIT0 | BIT1));
  }

  return 0;
}

VOID
ConfigTcVc (
  IN SBDF       Sbdf
  )
{
    UINT16  CapHeaderOffsetExtd;

    CapHeaderOffsetExtd = AmiPcieFindExtendedCapId (Sbdf, 2);
    if (CapHeaderOffsetExtd == 0) {
        CapHeaderOffsetExtd = AmiPcieFindExtendedCapId (Sbdf, 9);
        if (CapHeaderOffsetExtd == 0) {
            return;
        }
    }

    DEBUG((DEBUG_INFO, "ConfigTcVc %02x:%02x:%02x:%02x offset %x\n", Sbdf.Seg, Sbdf.Bus, Sbdf.Dev, Sbdf.Func, CapHeaderOffsetExtd));
    //
    // TC0~7 map to VC0
    // Offset 0x14: VC Resource Control Register
    // BIT[7:0]: TC/VC Map
    //
    PciSegmentWrite8((SbdfToBase (Sbdf) + CapHeaderOffsetExtd + 0x14), 0xFF);
}

VOID
RecursiveTbtConfigTcVc (
  IN SBDF       Sbdf
  )
{
    SBDF          ChildSbdf = {0,0,0,0,0};
    PCI_DEV_TYPE  DevType;
    UINT32        Data32;

    DEBUG ((DEBUG_INFO, "RecursiveTbtConfigTcVc %02x:%02x:%02x:%02x START\n", Sbdf.Seg, Sbdf.Bus, Sbdf.Dev, Sbdf.Func));

    Data32    = PciSegmentRead32 (SbdfToBase (Sbdf)) + 1;

    if ((Data32 == 0) || (Data32 == 0xFF)) {
        DEBUG ((DEBUG_INFO, "Controller doesn't exist or it's not supported, value: %d\n", Data32));
        return;
    }

    DevType = GetDeviceType (Sbdf);
    DEBUG ((DEBUG_INFO, "DevType: %d\n", DevType));

    ConfigTcVc(Sbdf);

    if (HasChildBus (Sbdf, &ChildSbdf) == TRUE) {
        while (FindNextPcieChild (DevType, &ChildSbdf)) {
            RecursiveTbtConfigTcVc (ChildSbdf);
        }
    }

    DEBUG ((DEBUG_INFO, "RecursiveTbtConfigTcVc %02x:%02x:%02x:%02x END\n", Sbdf.Seg, Sbdf.Bus, Sbdf.Dev, Sbdf.Func));
}

VOID
ITbtConfigTcVcCap(VOID)
{
    EFI_STATUS      Status;
    ITBT_INFO_HOB   *ITbtInfoHob;
    UINT8           ITbtRootPortIndex;
    UINTN           RpSeg;
    UINTN           RpBus;
    UINTN           RpDev;
    UINTN           RpFun;
    SBDF            Sbdf = {0,0,0,0,0};

    DEBUG((DEBUG_INFO, "ITbtConfigTcVcCap enter\n"));

    ITbtInfoHob = (ITBT_INFO_HOB *) GetFirstGuidHob (&gITbtInfoHobGuid);
    if (ITbtInfoHob == NULL) {
        DEBUG((DEBUG_ERROR, "ITBT Hob not found\n"));
        return;
    }

    for (ITbtRootPortIndex = 0; ITbtRootPortIndex < MAX_ITBT_PCIE_PORT; ITbtRootPortIndex++) {
        if (ITbtInfoHob->ITbtRootPortConfig[ITbtRootPortIndex].ITbtPcieRootPortEn == 0) {
            continue;
        }

        Status = GetItbtPcieRpInfo(ITbtRootPortIndex, &RpSeg, &RpBus, &RpDev, &RpFun);
        if (EFI_ERROR(Status)) {
            DEBUG((DEBUG_ERROR, "Error! Fail to get ITBT root port info.\n"));
            continue;
        }
        DEBUG((DEBUG_INFO, "ITBT Root port Info: Segment %x, Bus %x, Dev %x, Func %x\n", RpSeg, RpBus, RpDev, RpFun));

        Sbdf.Seg = (UINT32)RpSeg;
        Sbdf.Bus = (UINT32)RpBus;
        Sbdf.Dev = (UINT32)RpDev;
        Sbdf.Func = (UINT32)RpFun;

        RecursiveTbtConfigTcVc (Sbdf);
    }
}


VOID
TbtHookAfterPciBus (
  VOID
  )
{
#if defined(PCI_EXPRESS_SUPPORT) && PCI_EXPRESS_SUPPORT
    ITbtConfigTcVcCap();
#endif
}
