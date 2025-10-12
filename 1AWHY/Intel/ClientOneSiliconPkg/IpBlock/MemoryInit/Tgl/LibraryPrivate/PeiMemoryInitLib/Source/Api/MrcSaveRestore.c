/** @file

  Power state and boot mode save and restore data functions.

@copyright
  INTEL CONFIDENTIAL
  Copyright 1999 - 2021 Intel Corporation.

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

//
// Include files
//

#include "MrcTypes.h"
#include "MrcApi.h"
#include "MrcCommon.h"
#include "MrcGeneral.h"
#include "MrcGlobal.h"
#include "MrcSaveRestore.h"
#include "MrcSpdProcessing.h"
#include "MrcChipApi.h"

#define MRC_NUM_BYTE_GROUPS_UY  (8)
#define MRC_NUM_BYTE_GROUPS_H   (10)
#define R64BIT                  (0xFFFF)

//
// ------- IMPORTANT NOTE --------
// MRC_REGISTER_COUNT_COMMON and MRC_REGISTER_COUNT_SAGV in MrcInterface.h should match these tables.
// Update these define's whenever you add/remove registers from the tables below.

// Total Save/Restore registers = 2876 + 8940 * 4(= per sagv Point) = 38636
//
// These registers must be saved only once, they don't depend on SA GV point.
// Y/U: 64 + 864 + 232 + 148 = 1308
// H: 80 + 864 + 1552 + 232 + 8 + 148 + 4 = 2888
// MAX (Y/U, H) = 2888
const SaveDataControl SaveDataCommonPerByte[] = {
  // DATA[0:9]CH[0:1] : Y/U: 4 * 8 * 2 = 64, H: 4 * 10 * 2 = 80
  {0x144, 0x144}, // 4 WRRETRAINSWIZZLECONTROL - DATA0CH0
};


// "R64BIT" indicates the 64bit field instead of the end offset used in 32 bit registers.
const SaveDataControl SaveDataCommonPerCh[] = {
  // MC[0-1] CH[0-1] : 216 * 2 * 2 = 864
  {0x4044, 0x4044},  //  4 WmmReadConfig
  {0x4060, R64BIT},  //  8  RPQ/IPQ/WPQ
  {0x4068, R64BIT},  //  8  ScWdbwm
  {0x40BC, 0x40BC},  //  4  ScGsCfgTraining
  {0x40D0, 0x40D0},  //  4  GlobalDriverGateCfg
  {0x4120, 0x418C},  //  112 MrcFsmControl[0:27]
  {0x41E8, 0x41E8},  //  4 McMntsRdDataCtl
  {0x4210, 0x4210},  //  4  DdrMrParams
  {0x4224, 0x4228},  //  8  LpddrMr4, Ddr4Mpr Rank Temperature
  {0x4230, R64BIT},  //  8  DeswizzleLowErm
  {0x4254, 0x4254},  //  4  McInitState
  {0x4280, R64BIT},  //  8  Deswizzlelow
  {0x4298, R64BIT},  //  8  DeswizzleHighErm
  {0x42B8, R64BIT},  //  8  DeswizzleHigh
  {0x42E4, 0x42EC},  //  12 RefFsmStatus, WdbMbist0/1
  {0x42F8, 0x42F8},  //  4  RdbMbist
  {0x43E0, 0x43E4}   //  8  PL_AGENT_CFG_DTF
};

const SaveDataControl SaveDataCommonPerChDtHalo[] = {
  // MC[0-1] CH[0-1] : 388 * 2 * 2 = 1552
  {0xE4CC, 0xE4CC},  //  4  LpddrPasr
  {0xE680, 0xE73C},  //  192 MrcFsmControl[28:75]
  {0xE740, 0xE7FC},  //  192 MrsFsmStorageValues[0:47]
};

const SaveDataControl SaveDataCommonPerMc[] = {
  // MC[0-1] : 116 * 2 = 232
  {0x5000, 0x5010},  //  20 MadInterChannel
  {0x5018, 0x501C},  //  8  McdecsMisc, McdecsCbit
  {0x5024, 0x5028},  //  8  ChannelHash, ChannelEHash
  {0x5030, 0x5034},  //  8  McInitStateG, MrcRevision
  {0x5068, R64BIT},  //  8  ReadOccupancyCount
  {0x5080, 0x5080},  //  4  QueueCreditC
  {0x5130, R64BIT},  //  8  ScQos
  {0x5138, 0x5138},  //  4  McMainsGlobalDriverGateCfg
  {0x5154, 0x5154},  //  4  McdecsSecondCbit
  {0x5158, R64BIT},  //  8  EccInjAddrMask,
  {0x5160, R64BIT},  //  8  ScQos2
  {0x5168, 0x5168},  //  4  ScQos3
  {0x51B4, 0x51B4},  //  4  ParityControl
  {0x5200, 0x5210},  //  20 DdrplCfgDtf, DdrplFilterDtf, DdrplDebugDtf, DdrplVisaLanes, DdrplVisaCfgDtf
};

const SaveDataControl SaveDataCommonPerMcDtHalo[] = {
  // MC[0-1] : 4 * 2 = 8
  {0xD9B8, 0xD9B8}, // 4 MC0_MC_JEDEC_INIT_TIMING_P0_REG
};

const SaveDataControl SaveDataCommon[] = {
  // 148
  {0x280C, 0x280C}, // 4 DDRCRVCCDLLVOLTAGES - VCCDLL0
  {0x288C, 0x288C}, // 4 DDRCRVCCDLLVOLTAGES - VCCDLL1
  {0x2904, 0x2904}, // 4 DDRVTT0_CR_DDRCRVTTGENSTATUS_REG
  {0x2908, 0x290C}, // 8 VTTCOMPOFFSET, VTTCOMPOFFSET2  - VTT0
  {0x2988, 0x298C}, // 8 VTTCOMPOFFSET, VTTCOMPOFFSET2  - VTT1
  {0x2A08, 0x2A0C}, // 8 VTTCOMPOFFSET, VTTCOMPOFFSET2  - VTT2
  {0x2A88, 0x2A8C}, // 8 VTTCOMPOFFSET, VTTCOMPOFFSET2  - VTT3
  {0x2B00, 0x2B00}, // 4 COMPDATA
  {0x2B8C, 0x2B8C}, // 4 VSSHICOMPOFFSET
  {0x2C20, 0x2C20}, // 4 COMPOVR0
  {0x2C40, 0x2C44}, // 8 DDRCRALERT, COMPOVR1
  {0x2C84, 0x2C84}, // 4 DDRCRVIEWCTL
  {0x3504, 0x3510}, // 16 FLL_STATIC_CFG0/1, FLL_DEBUG_CFG, FLL_DYNAMIC_CFG
  {0x3520, 0x3520}, // 4 FLL_STATIC_CFG2
  {0x3E00, 0x3E1C}, // 32 DDRSCRAMBLECH[0:7]
  {0x3E28, 0x3E28}, // 4 DDRMISCCONTROL2
  {0x5880, 0x5880}, // 4 DDR_PTM_CTL_PCU
  {0x58A4, 0x58A4}, // 4 DDR_VOLTAGE_PCU
  {0x59B8, 0x59B8}, // 4 PCU PowerSaving
  {0x5D10, R64BIT}, // 8 PCU Sskpd
  {0x5F08, 0x5F08}, // 4 PCU MComp
};

const SaveDataControl SaveDataCommonDtHalo[] = {
  // 4
  {0x290C, 0x290C}  // DDRCRVCCDLLVOLTAGES_P0 - VCCDLL2
};

//
// These registers must be saved for each SA GV point.
// Total bytes to save
// Y/U: 4672 + 640 + 1616 + 336 + 824 + 4 = 8092 bytes.
// H: 5840 + 640 + 1616 + 80 + 824 + 120 = 9120 bytes.
// MAX (Y/U, H) = 9120 bytes.
const SaveDataControl SaveDataSaGvPerByte[] = {
  // DATA[0-9]CH[0-1] : U/Y: 292 * 8 * 2 = 4672, H: 292 * 10 * 2 = 5840
  {0x000, 0x08C}, // 144 DDRDATADQ[RANK0LANE0:RANK3LANE7] - DATA0CH0
  {0x09C, 0x0C8}, // 48 DDRDATADQS[RANK0:RANK3], RXCONTROL0RANK0/TXCONTROL0RANK0LANE0 - DATA0CH0
  {0x0E0, 0x10C}, // 48 DATAOFFSETCOMP, DATAOFFSETTRAIN, DATACONTROL[0-6], CMDBUSTRAIN, DCCFSMCONTROL, DCCCALCCONTROL - DATA0CH0
  {0x124, 0x140}, // 32 DCCPILUT[0-4], TCOCONTROL[0-1], DCCLANETARGET - DATA0CH0
  {0x148, 0x158}, // 20 WRRETRAINRANK2, WRRETRAINRANK3, WRRETRAINCONTROLSTATUS - DATA0CH0
};

const SaveDataControl SaveDataSaGvCcc[] = {
  // CH[0-7] : 80 * 8 = 640
  {0x3604, 0x3634},  //  52  CCC Regs VSSHICLKCOMPOFFSET, CTLCACOMPOFFSET, CCCPIDIVIDER, CCCPICODING0, PERBITDESKEWPRISENFALL, CCCVOLTAGEUSED, PERBITDESKEW0/1/2, DDRCRPINSUSED, CCCCLKCONTROLS - CH0
  {0x3640, 0x3648},  //  12  CCC Regs - CH0
  {0x3658, 0x3664},  //  16  CCC Regs - CH0
};

const SaveDataControl SaveDataSaGvMc[] = {
  // MC[0-1]CH{0-1] : 404 * 2 * 2 = 1616
  {0x4000, R64BIT},  //  8  TcPre(64bit)
  {0x4008, 0x4018},  //  20 TcAct, TcRdRd, TcRdWr, TcWrRd, TcWrWr
  {0x4020, R64BIT},  //  8 RoundTrip latency(64bit)
  {0x4028, 0x402C},  //  8 SchedCbit, SchedSecondCbit
  {0x4034, 0x4034},  //  4  ScPcit
  {0x4040, 0x4040},  //  4  PmPdwnCfg
  {0x4050, R64BIT},  //  8  TcPwrdn
  {0x4060, R64BIT},  //  8  QueueEntryDisableWpq
  {0x4070, R64BIT},  //  8  TcOdt
  {0x4078, 0x4078},  //  4  McSchedsSpare
  {0x4080, 0x4080},  //  4  ScOdtMatrix
  {0x4088, R64BIT},  //  8  ScGsCfg
  {0x4090, 0x40A0},  //  20 ScPhThrottling[0:3], ScWpqThreshold
  {0x40A8, R64BIT},  //  8  ScPrCntCfg
  {0x40B8, 0x40B8},  //  4  SpidLowPowerCtl
  {0x40C0, 0x40CC},  //  16 SchedThirdCbit, DeadLockBreaker, TcBubbleInj, CfgBubbleInj
  {0x40D4, 0x40D4},  //  4  ScBlockingRulesCfg
  {0x40F8, R64BIT},  //  8  WckConfig
  {0x4238, 0x4248},  //  20 TcRfp, TcRftp, TcSrftp, McRefreshStagger, TcZqcal
  {0x4250, 0x4250},  //  4  TcMr4Shaddow
  {0x4278, 0x4278},  //  4  ScWrDelay
  {0x4288, 0x4288},  //  4  ScPbr
  {0x4294, 0x4294},  //  4  TcLpddr4Misc
  {0x42C0, R64BIT},  //  8  TcSrExitTp
  {0x42C8, 0x42C8},  //  4  Lp4DqsOscillatorParams
  {0x4320, R64BIT},  //  8  Mr1RttNomDimm1Values
  {0x4328, R64BIT},  //  8  Mr2RttNomDimm1Values
  {0x4330, R64BIT},  //  8  Mr6VrefDimm1Values0
  {0x4338, R64BIT},  //  8  Mr6VrefDimm1Values1
  {0x4344, 0x4344},  //  4  Mr1OdicDimm1Values
  {0x4348, R64BIT},  //  8  Mr5RttParkValues
  {0x4350, R64BIT},  //  8  Mr5RttParkDimm1Values
  {0x4358, R64BIT},  //  8  Mr1RttNomValues
  {0x4360, R64BIT},  //  8  DiscreteMrValues0
  {0x4368, R64BIT},  //  8  DiscreteMrValues1
  {0x4370, R64BIT},  //  8  DiscreteMrValues2
  {0x4378, R64BIT},  //  8  DiscreteMrValues3
  {0x4380, R64BIT},  //  8  DiscreteMrValues4
  {0x4388, R64BIT},  //  8  DiscreteMrValues5
  {0x4390, R64BIT},  //  8  DiscreteMrValues6
  {0x4398, R64BIT},  //  8  DiscreteMrValues7
  {0x43A0, 0x43AC},  //  16 Ddr4Mr0Mr1Content, Ddr4Mr2Mr3Content, Ddr4Mr4Mr5Content, Ddr4Mr6Mr7Content
  {0x43B0, R64BIT},  //  8  Mr2RttWrValues
  {0x43B8, R64BIT},  //  8  Mr6VrefValues0
  {0x43C0, R64BIT},  //  8  Mr6VrefValues1
  {0x43C8, R64BIT},  //  8  LpddrMrContent
  {0x43D0, R64BIT},  //  8  MrsFsmControl
  {0x43DC, 0x43DC},  //  4  Mr1OdicValue
  {0x43E8, R64BIT},  //  8  EccDevice
  {0x43F0, R64BIT},  //  8  EccDeviceDimm1
  {0x43FC, 0x43FC},  //  4  McMntsspare
};

const SaveDataControl SaveDataSaGvMcUlxUlt[] = {
  // MC[0-1]CH{0-1] : 84 * 2 * 2 = 336
  {0x424C, 0x424C},  //  4  TcMr2Shaddow
  {0x41E0, 0x41E0},  //  4  MrsFsmTimingStorage
  {0x4190, 0x41D8},  //  76 MrsFsmPerRank[0:11], MrsFsmShadowValues[0:6]
};

const SaveDataControl SaveDataSaGvMcDtHalo[] = {
  // MC[0-1]CH{0-1] : 20 * 2 * 2 = 80
  {0xE07C, 0xE07C},  //  4   TcMpc
  {0xE44C, 0xE44C},  //  4   MrhConfig
  {0xE5F8, 0xE5F8},  //  4   McMntsspare2
  {0xE608, 0xE60C},  //  8   MrsFsmTimingStorage0, MrsFsmTimingStorage1
};

 const SaveDataControl SaveDataSaGv[] = {
  // 824
  {0x3E20, 0x3E24}, //  8  DDRMISCCONTROL0 (Needs to be restored 1st), DDRMISCCONTROL1
  {0x2800, 0x2808}, //  12 VCCDLLCONTROL, VCCDLLCOMPDLL, VCCDLLSAMPLER - VCC DLL0
  {0x2880, 0x2888}, //  12 VCCDLLCONTROL, VCCDLLCOMPDLL, VCCDLLSAMPLER - VCC DLL1
  {0x2900, 0x2900}, //  4 VTTGENCONTROL - VTT0
  {0x2908, 0x290C}, //  8 DDRVTT0 DDRCRVTTCOMPOFFSET, DDRCRVTTCOMPOFFSET2
  {0x2980, 0x2980}, //  4 VTTGENCONTROL - VTT1
  {0x2988, 0x298C}, //  8 DDRVTT1 DDRCRVTTCOMPOFFSET, DDRCRVTTCOMPOFFSET2
  {0x2A00, 0x2A00}, //  4 VTTGENCONTROL - VTT2
  {0x2A08, 0x2A0C}, //  8 DDRVTT2 DDRCRVTTCOMPOFFSET, DDRCRVTTCOMPOFFSET2
  {0x2A80, 0x2A80}, //  4 VTTGENCONTROL - VTT3
  {0x2A88, 0x2A8C}, //  8 DDRVTT3 DDRCRVTTCOMPOFFSET, DDRCRVTTCOMPOFFSET2
  {0x2B04, 0x2B04}, //  4 VREFCONTROL
  {0x2B0C, 0x2B0C}, //  4 VREFADJUST2
  {0x2B80, 0x2B88}, //  12 DDRRCOMPDATA, DDRCRVSSHICONTROL, DDRCRVSSHISAMPLER
  {0x2C00, 0x2C1C}, //  32 DDRCRDATACOMP[0/1], DDRCR[CA/CTL/CLK]COMP, COMPCTL[0-2]
  {0x2C24, 0x2C3C}, //  28 COMPCTL3, COMPTEM, DDRCOMPDATA, COMPCTL4, VSSHITARGET
  {0x2C48, 0x2C74}, //  48 VCCDLL TARGET, REPLICACTRL[0-2], COMPDLL, COMPDATACCC,
                    //     DQSDELAY, VSXHIFFCOMPREF[0-1], COMPDVFSRLOAD, VSSHIPANIC, COMPVTTPANIC
  {0x2C80, 0x2C8C}, //  16 COMPVTTPANIC, FLLWIRED, COMPDVFSRCOMP
  {0x2D24, 0x2D44}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -DATA0
  {0x2DA4, 0x2DC4}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -DATA1
  {0x2E24, 0x2E44}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -DATA2
  {0x2EA4, 0x2EC4}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -DATA3
  {0x2F24, 0x2F44}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -DATA4
  {0x2FA4, 0x2FC4}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -DATA5
  {0x3024, 0x3044}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -DATA6
  {0x30A4, 0x30C4}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -DATA7
  {0x3124, 0x3144}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -CMD0
  {0x31A4, 0x31C4}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -CMD1
  {0x3224, 0x3244}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -CTL0
  {0x32A4, 0x32C4}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -CTL1
  {0x3324, 0x3344}, //  36 VCCDLLWEAKLOCK, VCCDLLFFCONTROL, FFNBIAS, DDRCRVCCDLLCOMPDLL, DDRCRVCCDLLCOMPDATACCC, DDRCRVCCDLLCOMPOFFSET, VCCDLLVSXHIFF, VCCDLLCOUPLINGCAP, PITUNE -COMP

  {0x3500, 0x3500}, //  4  FLL_CMD_CFG
  {0x3E2C, 0x3E6C}, //  68 WRITECFGCH[0:7], READCFGCH[0:7], DDRMISCCONTROL7
  {0x3E80, 0x3EB4}, //  56 WRITECFGCH01:67, READCFGCH01:67, RXDQFIFORDENCH01:67, SPINEGATING, DDRWCKCONTROL

  {0x5060, 0x5060},  //  4  PmSrefConfig
};

const SaveDataControl SaveDataSaGvUlxUlt[] = {
  // 4
  {0x2B08, 0x2B08},  //  4 VREFADJUST1
};

const SaveDataControl SaveDataSaGvDtHalo[] = {
  // 120
  {0x2900, 0x2908}, // 12 DDRVCCDLL2_CR_DDRCRVCCDLLCONTROL, DDRVCCDLL2_CR_DDRCRVCCDLLCOMPDLL, DDRVCCDLL2_CR_DDRCRVCCDLLSAMPLER
  {0x2B08, 0x2B0C}, // 8 VREFCH0, VREFCH1
  {0x3380, 0x3380}, // 4 DLLDDRDATA8_CR_MASTERDLLCFG_P0_REG
  {0x3388, 0x3388}, // 4 DLLDDRDATA8_CR_CBTUNE1_P0_REG
  {0x3390, 0x3390}, // 4 DLLDDRDATA8_CR_CBTUNE2_P0_REG
  {0x33A8, 0x33B0}, // 12 DLLDDRDATA8_CR_DDRCRVCCDLLFFCONTROL_P0_REG, DLLDDRDATA8_CR_DDRCRVCCDLLFFNBIAS_P0_REG, DLLDDRDATA8_CR_DDRCRVCCDLLCOMPDLL_P0_REG
  {0x33BC, 0x33BC}, // 4 DLLDDRDATA8_CR_DDRCRVCCDLLVSXHIFF_P0_REG
  {0x33C0, 0x33C4}, // 8 DLLDDRDATA8_CR_DDRCRVCCDLLCOUPLINGCAP_P0_REG, DLLDDRDATA8_CR_PITUNE_P0_REG
  {0x3400, 0x3408}, // 12 DLLDDRDATA9_CR_MASTERDLLCFG_P0_REG, DLLDDRDATA9_CR_CBTUNE0_P0_REG, DLLDDRDATA9_CR_CBTUNE1_P0_REG
  {0x3410, 0x3410}, // 4 DLLDDRDATA9_CR_CBTUNE2_P0_REG
  {0x3428, 0x3430}, // 12 DLLDDRDATA9_CR_DDRCRVCCIDLLFFCONTROL_P0_REG, DLLDDRDATA9_CR_DDRCRVCCDLLFFNBIAS_P0_REG, DLLDDRDATA9_CR_DDRCRVCCDLLCOMPDLL_P0_REG
  {0x343C, 0x3440}, // 8 DLLDDRDATA9_CR_DDRCRVCCDLLVSXHIFF_P0_REG, DLLDDRDATA9_CR_DDRCRVCCDLLCOUPLINGCAP_P0_REG
  {0x3444, 0x3444}, // 4 DLLDDRDATA9_CR_PITUNE_P0_REG
  {0x3C00, 0x3C00}, // 4 DDRVTT4_CR_DDRCRVTTGENCONTROL
  {0x3C08, 0x3C0C}, // 8 DDRVTT4_CR_DDRCRVTTCOMPOFFSET, DDRVTT4_CR_DDRCRVTTCOMPOFFSET2
  {0x3C80, 0x3C80}, // 4 DDRVTT5_CR_DDRCRVTTGENCONTROL
  {0x3C88, 0x3C8C}, // 8 DDRVTT5_CR_DDRCRVTTCOMPOFFSET, DDRVTT5_CR_DDRCRVTTCOMPOFFSET2
};

typedef enum {
   SaveReg,
   RestoreReg
 } SaveRestore;

/**
  This function verifies that neither CPU fuses or DIMMs have changed.

  @param[in] MrcData - Include all MRC global data.

  @retval mrcSuccess if fast boot is allowed, otherwise mrcColdBootRequired.
**/
MrcStatus
MrcFastBootPermitted (
  IN     MrcParameters *const MrcData
  )
{
  const MrcInput            *Inputs;
  const MRC_FUNCTION        *MrcCall;
  const MrcControllerIn     *ControllerIn;
  const MrcChannelIn        *ChannelIn;
  const MrcDimmIn           *DimmIn;
  const UINT8               *CrcStart;
  MrcOutput                 *Outputs;
  MrcDebug                  *Debug;
  MrcSaveData               *Save;
  MrcContSave               *ControllerSave;
  MrcChannelSave            *ChannelSave;
  MrcDimmOut                *DimmSave;
  MrcCapabilityId           Capid0Reg;
  UINT32                    CrcSize;
  UINT32                    Offset;
  UINT16                    DimmCrc;
  UINT8                     Controller;
  UINT8                     Channel;
  UINT8                     Dimm;

  CrcStart = NULL;
  CrcSize  = 0;
  Inputs   = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;
  Save     = &MrcData->Save.Data;
  Outputs  = &MrcData->Outputs;
  Debug    = &Outputs->Debug;

  // Obtain the capabilities of the memory controller and see if they have changed.
  Offset = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_A_0_0_0_PCI_REG);
  Capid0Reg.A = MrcCall->MrcMmioRead32 (Offset);
  Offset = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_B_0_0_0_PCI_REG);
  Capid0Reg.B = MrcCall->MrcMmioRead32 (Offset);
  Offset = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_C_0_0_0_PCI_REG);
  Capid0Reg.C = MrcCall->MrcMmioRead32 (Offset);
  Offset = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_E_0_0_0_PCI_REG);
  Capid0Reg.E = MrcCall->MrcMmioRead32 (Offset);
  if ((Capid0Reg.A != Save->McCapId.A) ||
      (Capid0Reg.B != Save->McCapId.B) ||
      (Capid0Reg.C != Save->McCapId.C) ||
      (Capid0Reg.E != Save->McCapId.E)) {
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "Capabilities have changed, cold boot required\n '%X_%X_%X_%X' --> '%X_%X_%X_%X'\n",
      Save->McCapId.A,
      Save->McCapId.B,
      Save->McCapId.C,
      Save->McCapId.E,
      Capid0Reg.A,
      Capid0Reg.B,
      Capid0Reg.C,
      Capid0Reg.E
      );
    return mrcColdBootRequired;
  }
  // See if any of the DIMMs have changed.
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerIn   = &Inputs->Controller[Controller];
    ControllerSave = &Save->Controller[Controller];
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      ChannelIn   = &ControllerIn->Channel[Channel];
      ChannelSave = &ControllerSave->Channel[Channel];
      for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
        DimmIn   = &ChannelIn->Dimm[Dimm];
        DimmSave = &ChannelSave->Dimm[Dimm];
        if (DimmIn->Status == DIMM_DISABLED) {
          DimmCrc = 0;
        } else {
          CrcStart = MrcSpdCrcArea (MrcData, Controller, Channel, Dimm, &CrcSize);
          GetDimmCrc ((const UINT8 *const) CrcStart, CrcSize, &DimmCrc);
        }

        MRC_DEBUG_MSG (
          Debug,
          MSG_LEVEL_NOTE,
          "Channel %u Dimm %u DimmCrc %Xh, DimmSave->Crc %Xh\n",
          Channel,
          Dimm,
          DimmCrc,
          DimmSave->Crc
          );
        if (DimmCrc != DimmSave->Crc) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Dimm has changed, cold boot required\n");
          return mrcColdBootRequired;
        }
      }
    }
  }
  // Set RestoreMRs flag to use trained Opt Param Values for Power Savings.
  Outputs->RestoreMRs = TRUE;

  return mrcSuccess;
}

