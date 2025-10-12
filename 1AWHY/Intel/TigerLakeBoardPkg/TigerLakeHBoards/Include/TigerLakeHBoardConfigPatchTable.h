/** @file


 @copyright
  INTEL CONFIDENTIAL
  Copyright 2016 - 2020 Intel Corporation.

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

#ifndef _TIGERLAKE_CONFIG_PATCH_TABLE_H_
#define _TIGERLAKE_CONFIG_PATCH_TABLE_H_

#include <Library/SetupInitLib.h>
#include <SetupVariable.h>
#include <Protocol/RetimerCapsuleUpdate.h>

CONFIG_PATCH_TABLE  mTigerlakeHDdr4RvpSetupConfigPatchTable[] = {
//{-Type------------------Size----------------------------------------------Offset--------------------------------------------------------------Data----------------------},
  { SIZE_OF_FIELD(SETUP_DATA, TbtLegacyModeSupport),                        OFFSET_OF(SETUP_DATA, TbtLegacyModeSupport),                        0                         },
  { SIZE_OF_FIELD(SETUP_DATA, AuxOriOverrideSupport),                       OFFSET_OF(SETUP_DATA, AuxOriOverrideSupport),                       1                         },
  { SIZE_OF_FIELD(SETUP_DATA, HebcValueSupport),                            OFFSET_OF(SETUP_DATA, HebcValueSupport),                            1                         },
  { SIZE_OF_FIELD(SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C0]),      OFFSET_OF(SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C0]),      SERIAL_IO_I2C_TOUCHPAD    },
  { SIZE_OF_FIELD(SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C1]),      OFFSET_OF(SETUP_DATA, PchI2cSensorDevicePort[SERIAL_IO_I2C1]),      SERIAL_IO_I2C_TOUCHPANEL  },
  { SIZE_OF_FIELD(SETUP_DATA, PchSpiSensorDevicePort[SERIAL_IO_SPI1]),      OFFSET_OF(SETUP_DATA, PchSpiSensorDevicePort[SERIAL_IO_SPI1]),      SERIAL_IO_SPI_FINGERPRINT },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_ControlLogic0),                       OFFSET_OF(SETUP_DATA, MipiCam_ControlLogic0),                       0                         }, // Disable the Control Logic 1
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_ControlLogic1),                       OFFSET_OF(SETUP_DATA, MipiCam_ControlLogic1),                       0                         }, // Disable the Control Logic 2
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0),                               OFFSET_OF(SETUP_DATA, MipiCam_Link0),                               0                         }, // Disable the Camera 1
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1),                               OFFSET_OF(SETUP_DATA, MipiCam_Link1),                               0                         }, // Disable the Camera 2
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link2),                               OFFSET_OF(SETUP_DATA, MipiCam_Link2),                               0                         }, // Disable the Camera 3
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_ControlLogic0_I2cChannel),            OFFSET_OF(SETUP_DATA, MipiCam_ControlLogic0_I2cChannel),            0                         }, // Set default to I2C0 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_ControlLogic1_PchClockSource),        OFFSET_OF(SETUP_DATA, MipiCam_ControlLogic1_PchClockSource),        0                         }, // Set default to IMGCLKOUT_0 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_ControlLogic1_GpioGroupPadNumber[0]), OFFSET_OF(SETUP_DATA, MipiCam_ControlLogic1_GpioGroupPadNumber[0]), 12                        }, // Set default to 12 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_ControlLogic1_GpioGroupNumber[0]),    OFFSET_OF(SETUP_DATA, MipiCam_ControlLogic1_GpioGroupNumber[0]),    0x00                      }, // Set default to A for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_ControlLogic1_GpioGroupPadNumber[1]), OFFSET_OF(SETUP_DATA, MipiCam_ControlLogic1_GpioGroupPadNumber[1]), 4                         }, // Set default to 4 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_ControlLogic1_GpioGroupNumber[1]),    OFFSET_OF(SETUP_DATA, MipiCam_ControlLogic1_GpioGroupNumber[1]),    0x07                      }, // Set default to G for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_SensorModel),                   OFFSET_OF(SETUP_DATA, MipiCam_Link0_SensorModel),                   12                        }, // Set default to OV9234 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_CameraPhysicalLocation),        OFFSET_OF(SETUP_DATA, MipiCam_Link0_CameraPhysicalLocation),        0x61                      }, // Set default to Front for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_ModuleName[0]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link0_ModuleName[0]),                 0x36                      }, // Set default to 6BF115T2 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_ModuleName[1]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link0_ModuleName[1]),                 0x42                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_ModuleName[2]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link0_ModuleName[2]),                 0x46                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_ModuleName[3]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link0_ModuleName[3]),                 0x31                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_ModuleName[4]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link0_ModuleName[4]),                 0x31                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_ModuleName[5]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link0_ModuleName[5]),                 0x35                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_ModuleName[6]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link0_ModuleName[6]),                 0x54                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_ModuleName[7]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link0_ModuleName[7]),                 0x32                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_I2cDevicesEnabled),             OFFSET_OF(SETUP_DATA, MipiCam_Link0_I2cDevicesEnabled),             1                         }, // Set default to 1 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_I2cChannel),                    OFFSET_OF(SETUP_DATA, MipiCam_Link0_I2cChannel),                    0                         }, // Set default to I2C0 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_I2cAddress[0]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link0_I2cAddress[0]),                 0x36                      }, // Set default to 0x36 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_DriverData_LaneUsed),           OFFSET_OF(SETUP_DATA, MipiCam_Link0_DriverData_LaneUsed),           1                         }, // Set default to x1 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_DriverData_VcmType),            OFFSET_OF(SETUP_DATA, MipiCam_Link0_DriverData_VcmType),            0x00                      }, // Set default to VCM_NONE for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link0_DriverData_PmicPosition),       OFFSET_OF(SETUP_DATA, MipiCam_Link0_DriverData_PmicPosition),       1                         }, // Set default to Position 2 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_SensorModel),                   OFFSET_OF(SETUP_DATA, MipiCam_Link1_SensorModel),                   18                        }, // Set default to OV13858 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_ModuleName[0]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link1_ModuleName[0]),                 0x59                      }, // Set default to YHCEU for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_ModuleName[1]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link1_ModuleName[1]),                 0x48                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_ModuleName[2]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link1_ModuleName[2]),                 0x43                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_ModuleName[3]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link1_ModuleName[3]),                 0x45                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_ModuleName[4]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link1_ModuleName[4]),                 0x55                      },
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_I2cDevicesEnabled),             OFFSET_OF(SETUP_DATA, MipiCam_Link1_I2cDevicesEnabled),             6                         }, // Set default to 6 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_I2cAddress[0]),                 OFFSET_OF(SETUP_DATA, MipiCam_Link1_I2cAddress[0]),                 0x10                      }, // Set default to 0x10 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_DriverData_LinkUsed),           OFFSET_OF(SETUP_DATA, MipiCam_Link1_DriverData_LinkUsed),           0                         }, // Set default to OV13858 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_DriverData_CrdVersion),         OFFSET_OF(SETUP_DATA, MipiCam_Link1_DriverData_CrdVersion),         0x20                      }, // Set default to CRD-D for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_DriverData_LaneUsed),           OFFSET_OF(SETUP_DATA, MipiCam_Link1_DriverData_LaneUsed),           2                         }, // Set default to x2 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_DriverData_EepromType),         OFFSET_OF(SETUP_DATA, MipiCam_Link1_DriverData_EepromType),         0x08                      }, // Set default to CAT24C08 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_DriverData_VcmType),            OFFSET_OF(SETUP_DATA, MipiCam_Link1_DriverData_VcmType),            0x02                      }, // Set default to DW9714 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, MipiCam_Link1_DriverData_ControlLogic),       OFFSET_OF(SETUP_DATA, MipiCam_Link1_DriverData_ControlLogic),       1                         }, // Set default to Control Logic 2 for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, LowPowerS0Idle),                              OFFSET_OF(SETUP_DATA, LowPowerS0Idle),                              0                         }, // Low-power S0 idle bit 0n for TGL-H
  { SIZE_OF_FIELD(SETUP_DATA, Ac0TripPoint),                                OFFSET_OF(SETUP_DATA, Ac0TripPoint),                                87                        }, // Active Trip Point 0 : 87 C
  { SIZE_OF_FIELD(SETUP_DATA, Ac0FanSpeed),                                 OFFSET_OF(SETUP_DATA, Ac0FanSpeed),                                 90                        }, // Active Trip Point 0 Fan Speed: 90
  { SIZE_OF_FIELD(SETUP_DATA, Ac1FanSpeed),                                 OFFSET_OF(SETUP_DATA, Ac1FanSpeed),                                 50                        }  // Active Trip Point 0 Fan Speed: 50
};

CONFIG_PATCH_TABLE  mTigerlakeHDdr4RvpPchSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD(PCH_SETUP, PxDevSlp[0]),                        OFFSET_OF(PCH_SETUP, PxDevSlp[0]),                        1 },
  { SIZE_OF_FIELD(PCH_SETUP, PxDevSlp[1]),                        OFFSET_OF(PCH_SETUP, PxDevSlp[1]),                        0 },
  { SIZE_OF_FIELD(PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI0]),     OFFSET_OF(PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI0]),     0 },
  { SIZE_OF_FIELD(PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI1]),     OFFSET_OF(PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI1]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI2]),     OFFSET_OF(PCH_SETUP, PchSerialIoSpi[SERIAL_IO_SPI2]),     0 },
  { SIZE_OF_FIELD(PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART0]),   OFFSET_OF(PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART0]),   0 },
  { SIZE_OF_FIELD(PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART1]),   OFFSET_OF(PCH_SETUP, PchSerialIoUart[SERIAL_IO_UART1]),   0 },
  { SIZE_OF_FIELD(PCH_SETUP, PchUartHwFlowCtrl[2]),               OFFSET_OF(PCH_SETUP, PchUartHwFlowCtrl[2]),               0 },
  { SIZE_OF_FIELD(PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C2]),     OFFSET_OF(PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C2]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C3]),     OFFSET_OF(PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C3]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C4]),     OFFSET_OF(PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C4]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C5]),     OFFSET_OF(PCH_SETUP, PchSerialIoI2c[SERIAL_IO_I2C5]),     1 },
  { SIZE_OF_FIELD(PCH_SETUP, PmcLpmS0i2p1En),                     OFFSET_OF(PCH_SETUP, PmcLpmS0i2p1En),                     0 },
  { SIZE_OF_FIELD(PCH_SETUP, PmcLpmS0i2p2En),                     OFFSET_OF(PCH_SETUP, PmcLpmS0i2p2En),                     0 },
  { SIZE_OF_FIELD(PCH_SETUP, PmcLpmS0i3p1En),                     OFFSET_OF(PCH_SETUP, PmcLpmS0i3p1En),                     0 },
  { SIZE_OF_FIELD(PCH_SETUP, PmcLpmS0i3p2En),                     OFFSET_OF(PCH_SETUP, PmcLpmS0i3p2En),                     0 },
  { SIZE_OF_FIELD(PCH_SETUP, PmcLpmS0i3p3En),                     OFFSET_OF(PCH_SETUP, PmcLpmS0i3p3En),                     0 },
  { SIZE_OF_FIELD(PCH_SETUP, PmcLpmS0i3p4En),                     OFFSET_OF(PCH_SETUP, PmcLpmS0i3p4En),                     0 }
};

CONFIG_PATCH_TABLE  mTigerlakeHDdr4RvpSaSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD(SA_SETUP, PcieRootPortPMCE[0]),                  OFFSET_OF(SA_SETUP, PcieRootPortPMCE[0]),                 0 },
  { SIZE_OF_FIELD(SA_SETUP, PcieRootPortPMCE[1]),                  OFFSET_OF(SA_SETUP, PcieRootPortPMCE[1]),                 0 },
  { SIZE_OF_FIELD(SA_SETUP, PcieRootPortPMCE[2]),                  OFFSET_OF(SA_SETUP, PcieRootPortPMCE[2]),                 0 },
  { SIZE_OF_FIELD(SA_SETUP, PcieRootPortPMCE[3]),                  OFFSET_OF(SA_SETUP, PcieRootPortPMCE[3]),                 0 },
  { SIZE_OF_FIELD(SA_SETUP, CpuTraceHubMode),                      OFFSET_OF(SA_SETUP, CpuTraceHubMode),                     2 },
  { SIZE_OF_FIELD(SA_SETUP, DpInSetupFormSupport),                 OFFSET_OF(SA_SETUP, DpInSetupFormSupport),                1 },
  { SIZE_OF_FIELD(SA_SETUP, SaGv),                                 OFFSET_OF(SA_SETUP, SaGv),                                5 },
  { SIZE_OF_FIELD(SA_SETUP, HgSlot),                               OFFSET_OF(SA_SETUP, HgSlot),                              1 },
  { SIZE_OF_FIELD(SA_SETUP, SaIpuEnable),                          OFFSET_OF(SA_SETUP, SaIpuEnable),                         0 },
  { SIZE_OF_FIELD(SA_SETUP, PcieSlotSelection),                    OFFSET_OF(SA_SETUP, PcieSlotSelection),                   0 }
};

CONFIG_PATCH_TABLE  mTigerlakeHDdr4RvpCpuSetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD(CPU_SETUP, EnergyEfficientTurbo),                OFFSET_OF(CPU_SETUP, EnergyEfficientTurbo),               0 }
};


CONFIG_PATCH_STRUCTURE mTigerlakeHDdr4RvpConfigPatchStruct[] = {
  { L"Setup",    &gSetupVariableGuid,    sizeof(SETUP_DATA), mTigerlakeHDdr4RvpSetupConfigPatchTable,    SIZE_OF_TABLE(mTigerlakeHDdr4RvpSetupConfigPatchTable, CONFIG_PATCH_TABLE)    },
  { L"SaSetup",  &gSaSetupVariableGuid,  sizeof(SA_SETUP),   mTigerlakeHDdr4RvpSaSetupConfigPatchTable,  SIZE_OF_TABLE(mTigerlakeHDdr4RvpSaSetupConfigPatchTable, CONFIG_PATCH_TABLE)  },
  { L"CpuSetup", &gCpuSetupVariableGuid, sizeof(CPU_SETUP),  mTigerlakeHDdr4RvpCpuSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeHDdr4RvpCpuSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeHDdr4RvpPchSetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeHDdr4RvpPchSetupConfigPatchTable, CONFIG_PATCH_TABLE) },
  { L"MeSetup",  &gMeSetupVariableGuid,  sizeof(ME_SETUP),   NULL,                                       0                                                                             }
};

CONFIG_PATCH_TABLE  mTigerlakeHDdr4RvpPchB0SetupConfigPatchTable[] = {
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD (PCH_SETUP, PchRetToLowCurModeVolTranTime),       OFFSET_OF (PCH_SETUP, PchRetToLowCurModeVolTranTime),         0 },
  { SIZE_OF_FIELD (PCH_SETUP, PchRetToHighCurModeVolTranTime),      OFFSET_OF (PCH_SETUP, PchRetToHighCurModeVolTranTime),        0 }
};

CONFIG_PATCH_STRUCTURE mTglHPchB0ConfigPatchStruct[] = {
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeHDdr4RvpPchB0SetupConfigPatchTable, SIZE_OF_TABLE(mTigerlakeHDdr4RvpPchB0SetupConfigPatchTable, CONFIG_PATCH_TABLE) }
};

/**
  Patch Table to support IOTG Skew
**/
// AMI_OVERRIDE_START >>> GCC Build
CONFIG_PATCH_TABLE  mTigerlakeHEmbeddedConfigPatchTable[] = {
// AMI_OVERRIDE_END <<< GCC Build
//{-Type------------------Size-------------------------------------------Offset------------------------------------Data-------------},
  { SIZE_OF_FIELD(PCH_SETUP, IehMode),         OFFSET_OF(PCH_SETUP, IehMode),        1 },
  { SIZE_OF_FIELD(PCH_SETUP, EnableTcoTimer),  OFFSET_OF(PCH_SETUP, EnableTcoTimer), 1 }
};

// AMI_OVERRIDE_START >>> GCC Build
CONFIG_PATCH_STRUCTURE mTigerlakeHEmbeddedConfigPatchStruct[] = {
  { L"PchSetup", &gPchSetupVariableGuid, sizeof(PCH_SETUP),  mTigerlakeHEmbeddedConfigPatchTable, SIZE_OF_TABLE(mTigerlakeHEmbeddedConfigPatchTable, CONFIG_PATCH_TABLE) }
};
// AMI_OVERRIDE_END <<< GCC Build

#endif // _TIGERLAKE_CONFIG_PATCH_TABLE_H_
