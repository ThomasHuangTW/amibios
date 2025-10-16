/** @file
  GPIO definition table for TigerLake U

@copyright
  Copyright (c) 2018 - 2020 Intel Corporation. All rights reserved
  This software and associated documentation (if any) is furnished
  under a license and may only be used or copied in accordance
  with the terms of the license. Except as permitted by such
  license, no part of this software or documentation may be
  reproduced, stored in a retrieval system, or transmitted in any
  form or by any means without the express written consent of
  Intel Corporation.
  This file contains an 'Intel Peripheral Driver' and is
  licensed for Intel CPUs and chipsets under the terms of your
  license agreement with Intel or your vendor. This file may
  be modified by the user, subject to additional terms of the
  license agreement.
**/
#ifndef _TIGERLAKE_U_GPIO_TABLE_H_
#define _TIGERLAKE_U_GPIO_TABLE_H_

#include <Pins/GpioPinsVer2Lp.h>
#include <Library/GpioLib.h>
#include <Library/GpioConfig.h>

///
/// !!! For those GPIO pins are designed as native function, BIOS CAN NOT configure the pins to Native function in GPIO init table!!!
/// BIOS has to leave the native pins programming to Silicon Code(based on BIOS policies setting) or soft strap(set by CSME in FITc).
/// Configuring pins to native function in GPIO table would cause BIOS perform multiple programming the pins and then related function might be abnormal.
///

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableTglUp3Ddr4[] =
{
#if 0
// USB OC 1-2
  {GPIO_VER2_LP_GPP_A14, {GpioPadModeNative2, GpioHostOwnDefault, GpioDirIn,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // NA
//  {GPIO_VER2_LP_GPP_A14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_PWREN_N
//  {GPIO_VER2_LP_GPP_A14, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // NA
//  {GPIO_VER2_LP_GPP_A15, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // NA

  {GPIO_VER2_LP_GPP_H16, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_H16/DDPB_CTRLCLK/PCIE_LNK_DOWN
  {GPIO_VER2_LP_GPP_H17, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_H17/DDPB_CTRLDATA
  {GPIO_VER2_LP_GPP_E18, {GpioPadModeNative4, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_A18/DDSP_HPDB/DISP_MISCB/I2S4_RXD
  {GPIO_VER2_LP_GPP_E19, {GpioPadModeNative4, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_E19/DDP1_CTRLDATA/TBT_LSX0_RXD
  {GPIO_VER2_LP_GPP_E20, {GpioPadModeNative4, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_E20/DDP2_CTRLCLK/TBT_LSX1_TXD
  {GPIO_VER2_LP_GPP_E21, {GpioPadModeNative4, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_E21/DDP2_CTRLDATA/TBT_LSX1_RXD
  {GPIO_VER2_LP_GPP_D9,  {GpioPadModeNative2, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_D9/ISH_SPI_CS#/DDP3_CTRLCLK/TBT_LSX2_TXD/GSPI2_CS0#
  {GPIO_VER2_LP_GPP_D10, {GpioPadModeNative2, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_D10/ISH_SPI_CLK/DDP3_CTRLDATA/TBT_LSX2_RXD/GSPI2_CLK
  {GPIO_VER2_LP_GPP_D12, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_D12/ISH_SPI_MOSI/DDP4_CTRLDATA/TBT_LSX3_RXD/GSPI2_MOSI
  {GPIO_VER2_LP_GPP_A20, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault,   GpioIntDis,GpioResetDefault,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_RESET_N
//  {GPIO_VER2_LP_GPP_A20, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_A20/DDSP_HPD2/DISP_MISC2/I2S5_SFRM
  {GPIO_VER2_LP_GPP_E8,  {GpioPadModeNative2, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // SATA_LED#
//  {GPIO_VER2_LP_GPP_B22, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,    GpioIntDis, GpioResetDefault,  GpioTermNone,}},// SD_PWR_EN
  {GPIO_VER2_LP_GPP_B22, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault, GpioIntDis, GpioResetDefault,  GpioTermNone}},// SD_PWR_EN

  {GPIO_VER2_LP_GPP_B4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault,   GpioIntDis,GpioPlatformReset,  GpioTermNone}}, // GPP_B4/CPU_GP3
#endif

//  {GPIO_VER2_LP_GPP_A0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A1,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A5,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A7,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // NA
//  {GPIO_VER2_LP_GPP_A8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A10, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A10, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirIn,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // NA
  {GPIO_VER2_LP_GPP_A11, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A12, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A12, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,    GpioIntDis,                GpioHostDeepReset,  GpioTermWpu20K,GpioPadConfigUnlock}},  //
//  {GPIO_VER2_LP_GPP_A13, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A13, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,    GpioIntDis,                GpioHostDeepReset,  GpioTermWpu20K,GpioPadConfigUnlock}},  //
//  {GPIO_VER2_LP_GPP_A14, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A15, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A14, {GpioPadModeNative2, GpioHostOwnDefault, GpioDirIn,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // NA
  {GPIO_VER2_LP_GPP_A15, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirIn,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // NA
//  {GPIO_VER2_LP_GPP_A16, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A17, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A18, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A18, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirIn,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // NA
  {GPIO_VER2_LP_GPP_A19, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A20, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A20, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirIn,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // NA
  {GPIO_VER2_LP_GPP_A21, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A22, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_A23, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_A23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //TC_RETIMER_FORCE_PWR

//  {GPIO_VER2_LP_GPP_B0, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B1, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B2, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B2, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirIn,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B3, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B4, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,    GpioOutDefault,    GpioIntDis,              GpioPlatformReset,  GpioTermNone}}, // GPP_B4/CPU_GP3
  {GPIO_VER2_LP_GPP_B5, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B6, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B7, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B8, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B9, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B10, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B11, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B11, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B12, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B13, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B14, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B14, {GpioPadModeNative1, GpioHostOwnGpio, GpioDirOut,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B15, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B15,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,    GpioIntDis,                GpioHostDeepReset,  GpioTermWpu20K,GpioPadConfigUnlock}},  //TCH_RST_N WM2008+  
//  {GPIO_VER2_LP_GPP_B16, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B16,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,    GpioIntDis,                GpioHostDeepReset,  GpioTermWpu20K,GpioPadConfigUnlock}},  //TCH_RST_N WM2008+  
  {GPIO_VER2_LP_GPP_B17, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B18, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B19, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B20, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B20,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,    GpioIntDis,                GpioHostDeepReset,  GpioTermWpu20K,GpioPadConfigUnlock}},  //TCH_RST_N WM2008+  
  {GPIO_VER2_LP_GPP_B21, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_B22, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_B22, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutHigh,       GpioIntDis,              GpioHostDeepReset,  GpioTermWpu20K,GpioPadConfigUnlock}},  // SD_PWR_EN
  {GPIO_VER2_LP_GPP_B23, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA

//  {GPIO_VER2_LP_GPP_C0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_C1,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_C3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_C4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C5,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_C6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_C7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C6,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C7,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C10,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,    GpioIntDis,                GpioHostDeepReset,  GpioTermWpu20K,GpioPadConfigUnlock}},  //TCH_RST_N WM2008+  
  {GPIO_VER2_LP_GPP_C11,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,    GpioIntDis,                GpioHostDeepReset,  GpioTermWpu20K}},  //TCH_RST_N WM2008+
  {GPIO_VER2_LP_GPP_C12,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C13,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_C14,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C15,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C16,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C17,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C18,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C19,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_C20,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_C21,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // Disable WLAN wake function
  {GPIO_VER2_LP_GPP_C20,  {GpioPadModeNative1, GpioHostOwnGpio, GpioDirIn,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C21,  {GpioPadModeNative1, GpioHostOwnGpio, GpioDirOut,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, //
  {GPIO_VER2_LP_GPP_C22,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_C23,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, //
  {GPIO_VER2_LP_GPP_D0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D1,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_D5,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D5,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_D7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D7,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_D9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_D10,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D9,  {GpioPadModeNative2, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_D9/ISH_SPI_CS#/DDP3_CTRLCLK/TBT_LSX2_TXD/GSPI2_CS0#
  {GPIO_VER2_LP_GPP_D10, {GpioPadModeNative2, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_D10/ISH_SPI_CLK/DDP3_CTRLDATA/TBT_LSX2_RXD/GSPI2_CLK
  {GPIO_VER2_LP_GPP_D11, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D12, {GpioPadModeNative4, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_D12/ISH_SPI_MOSI/DDP4_CTRLDATA/TBT_LSX3_RXD/GSPI2_MOSI
  {GPIO_VER2_LP_GPP_D13,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D14,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D15,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_D16,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D17,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D18,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_D19,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA

//  {GPIO_VER2_LP_GPP_E0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_E1,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_E2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutHigh,       GpioIntDis,              GpioResetDefault,  GpioTermNone,}},//
  {GPIO_VER2_LP_GPP_E1,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutLow,        GpioIntDis,              GpioResetDefault,  GpioTermNone,}},//
  {GPIO_VER2_LP_GPP_E2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutLow,        GpioIntDis,              GpioResetDefault,  GpioTermNone,}},//
  {GPIO_VER2_LP_GPP_E3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_E4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E4,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,  GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //DEVSLP1
//  {GPIO_VER2_LP_GPP_E5,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E5,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,  GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //DEVSLP1
//  {GPIO_VER2_LP_GPP_E6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E6, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_H16/DDPB_CTRLCLK/PCIE_LNK_DOWN
//  {GPIO_VER2_LP_GPP_E7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutHigh,       GpioIntDis,              GpioResetDefault,  GpioTermNone,}},//
//  {GPIO_VER2_LP_GPP_E8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E8,  {GpioPadModeNative2, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // SATA_LED#
//  {GPIO_VER2_LP_GPP_E9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E9,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirIn,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_E10,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E10,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_H16/DDPB_CTRLCLK/PCIE_LNK_DOWN
//  {GPIO_VER2_LP_GPP_E11,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E11,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_H16/DDPB_CTRLCLK/PCIE_LNK_DOWN
  {GPIO_VER2_LP_GPP_E12,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E13,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E14,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E15,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E16,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E17,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_E18,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_E19,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_E20,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_E21,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E18, {GpioPadModeNative4, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_A18/DDSP_HPDB/DISP_MISCB/I2S4_RXD
  {GPIO_VER2_LP_GPP_E19, {GpioPadModeNative4, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_E19/DDP1_CTRLDATA/TBT_LSX0_RXD
  {GPIO_VER2_LP_GPP_E20, {GpioPadModeNative4, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_E20/DDP2_CTRLCLK/TBT_LSX1_TXD
  {GPIO_VER2_LP_GPP_E21, {GpioPadModeNative4, GpioHostOwnDefault, GpioDirInOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_E21/DDP2_CTRLDATA/TBT_LSX1_RXD
  {GPIO_VER2_LP_GPP_E22,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_E23,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA

//  {GPIO_VER2_LP_GPP_F0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_F1,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_F2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_F3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F5,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_F7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutHigh,       GpioIntDis,              GpioResetDefault,  GpioTermNone,}},//
  {GPIO_VER2_LP_GPP_F8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F10,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F11,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F12,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F13,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F14,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F15,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F16,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F17,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F18,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F19,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F20,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F21,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_F22,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_F23,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F22,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_F23,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA

//  {GPIO_VER2_LP_GPP_H0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_H1,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_H2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H5,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_H10,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_H11,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H10,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H11,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirDefault,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H12,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H13,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H14,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H15,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_H16,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_H17,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H16, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_H16/DDPB_CTRLCLK/PCIE_LNK_DOWN
  {GPIO_VER2_LP_GPP_H17, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  // GPP_H17/DDPB_CTRLDATA
//  {GPIO_VER2_LP_GPP_H18, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSci, GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // WIFI_BT_WAKE_N/PCIE_WAKE_LAN_N/PCIE_SSD_WAKE_N : Not default POR
//  {GPIO_VER2_LP_GPP_H19, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSci, GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // WIFI_BT_WAKE_N/PCIE_WAKE_LAN_N/PCIE_SSD_WAKE_N : Not default POR
  {GPIO_VER2_LP_GPP_H20,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H21,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H22,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_H23,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA

  {GPIO_VER2_LP_GPP_S0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_S1,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_S2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_S3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_S4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_S5,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_S6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_S7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_S4,  {GpioPadModeNative2, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_S5,  {GpioPadModeNative2, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_S6,  {GpioPadModeNative2, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_S7,  {GpioPadModeNative2, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA

//  {GPIO_VER2_LP_GPP_R0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_R1,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_R2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_R3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
//  {GPIO_VER2_LP_GPP_R4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_R5,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_R6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioOutDefault,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA
  {GPIO_VER2_LP_GPP_R7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // NA

//  {GPIO_VER2_LP_GPD0,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD1,   {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD2,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD3,   {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD4,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD5,   {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD6,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD7,   {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
  {GPIO_VER2_LP_GPD7,   {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutHigh,       GpioIntDis,              GpioDswReset,      GpioTermNone}},  //TCP_RETIMER_PERST_N
//  {GPIO_VER2_LP_GPD8,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD9,   {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD10,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
//  {GPIO_VER2_LP_GPD11,   {GpioPadModeGpio, GpioHostOwnGpio, GpioDirNone,   GpioDirNone,       GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }},  //NA
  {GPIO_VER2_LP_GPD11,   {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutHigh,       GpioIntDis,              GpioResetDefault,  GpioTermNone,}},//
  {0x0}
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableTglUDdr4[] =
{
  // M.2 Key-E - WLAN/BT
  {GPIO_VER2_LP_GPP_A13, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // BT_RF_KILL_N
  {GPIO_VER2_LP_GPP_B15, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // WIFI_RF_KILL_N
  {GPIO_VER2_LP_GPP_C22, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // WLAN_RST_N
  {GPIO_VER2_LP_GPP_C23, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSci, GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // WIFI_WAKE_N
  {GPIO_VER2_LP_GPP_H19, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSci, GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // UART_BT_WAKE_N : Not default POR
  {GPIO_VER2_LP_GPP_A10, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirIn,    GpioOutDefault, GpioIntDis,              GpioPlatformReset,  GpioTermNone}},                       // M.2 BT

  // X4 Pcie Slot for Gen3 and Gen 4
  {GPIO_VER2_LP_GPP_A14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_PWREN_N
  {GPIO_VER2_LP_GPP_C13, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_RESET_N
  {GPIO_VER2_LP_GPP_F5,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntSci,GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //ONBOARD_X4_PCIE_SLOT1_WAKE_N
  {GPIO_VER2_LP_GPP_F20, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_DGPU_SEL
  {GPIO_VER2_LP_GPP_F21, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirIn,  GpioOutDefault,GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_DGPU_PWROK

  // TBT Re-Timers
  //{GPIO_VER2_LP_GPP_A23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //TC_RETIMER_FORCE_PWR
  {GPIO_VER2_LP_GPD7,    {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,  GpioIntDis,GpioDswReset,  GpioTermNone}},  //TCP_RETIMER_PERST_N

  // Battery Charger Vmin to PCH PROCHOT, derived from ICL
  {GPIO_VER2_LP_GPP_B2,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntEdge|GpioIntSci,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //BC_PROCHOT_N

  // SATA Direct Connect
  {GPIO_VER2_LP_GPP_B4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //SATA_DIRECT_PWREN

  // FPS
  {GPIO_VER2_LP_GPP_B14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //FPS_RST_N
  {GPIO_VER2_LP_GPP_E3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault,GpioIntLevel|GpioIntApic,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //FPS_INT

  // PCH M.2 SSD
  {GPIO_VER2_LP_GPP_B16, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //M2_PCH_SSD_PWREN
  {GPIO_VER2_LP_GPP_H0,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //M2_SSD_RST_N


  // Camera
  {GPIO_VER2_LP_GPP_B23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CRD_CAM_PWREN - CAM1
  {GPIO_VER2_LP_GPP_C15, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //WF_CAM_RST_N  - CAM1

  {GPIO_VER2_LP_GPP_H12, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CAM2_RST_N

  {GPIO_VER2_LP_GPP_H15, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CAM3_PWREN
  {GPIO_VER2_LP_GPP_H13, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CAM3_RST_N

  // Camera Common GPIO's for all Camera, Rework Options
  {GPIO_VER2_LP_GPP_B18, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CRD_CAM_STROBE_1
  {GPIO_VER2_LP_GPP_C2,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //WF_CAM_CLK_EN

  // Audio
  {GPIO_VER2_LP_GPP_C5,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //SPKR_PD_N
  {GPIO_VER2_LP_GPP_C12, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntApic,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  // CODEC_INT_N

  // Touch Pad
  // Touch Pad and Touch Panel 2 share the same Power Enable, default is Touch pad
  {GPIO_VER2_LP_GPP_H1,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //TCH_PAD_LS_EN - PWR_En
  {GPIO_VER2_LP_GPP_C8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv,  GpioOutDefault,GpioIntEdge|GpioIntApic,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //TCH_PAD_INT_N

  // EC
  {GPIO_VER2_LP_GPP_E7,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntSmi,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //EC_SMI_N
  {GPIO_VER2_LP_GPP_E8,  {GpioPadModeNative2, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //SATA_LED#

  // SPI TPM, derived from ICL
  {GPIO_VER2_LP_GPP_C14, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault,GpioIntLevel | GpioIntApic, GpioHostDeepReset,  GpioTermWpu20K,  GpioPadConfigUnlock  }},  //SPI_TPM_INT_N

  // TypeC BIAS : Not used by default in RVP, derived from ICL
  {GPIO_VER2_LP_GPP_E22, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //DISP_AUX_P_BIAS_GPIO
  {GPIO_VER2_LP_GPP_E23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //DISP_AUX_N_BIAS_GPIO

  // LAN : Not used by Default in RVP

  // X1 Pcie Slot
  {GPIO_VER2_LP_GPP_F4,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntSci,GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //X1 Slot WAKE
  {GPIO_VER2_LP_GPP_F10, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //X1 Slot RESET
  {0x0}
};


GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableTglUDdr4Simics[] =
{
  // CPU M.2 SSD
  {GPIO_VER2_LP_GPP_D16, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CPU SSD PWREN
  {GPIO_VER2_LP_GPP_A11, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CPU SSD RESET

  // M.2 Key-E - WLAN/BT
  {GPIO_VER2_LP_GPP_A13, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // BT_RF_KILL_N
  {GPIO_VER2_LP_GPP_B15, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // WIFI_RF_KILL_N
  {GPIO_VER2_LP_GPP_C22, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,              GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // WLAN_RST_N
  {GPIO_VER2_LP_GPP_A10, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirIn,    GpioOutDefault, GpioIntDis,              GpioPlatformReset,  GpioTermNone }},                      // M.2 BT
//  All SCI GPIO's are not programmed due to HFPGA issue : 1505908653
//  {GPIO_VER2_LP_GPP_C23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntSci,GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //WIFI_WAKE_N
//  {GPIO_VER2_LP_GPP_H19, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntSci,GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //UART_BT_WAKE_N : Not default POR

  // X4 Pcie Slot for Gen3 and Gen 4
  {GPIO_VER2_LP_GPP_A14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_PWREN_N
  {GPIO_VER2_LP_GPP_C13, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_RESET_N
//  {GPIO_VER2_LP_GPP_B3,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntSci,GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //ONBOARD_X4_PCIE_SLOT1_WAKE_N
  {GPIO_VER2_LP_GPP_F20, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_DGPU_SEL
  {GPIO_VER2_LP_GPP_F21, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirIn,  GpioOutDefault,GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //ONBOARD_X4_PCIE_SLOT1_DGPU_PWROK

  // TBT Re-Timers
  //{GPIO_VER2_LP_GPP_A23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //TC_RETIMER_FORCE_PWR
  {GPIO_VER2_LP_GPD7,    {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,  GpioIntDis,GpioDswReset,  GpioTermNone}},  //TCP_RETIMER_PERST_N

  // Battery Charger Vmin to PCH PROCHOT, derived from TGL
//  {GPIO_VER2_LP_GPP_B2,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntEdge|GpioIntSci,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //BC_PROCHOT_N

  // SATA Direct Connect
  {GPIO_VER2_LP_GPP_B4,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //SATA_DIRECT_PWREN

  // FPS
  {GPIO_VER2_LP_GPP_B14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //FPS_RST_N
  {GPIO_VER2_LP_GPP_E3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault,GpioIntLevel|GpioIntApic,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //FPS_INT

  // PCH M.2 SSD
  {GPIO_VER2_LP_GPP_B16, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //M2_PCH_SSD_PWREN
  {GPIO_VER2_LP_GPP_H0,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //M2_SSD_RST_N

  // Camera
  {GPIO_VER2_LP_GPP_B23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CRD_CAM_PWREN - CAM1
  {GPIO_VER2_LP_GPP_C15, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //WF_CAM_RST_N  - CAM1

  {GPIO_VER2_LP_GPP_H12, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CAM2_RST_N

  {GPIO_VER2_LP_GPP_H15, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CAM3_PWREN
  {GPIO_VER2_LP_GPP_H13, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CAM3_RST_N

  // Camera Common GPIO's for all Camera, Rework Options
  {GPIO_VER2_LP_GPP_B18, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //CRD_CAM_STROBE_1
  {GPIO_VER2_LP_GPP_C2,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //WF_CAM_CLK_EN

  // Audio
  {GPIO_VER2_LP_GPP_C5,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //SPKR_PD_N
  {GPIO_VER2_LP_GPP_C12, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntApic,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  // CODEC_INT_N

  // Touch Pad
  // Touch Pad and Touch Panel 2 share the same Power Enable, default is Touch pad
  {GPIO_VER2_LP_GPP_H1,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //TCH_PAD_LS_EN - PWR_En
  {GPIO_VER2_LP_GPP_C8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv,  GpioOutDefault,GpioIntEdge|GpioIntApic,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //TCH_PAD_INT_N

  // EC
 // {GPIO_VER2_LP_GPP_E7,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntSmi,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //EC_SMI_N
  {GPIO_VER2_LP_GPP_E8,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //EC_SLP_S0_CS_N

  // SPI TPM, derived from TGL
  // {GPIO_VER2_LP_GPP_C14, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault,GpioIntLevel | GpioIntApic, GpioHostDeepReset,  GpioTermWpu20K,  GpioPadConfigUnlock  }},  //SPI_TPM_INT_N

  // TypeC BIAS : Not used by default in RVP, derived from TGL
  {GPIO_VER2_LP_GPP_E22, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutLow,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //DISP_AUX_P_BIAS_GPIO
  {GPIO_VER2_LP_GPP_E23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //DISP_AUX_N_BIAS_GPIO

  // LAN : Not used by Default in RVP
  {GPIO_VER2_LP_GPP_F7,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //LAN_RST_N

  // X1 Pcie Slot
  {GPIO_VER2_LP_GPP_F9,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //X1 Slot PWREN
  {GPIO_VER2_LP_GPP_F4,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntSci,GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //X1 Slot WAKE
  {GPIO_VER2_LP_GPP_F10, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone}},  //X1 Slot RESET
  {0x0}
};

//

// TGLU AEP
//
static GPIO_INIT_CONFIG mGpioTableTglULp4Aep[] =
{
  // CPU M.2 SSD
  {GPIO_VER2_LP_GPP_D16, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,   GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //CPU SSD PWREN
  {GPIO_VER2_LP_GPP_A11, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,   GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //CPU SSD RESET

  // M.2 Key-E - WLAN/BT
  {GPIO_VER2_LP_GPP_A13, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // BT_RF_KILL_N
  {GPIO_VER2_LP_GPP_B15, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock }}, // WIFI_RF_KILL_N
  // M.2 Key-B - WWAN
  {GPIO_VER2_LP_GPP_C13, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirIn,    GpioOutDefault, GpioIntEdge,              GpioPlatformReset,  GpioTermNone}},                       // WWAN_RESET_OUT
  {GPIO_VER2_LP_GPP_B17, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_PERST_N
  {GPIO_VER2_LP_GPP_C10, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_RST_N
  {GPIO_VER2_LP_GPP_C11, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_FCP_OFF_N
  {GPIO_VER2_LP_GPP_C9,  {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSci,  GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock}}, // WWAN_RESET_OUT
  {GPIO_VER2_LP_GPP_D15, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_DISABLE_N
  {GPIO_VER2_LP_GPP_H23, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_PWREN

  // TBT Re-Timers
  //{GPIO_VER2_LP_GPP_A23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutLow,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //TC_RETIMER_FORCE_PWR
  {GPIO_VER2_LP_GPD7,    {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioDswReset,       GpioTermNone}},  //TCP_RETIMER_PERST_N

  // Battery Charger Vmin to PCH PROCHOT, derived from ICL
  {GPIO_VER2_LP_GPP_B2,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntEdge|GpioIntSci,   GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //BC_PROCHOT_N

  // Sensor
  {GPIO_VER2_LP_GPP_D17, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSci,  GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //ISH_SAR_NIRQ_R
  {GPIO_VER2_LP_GPP_E16, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //ISH_SAR_DPR_PCH

  // FPS
  {GPIO_VER2_LP_GPP_B14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //FPS_RST_N
  {GPIO_VER2_LP_GPP_E3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,    GpioOutDefault, GpioIntLevel|GpioIntApic, GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //FPS_INT

  // PCH M.2 SSD
  {GPIO_VER2_LP_GPP_B16, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //M2_PCH_SSD_PWREN
  {GPIO_VER2_LP_GPP_H0,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //M2_SSD_RST_N

  // Camera Common GPIO's for all Camera, Rework Options
  {GPIO_VER2_LP_GPP_B18, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutLow,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //CRD_CAM_STROBE_1
  {GPIO_VER2_LP_GPP_C2,  {GpioPadModeNative1, GpioHostOwnDefault, GpioDirNone,  GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //GPPC_C_2_SMBALERTB

  // Touch Pad
  // Touch Pad and Touch Panel 2 share the same Power Enable, default is Touch pad
  {GPIO_VER2_LP_GPP_C8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv, GpioOutDefault, GpioIntEdge|GpioIntApic,  GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //TCH_PAD_INT_N

  // EC
  {GPIO_VER2_LP_GPP_E7,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSmi,  GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //EC_SMI_N
  {GPIO_VER2_LP_GPP_E8,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //EC_SLP_S0_CS_N

  // SPI TPM, derived from ICL
  {GPIO_VER2_LP_GPP_C14, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault,GpioIntLevel | GpioIntApic, GpioHostDeepReset,  GpioTermWpu20K,  GpioPadConfigUnlock  }},  //SPI_TPM_INT_N

  // X1 Pcie Slot
  {GPIO_VER2_LP_GPP_F4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,    GpioOutDefault, GpioIntLevel,             GpioResetDefault,   GpioTermNone,}},  //WWAN_WAKE_N
  {GPIO_VER2_LP_GPP_H2,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioResetDefault,   GpioTermNone,}},  //GNSS_DISABLE_N

  // Touch Panel 1
  {GPIO_VER2_LP_GPP_E6,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock}},  //THC0_RST
  {GPIO_VER2_LP_GPP_E17, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv, GpioOutDefault, GpioIntEdge|GpioIntApic,  GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //THC0_INT
  {GPIO_VER2_LP_GPP_D14, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutLow,    GpioIntDis,               GpioResetDefault,   GpioTermNone}},  //GPPC_D_14_ISH_UART0_TXD_SML0BCLK_I2C4B_SCL

  {0x0}
};

// TGLU DG1 AEP
//
static GPIO_INIT_CONFIG mGpioTableTglULp4Dg1Aep[] =
{
  // M.2 Key-E - WLAN/BT
  { GPIO_VER2_LP_GPP_A13, { GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut, GpioOutHigh, GpioIntDis, GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock } }, // BT_RF_KILL_N
  { GPIO_VER2_LP_GPP_B15, { GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut, GpioOutHigh, GpioIntDis, GpioHostDeepReset,  GpioTermNone, GpioPadConfigUnlock } }, // WIFI_RF_KILL_N

  // X4 Pcie Slot for Gen3 and Gen 4
  { GPIO_VER2_LP_GPP_C13, { GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,  GpioOutLow, GpioIntDis, GpioPlatformReset, GpioTermNone } },  //ONBOARD_X4_PCIE_SLOT1_RESET_N
  { GPIO_VER2_LP_GPP_F5,  { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntLevel | GpioIntSci, GpioHostDeepReset, GpioTermNone, GpioPadConfigUnlock } },  //ONBOARD_X4_PCIE_SLOT1_WAKE_N

  // TBT Re-Timers
  { GPIO_VER2_LP_GPD7,    { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioDswReset, GpioTermNone } },  //TCP_RETIMER_PERST_N

  // Battery Charger Vmin to PCH PROCHOT, derived from ICL
  { GPIO_VER2_LP_GPP_B2,  { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntEdge | GpioIntSci, GpioPlatformReset, GpioTermNone, GpioPadConfigUnlock } },  //BC_PROCHOT_N

  // PCH M.2 SSD
  { GPIO_VER2_LP_GPP_B16, { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone } },  //M2_PCH_SSD_PWREN
  { GPIO_VER2_LP_GPP_H0,  { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone } },  //M2_SSD_RST_N

  //{GPIO_VER2_LP_GPP_B23,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone}},  //CPU_CLOCK_FREQ HW Strap

  { GPIO_VER2_LP_GPP_H15, { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone } },  //CVF_HOST_IRQ/CAM3_PWREN
  { GPIO_VER2_LP_GPP_H13, { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone } },  //CVF_RST_N/CAM3_RST_N
  //{GPIO_VER2_LP_GPP_R5,   {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutLow, GpioIntDis, GpioPlatformReset, GpioTermNone}},  //CVF_HOST_WAKE

  { GPIO_VER2_LP_GPP_B18, { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutLow, GpioIntDis, GpioPlatformReset, GpioTermNone } },  //CRD_CAM_STROBE_1
  //{GPIO_VER2_LP_GPP_C2,   {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone}},  //PCH_STRAP HW strap

  //{GPIO_VER2_LP_GPP_C5,   {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone}},  //SMLO_ALERT_N HW Strap

  // Touch Pad
  // Touch Pad and Touch Panel 2 share the same Power Enable, default is Touch pad
  //{GPIO_VER2_LP_GPP_H1, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone}},  //BFX HW Strap
  { GPIO_VER2_LP_GPP_C8,  { GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv, GpioOutDefault, GpioIntEdge | GpioIntApic, GpioPlatformReset, GpioTermNone, GpioPadConfigUnlock } },  //TCH_PAD_INT_N

  // EC
  { GPIO_VER2_LP_GPP_E7,  { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntLevel | GpioIntSmi, GpioPlatformReset, GpioTermNone, GpioPadConfigUnlock } },  //EC_SMI_N
  { GPIO_VER2_LP_GPP_E8,  { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone } },  //EC_SLP_S0_CS_N

  // SPI TPM, derived from ICL
  { GPIO_VER2_LP_GPP_C14, { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntLevel | GpioIntSci, GpioHostDeepReset, GpioTermNone, GpioPadConfigUnlock } },  //SPI_TPM_INT_N

  // X1 Pcie Slot
  { GPIO_VER2_LP_GPP_F4,  { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntLevel | GpioIntSci, GpioHostDeepReset, GpioTermNone, GpioPadConfigUnlock } },  //X1 Slot WAKE
  { GPIO_VER2_LP_GPP_F10, { GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut, GpioOutHigh, GpioIntDis, GpioPlatformReset, GpioTermNone } },  //X1 Slot RESET

  { 0x0 }
};

//
// TGLU GCS
//
static GPIO_INIT_CONFIG mGpioTableTglULp4Gcs[] =
{
  // Camera Common GPIO's for all Camera, Rework Options
  {GPIO_VER2_LP_GPP_B18, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutLow,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //CRD_CAM_STROBE_1

  // M.2 Key-E - WLAN/BT
  {GPIO_VER2_LP_GPP_A13, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone, GpioPadConfigUnlock }}, // BT_RF_KILL_N
  {GPIO_VER2_LP_GPP_B15, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone, GpioPadConfigUnlock }}, // WIFI_RF_KILL_N
  {GPIO_VER2_LP_GPP_A8, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone, GpioPadConfigUnlock }}, // just change it gpio native mode not be used
  {GPIO_VER2_LP_GPP_A9, {GpioPadModeGpio, GpioHostOwnDefault, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone, GpioPadConfigUnlock }}, // just change it gpio native mode not be used
  {GPIO_VER2_LP_GPP_F4, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //CNV RF reset pin
  {GPIO_VER2_LP_GPP_F5, {GpioPadModeNative2, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //Modem clk request

  // EC
  {GPIO_VER2_LP_GPP_E7,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSmi,  GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //EC_SMI_N
  {GPIO_VER2_LP_GPP_E8,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //EC_SLP_S0_CS_N

  // FPS
  {GPIO_VER2_LP_GPP_B14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //FPS_RST_N
  {GPIO_VER2_LP_GPP_E3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,    GpioOutDefault, GpioIntLevel|GpioIntApic, GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //FPS_INT

  // Battery Charger Vmin to PCH PROCHOT, derived from ICL
  {GPIO_VER2_LP_GPP_B2,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntEdge|GpioIntSci,   GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //BC_PROCHOT_N

  // Sensor
  {GPIO_VER2_LP_GPP_D17, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSci,  GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //ISH_SAR_NIRQ_R

  // SPI TPM, derived from ICL
  {GPIO_VER2_LP_GPP_C14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSci,  GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //SPI_TPM_INT_N

  // CPU M.2 SSD
  {GPIO_VER2_LP_GPP_D16, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,   GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //CPU SSD PWREN
  {GPIO_VER2_LP_GPP_A11, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,   GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //CPU SSD RESET

  // PCH M.2 SSD
  {GPIO_VER2_LP_GPP_B16, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //M2_PCH_SSD_PWREN
  {GPIO_VER2_LP_GPP_H0,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //M2_SSD_RST_N

  // Touch Pad and Touch Panel 2 share the same Power Enable, default is Touch pad
  {GPIO_VER2_LP_GPP_C8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv, GpioOutDefault, GpioIntEdge|GpioIntApic,  GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //TCH_PAD_INT_N

  // Touch Panel 1
  {GPIO_VER2_LP_GPP_E6,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock}},  //THC0_RST
  {GPIO_VER2_LP_GPP_E17, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv, GpioOutDefault, GpioIntEdge|GpioIntApic,  GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //THC0_INT
  {GPIO_VER2_LP_GPP_D14, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutLow,     GpioIntDis,               GpioResetDefault,   GpioTermNone}},  //GPPC_D_14_ISH_UART0_TXD_SML0BCLK_I2C4B_SCL

  // TBT Re-Timers
  //{GPIO_VER2_LP_GPP_A23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutLow,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //TC_RETIMER_FORCE_PWR
  {GPIO_VER2_LP_GPD7,    {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioDswReset,       GpioTermNone}},  //TCP_RETIMER_PERST_N

  // M.2 Key-B - WWAN
  {GPIO_VER2_LP_GPP_B17, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_PERST_N
  {GPIO_VER2_LP_GPP_C10, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_RST_N
  {GPIO_VER2_LP_GPP_C11, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_FCP_OFF_N
  {GPIO_VER2_LP_GPP_C9,  {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirInInv, GpioOutDefault, GpioIntLevel|GpioIntSci,  GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock}}, // WWAN_RESET_OUT
  {GPIO_VER2_LP_GPP_D15, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_DISABLE_N
  {GPIO_VER2_LP_GPP_E16, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntLevel,             GpioPlatformReset,  GpioTermNone}},                       // WWAN_RESET_OUT
  {GPIO_VER2_LP_GPP_H2,  {GpioPadModeGpio, GpioHostOwnGpio,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioResetDefault,   GpioTermNone,}},  //GNSS_DISABLE_N
  {GPIO_VER2_LP_GPP_H23, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirOut,   GpioOutHigh,    GpioIntDis,               GpioPlatformReset,  GpioTermNone}},                       // WWAN_PWREN
  {GPIO_VER2_LP_GPP_C13, {GpioPadModeGpio, GpioHostOwnAcpi,    GpioDirIn,    GpioOutDefault, GpioIntEdge,              GpioPlatformReset,  GpioTermNone}},                       // WWAN_RESET_OUT

  {0x0}
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mTglUTouchPanel1GpioTable[] =
{
  // Touch Panel 1, Same pins shared between THC and I2C based Panel,
  {GPIO_VER2_LP_GPP_H14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock}},  //TCH_PNL_PWR_EN
  {GPIO_VER2_LP_GPP_E6,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock}},  //THC0_RST
  {GPIO_VER2_LP_GPP_E17, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv,  GpioOutDefault,GpioIntEdge|GpioIntApic,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //THC0_INT
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mTglUCvfGpioTable[] =
{
  {GPIO_VER2_LP_GPP_H15, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,   GpioOutHigh,  GpioIntEdge, GpioPlatformReset,  GpioTermNone, GpioPadConfigUnlock}},  //CVF_HOST_IRQ
  {GPIO_VER2_LP_GPP_H13, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,  GpioOutLow,   GpioIntDis,  GpioPlatformReset,  GpioTermNone, GpioPadConfigUnlock}},  //CVF_RST_N
  {GPIO_VER2_LP_GPP_R5,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,  GpioOutLow,  GpioIntDis,  GpioPlatformReset,  GpioTermNone, GpioPadConfigUnlock}},  //CVF_HOST_WAKE
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mTglUTouchPanel2GpioTable[] =
{
  // Touch Panel 2, Not used by default in RVP; Applicable for Converge Mobility RVP SKU only;
  {GPIO_VER2_LP_GPP_F7,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock}},  //TCH_PNL2_PWR_EN
  {GPIO_VER2_LP_GPP_F17, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,   GpioIntDis,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock}},  //THC1_SPI2_RSTB
  {GPIO_VER2_LP_GPP_F18, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv,  GpioOutDefault,GpioIntEdge|GpioIntApic,GpioPlatformReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //THC1_SPI2_INTB
};

/*static GPIO_INIT_CONFIG mTglTouchPanelGpioTable[] =
{
  // Touch panel specific handling if needed.
  {GPIO_VER2_LP_GPP_H14, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,  GpioOutHigh,  GpioIntDis, GpioPlatformReset, GpioTermNone,  GpioPadConfigUnlock}},  //TCH_PNL_PWR_EN

};*/

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mTglUTsnDeviceGpioTable[] =
{
  // TSN Device, Same pins shared between THC Touch Panel 2
  {GPIO_VER2_LP_GPP_F17, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //TSN_GMII_MDC_THC1_SPI2_RSTB
  {GPIO_VER2_LP_GPP_F18, {GpioPadModeNative1, GpioHostOwnDefault, GpioDirInOut,  GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //TSN_GMII_MDIO_THC1_SPI2_INTB
  {GPIO_VER2_LP_GPP_S0,  {GpioPadModeNative3, GpioHostOwnDefault, GpioDirInOut,  GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //TSN_SNDW1_CLK_RGMII_AUXTS
  {GPIO_VER2_LP_GPP_S1,  {GpioPadModeNative3, GpioHostOwnDefault, GpioDirIn,     GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //TSN_SNDW1_DATA_RGMII_INT
  {GPIO_VER2_LP_GPP_S2,  {GpioPadModeNative3, GpioHostOwnDefault, GpioDirOut,    GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //TSN_SNDW2_CLK_RGMII_RESET
  {GPIO_VER2_LP_GPP_S3,  {GpioPadModeNative3, GpioHostOwnDefault, GpioDirInOut,  GpioOutDefault,   GpioIntDis, GpioResetDefault,  GpioTermNone}},  //TSNSNDW1_DATA_DMIC_CLK_B_1_RGMII_PPS
};
#endif // _TIGERLAKE_U_GPIO_TABLE_H_