/**
  This function saves or restores register values based on the SaveRestore flag.

  @param[in, out] MrcData         - Include all the MRC global data.
  @param[in]      SaveRestoreDataCtrlPtr
                                  - Registers data group to be saved or restored.
  @param[in]      SizeoOfData     - Total size of the register group.
  @param[in]      RegOffset       - Register offset increment of the register group.
  @param[in, out] McRegister      - Save or Restore registers value in mrc save data.
  @param[in]      SaveRestore     - Control flag to save registers or to restore registers.
  @param[in]      SkipPrint       - Debug prints control flag.

  @retval         LocalRegLoopCnt - Returns number of registers saved/restored.
**/
UINT32
SaveRestoreRegisters (
  IN OUT  MrcParameters   *const MrcData,
  IN      SaveDataControl const *SaveRestoreDataCtrlPtr,
  IN      UINT32  SizeoOfData,
  IN      UINT32  RegOffset,
  IN OUT  UINT32  **McRegister,
  IN      UINT8   SaveRestore,
  IN      BOOLEAN SkipPrint
)
{
  UINT32                Offset;
  UINT32                Index;
  UINT32                Value;
  UINT64                Value64;
  UINT32                LocalRegLoopCnt;
  MrcDebug              *Debug;
  MrcDebugMsgLevel      DebugLevel;

  Debug = &MrcData->Outputs.Debug;
  DebugLevel = SkipPrint ? MSG_LEVEL_NEVER : MSG_LEVEL_NOTE;
  Value64 = 0;
  Value = 0;

  LocalRegLoopCnt = 0;
  for (Index = 0; Index < SizeoOfData / sizeof (SaveDataControl); Index++) {
    for (Offset = SaveRestoreDataCtrlPtr->StartMchbarOffset; Offset <= SaveRestoreDataCtrlPtr->EndMchbarOffset; Offset += sizeof (UINT32)) {
      LocalRegLoopCnt++;
      if (SaveRestore == SaveReg) {
        if (SaveRestoreDataCtrlPtr->EndMchbarOffset == R64BIT) {
          Value64 = MrcReadCR64 (MrcData, RegOffset + Offset);
          MRC_DEBUG_MSG (Debug, DebugLevel, "\n Index: %02d, StartMchbarOffset: %08x, Value: 0x%016llx,  ", Index, Offset + RegOffset, Value64);
          *(UINT64 *)(*McRegister)++ = Value64;
          (*McRegister)++;
          break;
        } else {
          Value = MrcReadCR (MrcData, RegOffset + Offset);
          MRC_DEBUG_MSG (Debug, DebugLevel, "\n Index: %02d, StartMchbarOffset: %08x, Value0x: %08x, ", Index, Offset + RegOffset, Value);
          *(*McRegister)++ = Value;
        }
      } else {
        if (SaveRestoreDataCtrlPtr->EndMchbarOffset == R64BIT) {
          Value64 = *(UINT64 *)(*McRegister)++;
          MrcWriteCR64 (MrcData, RegOffset + Offset, Value64);
          MRC_DEBUG_MSG (Debug, DebugLevel, "\n Index: %02d, StartMchbarOffset: %08x, Value0x: %016llx,  ", Index, Offset + RegOffset, Value64);
          (*McRegister)++;
          break;
        } else {
          Value = *(*McRegister)++;
          MrcWriteCR (MrcData, RegOffset + Offset, Value);
          MRC_DEBUG_MSG (Debug, DebugLevel, "\n Index: %02d, StartMchbarOffset: %08x, Value0x: %08x, ", Index, Offset + RegOffset, Value);
        }
      }
    }
    SaveRestoreDataCtrlPtr++;
  }
  return LocalRegLoopCnt;
}

