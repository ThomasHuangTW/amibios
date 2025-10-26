/** @file
  The DXE CPU PCIE RP Library Implements After Memory PEIM

@copyright
  INTEL CONFIDENTIAL
  Copyright 2019 - 2021 Intel Corporation.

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
**/
#include <Base.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/IoLib.h>
#include <Library/DebugLib.h>
#include <Ppi/SiPolicy.h>
#include <Library/HobLib.h>
#include <Library/PciSegmentLib.h>
#include <IndustryStandard/Pci22.h>
#include <Protocol/SaPolicy.h>
#include <Protocol/SaNvsArea.h>
#include <Library/PcdLib.h>
#include <Library/UsbLib.h>
#include <Library/PciExpressHelpersLib.h>
#include <Library/BaseMemoryLib.h>
#include <ConfigBlock/PcieDxeConfig.h>
#include <Register/SaRegsHostBridge.h>
#include <PcieRegs.h>
#include <Library/CpuPcieInitCommon.h>
#include <Library/PcdLib.h>

/**
Update CPU PCIE RP NVS AREA tables

**/
VOID
UpdateCpuPcieNVS (
  VOID
  )
{
  EFI_STATUS                       Status;
  PCIE_DXE_CONFIG                  *PcieDxeConfig;
  SA_POLICY_PROTOCOL               *SaPolicy;
  SYSTEM_AGENT_NVS_AREA_PROTOCOL   *SaNvsAreaProtocol;
  UINTN                            CpuPcieRpDev;
  UINTN                            CpuPcieRpFunc;
  UINTN                            RpIndex;
  UINT8                            EndpointBus;
  UINTN                            RootBaseAddress;
  UINT8                            Index;
  UINT8                            TempPciBus;
  UINT64                           EpBase;

  DEBUG ((DEBUG_INFO, "Update Cpu Pcie NVS Area.\n"));

  Status = gBS->LocateProtocol (&gSaPolicyProtocolGuid, NULL, (VOID **) &SaPolicy);
  ASSERT_EFI_ERROR (Status);

  Status = GetConfigBlock ((VOID *)SaPolicy, &gPcieDxeConfigGuid, (VOID *)&PcieDxeConfig);
  ASSERT_EFI_ERROR (Status);

  Status = gBS->LocateProtocol (&gSaNvsAreaProtocolGuid, NULL, (VOID **) &SaNvsAreaProtocol);
  if (Status != EFI_SUCCESS) {
    DEBUG ((DEBUG_ERROR, "Locate SA NVS Area failed.\n"));
    return;
  }

  //
  // Update ACPI NVS variable with corresponding Root port's BDF
  //
  for (RpIndex = 0; RpIndex < GetMaxCpuPciePortNum (); RpIndex++) {
    GetCpuPcieRpDevFun (RpIndex, &CpuPcieRpDev, &CpuPcieRpFunc);
    ///
    /// Get the PCIe Port Base Address to find Secondary bus number & sub-ordinate bus number
    ///
    RootBaseAddress = PCI_SEGMENT_LIB_ADDRESS (SA_SEG_NUM, SA_MC_BUS, (UINT32) CpuPcieRpDev, (UINT32) CpuPcieRpFunc, 0);

    TempPciBus  = (UINT8) (PcdGet8 (PcdSiliconInitTempPciBusMin));
    //
    // Assign bus numbers to the root port
    //
    PegPciSegmentAndThenOr32 (
      RootBaseAddress + PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET,
      (UINT32) ~B_PCI_BRIDGE_BNUM_SBBN_SCBN,
      ((UINT32) (TempPciBus << 8)) | ((UINT32) (TempPciBus << 16))
      );

    EpBase = PCI_SEGMENT_LIB_ADDRESS(SA_SEG_NUM, TempPciBus, 0, 0, 0);
    PciSegmentWrite16 (EpBase + PCI_VENDOR_ID_OFFSET, 0x8086);

    ///
    /// Get the Endpoint PCIe Port Bus number by reading secondary bus offset.
    ///
    EndpointBus = PciSegmentRead8 (RootBaseAddress + PCI_BRIDGE_SECONDARY_BUS_REGISTER_OFFSET);
    DEBUG((DEBUG_INFO, "EndpointBus = %d\n", EndpointBus));

    if (PciSegmentRead8 (PCI_SEGMENT_LIB_ADDRESS(SA_SEG_NUM, EndpointBus, SA_TEMP_DGPU_DEV, SA_TEMP_DGPU_FUN, R_PCI_BCC_OFFSET)) == PCI_CLASS_BRIDGE) {
      DEBUG((DEBUG_INFO, "Bridge present\n"));
      if (CpuPcieRpDev == SA_PEG_DEV_NUM) {
        switch (CpuPcieRpFunc) {

          case 0:
            SaNvsAreaProtocol->Area->IsBridgeDeviceBehindPeg1 = TRUE;
            break;

          case 1:
            SaNvsAreaProtocol->Area->IsBridgeDeviceBehindPeg2 = TRUE;
            break;

          case 2:
            SaNvsAreaProtocol->Area->IsBridgeDeviceBehindPeg3 = TRUE;
            break;

          default:
            SaNvsAreaProtocol->Area->IsBridgeDeviceBehindPeg1 = TRUE;

        }
      }
      for (Index = EndpointBus; Index < 0xFF; Index++) {
        EndpointBus = PciSegmentRead8 (PCI_SEGMENT_LIB_ADDRESS(SA_SEG_NUM, EndpointBus, SA_TEMP_DGPU_DEV, SA_TEMP_DGPU_FUN, PCI_BRIDGE_SECONDARY_BUS_REGISTER_OFFSET));
        if (EndpointBus == 0x00) {
          break;
        }
      }
      PegPciSegmentAnd32 (
        RootBaseAddress + PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET,
        (UINT32) ~B_PCI_BRIDGE_BNUM_SBBN_SCBN
        );
    }
  }



  SaNvsAreaProtocol->Area->PegLtrMaxSnoopLatency = V_SA_LTR_MAX_SNOOP_LATENCY_VALUE;
  SaNvsAreaProtocol->Area->PegLtrMaxNoSnoopLatency = V_SA_LTR_MAX_NON_SNOOP_LATENCY_VALUE;
}