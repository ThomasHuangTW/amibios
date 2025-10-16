/** @file

 @copyright
  INTEL CONFIDENTIAL
  Copyright 2016 - 2021 Intel Corporation.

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

#ifndef _TIGERLAKE_U_CONFIG_PATCH_TABLE_H_
#define _TIGERLAKE_U_CONFIG_PATCH_TABLE_H_

#include <Library/SetupInitLib.h>
#include <SetupVariable.h>
#include <Protocol/RetimerCapsuleUpdate.h>

CONFIG_PATCH_TABLE  mTigerlakeUDdr4RvpSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SETUP_DATA, TbtLegacyModeSupport),                   OFFSET_OF (SETUP_DATA, TbtLegacyModeSupport),                    0 },
  { SIZE_OF_FIELD (SETUP_DATA, AuxOriOverrideSupport),                  OFFSET_OF (SETUP_DATA, AuxOriOverrideSupport),                   1 },
  { SIZE_OF_FIELD (SETUP_DATA, HebcValueSupport),                       OFFSET_OF (SETUP_DATA, HebcValueSupport),                        1 },
  { SIZE_OF_FIELD (SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C0]), OFFSET_OF (SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C0]), SERIAL_IO_I2C_TOUCHPAD    },
  { SIZE_OF_FIELD (SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C1]), OFFSET_OF (SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C1]), SERIAL_IO_I2C_TOUCHPANEL  },
  { SIZE_OF_FIELD (SETUP_DATA, PchSpiSensorDevicePort[SERIAL_IO_SPI1]), OFFSET_OF (SETUP_DATA, PchSpiSensorDevicePort[SERIAL_IO_SPI1]), SERIAL_IO_SPI_FINGERPRINT },
  { SIZE_OF_FIELD (SETUP_DATA, Ac0TripPoint),                           OFFSET_OF (SETUP_DATA, Ac0TripPoint),                           87 },
  { SIZE_OF_FIELD (SETUP_DATA, Ac0FanSpeed),                            OFFSET_OF (SETUP_DATA, Ac0FanSpeed),                            90 },
  { SIZE_OF_FIELD (SETUP_DATA, Ac1FanSpeed),                            OFFSET_OF (SETUP_DATA, Ac1FanSpeed),                            50 }
};

CONFIG_PATCH_TABLE  mTigerlakeUDdr4RvpB0PchSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (PCH_SETUP, PchRetToHighCurModeVolTranTime),     OFFSET_OF (PCH_SETUP, PchRetToHighCurModeVolTranTime),        0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchRetToLowCurModeVolTranTime),      OFFSET_OF (PCH_SETUP, PchRetToLowCurModeVolTranTime),         0 }
};

CONFIG_PATCH_TABLE  mTigerlakeUDdr4RvpA0PchSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[0]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[0]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[1]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[1]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[2]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[2]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[3]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[3]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[4]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[4]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[5]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[5]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[6]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[6]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[7]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[7]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[8]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[8]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[9]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[9]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[10]),                OFFSET_OF (PCH_SETUP, PcieRootPortPTM[10]),                0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[11]),                OFFSET_OF (PCH_SETUP, PcieRootPortPTM[11]),                0 }
};

CONFIG_PATCH_TABLE  mTigerlakeUDdr4RvpPchSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (PCH_SETUP, PxDevSlp[0]),                        OFFSET_OF (PCH_SETUP, PxDevSlp[0]),                        1 },
  { SIZE_OF_FIELD (PCH_SETUP, PxDevSlp[1]),                        OFFSET_OF (PCH_SETUP, PxDevSlp[1]),                        1 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI0]),     OFFSET_OF (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI0]),     0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI1]),     OFFSET_OF (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI1]),     0 }, //U0T02#1
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI2]),     OFFSET_OF (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI2]),     0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART0]),   OFFSET_OF (PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART0]),   0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART1]),   OFFSET_OF (PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART1]),   0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchUartHwFlowCtrl[2]),               OFFSET_OF (PCH_SETUP, PchUartHwFlowCtrl[2]),               0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C2]),     OFFSET_OF (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C2]),     0 }, //U0T02#1
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C3]),     OFFSET_OF (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C3]),     0 }, //U0T02#1
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C4]),     OFFSET_OF (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C4]),     0 }, //U0T02#1
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C5]),     OFFSET_OF (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C5]),     0 }, //U0T02#1
};

CONFIG_PATCH_TABLE  mTigerlakeULP4xRvpGCSSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SETUP_DATA, PowermeterDeviceEnable),                 OFFSET_OF (SETUP_DATA, PowermeterDeviceEnable),                  1 },
  { SIZE_OF_FIELD (SETUP_DATA, TbtLegacyModeSupport),                   OFFSET_OF (SETUP_DATA, TbtLegacyModeSupport),                    0 },
  { SIZE_OF_FIELD (SETUP_DATA, AuxOriOverrideSupport),                  OFFSET_OF (SETUP_DATA, AuxOriOverrideSupport),                   1 },
  { SIZE_OF_FIELD (SETUP_DATA, HebcValueSupport),                       OFFSET_OF (SETUP_DATA, HebcValueSupport),                        1 },
  { SIZE_OF_FIELD (SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C0]), OFFSET_OF (SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C0]), SERIAL_IO_I2C_TOUCHPAD },
  { SIZE_OF_FIELD (SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C1]), OFFSET_OF (SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C1]), SERIAL_IO_I2C_TOUCHPANEL },
  { SIZE_OF_FIELD (SETUP_DATA, PchSpiSensorDevicePort[SERIAL_IO_SPI1]), OFFSET_OF (SETUP_DATA, PchSpiSensorDevicePort[SERIAL_IO_SPI1]), SERIAL_IO_SPI_FINGERPRINT },
  { SIZE_OF_FIELD (SETUP_DATA, WakeOnRTCS5),                            OFFSET_OF (SETUP_DATA, WakeOnRTCS5),                  1 },
  { SIZE_OF_FIELD (SETUP_DATA, PchI2cTouchPadType),                     OFFSET_OF (SETUP_DATA, PchI2cTouchPadType),           7 },
  { SIZE_OF_FIELD (SETUP_DATA, PchI2cTouchPadIrqMode),                  OFFSET_OF (SETUP_DATA, PchI2cTouchPadIrqMode),        0 },
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_ControlLogic1_Pld),              OFFSET_OF (SETUP_DATA, MipiCam_ControlLogic0_Pld),   33 },
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link1_DriverData_VoltageRail),   OFFSET_OF (SETUP_DATA, MipiCam_Link1_DriverData_VoltageRail),    0 },
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link0),                          OFFSET_OF (SETUP_DATA, MipiCam_Link0),                0 },
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link2),                          OFFSET_OF (SETUP_DATA, MipiCam_Link2),                0 },
  { SIZE_OF_FIELD (SETUP_DATA, Ac0TripPoint),                           OFFSET_OF (SETUP_DATA, Ac0TripPoint),                87 },
  { SIZE_OF_FIELD (SETUP_DATA, Ac0FanSpeed),                            OFFSET_OF (SETUP_DATA, Ac0FanSpeed),                90 },
  { SIZE_OF_FIELD (SETUP_DATA, Ac1FanSpeed),                            OFFSET_OF (SETUP_DATA, Ac1FanSpeed),                50 }
};

CONFIG_PATCH_TABLE  mTigerlakeULP4xRvpGCSCPUSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (CPU_SETUP , EnableCx),                               OFFSET_OF (CPU_SETUP , EnableCx),                     1 }
};

CONFIG_PATCH_TABLE  mTigerlakeULp4xGCSRvpPchSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (PCH_SETUP, PxDevSlp[0]),                        OFFSET_OF (PCH_SETUP, PxDevSlp[0]),                        1 },
  { SIZE_OF_FIELD (PCH_SETUP, PxDevSlp[1]),                        OFFSET_OF (PCH_SETUP, PxDevSlp[1]),                        1 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI0]),     OFFSET_OF (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI0]),     0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI1]),     OFFSET_OF (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI1]),     1 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI2]),     OFFSET_OF (PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI2]),     0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART0]),   OFFSET_OF (PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART0]),   0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART1]),   OFFSET_OF (PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART1]),   0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchUartHwFlowCtrl[2]),               OFFSET_OF (PCH_SETUP, PchUartHwFlowCtrl[2]),               0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C2]),     OFFSET_OF (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C2]),     0 }, //U0T02#1
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C3]),     OFFSET_OF (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C3]),     0 }, //U0T02#1
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C4]),     OFFSET_OF (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C4]),     0 }, //U0T02#1
  { SIZE_OF_FIELD (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C5]),     OFFSET_OF (PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C5]),     0 }, //U0T02#1
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[0]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[0]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[1]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[1]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[2]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[2]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[3]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[3]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[4]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[4]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[5]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[5]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[6]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[6]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[7]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[7]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[8]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[8]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[9]),                 OFFSET_OF (PCH_SETUP, PcieRootPortPTM[9]),                 0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[10]),                OFFSET_OF (PCH_SETUP, PcieRootPortPTM[10]),                0 },
  { SIZE_OF_FIELD (PCH_SETUP, PcieRootPortPTM[11]),                OFFSET_OF (PCH_SETUP, PcieRootPortPTM[11]),                0 },
  { SIZE_OF_FIELD (PCH_SETUP, ThcPort0Assignment),                 OFFSET_OF (PCH_SETUP, ThcPort0Assignment),                 1 },
  { SIZE_OF_FIELD (PCH_SETUP, StateAfterG3),                       OFFSET_OF (PCH_SETUP, StateAfterG3),                       0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchLan),                             OFFSET_OF (PCH_SETUP, PchLan),                             0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchHdAudioHdaLinkEnable),            OFFSET_OF (PCH_SETUP, PchHdAudioHdaLinkEnable),            1 }, //U0T02#1
  { SIZE_OF_FIELD (PCH_SETUP, PchHdAudioDmicLinkEnable[0]),        OFFSET_OF (PCH_SETUP, PchHdAudioDmicLinkEnable[0]),        0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchHdAudioDmicLinkEnable[1]),        OFFSET_OF (PCH_SETUP, PchHdAudioDmicLinkEnable[1]),        0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchHdAudioSndwLinkEnable[2]),        OFFSET_OF (PCH_SETUP, PchHdAudioSndwLinkEnable[2]),        1 },
  { SIZE_OF_FIELD (PCH_SETUP, PchHdAudioSndwLinkEnable[3]),        OFFSET_OF (PCH_SETUP, PchHdAudioSndwLinkEnable[3]),        1 }
};

CONFIG_PATCH_TABLE  mTigerlakeAxSaSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link1),                      OFFSET_OF (SETUP_DATA, MipiCam_Link1),                     1 }, // Enable the Camera 2 for Ax CPU
  { SIZE_OF_FIELD (SA_SETUP, CpuCrashLogDevice),                    OFFSET_OF (SA_SETUP, CpuCrashLogDevice),                   0 },
  { SIZE_OF_FIELD (SA_SETUP, EnableVtd),                            OFFSET_OF (SA_SETUP, EnableVtd),                           0 },
  { SIZE_OF_FIELD (SA_SETUP, D3ColdEnable),                         OFFSET_OF (SA_SETUP, D3ColdEnable),                        0 }
};

CONFIG_PATCH_TABLE  mTigerlakeBxSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link1),                      OFFSET_OF (SETUP_DATA, MipiCam_Link1),                     1 }, // Enable the Camera 2 for Bx CPU
};

CONFIG_PATCH_TABLE  mTigerlakeC0SetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link1_SensorModel),            OFFSET_OF (SETUP_DATA, MipiCam_Link1_SensorModel),          17 }, // Set default to OVTI01AS for TGL-R
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link1_ModuleName[0]),          OFFSET_OF (SETUP_DATA, MipiCam_Link1_ModuleName[0]),      0x59 }, // Set default to YHRN for TGL-R
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link1_ModuleName[1]),          OFFSET_OF (SETUP_DATA, MipiCam_Link1_ModuleName[1]),      0x48 },
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link1_ModuleName[2]),          OFFSET_OF (SETUP_DATA, MipiCam_Link1_ModuleName[2]),      0x52 },
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link1_ModuleName[3]),          OFFSET_OF (SETUP_DATA, MipiCam_Link1_ModuleName[3]),      0x4E },
  { SIZE_OF_FIELD (SETUP_DATA, MipiCam_Link1_I2cAddress[0]),          OFFSET_OF (SETUP_DATA, MipiCam_Link1_I2cAddress[0]),      0x36 }, // Set default to 0x36 for TGL-R
};

CONFIG_PATCH_TABLE  mTigerlakeAxMrcSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SA_SETUP, SaGv),                                 OFFSET_OF (SA_SETUP, SaGv),                                0 },
};

CONFIG_PATCH_TABLE  mTigerlakeULp4xGCSRvpSaSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortLinkDownGpios),            OFFSET_OF (SA_SETUP, PcieRootPortLinkDownGpios),           0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[0]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[0]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[1]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[1]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[2]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[2]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[3]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[3]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, TcssXdciEn),                           OFFSET_OF (SA_SETUP, TcssXdciEn),                          0 },
  { SIZE_OF_FIELD (SA_SETUP, SaGv),                                 OFFSET_OF (SA_SETUP, SaGv),                                5 },
};

CONFIG_PATCH_TABLE  mTigerlakeUDdr4RvpSaSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SA_SETUP, DCC),                                  OFFSET_OF (SA_SETUP, DCC),                                 1 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortLinkDownGpios),            OFFSET_OF (SA_SETUP, PcieRootPortLinkDownGpios),           0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[0]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[0]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[1]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[1]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[2]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[2]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[3]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[3]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, SaGv),                                 OFFSET_OF (SA_SETUP, SaGv),                                5 },
};

CONFIG_PATCH_TABLE  mTigerlakeULp4RvpSaSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortLinkDownGpios),            OFFSET_OF (SA_SETUP, PcieRootPortLinkDownGpios),           0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[0]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[0]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[1]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[1]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[2]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[2]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[3]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[3]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, SaGv),                                 OFFSET_OF (SA_SETUP, SaGv),                                5 },
};

//TGL U Dg1 AEP
CONFIG_PATCH_TABLE  mTigerlakeULp4Dg1SaSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD(SA_SETUP, PrimaryDisplay),                       OFFSET_OF(SA_SETUP, PrimaryDisplay),                      4 },  //Primary Display as HG
  { SIZE_OF_FIELD(SA_SETUP, CpuCrashLogDevice),                    OFFSET_OF(SA_SETUP, CpuCrashLogDevice),                   0 },
  { SIZE_OF_FIELD(SA_SETUP, PcieRootPortLinkDownGpios),            OFFSET_OF(SA_SETUP, PcieRootPortLinkDownGpios),           0 },
  { SIZE_OF_FIELD(SA_SETUP, PcieRootPortPMCE[0]),                  OFFSET_OF(SA_SETUP, PcieRootPortPMCE[0]),                 0 },
  { SIZE_OF_FIELD(SA_SETUP, PcieRootPortPMCE[1]),                  OFFSET_OF(SA_SETUP, PcieRootPortPMCE[1]),                 0 },
  { SIZE_OF_FIELD(SA_SETUP, PcieRootPortPMCE[2]),                  OFFSET_OF(SA_SETUP, PcieRootPortPMCE[2]),                 0 },
  { SIZE_OF_FIELD(SA_SETUP, PcieRootPortPMCE[3]),                  OFFSET_OF(SA_SETUP, PcieRootPortPMCE[3]),                 0 }
};

CONFIG_PATCH_TABLE  mTigerlakeULp5RvpSaSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SA_SETUP, CpuCrashLogDevice),                    OFFSET_OF (SA_SETUP, CpuCrashLogDevice),                   0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortLinkDownGpios),            OFFSET_OF (SA_SETUP, PcieRootPortLinkDownGpios),           0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[0]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[0]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[1]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[1]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[2]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[2]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[3]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[3]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, Lp5CccConfig),                         OFFSET_OF (SA_SETUP, Lp5CccConfig),                        0 },
  { SIZE_OF_FIELD (SA_SETUP, SaGv),                                 OFFSET_OF (SA_SETUP, SaGv),                                5 }
};

CONFIG_PATCH_TABLE  mTigerlakeULp5Type3SaSetupConfigPatchTable[] = {
  //{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (SA_SETUP, CpuCrashLogDevice),                    OFFSET_OF (SA_SETUP, CpuCrashLogDevice),                   0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortLinkDownGpios),            OFFSET_OF (SA_SETUP, PcieRootPortLinkDownGpios),           0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[0]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[0]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[1]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[1]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[2]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[2]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, PcieRootPortPMCE[3]),                  OFFSET_OF (SA_SETUP, PcieRootPortPMCE[3]),                 0 },
  { SIZE_OF_FIELD (SA_SETUP, Lp5CccConfig),                         OFFSET_OF (SA_SETUP, Lp5CccConfig),                        0xFF },
  { SIZE_OF_FIELD (SA_SETUP, SaGv),                                 OFFSET_OF (SA_SETUP, SaGv),                                5 }
};

CONFIG_PATCH_STRUCTURE mTigerlakeUDdr4RvpConfigPatchStruct[] = {
  { L"Setup",    &gSetupVariableGuid,    sizeof(SETUP_DATA), mTigerlakeUDdr4RvpSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"SaSetup",  &gSaSetupVariableGuid,  sizeof(SA_SETUP),   mTigerlakeUDdr4RvpSaSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpSaSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"CpuSetup", &gCpuSetupVariableGuid, sizeof(CPU_SETUP),  NULL, 0 },
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeUDdr4RvpPchSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpPchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"MeSetup",  &gMeSetupVariableGuid,  sizeof(ME_SETUP),   NULL, 0 }
};

CONFIG_PATCH_STRUCTURE mTigerlakeULp4RvpConfigPatchStruct[] = {
  { L"Setup",    &gSetupVariableGuid,    sizeof(SETUP_DATA), mTigerlakeUDdr4RvpSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"SaSetup",  &gSaSetupVariableGuid,  sizeof(SA_SETUP),   mTigerlakeULp4RvpSaSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeULp4RvpSaSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"CpuSetup", &gCpuSetupVariableGuid, sizeof(CPU_SETUP),  NULL, 0 },
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeUDdr4RvpPchSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpPchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"MeSetup",  &gMeSetupVariableGuid,  sizeof(ME_SETUP),   NULL, 0 }
};

//TGL U Dg1 AEP
CONFIG_PATCH_STRUCTURE mTigerlakeULp4Dg1ConfigPatchStruct[] = {
  { L"Setup",    &gSetupVariableGuid,    sizeof(SETUP_DATA), mTigerlakeUDdr4RvpSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"SaSetup",  &gSaSetupVariableGuid,  sizeof(SA_SETUP),   mTigerlakeULp4Dg1SaSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeULp4Dg1SaSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"CpuSetup", &gCpuSetupVariableGuid, sizeof(CPU_SETUP),  NULL, 0 },
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeUDdr4RvpPchSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpPchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"MeSetup",  &gMeSetupVariableGuid,  sizeof(ME_SETUP),   NULL, 0 }
};

CONFIG_PATCH_STRUCTURE mTigerlakeULp4GcsRvp[] = {
  { L"Setup",    &gSetupVariableGuid,    sizeof(SETUP_DATA), mTigerlakeULP4xRvpGCSSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeULP4xRvpGCSSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"SaSetup",  &gSaSetupVariableGuid,  sizeof(SA_SETUP),   mTigerlakeULp4xGCSRvpSaSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeULp4xGCSRvpSaSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"CpuSetup", &gCpuSetupVariableGuid, sizeof(CPU_SETUP),  mTigerlakeULP4xRvpGCSCPUSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeULP4xRvpGCSCPUSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeULp4xGCSRvpPchSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeULp4xGCSRvpPchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"MeSetup",  &gMeSetupVariableGuid,  sizeof(ME_SETUP),   NULL, 0 }
};

///
///

CONFIG_PATCH_STRUCTURE mTigerLakeULp5ConfigPatchStruct[] = {
  { L"Setup",    &gSetupVariableGuid,    sizeof(SETUP_DATA), mTigerlakeUDdr4RvpSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"SaSetup",  &gSaSetupVariableGuid,  sizeof(SA_SETUP),   mTigerlakeULp5RvpSaSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeULp5RvpSaSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeUDdr4RvpPchSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpPchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"MeSetup",  &gMeSetupVariableGuid,  sizeof(ME_SETUP),   NULL, 0 }
};

CONFIG_PATCH_STRUCTURE mTigerLakeULp5ConfigPatchStructType3[] = {
  { L"Setup",    &gSetupVariableGuid,    sizeof(SETUP_DATA), mTigerlakeUDdr4RvpSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"SaSetup",  &gSaSetupVariableGuid,  sizeof(SA_SETUP),   mTigerlakeULp5Type3SaSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeULp5Type3SaSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeUDdr4RvpPchSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpPchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"MeSetup",  &gMeSetupVariableGuid,  sizeof(ME_SETUP),   NULL, 0 }
};

CONFIG_PATCH_TABLE  mTglPchZ0PchSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[0]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[0]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[1]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[1]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[2]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[2]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[3]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[3]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[4]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[4]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[5]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[5]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[6]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[6]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[7]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[7]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[8]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[8]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[9]),         OFFSET_OF(PCH_SETUP, PcieRootPortAspm[9]),            4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[10]),        OFFSET_OF(PCH_SETUP, PcieRootPortAspm[10]),           4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortAspm[11]),        OFFSET_OF(PCH_SETUP, PcieRootPortAspm[11]),           4 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[0]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[0]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[1]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[1]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[2]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[2]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[3]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[3]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[4]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[4]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[5]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[5]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[6]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[6]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[7]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[7]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[8]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[8]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[9]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[9]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[10]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[10]),   1 },
  { SIZE_OF_FIELD(PCH_SETUP, PcieRootPortL1SubStates[11]),  OFFSET_OF(PCH_SETUP, PcieRootPortL1SubStates[11]),   1 }
};

CONFIG_PATCH_STRUCTURE mTglPchZ0ConfigPatchStruct[] = {
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTglPchZ0PchSetupConfigPatchTable, SIZE_OF_TABLE(mTglPchZ0PchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"MeSetup",  &gMeSetupVariableGuid,  sizeof(ME_SETUP),   NULL, 0 }
};

CONFIG_PATCH_STRUCTURE mTglPchA0ConfigPatchStruct[] = {
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeUDdr4RvpA0PchSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpA0PchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
};

CONFIG_PATCH_STRUCTURE mTglAxSaSetupConfigPatchStruct[] = {
  { L"SaSetup",  &gSaSetupVariableGuid,  sizeof(SA_SETUP),   mTigerlakeAxSaSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeAxSaSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
};

CONFIG_PATCH_STRUCTURE mTglBxConfigPatchStruct[] = {
  { L"Setup",    &gSetupVariableGuid,    sizeof(SETUP_DATA),   mTigerlakeBxSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeBxSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
};

CONFIG_PATCH_STRUCTURE mTglC0ConfigPatchStruct[] = {
  { L"Setup",    &gSetupVariableGuid,    sizeof(SETUP_DATA),   mTigerlakeC0SetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeC0SetupConfigPatchTable, CONFIG_PATCH_TABLE) },
};

CONFIG_PATCH_STRUCTURE mTglPchB0ConfigPatchStruct[] = {
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeUDdr4RvpB0PchSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUDdr4RvpB0PchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
};

//
// This marks the SAGV to be disabled for Lp4 on Ax stepping across Up3 and Up4
//
CONFIG_PATCH_STRUCTURE mTglAxMrcSetupConfigPatchStruct[] = {
  { L"SaSetup",  &gSaSetupVariableGuid,  sizeof(SA_SETUP),   mTigerlakeAxMrcSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeAxMrcSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
};

/**
  Patch Table to support IOTG Skew
**/
// AMI_OVERRIDE_START >>> GCC Build
CONFIG_PATCH_TABLE  mTigerlakeUEmbeddedConfigPatchTable[] = {
// AMI_OVERRIDE_END <<< GCC Build
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD(PCH_SETUP, IehMode),  OFFSET_OF(PCH_SETUP, IehMode),   1 },
  { SIZE_OF_FIELD(PCH_SETUP, EnableTcoTimer),  OFFSET_OF(PCH_SETUP, EnableTcoTimer),   1 }
};