/**
  This function saves any values that need to be used during non-cold boots.

  @param[in, out] MrcData - Include all the MRC global data.

  @retval mrcSuccess if the save occurred with no errors, otherwise returns an error code.
**/
MrcStatus
MrcSaveMCValues (
  IN OUT MrcParameters *const MrcData
  )
{
  const MrcInput        *Inputs;
  const MrcControllerIn *ControllerIn;
  const MrcChannelIn    *ChannelIn;
  const MrcSpd          *SpdIn;
  const MRC_FUNCTION    *MrcCall;
  MrcIntOutput          *MrcIntData;
  MrcOutput             *Outputs;
  MrcDebug              *Debug;
  MrcSaveData           *SaveData;
  MrcSaveHeader         *SaveHeader;
  MrcControllerOut      *ControllerOut;
  MrcChannelOut         *ChannelOut;
  MrcContSave           *ControllerSave;
  MrcChannelSave        *ChannelSave;
  MrcProfile            Profile;
  UINT32                *McRegister;
  UINT32                *McRegisterStart;
  UINT32                RegOffset;
  UINT32                Byte;
  UINT8                 *SpdBegin;
  UINT8                 Controller;
  UINT8                 Channel;
  UINT8                 Dimm;
  UINT8                 Rank;
  UINT8                 SaveRestore;  // @todo used for future simplification of single save/restore function call.
  UINT32                LocalRegLoopCnt;
  UINT32                TotalRegCnt;
  BOOLEAN               SkipPrint;
  BOOLEAN               UlxUlt;

  // Copy channel and DIMM information to the data area that will be saved.
  Inputs      = &MrcData->Inputs;
  MrcCall     = Inputs->Call.Func;
  Outputs     = &MrcData->Outputs;
  SaveData    = &MrcData->Save.Data;
  SaveHeader  = &MrcData->Save.Header;
  Debug       = &Outputs->Debug;
  SaveRestore = SaveReg; // @todo used for future simplification of single save/restore function call. Filled from input parameter.
  SkipPrint   = TRUE;
  UlxUlt      = Inputs->UlxUlt;

  MrcFlushRegisterCachedData (MrcData);
  MrcIntData  = ((MrcIntOutput *) (MrcData->IntOutputs.Internal));
  TotalRegCnt = 0;
  LocalRegLoopCnt = 0;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerIn                  = &Inputs->Controller[Controller];
    ControllerOut                 = &Outputs->Controller[Controller];
    ControllerSave                = &SaveData->Controller[Controller];
    ControllerSave->ChannelCount  = ControllerOut->ChannelCount;
    ControllerSave->Status        = ControllerOut->Status;
    ControllerSave->ValidChBitMask = ControllerOut->ValidChBitMask;

    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      ChannelIn   = &ControllerIn->Channel[Channel];
      ChannelOut  = &ControllerOut->Channel[Channel];
      ChannelSave                   = &ControllerSave->Channel[Channel];
      ChannelSave->DimmCount        = ChannelOut->DimmCount;
      ChannelSave->ValidRankBitMask = ChannelOut->ValidRankBitMask;
      ChannelSave->ValidSubChBitMask= ChannelOut->ValidSubChBitMask;
      ChannelSave->ValidByteMask    = ChannelOut->ValidByteMask;
      ChannelSave->Status           = ChannelOut->Status;
      if (MrcIntData->SaGvPoint == MrcSaGvPoint0 || Outputs->FreqMax >= SaveData->Frequency[MrcIntData->SaGvPoint - 1]) {
        // save Timing only when current frequncy is higher than previous Sagv points.
        for (Profile = STD_PROFILE; Profile < MAX_PROFILE; Profile++) {
          MrcCall->MrcCopyMem ((UINT8 *) &ChannelSave->Timing[Profile], (UINT8 *) &ChannelOut->Timing[Profile], sizeof (MrcTiming));
        }
      }
      for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
        MrcCall->MrcCopyMem ((UINT8 *) &ChannelSave->Dimm[Dimm], (UINT8 *) &ChannelOut->Dimm[Dimm], sizeof (MrcDimmOut));
        SpdIn = &ChannelIn->Dimm[Dimm].Spd.Data;
        if (Outputs->DdrType == MRC_DDR_TYPE_DDR5) {
          SpdBegin = (UINT8 *) &SpdIn->Ddr5.ManufactureInfo;
          ChannelSave->DimmSave [Dimm].SpdDramDeviceType = SpdIn->Ddr5.Base.DramDeviceType.Data;
          ChannelSave->DimmSave [Dimm].SpdModuleType = SpdIn->Ddr5.Base.ModuleType.Data;
          ChannelSave->DimmSave [Dimm].SpdModuleMemoryBusWidth = SpdIn->Ddr5.ModuleCommon.ModuleMemoryBusWidth.Bits.PrimaryBusWidth;
        } else { // DDR4 / LP4 / LP5
          SpdBegin = (UINT8 *) &SpdIn->Ddr4.ManufactureInfo;
          ChannelSave->DimmSave [Dimm].SpdDramDeviceType = SpdIn->Ddr4.Base.DramDeviceType.Data;
          ChannelSave->DimmSave [Dimm].SpdModuleType = SpdIn->Ddr4.Base.ModuleType.Data;
          ChannelSave->DimmSave [Dimm].SpdModuleMemoryBusWidth = SpdIn->Ddr4.Base.ModuleMemoryBusWidth.Data;
        }
        // Save just enough SPD information so it can be restored during non-cold boot.
        MrcCall->MrcCopyMem ((UINT8 *) &ChannelSave->DimmSave[Dimm].SpdSave[0], SpdBegin, sizeof (ChannelSave->DimmSave[Dimm].SpdSave));

        // Save MR values for the current SAGV point
        for (Rank = 0; Rank < MAX_RANK_IN_DIMM; Rank++) {
          MrcCall->MrcCopyMem ((UINT8 *) &ChannelSave->DimmSave[Dimm].Rank[MrcIntData->SaGvPoint][Rank], (UINT8 *) &ChannelOut->Dimm[Dimm].Rank[Rank], sizeof (MrcRankOut));
        }
      } // for Dimm
    } // for Channel
  } // for Controller

  for (Profile = STD_PROFILE; Profile < MAX_PROFILE; Profile++) {
    SaveData->VddVoltage[Profile] = Outputs->VddVoltage[Profile];
  }
  SaveData->ValidRankMask  = Outputs->ValidRankMask;
  SaveData->ValidChBitMask = Outputs->ValidChBitMask;
  SaveData->ValidMcBitMask = Outputs->ValidMcBitMask;

  // Copy specified memory controller MMIO registers to the data area that will be saved.
  // Start with the common section.
  if ((Inputs->SaGv == MrcSaGvEnabled) && (MrcIntData->SaGvPoint != SaveData->SaGvLast)) {
     // If SA GV is enabled, only save the Common registers at the last point (currently High).
  } else {

    McRegister = SaveData->RegSaveCommon;
    RegOffset  = 0;
    LocalRegLoopCnt = SaveRestoreRegisters (MrcData, SaveDataCommon, sizeof (SaveDataCommon), RegOffset, (void *)&McRegister, SaveRestore, SkipPrint);
    if (!UlxUlt) {
      RegOffset = NO_ADJ;
      LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataCommonDtHalo, sizeof (SaveDataCommonDtHalo), RegOffset, (void *) &McRegister, SaveRestore, SkipPrint);
    }
    TotalRegCnt += LocalRegLoopCnt;
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\tSaveDataCommon RegCnt : %04d, TotalRegCnt : %04d,", LocalRegLoopCnt, TotalRegCnt);
    LocalRegLoopCnt = 0;
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n Controller : %d", Controller);
      // Common per-Mc registers
      RegOffset = INC_OFFSET_CALC_CH (MC0_MAD_INTER_CHANNEL_REG, MC1_MAD_INTER_CHANNEL_REG, Controller);
      LocalRegLoopCnt = SaveRestoreRegisters (MrcData, SaveDataCommonPerMc, sizeof (SaveDataCommonPerMc), RegOffset, (void *) &McRegister, SaveRestore, SkipPrint);
      if (!UlxUlt) {
        RegOffset = INC_OFFSET_CALC_CH (MC0_MAD_INTER_CHANNEL_P0_REG, MC1_MAD_INTER_CHANNEL_P0_REG, Controller);
        RegOffset |= NO_ADJ;
        LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataCommonPerMcDtHalo, sizeof (SaveDataCommonPerMcDtHalo), RegOffset, (void *) &McRegister, SaveRestore, SkipPrint);
      }
      TotalRegCnt += LocalRegLoopCnt;
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\tSaveDataCommonPerMc RegCnt : %04d, TotalRegCnt : %04d", LocalRegLoopCnt, TotalRegCnt);
      LocalRegLoopCnt = 0;
      // Common per-Ch registers
      for (Channel = 0; Channel < MAX_CHANNEL / 2; Channel++) {
        RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_WMM_READ_CONFIG_REG, MC1_CH0_CR_WMM_READ_CONFIG_REG, Controller, MC0_CH1_CR_WMM_READ_CONFIG_REG, Channel);
        LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataCommonPerCh, sizeof (SaveDataCommonPerCh), RegOffset, (void *) &McRegister, SaveRestore, SkipPrint);
        if (!UlxUlt) {
          RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_WMM_READ_CONFIG_P0_REG, MC1_CH0_CR_WMM_READ_CONFIG_P0_REG, Controller, MC0_CH1_CR_WMM_READ_CONFIG_P0_REG, Channel);
          RegOffset |= NO_ADJ;
          LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataCommonPerChDtHalo, sizeof (SaveDataCommonPerChDtHalo), RegOffset, (void *) &McRegister, RestoreReg, SkipPrint);
        }
      }
      TotalRegCnt += LocalRegLoopCnt;
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\tSaveDataCommonPerCh RegCnt : %04d, TotalRegCnt : %04d", LocalRegLoopCnt, TotalRegCnt);
      LocalRegLoopCnt = 0;
      // Common per-byte registers
      for (Byte = 0; Byte < MRC_NUM_BYTE_GROUPS_UY; Byte++) {
        RegOffset = INC_OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, DATA0CH1_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, Controller, DATA1CH0_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, Byte);
        LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataCommonPerByte, sizeof (SaveDataCommonPerByte), RegOffset, (void *) &McRegister, SaveRestore, SkipPrint);
      }
      if (!UlxUlt) {
        //Byte continues from previous for loop
        for (; Byte < MRC_NUM_BYTE_GROUPS_H; Byte++) {
          RegOffset = INC_OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, DATA0CH1_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, Controller, DATA1CH0_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, Byte);
          LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataCommonPerByte, sizeof (SaveDataCommonPerByte), RegOffset, (void *) &McRegister, SaveRestore, SkipPrint);
        }
      }
      TotalRegCnt += LocalRegLoopCnt;
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\tSaveDataCommonPerByte RegCnt : %04d, TotalRegCnt : %04d", LocalRegLoopCnt, TotalRegCnt);
    }

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n SaveMCValues: Common section: saved %d bytes\n", (McRegister - SaveData->RegSaveCommon) * 4);
    if ((UINT32) (McRegister - SaveData->RegSaveCommon) > MRC_REGISTER_COUNT_COMMON) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "\n\tERROR: RegSaveCommon overflow!\n");
      return mrcFail;
    }
  } // if SAGV and Low point
  // Sagv save registers total count
  TotalRegCnt = 0;
  McRegister = SaveData->SaGvRegSave[MrcIntData->SaGvPoint];
  McRegisterStart = McRegister;

  // Each Sagv Save register count
  LocalRegLoopCnt = 0;
  RegOffset       = 0;
  LocalRegLoopCnt = SaveRestoreRegisters (MrcData, SaveDataSaGv, sizeof (SaveDataSaGv), RegOffset, (void *)&McRegister, SaveRestore, SkipPrint);

  if (UlxUlt) {
    RegOffset = 0;
    LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataSaGvUlxUlt, sizeof (SaveDataSaGvUlxUlt), RegOffset, (void *)&McRegister, SaveRestore, SkipPrint);
  } else {
    RegOffset = NO_ADJ;
    LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataSaGvDtHalo, sizeof (SaveDataSaGvDtHalo), RegOffset, (void *)&McRegister, SaveRestore, SkipPrint);
  }
  TotalRegCnt += LocalRegLoopCnt;

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\tSaveDataSaGv RegCnt : %04d, TotalRegCnt : %04d", LocalRegLoopCnt, TotalRegCnt);
  LocalRegLoopCnt = 0;
  // Sagv Mc registers
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    LocalRegLoopCnt = 0;
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n Controller : %d", Controller);
    for (Channel = 0; Channel < MAX_CHANNEL / 2; Channel++) {
      RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_TC_PRE_REG, MC1_CH0_CR_TC_PRE_REG, Controller, MC0_CH1_CR_TC_PRE_REG, Channel);
      LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataSaGvMc, sizeof (SaveDataSaGvMc), RegOffset, (void *)&McRegister, SaveRestore, SkipPrint);
    }

    if (UlxUlt) {
      for (Channel = 0; Channel < MAX_CHANNEL / 2; Channel++) {
        RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_TC_PRE_REG, MC1_CH0_CR_TC_PRE_REG, Controller, MC0_CH1_CR_TC_PRE_REG, Channel);
        LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataSaGvMcUlxUlt, sizeof (SaveDataSaGvMcUlxUlt), RegOffset, (void *)&McRegister, SaveRestore, SkipPrint);
      }
    } else {
      for (Channel = 0; Channel < MAX_CHANNEL / 2; Channel++) {
        RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_TC_PRE_P0_REG, MC1_CH0_CR_TC_PRE_P0_REG, Controller, MC0_CH1_CR_TC_PRE_P0_REG, Channel);
        RegOffset |= NO_ADJ;
        LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataSaGvMcDtHalo, sizeof (SaveDataSaGvMcDtHalo), RegOffset, (void *)&McRegister, SaveRestore, SkipPrint);
      }
    }
    TotalRegCnt += LocalRegLoopCnt;
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\t SaveDataSaGvMc RegCnt : %04d, TotalRegCnt : %04d", LocalRegLoopCnt, TotalRegCnt);
  }

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    LocalRegLoopCnt = 0;
    // Per-byte registers
    for (Byte = 0; Byte < MRC_NUM_BYTE_GROUPS_UY; Byte++) {
      RegOffset = INC_OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRDATADQRANK0LANE0_REG, DATA0CH1_CR_DDRDATADQRANK0LANE0_REG, Controller, DATA1CH0_CR_DDRDATADQRANK0LANE0_REG, Byte);
      LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataSaGvPerByte, sizeof (SaveDataSaGvPerByte), RegOffset, (void *)&McRegister, SaveRestore, SkipPrint);
    }
    if (!UlxUlt) {
      //Byte continues from previous for loop
      for (; Byte < MRC_NUM_BYTE_GROUPS_H; Byte++) {
        RegOffset = INC_OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRDATADQRANK0LANE0_REG, DATA0CH1_CR_DDRDATADQRANK0LANE0_REG, Controller, DATA1CH0_CR_DDRDATADQRANK0LANE0_REG, Byte);
        LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataSaGvPerByte, sizeof (SaveDataSaGvPerByte), RegOffset, (void *) &McRegister, SaveRestore, SkipPrint);
      }
    }
    TotalRegCnt += LocalRegLoopCnt;
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\t SaveDataSaGvPerByte RegCnt : %04d, TotalRegCnt : %04d", LocalRegLoopCnt, TotalRegCnt);
  }
  LocalRegLoopCnt = 0;
  // Common per-CCC registers
  for (Channel = 0; Channel < (MAX_CONTROLLER * MAX_CCC_PER_CONTROLLER); Channel++) {
    RegOffset = INC_OFFSET_CALC_CH (CH0CCC_CR_DDRCRVSSHICLKCOMPOFFSET_REG, CH1CCC_CR_DDRCRVSSHICLKCOMPOFFSET_REG, Channel);
    LocalRegLoopCnt += SaveRestoreRegisters (MrcData, SaveDataSaGvCcc, sizeof (SaveDataSaGvCcc), RegOffset, (void *)&McRegister, SaveRestore, SkipPrint);
  }
  TotalRegCnt += LocalRegLoopCnt;
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\tSaveDataSaGvCcc RegCnt : %04d, TotalRegCnt : %04d\n", LocalRegLoopCnt, TotalRegCnt);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " SAGV section: saved %d bytes\n", (McRegister - McRegisterStart) * 4);
  if ((UINT32) (McRegister - McRegisterStart) > MRC_REGISTER_COUNT_SAGV) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "\nERROR: RegSaveHigh/Mid/Low overflow!\n");
    return mrcFail;
  }

  MrcVersionGet (MrcData, &SaveData->Version);
  SaveData->CpuModel               = Inputs->CpuModel;
  SaveData->CpuStepping            = Inputs->CpuStepping;
  SaveData->CpuFamily              = Inputs->CpuFamily;
  SaveData->Frequency[MrcIntData->SaGvPoint] = Outputs->Frequency;
  SaveData->BurstLength            = Outputs->BurstLength;
  SaveData->MemoryClock            = Outputs->MemoryClock;
  SaveData->Ratio                  = Outputs->Ratio;
  SaveData->RefClk                 = Outputs->RefClk;
  SaveData->EccSupport             = Outputs->EccSupport;
  SaveData->DdrType                = Outputs->DdrType;
  SaveData->Lpddr                  = Outputs->Lpddr;
  SaveData->Lp4x                   = Outputs->Lp4x;
  SaveData->LpByteMode             = Outputs->LpByteMode;
  SaveData->EnhancedChannelMode    = Outputs->EnhancedChannelMode;
  SaveData->TCRSensitiveHynixDDR4  = Outputs->TCRSensitiveHynixDDR4;
  SaveData->TCRSensitiveMicronDDR4 = Outputs->TCRSensitiveMicronDDR4;
  SaveData->XmpProfileEnable       = Outputs->XmpProfileEnable;
  SaveData->MaxChannels            = Outputs->MaxChannels;
  SaveData->Vdd2Mv                 = Outputs->Vdd2Mv;
  SaveData->MeStolenSize           = Inputs->MeStolenSize;
  SaveData->ImrAlignment           = Inputs->ImrAlignment;
  SaveData->Gear2[MrcIntData->SaGvPoint] = Outputs->Gear2;
  SaveData->FreqMax                = Outputs->FreqMax;
  SaveData->MaxDqBits              = Outputs->MaxDqBits;
  SaveData->MaxFreqOnStdProfile    = Outputs->MaxFreqOnStdProfile;
