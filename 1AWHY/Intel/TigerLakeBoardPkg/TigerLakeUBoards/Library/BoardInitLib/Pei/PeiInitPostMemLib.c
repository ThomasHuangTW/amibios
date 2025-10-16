/** @file

@copyright
  INTEL CONFIDENTIAL
  Copyright 2017 - 2021 Intel Corporation.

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

#include <PiPei.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>

#include <Library/SiliconInitLib.h>
#include <Library/PreSiliconEnvDetectLib.h>
#include <Library/BoardConfigLib.h>

#include "GpioTableTglUPostMem.h"
#include <Pins/GpioPinsVer1Lp.h>
#include <Library/PeiServicesLib.h>
#include <Library/IoLib.h>
#include <Library/GpioLib.h>
#include <PlatformBoardId.h>
#include <PlatformBoardConfig.h>
#include <UsbTypeC.h>

//GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableTglUp3Ddr4[];

//#include <AmiLib.h>
//#include <AmiPreMemGpioTable.h>
//#include <AmiGpioTable.h>
//#include <PlatformBoardId.h>
//#include <Library/PreSiliconEnvDetectLib.h>
/**
  Tigerlake U boards configuration init function for PEI post memory phase.

  @retval EFI_SUCCESS             The function completed successfully.
**/
EFI_STATUS
EFIAPI
TglUGpioTableInit (
  VOID
  )
{
  EFI_STATUS        Status;
  GPIO_INIT_CONFIG  *GpioTable;
  UINT16    BoardId;
  //
  // GPIO Table Init, Update PostMem GPIO table to PcdBoardGpioTable
  //
  Status = EFI_SUCCESS;
  GpioTable = NULL;
  //
  // GPIO Table Init
  //
  BoardId = PcdGet16(PcdBoardId);

  switch (BoardId) {
    case BoardIdTglUDdr4:
      GpioTable = mGpioTableTglUp3Ddr4;
      if (IsSimicsEnvironment()) {
        DEBUG ((DEBUG_INFO, "Simics Environment : GpioTableTglUDdr4Simics Update\n"));
        GpioTable = mGpioTableTglUDdr4Simics;
      }
      break;
    case BoardIdTglULp4Type4:
    case BoardIdTglULp4Exs:
    case BoardIdTglULp5Type3:
    case BoardIdTglULp5Type4:
      //U0T02# GpioTable = mGpioTableTglUDdr4;
      if (IsSimicsEnvironment()) {
        DEBUG ((DEBUG_INFO, "Simics Environment : GpioTableTglUDdr4Simics Update\n"));
        GpioTable = mGpioTableTglUDdr4Simics;
      }
      break;
    case BoardIdTglULp4Aep:
      GpioTable = mGpioTableTglULp4Aep;
      break;
    case BoardIdTglULp4Dg1Aep:
      GpioTable = mGpioTableTglULp4Dg1Aep;
      break;
    case BoardIdTglULp4Gcs:
      GpioTable = mGpioTableTglULp4Gcs;
      break;
  }
  if (GpioTable != NULL) {
    ConfigureGpioTabletoPCD (GpioTable, POST_MEM);
  } else {
    DEBUG ((DEBUG_INFO, "PostMem GpioTable is NULL\n"));
  }

  return Status;
}

/**
  Board I2C pads termination configuration init function for PEI pre-memory phase.
**/
VOID
TglUSerialIoI2cPadsTerminationInit (
  VOID
  )
{
}

/**
  Touch panel GPIO init function for PEI post memory phase.
**/
VOID
TglUTouchPanelGpioInit (
  VOID
  )
{
  PcdSet32S (PcdBoardGpioTableTouchPanel1,  (UINTN) mTglUTouchPanel1GpioTable);
  PcdSet16S (PcdBoardGpioTableTouchPanel1Size,  sizeof(mTglUTouchPanel1GpioTable)/ sizeof(GPIO_INIT_CONFIG));
  PcdSet32S (PcdBoardGpioTableTouchPanel2,  (UINTN) mTglUTouchPanel2GpioTable);
  PcdSet16S (PcdBoardGpioTableTouchPanel2Size,  sizeof(mTglUTouchPanel2GpioTable)/ sizeof(GPIO_INIT_CONFIG));
}


