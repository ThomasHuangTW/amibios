/** @file
  This is part of the implementation of DG2 OpRegion initialization.
  Software SCI interface between system BIOS, ASL code, and Graphics drivers.
  The code in this file will load the driver and initialize the interface

@copyright
  INTEL CONFIDENTIAL
  Copyright 2021 Intel Corporation.

  The source code contained or described herein and all documents related to the
  source code ("Material") are owned by Intel Corporation or its suppliers or
  licensors. Title to the Material remains with Intel Corporation or its suppliers
  and licensors. The Material may contain trade secrets and proprietary and
  confidential information of Intel Corporation and its suppliers and licensors,
  and is protected by worldwide copyright and trade secret laws and treaty
  provisions. No part of the Material may be used, copied, reproduced, modified,
  published, uploaded, posted, transmitted, distributed, or disclosed in any way
  without Intel's prior express written permission.

  No license under any patent, copyright, trade secret or other intellectual
  property right is granted to or conferred upon you by disclosure or delivery
  of the Materials, either expressly, by implication, inducement, estoppel or
  otherwise. Any license under such intellectual property rights must be
  express and approved by Intel in writing.

  Unless otherwise agreed by Intel in writing, you may not remove or alter
  this notice or any other notice embedded in Materials by Intel or
  Intel's suppliers or licensors in any way.

  This file contains an 'Intel Peripheral Driver' and is uniquely identified as
  "Intel Reference Module" and is licensed for Intel CPUs and chipsets under
  the terms of your license agreement with Intel or your vendor. This file may
  be modified by the user, subject to additional terms of the license agreement.

  @par Specification Reference:
  - OpRegion / Software SCI SPEC
**/
#include <IndustryStandard/Acpi.h>
#include <Protocol/AcpiSystemDescriptionTable.h>
#include <Library/BaseLib.h>
#include <Library/UefiLib.h>
#include <Library/IoLib.h>
#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/TimerLib.h>
#include <Protocol/AcpiTable.h>
#include <Protocol/PciIo.h>
#include <Library/PciSegmentLib.h>
#include <Library/CpuPlatformLib.h>
#include <PcieRegs.h>
#include <Register/SaRegsHostBridge.h>
#include "Dg2OpRegion.h"
#include "HybridGraphicsInfo.h"
#include <Protocol/PlatformNvsArea.h>
#include <SetupVariable.h>

GLOBAL_REMOVE_IF_UNREFERENCED DG2_OPREGION_PROTOCOL  Dg2OpRegion;

/**
  Check if the device id is DG2

  @param[in] UINT16      DeviceId

  @retval    BOOLEAN     TRUE if DG2 DeviceId , FALSE otherwise.

**/
BOOLEAN
IsDg2Device (
  IN UINT16  DeviceId
)
{
  switch (DeviceId) {
    case DG2_DEVICE_ID_1:
    case DG2_DEVICE_ID_2:
    case DG2_DEVICE_ID_3:
    case DG2_DEVICE_ID_4:
    case DG2_DEVICE_ID_5:
    case DG2_DEVICE_ID_6:
    case DG2_DEVICE_ID_7:
    case DG2_DEVICE_ID_8:
    case DG2_DEVICE_ID_9:
      return TRUE;
    default:
      return FALSE;
  }
}