#ifdef UP_SERVER_FLAG
  if(Inputs->BoardType == btUpServer) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Output UP CLTM TSOD Offset\nValue = c0d0:%xh\tcod1:%xh\tc1d0:%xh\tc1d1:%xh\n", Outputs->ThermOffset[0][0],Outputs->ThermOffset[0][1], Outputs->ThermOffset[1][0], Outputs->ThermOffset[1][1] );
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
        SaveData->ThermOffset[Channel][Dimm] = Outputs->ThermOffset[Channel][Dimm];                        ///TSOD Thermal Offset
      }
    }
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Save UP CLTM TSOD Offset  \nValue = c0d0:%xh\tcod1:%xh\tc1d0:%xh\tc1d1:%xh\n", SaveData->ThermOffset[0][0],SaveData->ThermOffset[0][1], SaveData->ThermOffset[1][0], SaveData->ThermOffset[1][1] );
  }
#endif

  SaveData->SaMemCfgCrc = MrcCalculateCrc32 ((UINT8 *) Inputs->SaMemCfgAddress.Ptr, Inputs->SaMemCfgSize);
  SaveHeader->Crc       = MrcCalculateCrc32 ((UINT8 *) SaveData, sizeof (MrcSaveData));
  MrcData->Save.Size    = sizeof (MrcSave);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Saved data CRC = %xh\n", SaveHeader->Crc);

  return mrcSuccess;
}

