/** @file
  Tigerlake H RVP GPIO definition table for Pre-Memory Initialization

@copyright
  Copyright (c) 2019 - 2021 Intel Corporation. All rights reserved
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
#ifndef _TIGERLAKE_H_PREMEM_GPIO_TABLE_H_
#define _TIGERLAKE_H_PREMEM_GPIO_TABLE_H_

#include <Pins/GpioPinsVer2H.h>
#include <Library/GpioLib.h>
#include <Library/GpioConfig.h>
#include <PlatformDpInPcdConfig.h>

///
/// !!! For those GPIO pins are designed as native function, BIOS CAN NOT configure the pins to Native function in GPIO init table!!!
/// BIOS has to leave the native pins programming to Silicon Code(based on BIOS policies setting) or soft strap(set by CSME in FITc).
/// Configuring pins to native function in GPIO table would cause BIOS perform multiple programming the pins and then related function might be abnormal.
///

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTablePreMemTglHDdr4[] =
{
  {GPIO_VER2_H_GPP_F3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutLow,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //TC_RETIMER_FORCE_PWR
  //
  // Dp-In GPIO settings
  //
  {GPIO_VER2_H_GPP_H6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_H7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_H8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_H9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_I10, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,     GpioIntDis,     GpioPlatformReset, GpioTermNone}}, //PERST_SLTA
  {GPIO_VER2_H_GPP_K4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,     GpioIntDis,     GpioPlatformReset, GpioTermNone}}, //PERST_SLTB
  {GPIO_VER2_H_GPP_K0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,     GpioIntDis,     GpioPlatformReset, GpioTermNone}}, //PERST_SLTC
  {GPIO_VER2_H_GPP_I9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,     GpioIntDis,     GpioPlatformReset, GpioTermNone}}, //PERST_N_M2_SLOTB_N
  {0x0}
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableEarlyPreMemTglHDdr4[] =
{
  {GPIO_VER2_H_GPP_I10, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutLow,     GpioIntDis,     GpioPlatformReset, GpioTermNone}},   //PERST_SLTA
  {GPIO_VER2_H_GPP_H10, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,    GpioIntDis,     GpioPlatformReset, GpioTermNone}},   //SLTA_MAIN_PWR_EN
  {GPIO_VER2_H_GPP_K4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutLow,     GpioIntDis,     GpioPlatformReset, GpioTermNone}},   //PERST_SLTB
  {GPIO_VER2_H_GPP_K3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,    GpioIntDis,     GpioPlatformReset, GpioTermNone}},   //SLTB_MAIN_PWR_EN
  {GPIO_VER2_H_GPP_K0,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutLow,     GpioIntDis,     GpioPlatformReset, GpioTermNone}},   //PERST_SLTC
  {GPIO_VER2_H_GPP_H12, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,    GpioIntDis,     GpioPlatformReset, GpioTermNone}},   //SLTC_MAIN_PWR_EN
  {GPIO_VER2_H_GPP_I9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutLow,     GpioIntDis,     GpioPlatformReset, GpioTermNone}},   //PERST_N_M2_SLOTB_N
  {GPIO_VER2_H_GPP_H17, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,    GpioIntDis,     GpioPlatformReset, GpioTermNone}},   //CPU_SSD2_PWR_EN
  {0x0}
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableEarlyPreMemTglHDdr4Cfg5[] =
{
  {GPIO_VER2_H_GPP_H13,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutLow,    GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //PEGx8_SLOT_RST_N
  {GPIO_VER2_H_GPP_F18,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,   GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //PEGX8_PWREN
  {GPIO_VER2_H_GPP_I10,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutLow,    GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //CPU_M.2_PERST
  {GPIO_VER2_H_GPP_H10,    {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,   GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //CPU_M.2_PWR_EN
  {GPIO_VER2_H_GPP_K4,     {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutLow,    GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //CPU-M.2_PERST
  {GPIO_VER2_H_GPP_K3,     {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutHigh,   GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //CPU_M.2_PWR_EN
  {0x0}
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTablePreMemTglHDdr4Bep[] =
{
  {GPIO_VER2_H_GPP_F3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutLow,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //TC_RETIMER_FORCE_PWR
  {GPIO_VER2_H_GPP_I9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutHigh,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //PERST_N_M2_SLOTB_N
  {0x0}
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTablePreMemTglHDdr4Simics[] =
{
  {GPIO_VER2_H_GPP_C11, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutHigh,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //WWAN_FCP_OFF_N
  {GPIO_VER2_H_GPP_D15, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutHigh,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //WWAN_DISABLE_N
  {GPIO_VER2_H_GPP_H23, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutHigh,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //WWAN_PWREN
  {GPIO_VER2_H_GPP_B17, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutLow,      GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //WWAN_PERST_N
  // {GPIO_VER2_H_GPP_C9,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirInInv,  GpioOutDefault,GpioIntLevel|GpioIntSci,GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock  }},  //WWAN_WAKE_N
  {GPIO_VER2_H_GPP_C10, {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutLow,      GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //WWAN_RST_N
  {GPIO_VER2_H_GPP_F3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutLow,     GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //TC_RETIMER_FORCE_PWR
  //
  // Dp-In GPIO settings
  //
  {GPIO_VER2_H_GPP_H6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn, GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_H7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn, GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_H8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn, GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_H9,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn, GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {0x0}
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableTglHDdr4WwanOnEarlyPreMem[] =
{
  {GPIO_VER2_H_GPP_B15,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutHigh,     GpioIntDis,               GpioResumeReset,    GpioTermNone,  GpioOutputStateUnlock}},  //WWAN_PWREN
  {GPIO_VER2_H_GPP_F16,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutHigh,     GpioIntDis,               GpioResumeReset,    GpioTermNone,  GpioOutputStateUnlock}},  //WWAN_FCP_OFF_N
  {GPIO_VER2_H_GPP_C15,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutHigh,     GpioIntDis,               GpioResumeReset,    GpioTermNone,  GpioOutputStateUnlock}},  //WWAN_RST_N
  {GPIO_VER2_H_GPP_H23,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutHigh,     GpioIntDis,               GpioPlatformReset,  GpioTermNone,  GpioOutputStateUnlock}},  //WWAN_PERST_N
  {GPIO_VER2_H_GPP_B1,   {GpioPadModeGpio, GpioHostOwnGpio, GpioDirInInv,  GpioOutDefault,  GpioIntLevel|GpioIntSci,  GpioHostDeepReset,  GpioTermNone,  GpioPadConfigUnlock}},    //WWAN_WAKE_N
  {GPIO_VER2_H_GPP_F0,   {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutHigh,     GpioIntDis,               GpioResumeReset,    GpioTermNone,  GpioOutputStateUnlock}},  //WWAN_DISABLE_N
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableTglHDdr4WwanOffEarlyPreMem[] =
{
  {GPIO_VER2_H_GPP_C15,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutLow,      GpioIntDis,               GpioResumeReset,    GpioTermNone,  GpioOutputStateUnlock}},  //WWAN_RST_N
  {GPIO_VER2_H_GPP_H23,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutLow,      GpioIntDis,               GpioResumeReset,    GpioTermNone,  GpioOutputStateUnlock}},  //WWAN_PERST_N
  {GPIO_VER2_H_GPP_F16,  {GpioPadModeGpio, GpioHostOwnAcpi, GpioDirOut,    GpioOutLow,      GpioIntDis,               GpioResumeReset,    GpioTermNone,  GpioOutputStateUnlock}},  //WWAN_FCP_OFF_N
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableTglHDdr4DgpuActiveLowOnPreMem[] =
{
  {GPIO_VER2_H_GPP_B17,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutLow,      GpioIntDis,               GpioPlatformReset,  GpioTermNone}},  //DGPU_PWREN_N
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTableTglHDdr4DgpuActiveHighOnPreMem[] =
{
  {GPIO_VER2_H_GPP_B17,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,    GpioOutHigh,      GpioIntDis,               GpioPlatformReset, GpioTermNone}},	//DGPU_PWREN_N
};

GLOBAL_REMOVE_IF_UNREFERENCED GPIO_INIT_CONFIG mGpioTablePreMemTglHDdr4Cfg5[] =
{
  {GPIO_VER2_H_GPP_F3,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutLow,   GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //TC_RETIMER_FORCE_PWR
  {GPIO_VER2_H_GPP_B17, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut,   GpioOutLow,    GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //DGPU_PWREN
  //
  // Dp-In GPIO settings
  //
  {GPIO_VER2_H_GPP_H6,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_H7,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_H8,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirIn,  GpioOutDefault, GpioIntDefault, GpioPlatformReset, GpioTermNone } },//DP_IN Detect Port 1 for BoardIdTglHDdr4SODimm
  {GPIO_VER2_H_GPP_H13, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,    GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //PEGx8_SLOT_RST_N
  {GPIO_VER2_H_GPP_I10, {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,    GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //CPU_M.2_PERST
  {GPIO_VER2_H_GPP_K4,  {GpioPadModeGpio, GpioHostOwnGpio, GpioDirOut, GpioOutHigh,    GpioIntDis,  GpioPlatformReset,  GpioTermNone}},  //CPU-M.2_PERST
  {0x0}
};

GLOBAL_REMOVE_IF_UNREFERENCED DPIN_GPIO_DATA_ARRAY mDpInGpioTablePreMemTglHDdr4 =
{
  // Number Of Dp-In Ports
  4,
  // Dp-In Gpio Config Array of 4 element
  // DpInPortNumber | DpInSkipGpioChecking | DpInPresenceDetectLabel | DpInGpioPad
  {{ 0,               FALSE,                 LABEL_HIGH,               GPIO_VER2_H_GPP_H6 },
  {  1,               FALSE,                 LABEL_HIGH,               GPIO_VER2_H_GPP_H7 },
  {  2,               FALSE,                 LABEL_HIGH,               GPIO_VER2_H_GPP_H8 },
  {  3,               FALSE,                 LABEL_HIGH,               GPIO_VER2_H_GPP_H9 }}
};

#endif // _TIGERLAKE_H_PREMEM_GPIO_TABLE_H_