/**
  This function gets registered as a callback to Update DG2 Graphics OpRegion after PCI enumeration for VRAMSR support

  @param[in] Event     - A pointer to the Event that triggered the callback.
  @param[in] Context   - A pointer to private data registered with the callback function.

**/
VOID
EFIAPI
UpdateDg2OnPciEnumComplete (
  IN EFI_EVENT    Event,
  IN VOID         *Context
  )
{
  EFI_STATUS                     Status;
  UINTN                          HandleCount;
  PCI_TYPE00                     Pci;
  UINTN                          Index;
  UINTN                          Segment;
  UINTN                          Bus;
  UINTN                          Device;
  UINTN                          Function;
  EFI_HANDLE                     *HandleBuffer;
  EFI_PCI_IO_PROTOCOL            *PciIo;
  PCI_DATA_STRUCTURE             *PcirBlockPtr;
  PCI_EXPANSION_ROM_HEADER       *LocalRomImage;
  PLATFORM_NVS_AREA_PROTOCOL     *PlatformNvsAreaProtocol;
  UINT64                         Dg2BaseAddress;
  UINT64                         ConfigDataSize;
  UINTN                          VariableSize;
  SETUP_DATA                     SetupVariables;
  BOOLEAN                        Dg2DeviceFound;
  VOID                           *ProtocolPointer;

  Bus              = 0;
  Device           = 0;
  Function         = 0;
  Dg2DeviceFound    = FALSE;

  DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete Start\n"));

  Status = gBS->LocateProtocol (&gEfiPciEnumerationCompleteProtocolGuid, NULL, (VOID **) &ProtocolPointer);
  if (EFI_ERROR (Status)) {
    return;
  }

  ///
  ///  Get the SA policy and the required Dg2 config block.
  ///
  VariableSize = sizeof (SETUP_DATA);
  ZeroMem (&SetupVariables, VariableSize);
  Status = gRT->GetVariable (
                  L"Setup",
                  &gSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SetupVariables
                  );
  ASSERT_EFI_ERROR (Status);

  ///
  ///  Locate the SA Global NVS Protocol.
  ///
  Status = gBS->LocateProtocol (&gPlatformNvsAreaProtocolGuid, NULL, (VOID **) &PlatformNvsAreaProtocol);
  ASSERT_EFI_ERROR (Status);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete - Not able to locate NVS protocol 0x%x \n", Status));
    return;
  }

  ///
  ///  Get all PCI IO protocols handles
  ///
  Status = gBS->LocateHandleBuffer (
                  ByProtocol,
                  &gEfiPciIoProtocolGuid,
                  NULL,
                  &HandleCount,
                  &HandleBuffer
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete -Not able to get PCI IO handles 0x%x \n", Status));
    return;
  }

  for (Index = 0; Index < HandleCount; Index++) {
    ///
    ///  Get the PCI IO Protocol Interface corresponding to each handle
    ///
    PciIo = NULL;

    Status = gBS->HandleProtocol (
                    HandleBuffer[Index],
                    &gEfiPciIoProtocolGuid,
                    (VOID **) &PciIo
                    );

    if (EFI_ERROR (Status)) {
      ///
      /// Not able to locate the pci io protocol, skip to the next device,
      ///
      continue;
    }

    Status = PciIo->Pci.Read (
                              PciIo,
                              EfiPciIoWidthUint32,
                              0,
                              sizeof (Pci) / sizeof (UINT32),
                              &Pci
                              );

    if (EFI_ERROR (Status) || (NULL == PciIo->RomImage)) {
      ///
      ///  If this PCI device doesn't have a ROM image, skip to the next device,
      ///
      continue;
    }

    LocalRomImage = PciIo->RomImage;
    PcirBlockPtr = (PCI_DATA_STRUCTURE *) ((UINTN) LocalRomImage + LocalRomImage->PcirOffset);
    if ((OPTION_ROM_SIGNATURE != LocalRomImage->Signature) || (NULL == PcirBlockPtr)) {
      ///
      ///  If this PCI device doesn't have a valid Option rom image or pcir block,
      ///  skip to the next device,
      ///
      continue;
    }

    ///
    /// If DG2 device is found then get the OpRegion start address, OpRegion offset and size
    ///
    if ((Pci.Hdr.VendorId == 0x8086) && (IsDg2Device (Pci.Hdr.DeviceId))) {
      Dg2DeviceFound  = TRUE;
      break;
    }
  }

  if (Dg2DeviceFound == FALSE) {
    DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete -DG2 Device not found\n"));
    return;
  }

  ///
  /// Find the b.d.f of the DG2 device
  ///
  Status = PciIo->GetLocation (
                      PciIo,
                      &Segment,
                      &Bus,
                      &Device,
                      &Function
                      );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete - Not able to locate the b.d.f of DG2 device 0x%x \n", Status));
    return;
  }

  DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete - DG2 device b.d.f 0x%x : 0x%x : 0x%x \n", Bus, Device, Function));
  Dg2BaseAddress = PCI_SEGMENT_LIB_ADDRESS (SA_SEG_NUM, Bus, Device, Function, 0);
  DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete - Dg2BaseAddress : 0x%x \n", Dg2BaseAddress));
  PlatformNvsAreaProtocol->Area->Dg2BaseAddress = Dg2BaseAddress;

  ///
  ///  Allocate NVS memory of OpRegion Size + 16KB of buffer for VBT which Gfx driver will copy into.
  ///
  ConfigDataSize = sizeof (DG2_OPREGION_STRUCTURE) + SIZE_16KB;

  ///
  ///  Allocate an ACPI NVS memory buffer as the DG2 NVS OpRegion.
  ///
  Status  = (gBS->AllocatePool) (EfiACPIMemoryNVS, ConfigDataSize, (VOID **) &Dg2OpRegion.OpRegion);
  ASSERT_EFI_ERROR (Status);
  DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete allocated Nvs OpRegion 0x%x \n", (UINT32) (UINTN) (Dg2OpRegion.OpRegion)));

  SetMem (Dg2OpRegion.OpRegion, ConfigDataSize, 0);
  PlatformNvsAreaProtocol->Area->Dg2OpRegionAddress = (UINT32) (UINTN) (Dg2OpRegion.OpRegion);

  ///
  /// Initialize OpRegion Header
  ///
  CopyMem (Dg2OpRegion.OpRegion->Header.SIGN, DG2_HEADER_SIGNATURE, sizeof (DG2_HEADER_SIGNATURE));
  ///
  /// Set OpRegion Size in KBs
  ///
  Dg2OpRegion.OpRegion->Header.SIZE = HEADER_SIZE / 1024;
  Dg2OpRegion.OpRegion->Header.OVER = (UINT32) (LShiftU64 (HEADER_OPREGION_VER, 16) + LShiftU64 (HEADER_OPREGION_REV, 8));

  ///
  /// All Mailboxes are supported.
  ///
  Dg2OpRegion.OpRegion->Header.MBOX = HEADER_MBOX_SUPPORT;

  ///
  /// Update DG2 Opregion fields
  ///
  if (SetupVariables.Dg2PlatformSupport == 1) {
    //
    // Set PCON BIT9 & BIT10 if External Gfx adapter is in MB-down config
    //
    Dg2OpRegion.OpRegion->Header.PCON |= (BIT9 | BIT10);
  }

  // For DG2 MBD RVP, BIT 12 & BIT 11 of PCON variable in DG2 Op-region are required to be set to support VRAM Self Refresh feature
  // By default enabling VRAM SR, oem can override this
  Dg2OpRegion.OpRegion->Header.PCON |= (BIT12 | BIT11);

  DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete - PCON 0x%x Nvs OpRegion 0x%x \n", Dg2OpRegion.OpRegion->Header.PCON, PlatformNvsAreaProtocol->Area->Dg2OpRegionAddress));
  ///
  ///  Set ASLS Register to the OpRegion physical memory address..
  ///
  PciSegmentWrite32 (Dg2BaseAddress + R_SA_DG2_ASLS_OFFSET, (UINT32) (UINTN) (Dg2OpRegion.OpRegion));
  DEBUG ((DEBUG_INFO, "UpdateDg2OnPciEnumComplete - Value at R_SA_DG2_ASLS_OFFSET 0x%x \n", (PciSegmentRead32 (Dg2BaseAddress + R_SA_DG2_ASLS_OFFSET))));
}

/**
  DG2 Op-Region Initialization for VRAM SR support

  @param[in] ImageHandle          Handle for the image of this driver
  @param[in] SystemTable          Pointer to the EFI System Table

  @retval EFI_SUCCESS             The function completed successfully
**/
EFI_STATUS
EFIAPI
DxeDg2OpregionInit (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
)
{
  CPU_FAMILY  CpuFamily;
  VOID        *Registration;

  CpuFamily = GetCpuFamily();

  if (CpuFamily == EnumCpuTglDtHalo) {
    ///
    /// Create PCI Enumeration Completed callback for DG2
    ///
    EfiCreateProtocolNotifyEvent (
      &gEfiPciEnumerationCompleteProtocolGuid,
      TPL_CALLBACK,
      UpdateDg2OnPciEnumComplete,
      NULL,
      &Registration
      );
  }

  return EFI_SUCCESS;
}