/**
  This function saves any updates to values that need to be used during non-cold boots.

  @param[in, out] MrcData - Include all the MRC global data.

  @retval mrcSuccess
**/
MrcStatus
MrcUpdateSavedMCValues (
  IN OUT MrcParameters *const MrcData
  )
{
  const MrcInput        *Inputs;
  MrcSaveData           *SaveData;
  MrcSaveHeader         *SaveHeader;
  MrcStatus             Status;

  Inputs      = &MrcData->Inputs;
  SaveData    = &MrcData->Save.Data;
  SaveHeader  = &MrcData->Save.Header;
  Status      = mrcSuccess;

  // In Fast Boot, MeStolenSize may have changed. This should be updated within Save Data structure.
  SaveData->MeStolenSize           = Inputs->MeStolenSize;
  SaveData->ImrAlignment           = Inputs->ImrAlignment;

  SaveData->SaMemCfgCrc = MrcCalculateCrc32 ((UINT8 *) Inputs->SaMemCfgAddress.Ptr, Inputs->SaMemCfgSize);
  SaveHeader->Crc       = MrcCalculateCrc32 ((UINT8 *) SaveData, sizeof (MrcSaveData));
  MRC_DEBUG_MSG (&MrcData->Outputs.Debug, MSG_LEVEL_NOTE, "Saved data CRC = %xh\n", SaveHeader->Crc);

  return Status;
}

