/** @file
 Source code for the board PCH configuration Pcd init functions for Pre-Mmeory Init phase.

@copyright
  INTEL CONFIDENTIAL
  Copyright 2015 - 2021 Intel Corporation.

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

  This file contains a 'Sample Driver' and is licensed as such under the terms
  of your license agreement with Intel or your vendor. This file may be modified
  by the user, subject to the additional terms of the license agreement.

@par Specification Reference:
**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/PcdLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DebugLib.h>

#include <Library/PreSiliconEnvDetectLib.h>
#include <Include/PlatformBoardId.h>
//#include <PlatformBoardConfig.h>        // for USB 20 AFE & Root Port Clk Info.
#include <GpioTableTglHPreMem.h>

#include <Library/BoardConfigLib.h>
//#include "PchUsb2PhyTuningTable.h"
#include "PchUsbOcMappingTable.h"

/**
  Board Root Port Clock Info configuration init function for PEI pre-memory phase.

  @retval EFI_SUCCESS   The function completed successfully.
**/
EFI_STATUS
TglHRootPortClkInfoInit (
  VOID
  )
{
  PCD64_BLOB Clock[PCH_MAX_PCIE_CLOCKS];
  UINT32 Index;
  UINT16    BoardId;
  BoardId = PcdGet16 (PcdBoardId);

  //
  // The default clock assignment will be FREE_RUNNING, which corresponds to PchClockUsageUnspecified
  // This is safe but power-consuming setting. If Platform code doesn't contain port-clock map for a given board,
  // the clocks will keep on running anyway, allowing PCIe devices to operate. Downside is that clocks will
  // continue to draw power. To prevent this, remember to provide port-clock map for every board.
  //
  for (Index = 0; Index < PCH_MAX_PCIE_CLOCKS; Index++) {
    Clock[Index].PcieClock.ClkReqSupported = TRUE;
    Clock[Index].PcieClock.ClockUsage = FREE_RUNNING;
  }

  ///
  /// Assign ClkReq signal to root port. (Base 0)
  /// For LP, Set 0 - 6
  /// For H,  Set 0 - 15
  /// Note that if GbE is enabled, ClkReq assigned to GbE will not be available for Root Port.
  ///
  switch (BoardId) {
    case BoardIdTglHDdr4SODimmBEP:
      Clock[0].PcieClock.ClockUsage = NOT_USED;
      Clock[1].PcieClock.ClockUsage = NOT_USED;
      Clock[2].PcieClock.ClockUsage = NOT_USED;
      Clock[3].PcieClock.ClockUsage = PCIE_PCH + 7;     //M.2 Wifi
      Clock[4].PcieClock.ClockUsage = NOT_USED;
      Clock[5].PcieClock.ClockUsage = PCIE_PCH + 16;    //X4 M.2 SSD
      Clock[6].PcieClock.ClockUsage = NOT_USED;
      Clock[7].PcieClock.ClockUsage = PCIE_PEG + 0;
      Clock[8].PcieClock.ClockUsage = LAN_CLOCK;        //GbE
      Clock[9].PcieClock.ClockUsage = PCIE_PEG + 1;
      Clock[10].PcieClock.ClockUsage = NOT_USED;
      Clock[11].PcieClock.ClockUsage = NOT_USED;
      Clock[12].PcieClock.ClockUsage = NOT_USED;
      Clock[13].PcieClock.ClockUsage = NOT_USED;
      Clock[14].PcieClock.ClockUsage = NOT_USED;
      Clock[15].PcieClock.ClockUsage = NOT_USED;
      break;

    case BoardIdTglHDdr4SODimm:
    default:
      if (PcdGet16(PcdBoardBomId) == BomIdTglHDdr4SODimmCfg5) {
        Clock[0].PcieClock.ClockUsage = NOT_USED;
        Clock[1].PcieClock.ClockUsage = NOT_USED;
        Clock[2].PcieClock.ClockUsage = PCIE_PCH + 7;
        Clock[3].PcieClock.ClockUsage = PCIE_PEG + 2;
        Clock[4].PcieClock.ClockUsage = PCIE_PEG + 3;
        Clock[5].PcieClock.ClockUsage = PCIE_PCH + 16;
        Clock[6].PcieClock.ClockUsage = PCIE_PCH + 8;
        Clock[7].PcieClock.ClockUsage = PCIE_PEG + 0;
        Clock[8].PcieClock.ClockUsage = LAN_CLOCK;        //GbE
        Clock[9].PcieClock.ClockUsage = PCIE_PEG + 1;
        Clock[10].PcieClock.ClockUsage = PCIE_PCH + 5;
        Clock[11].PcieClock.ClockUsage = NOT_USED;
        Clock[12].PcieClock.ClockUsage = NOT_USED;
        Clock[13].PcieClock.ClockUsage = NOT_USED;
        Clock[14].PcieClock.ClockUsage = NOT_USED;
        Clock[15].PcieClock.ClockUsage = NOT_USED;
      } else {
        Clock[0].PcieClock.ClockUsage = PCIE_PCH + 20;
        Clock[1].PcieClock.ClockUsage = PCIE_PCH;
        Clock[2].PcieClock.ClockUsage = PCIE_PEG + 2;     //PEG11
        Clock[3].PcieClock.ClockUsage = PCIE_PCH + 7;
        Clock[4].PcieClock.ClockUsage = PCIE_PEG + 3;     //PEG12
        Clock[5].PcieClock.ClockUsage = PCIE_PCH + 16;
        Clock[6].PcieClock.ClockUsage = PCIE_PCH + 8;     //CFG3: M.2 WWAN
        Clock[7].PcieClock.ClockUsage = PCIE_PEG + 0;     //PEG60
        Clock[8].PcieClock.ClockUsage = LAN_CLOCK;        //GbE
        Clock[9].PcieClock.ClockUsage = PCIE_PEG + 1;     //PEG10
        Clock[10].PcieClock.ClockUsage = PCIE_PCH + 5;
        Clock[11].PcieClock.ClockUsage = NOT_USED;
        Clock[12].PcieClock.ClockUsage = NOT_USED;
        Clock[13].PcieClock.ClockUsage = NOT_USED;
        Clock[14].PcieClock.ClockUsage = NOT_USED;
        Clock[15].PcieClock.ClockUsage = NOT_USED;
      }
      break;
  }
  PcdSet64S (PcdPcieClock0,  Clock[ 0].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock1,  Clock[ 1].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock2,  Clock[ 2].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock3,  Clock[ 3].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock4,  Clock[ 4].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock5,  Clock[ 5].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock6,  Clock[ 6].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock7,  Clock[ 7].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock8,  Clock[ 8].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock9,  Clock[ 9].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock10, Clock[10].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock11, Clock[11].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock12, Clock[12].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock13, Clock[13].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock14, Clock[14].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over
  PcdSet64S (PcdPcieClock15, Clock[15].Blob); // @todo Those individual PCDs should probably be replaced with something like a VOID* that can be iterated over

  return EFI_SUCCESS;
}

/**
  Board USB related configuration init function for PEI pre-memory phase.

  @param[in]  VOID

  @retval EFI_SUCCESS   The function completed successfully.
**/
EFI_STATUS
TglHUsbConfigInit (
  VOID
  )
{
  UINT16    BoardId;
  BoardId = PcdGet16 (PcdBoardId);
  USB_OC_MAP_TABLE   *Usb2OcMappingTable;
  USB_OC_MAP_TABLE   *Usb3OcMappingTable;

  //
  // USB2 PHY settings.
  //
  PcdSet32S (PcdUsb2PhyTuningTable, (UINT32) &mUsb2PhyTuningTable);

  //
  // USB Port Over Current Pin
  //
  switch (BoardId) {
    case BoardIdTglHDdr4SODimmBEP:
      Usb2OcMappingTable = &mTglHBepUsb2OverCurrentMappingTable;
      Usb3OcMappingTable = &mTglHBepUsb3OverCurrentMappingTable;
      break;
  default:
      Usb2OcMappingTable = &mTglHUsb2VwOverCurrentMappingTable;
      Usb3OcMappingTable = &mTglHUsb3OverCurrentMappingTable;
      break;
  }

  PcdSet32S (PcdUsb2OverCurrentPinTable, (UINT32) Usb2OcMappingTable);
  PcdSet32S (PcdUsb3OverCurrentPinTable, (UINT32) Usb3OcMappingTable);

  return EFI_SUCCESS;
}

/**
  Board GPIO Group Tier configuration init function for PEI pre-memory phase.

  @param[in]  BoardId   An unsigned integrer represent the board id.

  @retval EFI_SUCCESS   The function completed successfully.
**/
VOID
TglHGpioGroupTierInit (
  VOID
  )
{
  //
  // GPIO Group Tier
  //
  PcdSet32S (PcdGpioGroupToGpeDw0, 0);
  PcdSet32S (PcdGpioGroupToGpeDw1, 0);
  PcdSet32S (PcdGpioGroupToGpeDw2, 0);

  return;
}

/**
  GPIO init function for PEI pre-memory phase.

  @param[in]  BoardId   An unsigned integrer represent the board id.

  @retval EFI_SUCCESS   The function completed successfully.
**/
EFI_STATUS
TglHGpioTablePreMemInit (
  IN UINT16 BoardId
  )
{
  EFI_STATUS         Status = EFI_SUCCESS;
  //
  // GPIO Table Init, Update PreMem GPIO table to PcdBoardGpioTablePreMem
  //
  BoardId = PcdGet16 (PcdBoardId);
  DEBUG((DEBUG_INFO, "TglHGpioTablePreMemInit: BoardId-> x%x\n", BoardId));
  if (IsSimicsEnvironment()) {
    DEBUG ((DEBUG_INFO, "Simics Environment : GpioTablePreMemTglHDdr4Simics Update\n"));
    ConfigureGpioTabletoPCD (mGpioTablePreMemTglHDdr4Simics, PRE_MEM);
  } else {
      switch (BoardId) {
        case BoardIdTglHDdr4SODimmBEP:
          ConfigureGpioTabletoPCD (mGpioTablePreMemTglHDdr4Bep, PRE_MEM);
        break;

        case BoardIdTglHDdr4SODimm:
        default:
          if (PcdGetBool (PcdDgpuPowerEnable) == TRUE) {
            PcdSet32S (PcdBoardGpioTableDgpuOnEarlyPreMem, (UINTN) mGpioTableTglHDdr4DgpuActiveLowOnPreMem);
            PcdSet16S (PcdBoardGpioTableDgpuOnEarlyPreMemSize, sizeof (mGpioTableTglHDdr4DgpuActiveLowOnPreMem) / sizeof (GPIO_INIT_CONFIG));
          } else {
              PcdSet32S (PcdBoardGpioTableDgpuOnEarlyPreMem, (UINTN) mGpioTableTglHDdr4DgpuActiveHighOnPreMem);
              PcdSet16S (PcdBoardGpioTableDgpuOnEarlyPreMemSize, sizeof (mGpioTableTglHDdr4DgpuActiveHighOnPreMem) / sizeof (GPIO_INIT_CONFIG));
          }
          if (PcdGet16(PcdBoardBomId) == BomIdTglHDdr4SODimmCfg3) {
            PcdSet32S (PcdBoardGpioTableWwanOnEarlyPreMem, (UINTN) mGpioTableTglHDdr4WwanOnEarlyPreMem);
            PcdSet16S (PcdBoardGpioTableWwanOnEarlyPreMemSize, sizeof (mGpioTableTglHDdr4WwanOnEarlyPreMem) / sizeof (GPIO_INIT_CONFIG));
            PcdSet32S (PcdBoardGpioTableWwanOffEarlyPreMem, (UINTN) mGpioTableTglHDdr4WwanOffEarlyPreMem);
            PcdSet16S (PcdBoardGpioTableWwanOffEarlyPreMemSize, sizeof (mGpioTableTglHDdr4WwanOffEarlyPreMem) / sizeof (GPIO_INIT_CONFIG));
            ConfigureGpioTabletoPCD (mGpioTablePreMemTglHDdr4, PRE_MEM);
            ConfigureGpioTabletoPCD (mGpioTableEarlyPreMemTglHDdr4, EARLY_PRE_MEM);
          } else if (PcdGet16(PcdBoardBomId) == BomIdTglHDdr4SODimmCfg5) {
            ConfigureGpioTabletoPCD (mGpioTablePreMemTglHDdr4Cfg5, PRE_MEM);
            ConfigureGpioTabletoPCD (mGpioTableEarlyPreMemTglHDdr4Cfg5, EARLY_PRE_MEM);
          } else {
            ConfigureGpioTabletoPCD (mGpioTablePreMemTglHDdr4, PRE_MEM);
            ConfigureGpioTabletoPCD (mGpioTableEarlyPreMemTglHDdr4, EARLY_PRE_MEM);
          }
        break;
      }
  }
  return Status;
}

/**
  DP-In GPIO init function for PEI pre-memory phase.

  @retval EFI_SUCCESS       The function completed successfully.
  @retval EFI_UNSUPPORTED   Get PCD fail.
**/
EFI_STATUS
TglHPcdBoardDpInGpioTableInit (
  VOID
  )
{
  UINTN                    Size;
  EFI_STATUS               Status = EFI_SUCCESS;
  DPIN_GPIO_DATA_ARRAY     *DpInGpioDataArrayPtr;
  UINT8                    Index;
  UINT16                   BoardId;

  BoardId = PcdGet16 (PcdBoardId);
  switch (BoardId) {
    case BoardIdTglHDdr4SODimmBEP:
      //Dp sink port GPIO NC
      break;
    default:
      //
      // DP-IN GPIO Table Init.
      //

      // APTIOV_OVERRIDE_RC_START - CppCheck inline supress
      // cppcheck-suppress unreadVariable
      // APTIOV_OVERRIDE_RC_END - CppCheck inline supress
      Size = 0;
      DpInGpioDataArrayPtr = PcdGetPtr (PcdBoardDpInGpioTable);
      if (DpInGpioDataArrayPtr == NULL) {
        DEBUG ((DEBUG_ERROR, "Can not find proper BoardId result in GpioTable = NULL, Assert!\n"));
        return EFI_UNSUPPORTED;
      }

      ZeroMem (DpInGpioDataArrayPtr, sizeof (DPIN_GPIO_DATA_ARRAY));
      if (IsSimicsEnvironment ()) {
        DEBUG ((DEBUG_INFO, "Simics Environment : GpioTablePreMemTglHDdr4Simics Update\n"));
        DpInGpioDataArrayPtr->NumberOfDpInPort = 4;
        for (Index = 0; (Index < DpInGpioDataArrayPtr->NumberOfDpInPort) && (Index < MAX_DPIN_EXT_PORT); Index++) {
          CopyMem (&(DpInGpioDataArrayPtr->DpInGpioConfig[Index]), &mDpInGpioTablePreMemTglHDdr4.DpInGpioConfig[Index], sizeof (DPIN_GPIO_DATA));
        }
      } else {
        DpInGpioDataArrayPtr->NumberOfDpInPort = mDpInGpioTablePreMemTglHDdr4.NumberOfDpInPort;
        for (Index = 0; (Index < DpInGpioDataArrayPtr->NumberOfDpInPort) && (Index < MAX_DPIN_EXT_PORT); Index++ ) {
          CopyMem (&(DpInGpioDataArrayPtr->DpInGpioConfig[Index]), &mDpInGpioTablePreMemTglHDdr4.DpInGpioConfig[Index], sizeof (DPIN_GPIO_DATA));
        }
      }

      Size = (UINTN) (sizeof (DPIN_GPIO_DATA_ARRAY));
      Status = PcdSetPtrS (PcdBoardDpInGpioTable, &Size, DpInGpioDataArrayPtr);
      ASSERT_EFI_ERROR (Status);
      break;
    }

  return Status;
}