// AMI_OVERRIDE_START >>> GCC Build
CONFIG_PATCH_STRUCTURE mTigerlakeUEmbeddedConfigPatchStruct[] = {
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeUEmbeddedConfigPatchTable, SIZE_OF_TABLE(mTigerlakeUEmbeddedConfigPatchTable, CONFIG_PATCH_TABLE) }
};
// AMI_OVERRIDE_END <<< GCC Build

/**
  WA to enable BT audio offload for integrated bluetooth TGL LP A0/Z0
**/
CONFIG_PATCH_TABLE mTglUA0ConfigPatchTable [] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD(PCH_SETUP, CnviBtAudioOffload),               OFFSET_OF(PCH_SETUP, CnviBtAudioOffload),   1 },
  { SIZE_OF_FIELD(PCH_SETUP, PchHdAudioNhltEndpointBluetooth),  OFFSET_OF(PCH_SETUP, PchHdAudioNhltEndpointBluetooth),   1 },
  { SIZE_OF_FIELD(PCH_SETUP, PchHdAudioFeature[1]),             OFFSET_OF(PCH_SETUP, PchHdAudioFeature[1]),   1 },
  { SIZE_OF_FIELD(PCH_SETUP, PchHdAudioFeature[5]),             OFFSET_OF(PCH_SETUP, PchHdAudioFeature[5]),   1 }
};

CONFIG_PATCH_STRUCTURE mTglUA0ConfigPatchStruct[] = {
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTglUA0ConfigPatchTable, SIZE_OF_TABLE(mTglUA0ConfigPatchTable, CONFIG_PATCH_TABLE) }
};

#endif // _TIGERLAKE_U_CONFIG_PATCH_TABLE_H_