/**
  This function copies the non-training information that needs to be restored
  from the 'save' data structure to the 'Output' data structure.

  @param[in, out] MrcData - include all the MRC global data.

  @retval mrcSuccess if the copy completed with no errors, otherwise returns an error code.
**/
MrcStatus
MrcRestoreNonTrainingValues (
  IN OUT MrcParameters *const MrcData
  )
{
  MRC_FUNCTION      *MrcCall;
  MrcInput          *Inputs;
  MrcControllerIn   *ControllerIn;
  MrcChannelIn      *ChannelIn;
  MrcSaveData       *SaveData;
  MrcContSave       *ControllerSave;
  MrcChannelSave    *ChannelSave;
  MrcDimmOut        *DimmSave;
  MrcOutput         *Outputs;
  MrcDebug          *Debug;
  MrcIntOutput      *MrcIntData;
  MrcControllerOut  *ControllerOut;
  MrcChannelOut     *ChannelOut;
  MrcDimmOut        *DimmOut;
  MrcSpd            *SpdIn;
  UINT8             *SpdBegin;
  MrcProfile        Profile;
  MrcSaGvPoint      SaGvPoint;
  UINT8             Controller;
  UINT8             Channel;
  UINT8             Dimm;
  UINT8             Rank;

  SaveData    = &MrcData->Save.Data;
  Outputs     = &MrcData->Outputs;
  Debug       = &Outputs->Debug;
  Inputs      = &MrcData->Inputs;
  MrcCall     = Inputs->Call.Func;
  MrcIntData  = ((MrcIntOutput *) (MrcData->IntOutputs.Internal));
  SaGvPoint   = MrcIntData->SaGvPoint;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerIn                = &Inputs->Controller[Controller];
    ControllerSave              = &SaveData->Controller[Controller];
    ControllerOut               = &Outputs->Controller[Controller];
    ControllerOut->ChannelCount = ControllerSave->ChannelCount;
    ControllerOut->ValidChBitMask = ControllerSave->ValidChBitMask;
    ControllerOut->Status       = ControllerSave->Status;
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      ChannelIn                     = &ControllerIn->Channel[Channel];
      ChannelSave                   = &ControllerSave->Channel[Channel];
      ChannelOut                    = &ControllerOut->Channel[Channel];
      ChannelOut->DimmCount         = ChannelSave->DimmCount;
      ChannelOut->ValidRankBitMask  = ChannelSave->ValidRankBitMask;
      ChannelOut->Status            = ChannelSave->Status;
      ChannelOut->ValidSubChBitMask = ChannelSave->ValidSubChBitMask;
      ChannelOut->ValidByteMask     = ChannelSave->ValidByteMask;
      for (Profile = STD_PROFILE; Profile < MAX_PROFILE; Profile++) {
        MrcCall->MrcCopyMem ((UINT8 *) &ChannelOut->Timing[Profile], (UINT8 *) &ChannelSave->Timing[Profile], sizeof (MrcTiming));
      }
      for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
        DimmSave = &ChannelSave->Dimm[Dimm];
        DimmOut  = &ChannelOut->Dimm[Dimm];
        if (DimmSave->Status == DIMM_PRESENT || DimmSave->Status == DIMM_DISABLED) {
          SpdIn   = &ChannelIn->Dimm[Dimm].Spd.Data;
          MrcCall->MrcCopyMem ((UINT8 *) DimmOut, (UINT8 *) DimmSave, sizeof (MrcDimmOut));
          if (SaveData->DdrType == MRC_DDR_TYPE_DDR5) {
            SpdBegin = (UINT8 *) &SpdIn->Ddr5.ManufactureInfo;
            SpdIn->Ddr5.Base.DramDeviceType.Data = ChannelSave->DimmSave[Dimm].SpdDramDeviceType;
            SpdIn->Ddr5.Base.ModuleType.Data     = ChannelSave->DimmSave[Dimm].SpdModuleType;
            SpdIn->Ddr5.ModuleCommon.ModuleMemoryBusWidth.Bits.PrimaryBusWidth = ChannelSave->DimmSave[Dimm].SpdModuleMemoryBusWidth;
          } else { // DDR4 / LP4 / LP5
            SpdBegin = (UINT8 *) &SpdIn->Ddr4.ManufactureInfo;
            SpdIn->Ddr4.Base.DramDeviceType.Data = ChannelSave->DimmSave[Dimm].SpdDramDeviceType;
            SpdIn->Ddr4.Base.ModuleType.Data     = ChannelSave->DimmSave[Dimm].SpdModuleType;
            SpdIn->Ddr4.Base.ModuleMemoryBusWidth.Data = ChannelSave->DimmSave[Dimm].SpdModuleMemoryBusWidth;
          }
          // Restore just enough SPD information so it can be passed out in the HOB.
          // If SAGV enabled, only do this on the last pass, due to LPDDR VendorId patching.
          if ((Inputs->SaGv != MrcSaGvEnabled) || (SaGvPoint == SaveData->SaGvLast)) {
            MrcCall->MrcCopyMem (SpdBegin, (UINT8 *) &ChannelSave->DimmSave[Dimm].SpdSave[0], sizeof (ChannelSave->DimmSave[Dimm].SpdSave));
          }
          // Restore MR values for the current SAGV point
          for (Rank = 0; Rank < MAX_RANK_IN_DIMM; Rank++) {
            MrcCall->MrcCopyMem ((UINT8 *) &ChannelOut->Dimm[Dimm].Rank[Rank], (UINT8 *) &ChannelSave->DimmSave[Dimm].Rank[MrcIntData->SaGvPoint][Rank], sizeof (MrcRankOut));
          }
        } else {
          DimmOut->Status = DimmSave->Status;
        }
      } // for Dimm
    } // for Channel
  } // for Controller

  for (Profile = STD_PROFILE; Profile < MAX_PROFILE; Profile++) {
    Outputs->VddVoltage[Profile] = SaveData->VddVoltage[Profile];
  }
  Outputs->ValidRankMask  = SaveData->ValidRankMask;
  Outputs->ValidChBitMask = SaveData->ValidChBitMask;
  Outputs->ValidMcBitMask = SaveData->ValidMcBitMask;

// ------- IMPORTANT NOTE --------
// MeStolenSize should not be saved/restored (except on S3).  There is no rule stating that ME FW cannot request
// a different amount of ME UMA space from one boot to the next.  Also, if ME FW is updated/changed, the UMA
// Size requested from the previous version should not be restored.
//
  Inputs->CpuModel                = SaveData->CpuModel;
  Inputs->CpuStepping             = SaveData->CpuStepping;
  Inputs->CpuFamily               = SaveData->CpuFamily;
  Outputs->FreqMax                = SaveData->FreqMax;
  Outputs->MemoryClock            = SaveData->MemoryClock;
  Outputs->BurstLength            = SaveData->BurstLength;
  Outputs->Ratio                  = SaveData->Ratio;
  Outputs->RefClk                 = SaveData->RefClk;
  Outputs->EccSupport             = SaveData->EccSupport;
  Outputs->DdrType                = SaveData->DdrType;
  Outputs->Lpddr                  = SaveData->Lpddr;
  Outputs->EnhancedChannelMode    = SaveData->EnhancedChannelMode;
  Outputs->Lp4x                   = SaveData->Lp4x;
  Outputs->LpByteMode             = SaveData->LpByteMode;
  Outputs->TCRSensitiveHynixDDR4  = SaveData->TCRSensitiveHynixDDR4;
  Outputs->TCRSensitiveMicronDDR4 = SaveData->TCRSensitiveMicronDDR4;
  Outputs->XmpProfileEnable       = SaveData->XmpProfileEnable;
  Outputs->MaxChannels            = SaveData->MaxChannels;
  Outputs->Vdd2Mv                 = SaveData->Vdd2Mv;
  Outputs->Gear2                  = SaveData->Gear2[SaGvPoint];
  Outputs->Frequency              = SaveData->Frequency[SaGvPoint];
  Outputs->MaxDqBits              = SaveData->MaxDqBits;
  Outputs->HighFrequency          = Outputs->Frequency;
  Outputs->HighGear               = ((Outputs->Gear2 == 1) ? 2 : 1);
  if (Outputs->Gear2 == 1) {
    Outputs->Gear2Ever = 1;
  }

  Outputs->MemoryClock      = ConvertFreq2Clock (MrcData, Outputs->Frequency);
  Outputs->Ratio            = MrcFrequencyToRatio (MrcData, Outputs->Frequency, Outputs->RefClk, Inputs->BClkFrequency);
  MRC_DEBUG_MSG (
    Debug,
    MSG_LEVEL_NOTE,
    "SAGV point %u: Frequency=%u, tCK=%ufs, Ratio=%u, Gear%d, Inputs->BClkFrequency=%x,Outputs->RefClk=%d\n",
    SaGvPoint,
    Outputs->Frequency,
    Outputs->MemoryClock,
    Outputs->Ratio,
    Outputs->Gear2 ? 2 : 1,
    Inputs->BClkFrequency,
    Outputs->RefClk
  );

  Outputs->LpddrEctDone            = TRUE;
  Outputs->LowFreqCsCmd2DSweepDone = TRUE;
  if(Inputs->BootMode == bmS3) {
    Inputs->MeStolenSize      = SaveData->MeStolenSize;
    Inputs->ImrAlignment      = SaveData->ImrAlignment;
  }

  //Clear out SPID Low Power Control register
  MrcDdrPhyRegisterSettings (MrcData);