/**
  CVF GPIO init function for PEI post memory phase.
**/
VOID
TglUCvfGpioInit (
  VOID
  )
{
  PcdSet32S (PcdBoardGpioTableCvf,  (UINTN) mTglUCvfGpioTable);
  PcdSet16S (PcdBoardGpioTableCvfSize,  sizeof(mTglUCvfGpioTable)/ sizeof(GPIO_INIT_CONFIG));
}

/**
  Tsn device GPIO init function for PEI post memory phase.
**/
VOID
TglUTsnDeviceGpioInit (
  VOID
  )
{
#if FixedPcdGet8(PcdEmbeddedEnable) == 0x1
  PcdSet32S (PcdBoardGpioTableTsnDevice,  (UINTN) mTglUTsnDeviceGpioTable);
  PcdSet16S (PcdBoardGpioTableTsnDeviceSize,  sizeof(mTglUTsnDeviceGpioTable)/ sizeof(GPIO_INIT_CONFIG));
#endif
}

/**
  HDA VerbTable init function for PEI post memory phase.
**/
VOID
TglUHdaVerbTableInit (
  VOID
  )
{
  HDAUDIO_VERB_TABLE *VerbTable;
  HDAUDIO_VERB_TABLE *VerbTable2;

  VerbTable  = NULL;
  VerbTable2 = NULL;

  DEBUG ((DEBUG_INFO, "HDA: Init default verb tables (Realtek ALC700 and ALC701)\n"));
  VerbTable = &HdaVerbTableAlc711;
  VerbTable2 = &HdaVerbTableAlc701;

  PcdSet32S (PcdHdaVerbTable, (UINT32) VerbTable);
  PcdSet32S (PcdHdaVerbTable2, (UINT32) VerbTable2);

  PcdSet32S (PcdDisplayAudioHdaVerbTable, (UINT32) &HdaVerbTableDisplayAudio);

  // TGL POR Codecs - Realtek ALC700, ALC701, ALC274 (external - connected via HDA header)
  PcdSet32S (PcdCommonHdaVerbTable1, (UINT32) &HdaVerbTableAlc711);

  PcdSet32S (PcdCommonHdaVerbTable2, (UINT32) &HdaVerbTableAlc701);

  PcdSet32S (PcdCommonHdaVerbTable3, (UINT32) &HdaVerbTableAlc274);

  return;
}