#ifdef UP_SERVER_FLAG
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Save UP CLTM TSOD Offset  \nValue = c0d0:%xh\tcod1:%xh\tc1d0:%xh\tc1d1:%xh\n", SaveData->ThermOffset[0][0],SaveData->ThermOffset[0][1], SaveData->ThermOffset[1][0], SaveData->ThermOffset[1][1] );
  for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
    for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
      Outputs->ThermOffset[Channel][Dimm] = SaveData->ThermOffset[Channel][Dimm];                        ///TSOD Thermal Offset
    }
  }
MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Output UP CLTM TSOD Offset\nValue = c0d0:%xh\tcod1:%xh\tc1d0:%xh\tc1d1:%xh\n", Outputs->ThermOffset[0][0],Outputs->ThermOffset[0][1], Outputs->ThermOffset[1][0], Outputs->ThermOffset[1][1] );
#endif

  return mrcSuccess;
}

/**
  This function writes the previously determined training values back to the memory controller,
  for the SAGV section

  @param[in] MrcData    - Include all the MRC global data.
  @param[in] McRegister - Data array to restore the values from.

  @retval mrcSuccess if the memory controller write back completed with no errors, otherwise returns an error code.
**/
MrcStatus
MrcRestoreTrainingSaGv (
  IN MrcParameters *const MrcData,
  IN UINT32               *McRegister
  )
{
  MrcDebug              *Debug;
  UINT32                *McRegisterStart;
  UINT32                RegOffset;
  UINT32                Controller;
  UINT32                Channel;
  UINT32                Byte;
  BOOLEAN               SkipPrint;
  BOOLEAN               UlxUlt;

  Debug     = &MrcData->Outputs.Debug;
  SkipPrint = TRUE;
  UlxUlt    = MrcData->Inputs.UlxUlt;
  McRegisterStart = McRegister;

  RegOffset = 0;
  SaveRestoreRegisters (MrcData, SaveDataSaGv, sizeof (SaveDataSaGv), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);

  if (UlxUlt) {
    RegOffset = 0;
    SaveRestoreRegisters (MrcData, SaveDataSaGvUlxUlt, sizeof (SaveDataSaGvUlxUlt), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
  } else {
    RegOffset = NO_ADJ;
    SaveRestoreRegisters (MrcData, SaveDataSaGvDtHalo, sizeof (SaveDataSaGvDtHalo), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
  }

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    // per channel registers
    for (Channel = 0; Channel < MAX_CHANNEL / 2; Channel++) {
      RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_TC_PRE_REG, MC1_CH0_CR_TC_PRE_REG, Controller, MC0_CH1_CR_TC_PRE_REG, Channel);
      SaveRestoreRegisters (MrcData, SaveDataSaGvMc, sizeof (SaveDataSaGvMc), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
    }
    if (UlxUlt) {
      for (Channel = 0; Channel < MAX_CHANNEL / 2; Channel++) {
        RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_TC_PRE_REG, MC1_CH0_CR_TC_PRE_REG, Controller, MC0_CH1_CR_TC_PRE_REG, Channel);
        SaveRestoreRegisters (MrcData, SaveDataSaGvMcUlxUlt, sizeof (SaveDataSaGvMcUlxUlt), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
      }
    } else {
      for (Channel = 0; Channel < MAX_CHANNEL / 2; Channel++) {
        RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_TC_PRE_P0_REG, MC1_CH0_CR_TC_PRE_P0_REG, Controller, MC0_CH1_CR_TC_PRE_P0_REG, Channel);
        RegOffset |= NO_ADJ;
        SaveRestoreRegisters (MrcData, SaveDataSaGvMcDtHalo, sizeof (SaveDataSaGvMcDtHalo), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
      }
    }
  }
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    // Per-byte registers
    for (Byte = 0; Byte < MRC_NUM_BYTE_GROUPS_UY; Byte++) {
      RegOffset = INC_OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRDATADQRANK0LANE0_REG, DATA0CH1_CR_DDRDATADQRANK0LANE0_REG, Controller, DATA1CH0_CR_DDRDATADQRANK0LANE0_REG, Byte);
      SaveRestoreRegisters (MrcData, SaveDataSaGvPerByte, sizeof (SaveDataSaGvPerByte), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
    }
    if (!UlxUlt) {
      //Byte continues from previous for loop
      for (; Byte < MRC_NUM_BYTE_GROUPS_H; Byte++) {
        RegOffset = INC_OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRDATADQRANK0LANE0_REG, DATA0CH1_CR_DDRDATADQRANK0LANE0_REG, Controller, DATA1CH0_CR_DDRDATADQRANK0LANE0_REG, Byte);
        SaveRestoreRegisters (MrcData, SaveDataSaGvPerByte, sizeof (SaveDataSaGvPerByte), RegOffset, (void *) &McRegister, RestoreReg, SkipPrint);
      }
    }
  }
  // Common per-CCC registers
  for (Channel = 0; Channel < (MAX_CONTROLLER * MAX_CCC_PER_CONTROLLER); Channel++) {
    RegOffset = INC_OFFSET_CALC_CH (CH0CCC_CR_DDRCRVSSHICLKCOMPOFFSET_REG, CH1CCC_CR_DDRCRVSSHICLKCOMPOFFSET_REG, Channel);
    SaveRestoreRegisters (MrcData, SaveDataSaGvCcc, sizeof (SaveDataSaGvCcc), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
  }
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SAGV section: Restored %d bytes\n", (McRegister - McRegisterStart) * 4);
  if ((UINT32) (McRegister - McRegisterStart) > MRC_REGISTER_COUNT_SAGV) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "ERROR: RegSaveHigh/Mid/Low overflow!\n");
    return mrcFail;
  }

  return mrcSuccess;
}