/**
  Misc. init function for PEI post memory phase.
**/
VOID
TglUBoardMiscInit (
  VOID
  )
{
  UINT16    BoardId;
  BoardId = PcdGet16(PcdBoardId);
  PcdSet8S (PcdSataPortsEnable0, 0x1);
  PcdSetBoolS (PcdSataLedEnable, FALSE);
  PcdSetBoolS (PcdVrAlertEnable, FALSE);
  PcdSetBoolS (PcdPchThermalHotEnable, FALSE);
  PcdSetBoolS (PcdMemoryThermalSensorGpioCPmsyncEnable, FALSE);
  PcdSetBoolS (PcdMemoryThermalSensorGpioDPmsyncEnable, FALSE);

  //
  // For PCIe Slot1 - x4 Connector
  //
  PcdSet32S (PcdPcieSlot1WakeGpioPin, GPIO_VER2_LP_GPP_F5);
  PcdSet8S (PcdPcieSlot1RootPort, 5);
  PcdSet32S (PcdDg1VramSRGpio, GPIO_VER2_LP_GPP_F20);
  PcdSetBoolS (PcdDg1VramSRGpioPolarity, PIN_GPIO_ACTIVE_LOW);

  //
  // For PCIe Slot2 - x1 Connector
  //
  PcdSet32S (PcdPcieSlot2WakeGpioPin, GPIO_VER2_LP_GPP_F4);
  PcdSet32S (PcdPchPCIeSlot2PwrEnableGpioNo, GPIO_VER2_LP_GPP_F9);
  PcdSet32S (PcdPchPCIeSlot2RstGpioNo, GPIO_VER2_LP_GPP_F10);
  PcdSetBoolS (PcdPchPCIeSlot2PwrEnableGpioPolarity, PIN_GPIO_ACTIVE_HIGH);
  PcdSetBoolS (PcdPchPCIeSlot2RstGpioPolarity, PIN_GPIO_ACTIVE_LOW);
  PcdSet8S (PcdPcieSlot2RootPort, 8);

  //
  // MIPI CAM
  //
  PcdSetBoolS(PcdMipiCamGpioEnable, TRUE);

  switch (BoardId) {
    case BoardIdTglUDdr4:
    case BoardIdTglULp4Type4:
    case BoardIdTglULp4Exs:
    case BoardIdTglULp5Type3:
    case BoardIdTglULp5Type4:
    case BoardIdTglULp4Dg1Aep:
      //
      // PCH M.2 SSD and Sata port
      //
      PcdSet32S (PcdPchSsd1PwrEnableGpioNo, GPIO_VER2_LP_GPP_B16);  // PCH M.2 SSD power enable gpio pin
      PcdSet32S (PcdPchSsd1RstGpioNo, GPIO_VER2_LP_GPP_H0);  // PCH M.2 SSD reset gpio pin
      PcdSetBoolS (PcdPchSsd1PwrEnableGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // PCH M.2 SSD power enable gpio pin polarity
      PcdSetBoolS (PcdPchSsd1RstGpioPolarity, PIN_GPIO_ACTIVE_LOW);  // PCH M.2 SSD reset gpio pin polarity
      PcdSet32S (PcdPchSataPortPwrEnableGpioNo, GPIO_VER2_LP_GPP_B4);  // Sata port power pin
      PcdSetBoolS (PcdPchSataPortPwrEnableGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Sata port power pin polarity
      //
      // Touch Pad and Panels 0 & 1
      //
      PcdSet32S (PcdTouchpadIrqGpio, GPIO_VER2_LP_GPP_C8);  // Touch Pad Interrupt Pin
      PcdSetBoolS (PcdTouchpadIrqGpioPolarity, PIN_GPIO_ACTIVE_LOW);  // Touch Pad Interrupt pin polarity
      PcdSet32S (PcdTouchpanelIrqGpio, GPIO_VER2_LP_GPP_E17);  // Touch 0 Interrupt Pin
      PcdSet32S (PcdTouchpanelPwrEnableGpio, GPIO_VER2_LP_GPP_H14);  // Touch 0 power enable pin
      PcdSet32S (PcdTouchpanelRstGpio, GPIO_VER2_LP_GPP_E6);  // Touch 0 reset pin
      PcdSetBoolS (PcdTouchpanelIrqGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 0 Interrupt Pin polarity
      PcdSetBoolS (PcdTouchpanelPwrEnableGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 0 power enable pin polarity
      PcdSetBoolS (PcdTouchpanelRstGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 0 reset pin polarity
      PcdSet32S (PcdTouchpanel1IrqGpio, GPIO_VER2_LP_GPP_F18);  // Touch 1 Interrupt Pin
      PcdSet32S (PcdTouchpanel1PwrEnableGpio, GPIO_VER2_LP_GPP_F7);  // Touch 1 power enable pin
      PcdSet32S (PcdTouchpanel1RstGpio, GPIO_VER2_LP_GPP_F17);  // Touch 1 reset pin
      PcdSetBoolS (PcdTouchpanel1IrqGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 1 Interrupt Pin polarity
      PcdSetBoolS (PcdTouchpanel1PwrEnableGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 1 power enable pin polarity
      PcdSetBoolS (PcdTouchpanel1RstGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 1 reset pin polarity
      //
      // WLAN
      //
      PcdSet32S (PcdWlanWakeGpio, GPIO_VER2_LP_GPP_C23);  // WiFi wake pin
      PcdSet8S (PcdWlanRootPortNumber, 3);
      break;
    case BoardIdTglULp4Aep:
      //
      // PCH M.2 SSD and Sata port
      //
      PcdSet32S (PcdPchSsd1PwrEnableGpioNo, GPIO_VER2_LP_GPP_B16);  // PCH M.2 SSD power enable gpio pin
      PcdSet32S (PcdPchSsd1RstGpioNo, GPIO_VER2_LP_GPP_H0);  //PCH M.2 SSD reset gpio pin
      PcdSetBoolS (PcdPchSsd1PwrEnableGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // PCH M.2 SSD power enable gpio pin polarity
      PcdSetBoolS (PcdPchSsd1RstGpioPolarity, PIN_GPIO_ACTIVE_LOW);  // PCH M.2 SSD reset gpio pin polarity
      //
      // Touch Pad and Panels 0 & 1
      //
      PcdSet32S (PcdTouchpadIrqGpio, GPIO_VER2_LP_GPP_C8);  // Touch Pad Interrupt Pin
      PcdSetBoolS (PcdTouchpadIrqGpioPolarity, PIN_GPIO_ACTIVE_LOW);  // Touch Pad Interrupt pin polarity
      PcdSet32S (PcdTouchpanelIrqGpio, GPIO_VER2_LP_GPP_E17);  // Touch 0 Interrupt Pin
      PcdSet32S (PcdTouchpanelRstGpio, GPIO_VER2_LP_GPP_E6);  // Touch 0 reset pin
      PcdSetBoolS (PcdTouchpanelIrqGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 0 Interrupt Pin polarity
      PcdSetBoolS (PcdTouchpanelRstGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 0 reset pin polarity
      break;
    case BoardIdTglULp4Gcs:
      //
      // PCH M.2 SSD and Sata port
      //
      PcdSet32S (PcdPchSsd1PwrEnableGpioNo, GPIO_VER2_LP_GPP_B16);  // PCH M.2 SSD power enable gpio pin
      PcdSet32S (PcdPchSsd1RstGpioNo, GPIO_VER2_LP_GPP_H0);  //PCH M.2 SSD reset gpio pin
      PcdSetBoolS (PcdPchSsd1PwrEnableGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // PCH M.2 SSD power enable gpio pin polarity
      //
      // Touch Pad and Panels 0 & 1
      //
      PcdSet32S (PcdTouchpadIrqGpio, GPIO_VER2_LP_GPP_C8);  // Touch Pad Interrupt Pin
      PcdSetBoolS (PcdTouchpadIrqGpioPolarity, PIN_GPIO_ACTIVE_LOW);  // Touch Pad Interrupt pin polarity
      PcdSet32S (PcdTouchpanelIrqGpio, GPIO_VER2_LP_GPP_E17);  // Touch 0 Interrupt Pin
      PcdSet32S (PcdTouchpanelRstGpio, GPIO_VER2_LP_GPP_E6);  // Touch 0 reset pin
      PcdSetBoolS (PcdTouchpanelIrqGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 0 Interrupt Pin polarity
      PcdSetBoolS (PcdTouchpanelRstGpioPolarity, PIN_GPIO_ACTIVE_HIGH);  // Touch 0 reset pin polarity
      break;
  }
  return;
}

/**
  Tbt init function for PEI post memory phase.
**/
VOID
TglUBoardTbtInit (
  VOID
  )
{
  PcdSet8S (PcdCpuUsb30OverCurrentPinPort0, USB_OC_SKIP);
  PcdSet8S (PcdCpuUsb30OverCurrentPinPort1, USB_OC_SKIP);
  PcdSet8S (PcdCpuUsb30OverCurrentPinPort2, USB_OC_SKIP);
  PcdSet8S (PcdCpuUsb30OverCurrentPinPort3, USB_OC_SKIP);
  PcdSet8S (PcdCpuUsb30OverCurrentPinPort4, USB_OC_SKIP);
  PcdSet8S (PcdCpuUsb30OverCurrentPinPort5, USB_OC_SKIP);

  //
  // Clear ALL port setting by default.
  //
  PcdSet8S (PcdCpuUsb30PortEnable, 0);

  if (PcdGet8 (PcdEcEspiFlashSharingMode) == 1) {
    PcdSet8S (PcdCpuUsb30OverCurrentPinPort0, 0);
    PcdSet8S (PcdCpuUsb30OverCurrentPinPort1, 1);
    PcdSet8S (PcdCpuUsb30OverCurrentPinPort2, 2);
    PcdSet8S (PcdCpuUsb30OverCurrentPinPort3, 3);
  } else {
    PcdSet8S (PcdCpuUsb30OverCurrentPinPort0, 0);
    PcdSet8S (PcdCpuUsb30OverCurrentPinPort1, 0);
    PcdSet8S (PcdCpuUsb30OverCurrentPinPort2, 3);
    PcdSet8S (PcdCpuUsb30OverCurrentPinPort3, 3);
  }

  PcdSet8S (PcdCpuUsb30PortEnable, 0x0F);
  PcdSet8S (PcdITbtRootPortNumber, 4);
  PcdSet8S (PcdTcssPdType, TcssPdTypeCypress);
}

/**
   Security GPIO init function for PEI post memory phase.
**/
VOID
TglUBoardSecurityInit (
  VOID
  )
{
  GPIO_PAD  GpioPad;
  UINT32    GpioIrqNumber;
  UINT32    VerFtif;

  if (FeaturePcdGet (PcdTpm2Enable) == TRUE) {
    //
    // If dTPM is connected to the SPI I/F, configure interrupt
    //
    VerFtif = MmioRead32 (R_PTT_TXT_STS_FTIF);

    if ((VerFtif & FTIF_FT_LOC_MASK) == V_FTIF_SPI_DTPM_PRESENT) {
      GpioPad = (GPIO_PAD) GPIO_VER2_LP_GPP_C14;
      GpioGetPadIoApicIrqNumber (GpioPad, &GpioIrqNumber);

      DEBUG ((DEBUG_INFO, "TPM Interrupt Number: %d\n", GpioIrqNumber));
      PcdSet32S (PcdTpm2CurrentIrqNum, GpioIrqNumber);
    } else {
      PcdSet32S (PcdTpm2CurrentIrqNum, 0);
    }
  }
}

/**
  Board Specific Init for PEI post memory phase.
**/
VOID
PeiTglUBoardSpecificInitPostMemNull (
  VOID
  )
{
}

/**
  Board's PCD function hook init function for PEI post memory phase.
**/
VOID
TglUBoardFunctionInit (
  VOID
)
{
  PcdSet32S (PcdFuncPeiBoardSpecificInitPostMem, (UINTN) PeiTglUBoardSpecificInitPostMemNull);
}

/**
  PMC-PD solution enable init lib
**/
VOID
TglUBoardPmcPdInit (
  VOID
  )
{
  PcdSetBoolS (PcdBoardPmcPdEnable, 1);
}

/**
  TypeC init function for before silicon init.
**/
VOID
TglUBoardTypeCPortMapping (
  VOID
  )
{
  UINT16                          BoardId;

  BoardId = PcdGet16 (PcdBoardId);

  switch (BoardId) {
    //
    //   Board             Type C port     CPU Port    PCH Port    Split support
    //   TGL U DDR4             1            0            1            Yes
    //   ERB                    2            1            5            Yes
    //                          3            2            6            Yes
    //                          4            3            7            Yes
    case BoardIdTglUDdr4:
    case BoardIdTglULp4Type4:
    case BoardIdTglULp4Exs:
    case BoardIdTglULp5Type3:
    case BoardIdTglULp5Type4:
    case BoardIdTglULp4Aep:
    case BoardIdTglULp4Gcs:
      PcdSetBoolS (PcdUsbTypeCSupport, TRUE);
      // Number of ports supported
      PcdSet8S (PcdTypeCPortsSupported, 4);
      // Type C port 1 mapping
      PcdSet8S (PcdUsbTypeCPort1, 0);
      PcdSet8S (PcdUsbTypeCPort1Pch, 1);
      PcdSet8S (PcdUsbCPort1Properties, (0 | USB_TYPEC_CPU << 1 | SPLIT_SUPPORTED));
      // Type C port 2 mapping
      PcdSet8S (PcdUsbTypeCPort2, 1);
      PcdSet8S (PcdUsbTypeCPort2Pch, 5);
      PcdSet8S (PcdUsbCPort2Properties, (0 | USB_TYPEC_CPU << 1 | SPLIT_SUPPORTED));
      // Type C port 3 mapping
      PcdSet8S (PcdUsbTypeCPort3, 2);
      PcdSet8S (PcdUsbTypeCPort3Pch, 6);
      PcdSet8S (PcdUsbCPort3Properties, (0 | USB_TYPEC_CPU << 1 | SPLIT_SUPPORTED));
      // Type C port 4 mapping
      PcdSet8S (PcdUsbTypeCPort4, 3);
      PcdSet8S (PcdUsbTypeCPort4Pch, 7);
      PcdSet8S (PcdUsbCPort4Properties, (0 | USB_TYPEC_CPU << 1 | SPLIT_SUPPORTED));
      break;
    default:
      PcdSetBoolS (PcdUsbTypeCSupport, FALSE);
      break;
  }
}

/**
  Configure GPIO, TouchPanel, HDA, PMC, TBT etc.

  @retval  EFI_SUCCESS   Operation success.
**/
EFI_STATUS
EFIAPI
TglUBoardInitBeforeSiliconInit (
  VOID
  )
{
// AMI_OVERRIDE_START >>> Run AmiBoardInit when EC disable.
#ifdef AMI_CRB_EC_SUPPORT_FLAG
  TglUGpioTableInit ();
#endif
// AMI_OVERRIDE_END <<< Run AmiBoardInit when EC disable.

  TglUSerialIoI2cPadsTerminationInit ();
  TglUTouchPanelGpioInit ();
  TglUCvfGpioInit();
  TglUHdaVerbTableInit ();
  TglUBoardMiscInit ();
  TglUBoardTbtInit ();
  TglUBoardFunctionInit ();
  TglUBoardSecurityInit ();
  TglUBoardPmcPdInit ();
  TglUBoardTypeCPortMapping ();

#if FixedPcdGet8(PcdEmbeddedEnable) == 0x1
  TglUTsnDeviceGpioInit ();
#endif

  GpioInit (PcdGetPtr (PcdBoardGpioTable));
  ///
  /// Do Late PCH init
  ///
  LateSiliconInit ();

  return EFI_SUCCESS;
}

VOID
TglUBoardSpecificGpioInitPostMem (
  VOID
  )
{
  UINT16    BoardId;
  BoardId = PcdGet16 (PcdBoardId);
  //
  // Update OEM table ID
  //
  switch (BoardId) {
    case BoardIdTglUDdr4:
    case BoardIdTglULp4Type4:
    case BoardIdTglULp4Exs:
    case BoardIdTglULp4Aep:
    case BoardIdTglULp4Dg1Aep:
    case BoardIdTglULp4Gcs:
      PcdSet64S (PcdXhciAcpiTableSignature, SIGNATURE_64 ('x', 'h', '_', 't', 'u', 'd', 'd', '4'));
      break;

    case BoardIdTglULp5Type3:
    case BoardIdTglULp5Type4:
      PcdSet64S (PcdXhciAcpiTableSignature, SIGNATURE_64 ('x', 'h', '_', 't', 'u', 'l', 'd', '5'));
      break;
  }

  //
  //Modify Preferred_PM_Profile field based on Board SKU's. Default is set to Mobile
  //
  PcdSet8S (PcdPreferredPmProfile, EFI_ACPI_2_0_PM_PROFILE_MOBILE);
  if (PcdGet8 (PcdPlatformFlavor) == FlavorUpServer) {
    PcdSet8S (PcdPreferredPmProfile, EFI_ACPI_2_0_PM_PROFILE_ENTERPRISE_SERVER);
  }

  //
  // Assign FingerPrint, Gnss, Bluetooth & TouchPanel relative GPIO.
  //
  switch (BoardId) {
    case BoardIdTglUDdr4:
    case BoardIdTglULp4Type4:
    case BoardIdTglULp4Exs:
    case BoardIdTglULp5Type3:
    case BoardIdTglULp5Type4:
      PcdSet32S (PcdFingerPrintIrqGpio,         GPIO_VER2_LP_GPP_E3);  // Finger Print Sensor Interrupt Pin
      PcdSet32S (PcdTouchpanelIrqGpio,          GPIO_VER2_LP_GPP_E17); // Touch Interrupt Pin
      PcdSet32S (PcdTouchpadIrqGpio,            GPIO_VER2_LP_GPP_C8);  // Force Pad Interrupt Pin
      PcdSet32S (PcdHdaI2sCodecIrqGpio,         GPIO_VER2_LP_GPP_C12); // Audio I2S Codec IRQ Pin
      PcdSet8S  (PcdHdaI2sCodecI2cBusNumber,    0);                    // Audio I2S Codec conntected to I2C0
      PcdSet32S (PcdWwanModemBaseBandResetGpio, GPIO_VER2_LP_GPP_C10); // WWAN/Modem Base Band Reset pin
      PcdSet8S  (PcdBleUsbPortNumber,           2);                    // Bluetooth USB Port
      //
      // Configure GPIOs for BT modules - UART or USB
      //
      PcdSet32S (PcdBtRfKillGpio, GPIO_VER2_LP_GPP_A13); // Bluetooth RF-KILL# pin
      if (PcdGet8 (PcdDiscreteBtModule) == 2) {          // Only for BT Over UART Selection
        PcdSet32S (PcdBtIrqGpio, GPIO_VER2_LP_GPP_H19);  // Bluetooth IRQ Pin
      }
      break;
    case BoardIdTglULp4Aep:
    case BoardIdTglULp4Dg1Aep:
    case BoardIdTglULp4Gcs:
      PcdSet32S (PcdFingerPrintIrqGpio,         GPIO_VER2_LP_GPP_E3);  // Finger Print Sensor Interrupt Pin
      PcdSet32S (PcdTouchpanelIrqGpio,          GPIO_VER2_LP_GPP_E17); // Touch Interrupt Pin
      PcdSet32S (PcdTouchpadIrqGpio,            GPIO_VER2_LP_GPP_C8);  // Force Pad Interrupt Pin
      PcdSet32S (PcdHdaI2sCodecIrqGpio,         0);                    // Audio I2S Codec IRQ Pin
      PcdSet8S  (PcdHdaI2sCodecI2cBusNumber,    0);                    // Audio I2S Codec conntected to I2C0
      PcdSet32S (PcdWwanModemBaseBandResetGpio, GPIO_VER2_LP_GPP_C10); // WWAN/Modem Base Band Reset pin
      PcdSet8S  (PcdBleUsbPortNumber,           2);                    // Bluetooth USB Port
      //
      // Configure GPIOs for BT modules - UART or USB
      //
      PcdSet32S (PcdBtRfKillGpio, GPIO_VER2_LP_GPP_A13); // Bluetooth RF-KILL# pin
      break;
  }
  PcdSet64S (PcdBoardRtd3TableSignature, SIGNATURE_64 ('T', 'g', 'l', 'U', '_', 'R', 'v', 'p'));
}

VOID
TglUInitCommonPlatformPcdPostMem (
  VOID
  )
{
// AMI_OVERRIDE_START >>> cppcheck error unreadVariable.
//  UINT16                          BoardId;
// AMI_OVERRIDE_END <<< cppcheck error unreadVariable.
// AMI_OVERRIDE_START >>> cppcheck error unreadVariable.
//  BoardId = PcdGet16(PcdBoardId);
// AMI_OVERRIDE_END <<< cppcheck error unreadVariable.

  PcdSet32S (PcdEcSmiGpio, GPIO_VER2_LP_GPP_E7);
  PcdSet32S (PcdEcLowPowerExitGpio,GPIO_VER2_LP_GPP_E8);
  PcdSetBoolS (PcdPssReadSN, TRUE);
  PcdSet8S (PcdPssI2cSlaveAddress, 0x6E);
  PcdSet8S (PcdPssI2cBusNumber, 0x05);
  PcdSetBoolS (PcdSpdAddressOverride, FALSE);

  //
  // Battery Present
  // Real & Virtual battery is need to supported in all except Desktop
  //
  PcdSet8S (PcdBatteryPresent, BOARD_REAL_BATTERY_SUPPORTED | BOARD_VIRTUAL_BATTERY_SUPPORTED);
  //
  // Real Battery 1 Control & Real Battery 2 Control
  //
  PcdSet8S (PcdRealBattery1Control, 1);
  PcdSet8S (PcdRealBattery2Control, 2);

  //
  // Sky Camera Sensor
  //
  PcdSetBoolS (PcdMipiCamSensor, FALSE);

  //
  // H8S2113 SIO, UART
  //
  PcdSetBoolS (PcdH8S2113SIO, FALSE);
  PcdSetBoolS (PcdH8S2113UAR, FALSE);

  //
  // NCT6776F COM, SIO & HWMON
  //
  PcdSetBoolS (PcdNCT6776FCOM, FALSE);
  PcdSetBoolS (PcdNCT6776FSIO, FALSE);
  PcdSetBoolS (PcdNCT6776FHWMON, FALSE);
  //
  // ZPODD
  //
  PcdSet8S (PcdZPoddConfig, 0);
  //
  // SMC Runtime Sci Pin
  // EC will use eSpi interface to generate SCI
  //
  PcdSet32S (PcdSmcRuntimeSciPin, 0x00);
  //
  // Convertable Dock Support
  // Not supported only for S & H SKU's
  PcdSetBoolS (PcdConvertableDockSupport, TRUE);
  //
  // Ec Hotkey F3, F4, F5, F6, F7 and F8 Support
  //
  PcdSet8S (PcdEcHotKeyF3Support, TRUE);
  PcdSet8S (PcdEcHotKeyF4Support, TRUE);
  PcdSet8S (PcdEcHotKeyF5Support, TRUE);
  PcdSet8S (PcdEcHotKeyF6Support, TRUE);
  PcdSet8S (PcdEcHotKeyF7Support, TRUE);
  PcdSet8S (PcdEcHotKeyF8Support, TRUE);

  //
  // Virtual Button Volume Up & Done Support
  // Virtual Button Home Button Support
  // Virtual Button Rotation Lock Support
  //
  PcdSetBoolS (PcdVirtualButtonVolumeUpSupport, TRUE);
  PcdSetBoolS (PcdVirtualButtonVolumeDownSupport, TRUE);
  PcdSetBoolS (PcdVirtualButtonHomeButtonSupport, TRUE);
  PcdSetBoolS (PcdVirtualButtonRotationLockSupport, TRUE);
  //
  // Slate Mode Switch Support
  //
  PcdSetBoolS (PcdSlateModeSwitchSupport, TRUE);
  //
  // Virtual Gpio Button Support
  //
  PcdSetBoolS (PcdVirtualGpioButtonSupport, TRUE);
  //
  // Ac Dc Auto Switch Support
  //
  PcdSetBoolS (PcdAcDcAutoSwitchSupport, TRUE);

  //
  // Pm Power Button Gpio Pin
  //
  PcdSet32S (PcdPmPowerButtonGpioPin, GPIO_VER2_LP_GPD3);
  //
  // Acpi Enable All Button Support
  //
  PcdSetBoolS (PcdAcpiEnableAllButtonSupport, TRUE);
  //
  // Acpi Hid Driver Button Support
  //
  PcdSetBoolS (PcdAcpiHidDriverButtonSupport, TRUE);
}


/**
  Board init for PEI after Silicon initialized

  @retval  EFI_SUCCESS   Operation success.
**/
EFI_STATUS
EFIAPI
TglUBoardInitAfterSiliconInit (
  VOID
  )
{
  DEBUG ((DEBUG_INFO, "TglUBoardInitAfterSiliconInit \n"));
  TglUBoardSpecificGpioInitPostMem ();
  TglUInitCommonPlatformPcdPostMem ();

  return EFI_SUCCESS;
}