/**
  This function restores host structure data for CmdPiCode/CtlPiCode and update cache for RcvEn, TxDqs, TxDq
  This is needed to do CmdT and CmdV margining in RMT on Fast Flow and for LP5 since we are using Low/POR frequency switch duting JEDEC reset.

  @param[in] MrcData - Include all the MRC global data.

  @retval mrcSuccess if the memory controller write back completed with no errors, otherwise returns an error code.
**/
MrcStatus
MrcRestoreCCCHostStructure (
  IN     MrcParameters *const MrcData
  )
{
  UINT32                Controller;
  UINT32                Channel;
  UINT32                Byte;
  UINT32                Rank;
  UINT8                 CmdGroup;
  UINT8                 CmdGroupMax;
  INT64                 GetSetVal;
  MrcIntCmdTimingOut    *IntCmdTiming;
  MrcDebug              *Debug;
  MrcInput              *Inputs;
  MrcIntOutput          *MrcIntData;
  MrcOutput             *Outputs;

  Inputs      = &MrcData->Inputs;
  Outputs     = &MrcData->Outputs;
  MrcIntData  = ((MrcIntOutput *) (MrcData->IntOutputs.Internal));
  Debug       = &Outputs->Debug;
  CmdGroupMax = (Outputs->DdrType == MRC_DDR_TYPE_DDR4) ? MAX_COMMAND_GROUPS : 1;

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nRestoring: Restoring host structure data for CmdPiCode/CtlPiCode\n");
  InitializeRegisterCache (MrcData); // Invalidate CR cache, in case it got some registers cached before they were restored from MrcSave
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      IntCmdTiming = &MrcIntData->Controller[Controller].CmdTiming[Channel];
      // Restore CMD/CTL PI settings, for Margin Limit Check
      //@todo - DDR5 support.
      for (CmdGroup = 0; CmdGroup < CmdGroupMax; CmdGroup++) {
        MrcGetSetCcc (MrcData, Controller, Channel, MRC_IGNORE_ARG, CmdGroup, CmdGrpPi, ReadCached, &GetSetVal);
        IntCmdTiming->CmdPiCode[CmdGroup] = (UINT16) GetSetVal;
      }
      MrcGetSetMcChRnk (MrcData, Controller, Channel, (Inputs->UlxUlt ? MRC_IGNORE_ARG : 0), CmdVref, ReadCached, &GetSetVal);
      MrcIntData->Controller[Controller].CaVref[Channel] = (UINT16) GetSetVal;
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        MrcGetSetCcc (MrcData, Controller, Channel, Rank, 0, CtlGrpPi, ReadCached, &GetSetVal);
        IntCmdTiming->CtlPiCode[Rank] = (UINT16) GetSetVal;
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          // Bring RcvEn,TxDqs,TxDq  to CR cache, we shift CmdT for Margin check
          MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RecEnDelay, ReadCached, &GetSetVal);
          MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqsDelay, ReadCached, &GetSetVal);
          MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqDelay, ReadCached, &GetSetVal);
        } // Byte
      } // for Rank
    } // for Channel
  } // for Controller
  return mrcSuccess;
}
/**
  This function writes the previously determined training values back to the memory controller.
  We also have SAGV flow for S3/Warm/Fast boot here.

  @param[in] MrcData - Include all the MRC global data.

  @retval mrcSuccess if the memory controller write back completed with no errors, otherwise returns an error code.
**/
MrcStatus
MrcRestoreTrainingValues (
  IN     MrcParameters *const MrcData
  )
{
  MrcDebug              *Debug;
  MrcInput              *Inputs;
  MrcIntOutput          *MrcIntData;
  MrcOutput             *Outputs;
  MrcSaveData           *SaveData;
  MrcStatus             Status;
  UINT32                *McRegister;
  UINT32                RegOffset;
  UINT32                Controller;
  UINT32                Channel;
  UINT32                Byte;
  BOOLEAN               SkipPrint;
  BOOLEAN               UlxUlt;
  BOOLEAN               Lpddr5;

  Inputs      = &MrcData->Inputs;
  Outputs     = &MrcData->Outputs;
  Debug       = &Outputs->Debug;
  SaveData    = &MrcData->Save.Data;
  UlxUlt      = Inputs->UlxUlt;
  MrcIntData  = ((MrcIntOutput *) (MrcData->IntOutputs.Internal));
  SkipPrint   = TRUE;
  Lpddr5 = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5);
  // @todo - RCOMP must be executed by MRC first.
  // First restore the SAGV section to restore NIL/IL
  McRegister = SaveData->SaGvRegSave[MrcIntData->SaGvPoint];

  Status = MrcRestoreTrainingSaGv (MrcData, McRegister);
  if (Status != mrcSuccess) {
    return Status;
  }

  McRegister = SaveData->RegSaveCommon;
  RegOffset   = 0;
  SaveRestoreRegisters (MrcData, SaveDataCommon, sizeof (SaveDataCommon), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
  if (!UlxUlt) {
    RegOffset = NO_ADJ;
    SaveRestoreRegisters (MrcData, SaveDataCommonDtHalo, sizeof (SaveDataCommonDtHalo), RegOffset, (void *) &McRegister, RestoreReg, SkipPrint);
  }

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    // Common per-Mc registers
    RegOffset = INC_OFFSET_CALC_CH (MC0_MAD_INTER_CHANNEL_REG, MC1_MAD_INTER_CHANNEL_REG, Controller);
    SaveRestoreRegisters (MrcData, SaveDataCommonPerMc, sizeof (SaveDataCommonPerMc), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
    if (!UlxUlt) {
      RegOffset = INC_OFFSET_CALC_CH (MC0_MAD_INTER_CHANNEL_P0_REG, MC1_MAD_INTER_CHANNEL_P0_REG, Controller);
      RegOffset |= NO_ADJ;
      SaveRestoreRegisters (MrcData, SaveDataCommonPerMcDtHalo, sizeof (SaveDataCommonPerMcDtHalo), RegOffset, (void *) &McRegister, RestoreReg, SkipPrint);
    }

    // Common per-Ch registers
    for (Channel = 0; Channel < MAX_CHANNEL / 2; Channel++) {
      RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_WMM_READ_CONFIG_REG, MC1_CH0_CR_WMM_READ_CONFIG_REG, Controller, MC0_CH1_CR_WMM_READ_CONFIG_REG, Channel);
      SaveRestoreRegisters (MrcData, SaveDataCommonPerCh, sizeof (SaveDataCommonPerCh), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
      if (!UlxUlt) {
        RegOffset = INC_OFFSET_CALC_MC_CH (MC0_CH0_CR_WMM_READ_CONFIG_P0_REG, MC1_CH0_CR_WMM_READ_CONFIG_P0_REG, Controller, MC0_CH1_CR_WMM_READ_CONFIG_P0_REG, Channel);
        RegOffset |= NO_ADJ;
        SaveRestoreRegisters (MrcData, SaveDataCommonPerChDtHalo, sizeof (SaveDataCommonPerChDtHalo), RegOffset, (void *) &McRegister, RestoreReg, SkipPrint);
      }
    }

    // Common per-byte registers
    for (Byte = 0; Byte < MRC_NUM_BYTE_GROUPS_UY; Byte++) {
      RegOffset = INC_OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, DATA0CH1_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, Controller, DATA1CH0_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, Byte);
      SaveRestoreRegisters (MrcData, SaveDataCommonPerByte, sizeof (SaveDataCommonPerByte), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
    }
    if (!UlxUlt) {
        //Byte continues from previous for loop
        for (; Byte < MRC_NUM_BYTE_GROUPS_H; Byte++) {
          RegOffset = INC_OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, DATA0CH1_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, Controller, DATA1CH0_CR_DDRCRWRRETRAINSWIZZLECONTROL_REG, Byte);
          RegOffset |= NO_ADJ;
          SaveRestoreRegisters (MrcData, SaveDataCommonPerByte, sizeof (SaveDataCommonPerByte), RegOffset, (void *)&McRegister, RestoreReg, SkipPrint);
        }
    }
  }

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\tCommon section: Restored %d bytes\n", (McRegister - SaveData->RegSaveCommon) * 4);
  if ((UINT32) (McRegister - SaveData->RegSaveCommon) > MRC_REGISTER_COUNT_COMMON) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "\nERROR: RegSaveCommon overflow!\n");
    return mrcFail;
  }

  // Restore Host structure data for CmdPiCode/CtlPiCode and update cache for RcvEn, TxDqs, TxDq
  if ((Inputs->BootMode == bmFast) && ((Inputs->MarginLimitCheck != MARGIN_CHECK_DISABLE) || Lpddr5)) {
    MrcRestoreCCCHostStructure (MrcData);
  }

  // Must be the last register written for basic init (Must be after MC Init).
  MrcWriteCR (MrcData, DDRSCRAM_CR_DDRLASTCR_REG, 1);

  // Sync CCC PI.
  MrcBlockTrainResetToggle (MrcData, FALSE);
  IoReset (MrcData);
  MrcBlockTrainResetToggle (MrcData, TRUE);

  // Clear CR Cache
  InitializeRegisterCache (MrcData);

  // Do First RCOMP after programming the CR's
  ForceRcomp (MrcData);

  return mrcSuccess;
}

/**
  Calculates a CRC-32 of the specified data buffer.

  @param[in] Data     - Pointer to the data buffer.
  @param[in] DataSize - Size of the data buffer, in bytes.

  @retval The CRC-32 value.
**/
UINT32
MrcCalculateCrc32 (
  IN     const UINT8       *const Data,
  IN     const UINT32      DataSize
  )
{
  UINT32 i;
  UINT32 j;
  UINT32 crc;
  UINT32 CrcTable[256];

  crc = (UINT32) (-1);

  // Initialize the CRC base table.
  for (i = 0; i < 256; i++) {
    CrcTable[i] = i;
    for (j = 8; j > 0; j--) {
      CrcTable[i] = (CrcTable[i] & 1) ? (CrcTable[i] >> 1) ^ 0xEDB88320 : CrcTable[i] >> 1;
    }
  }
  // Calculate the CRC.
  for (i = 0; i < DataSize; i++) {
    crc = (crc >> 8) ^ CrcTable[(UINT8) crc ^ (Data)[i]];
  }

  return ~crc;
}


#ifdef UP_SERVER_FLAG
#ifdef MRC_DEBUG_PRINT
/**
  This function Print the CLTM related registers.

  @param MrcData - Include all the MRC global data.

  @retval None.
**/
void
MrcCltmPrintMchRegisters (
  MrcParameters          *MrcData
  )
{
  MrcOutput               *Outputs;
  MrcDebug                *Debug;

  Outputs                 = &MrcData->Outputs;
  Debug                   = &Outputs->Debug;

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "UP Power weight Energy registers...\n");
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_ENERGY_SCALEFACTOR %Xh: %Xh \n", PCU_CR_DDR_ENERGY_SCALEFACTOR_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_ENERGY_SCALEFACTOR_PCU_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH0_CR_PM_DIMM_RD_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH0_CR_PM_DIMM_RD_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH0_CR_PM_DIMM_RD_ENERGY_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH1_CR_PM_DIMM_RD_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH1_CR_PM_DIMM_RD_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH1_CR_PM_DIMM_RD_ENERGY_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH0_CR_PM_DIMM_WR_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH0_CR_PM_DIMM_WR_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH0_CR_PM_DIMM_WR_ENERGY_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH1_CR_PM_DIMM_WR_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH1_CR_PM_DIMM_WR_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH1_CR_PM_DIMM_WR_ENERGY_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH0_CR_PM_DIMM_ACT_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH0_CR_PM_DIMM_ACT_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH0_CR_PM_DIMM_ACT_ENERGY_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH1_CR_PM_DIMM_ACT_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH1_CR_PM_DIMM_ACT_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH1_CR_PM_DIMM_ACT_ENERGY_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH0_CR_PM_DIMM_IDLE_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH0_CR_PM_DIMM_IDLE_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH0_CR_PM_DIMM_IDLE_ENERGY_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH1_CR_PM_DIMM_IDLE_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH1_CR_PM_DIMM_IDLE_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH1_CR_PM_DIMM_IDLE_ENERGY_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH0_CR_PM_DIMM_PD_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH0_CR_PM_DIMM_PD_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH0_CR_PM_DIMM_PD_ENERGY_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MCHBAR_CH1_CR_PM_DIMM_PD_ENERGY_REG %Xh: %Xh \n", MCHBAR_CH1_CR_PM_DIMM_PD_ENERGY_REG, MrcReadCR (MrcData, MCHBAR_CH1_CR_PM_DIMM_PD_ENERGY_REG));

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Power budget registers ...\n");

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_WARM_BUDGET_CH0 %Xh: %Xh \n", PCU_CR_DDR_WARM_BUDGET_CH0_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_WARM_BUDGET_CH0_PCU_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_WARM_BUDGET_CH1 %Xh: %Xh \n", PCU_CR_DDR_WARM_BUDGET_CH1_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_WARM_BUDGET_CH1_PCU_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_HOT_BUDGET_CH0 %Xh: %Xh \n", PCU_CR_DDR_HOT_BUDGET_CH0_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_HOT_BUDGET_CH0_PCU_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_HOT_BUDGET_CH1 %Xh: %Xh \n", PCU_CR_DDR_HOT_BUDGET_CH1_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_HOT_BUDGET_CH1_PCU_REG));


    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Thermal Thresholds registers...\n");
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_WARM_THRESHOLD_CH0 %Xh: %Xh \n", PCU_CR_DDR_WARM_THRESHOLD_CH0_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_WARM_THRESHOLD_CH0_PCU_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_WARM_THRESHOLD_CH1 %Xh: %Xh \n", PCU_CR_DDR_WARM_THRESHOLD_CH1_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_WARM_THRESHOLD_CH1_PCU_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_HOT_THRESHOLD_CH0 %Xh: %Xh \n", PCU_CR_DDR_HOT_THRESHOLD_CH0_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_HOT_THRESHOLD_CH0_PCU_REG));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_HOT_THRESHOLD_CH1 %Xh: %Xh \n", PCU_CR_DDR_HOT_THRESHOLD_CH1_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_HOT_THRESHOLD_CH1_PCU_REG));

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "CLTM Configuration registers...\n");
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_PTM_CTL %Xh: %Xh \n", PCU_CR_DDR_PTM_CTL_PCU_REG, MrcReadCR (MrcData, PCU_CR_DDR_PTM_CTL_PCU_REG));
}
#endif //MRC_DEBUG_PRINT
#endif
