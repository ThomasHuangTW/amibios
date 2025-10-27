/** @file
  This file contains all the MRC general API to the MRC wrapper.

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

#include "MrcGeneral.h"
#include "MrcMaintenance.h"
#include "MrcMemoryApi.h"
#include "MrcDdr3.h"
#include "MrcDdr4.h"
#include "MrcLpddr4.h"
#include "MrcLpddr5Registers.h"
#include "MrcStartMemoryConfiguration.h"
#include "MrcMcConfiguration.h"
#include "MrcTimingConfiguration.h"
#include "MrcSchedulerParameters.h"
#include "MrcCpgcApi.h"
#include "MrcGears.h"
#include "MrcChipApi.h"

const MrcVersionWithSignature cVersion = {
  0x5F52455643524D5FULL,    // SIGNATURE_64 ('_','M','R','C','V','E','R','_');
  #include "MrcVersion.h"
};

// Number of Scrambler Groups
#define MRC_NUM_SCRAM (8)

// Number of "b" in y=mx+b linear calculation equation for VF curve, "m" is scaled to 100 due to decimal numbers usage
#define VDDQ_VF_CURVE_LINEAR_POINT_700 ((VDD_0_70)-(((((VDD_0_70 - VDD_0_65) * 100) / (f4267 - f2667)) * f4267) / 100))
#define VDDQ_VF_CURVE_LINEAR_POINT_800 ((VDD_0_80)-(((((VDD_0_80 - VDD_0_70) * 100) / (f5400 - f4267)) * f5400) / 100))

// RCOMP target values for { RdOdt, WrDS, WrDSCmd, WrDSCtl, WrDSClk } - per DDR Type
const UINT16 RcompTargetLpddr4[MAX_RCOMP_TARGETS]             = { 80, 40, 40, 40, 30 };
const UINT16 RcompTargetLpddr4x[MAX_RCOMP_TARGETS]            = { 40, 40, 30, 30, 30 };
const UINT16 RcompTargetLpddr5[MAX_RCOMP_TARGETS]             = { 40, 36, 35, 35, 35 };
const UINT16 RcompTargetUDdr4[MAX_RCOMP_TARGETS]              = { 50, 25, 25, 25, 25 };
const UINT16 RcompTargetUDdr4_MD[MAX_RCOMP_TARGETS]           = { 60, 25, 25, 25, 25 };
const UINT16 RcompTargetHDdr4_P0[MAX_RCOMP_TARGETS]           = { 60, 25, 40, 40, 40 };
const UINT16 RcompTargetHDdr4[MAX_RCOMP_TARGETS]              = { 45, 25, 25, 25, 25 };
const UINT16 RcompTargetHDdr5[MAX_RCOMP_TARGETS]              = { 50, 25, 25, 25, 25 };

const MrcFrequency SagvFreqPor[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {f2133, f2133, f3200, f2667}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {f2200, f3200, f4400, f5400}, // LPDDR5
  {f2133, f3200, f4267, f2667}  // LPDDR4
};

const MrcFrequency SagvFreqPorY[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {    0,     0,     0,     0}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {f2200, f3200, f4400, f5400}, // LPDDR5
  {f2133, f3200, f4267, f4267}  // LPDDR4
};

const MrcFrequency SagvFreqPorH[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {f2133, f2133, f3200, f8400}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {    0,     0,     0,     0}, // LPDDR5
  {    0,     0,     0,     0}  // LPDDR4
};

const MrcFrequency SagvFreqPorHOverClock[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {f2133, f2133, f8400, f8400}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {    0,     0,     0,     0}, // LPDDR5
  {    0,     0,     0,     0}  // LPDDR4
};

const MrcFrequency SagvFreqPorHRealTimeOverClock[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {f8400, f8400, f3200, f3200}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {    0,     0,     0,     0}, // LPDDR5
  {    0,     0,     0,     0}  // LPDDR4
};

// Only valid combinations of Gear Ratio per point is:
// | point | set1 | set2 | set3
// | 0     | 1    | 2    | 2
// | 1     | 1    | 2    | 2
// | 2     | 1    | 2    | 2
// | 3     | 1    | 2    | 1

const UINT8 SaGvGearPor[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {    2,     2,     2,     1}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {    2,     2,     2,     2}, // LPDDR5
  {    2,     2,     2,     1}  // LPDDR4
};

const UINT8 SaGvGearPorY[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {    0,     0,     0,     0}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {    2,     2,     2,     2}, // LPDDR5
  {    2,     2,     2,     2}  // LPDDR4
};

const UINT8 SaGvGearPorH[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {    2,     2,     2,     1}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {    0,     0,     0,     0}, // LPDDR5
  {    0,     0,     0,     0}  // LPDDR4
};

const UINT8 SaGvGearPorHOverClock[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {    2,     2,     2,     1}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {    0,     0,     0,     0}, // LPDDR5
  {    0,     0,     0,     0}  // LPDDR4
};

const UINT8 SaGvGearPorHRealTimeOverClock[MAX_MRC_DDR_TYPE - 1][MAX_SAGV_POINTS] = {
//     0,     1,     2,     3
  {    2,     2,     1,     1}, // DDR4
  {    0,     0,     0,     0}, // DDR5
  {    0,     0,     0,     0}, // LPDDR5
  {    0,     0,     0,     0}  // LPDDR4
};

#ifdef MRC_DEBUG_PRINT
extern const char CcdString[];
const char TrainEnString[]  = "TrainingEnables";
const char TrainEn2String[] = "TrainingEnables2";
const char ThermEnString[]  = "ThermalEnables";
const char PrintBorder[]    = "*************************************\n";
#endif // MRC_DEBUG_PRINT

// This table is used for LPDDR MR5 decoding
struct {
  UINT8   VendorId;
  UINT16  JedecId;
  char    *VendorName;
} DramVendorList [] = {
  { 1,    0xCE00, "Samsung" },
  { 3,    0xFE02, "Elpida"  },
  { 6,    0xAD00, "Hynix"   },
  { 0xFF, 0x2C00, "Micron"  },
};
/**
  Enable/Disable DLL WeakLock if needed.
  Note: We don't enable it in McConfig because CKE is still low during that step.

  @param[in] MrcData - The MRC general data.
  @param[in]  Enable - BOOLEAN control to enable (if TRUE), or disable (if FALSE) WeakLock.

  @retval None
**/
void
MrcWeaklockEnDis (
  IN MrcParameters *const MrcData,
  IN BOOLEAN              Enable
  )
{
  static const GSM_GT Groups[2] = {GsmIocDllWeakLock, GsmIocDllWeakLock1};
  UINT32          Index;
  UINT32          GsmGtIdx;
  INT64           GetSetVal;
  DLLDDRCOMP_CR_DLLWEAKLOCK_STRUCT  RcompWeakLock;
  DLLDDRCCC0_CR_DLLWEAKLOCK_STRUCT  CccWeakLock;
  UINT32          DllCccRegs[] = {DLLDDRCCC0_CR_DLLWEAKLOCK_REG, DLLDDRCCC1_CR_DLLWEAKLOCK_REG,
                                  DLLDDRCCC2_CR_DLLWEAKLOCK_REG, DLLDDRCCC3_CR_DLLWEAKLOCK_REG};

  GetSetVal = (Enable) ? 1 : 0;
  for (GsmGtIdx = 0; GsmGtIdx < ARRAY_COUNT (Groups); GsmGtIdx++) {
    for (Index = 0; Index < 8; Index++) {
      MrcGetSetStrobe (
        MrcData,
        MRC_IGNORE_ARG,
        MRC_IGNORE_ARG,
        MRC_IGNORE_ARG,
        Index,
        Groups[GsmGtIdx],
        WriteCached,
        &GetSetVal
        );
    }
  }

  for (Index = 0; Index < ARRAY_COUNT (DllCccRegs); Index++) {
    CccWeakLock.Data = MrcReadCR (MrcData, DllCccRegs[Index]);
    CccWeakLock.Bits.DllWeakLock0 = Enable;
    CccWeakLock.Bits.DllWeakLock1 = Enable;
    MrcWriteCR (MrcData, DllCccRegs[Index], CccWeakLock.Data);
  }

  RcompWeakLock.Data = MrcReadCR (MrcData, DLLDDRCOMP_CR_DLLWEAKLOCK_REG);
  RcompWeakLock.Bits.DllWeakLock0 = Enable;
  RcompWeakLock.Bits.DllWeakLock1 = Enable;
  MrcWriteCR (MrcData, DLLDDRCOMP_CR_DLLWEAKLOCK_REG, RcompWeakLock.Data);
}

/**
  This function returns the current configuration of Frequency and Gear ratio based on the
  current SAGV point, DDR type, and SAGV input parameters: SaGvFreq, SaGvGear.

  It will update FreqOut and GearOut with the result.

  @param[in]  MrcData   - Pointer to global MRC data.
  @param[in]  SaGvPoint - Current operating SAGV point.
  @param[out] FreqOut   - Pointer to return the SAGV point Frequency.
  @param[out] GearOut   - Pointer to return the SAGV point Gear.
**/
VOID
MrcGetSagvConfig (
  IN  MrcParameters *const  MrcData,
  IN  MrcSaGvPoint          SaGvPoint,
  OUT MrcFrequency          *FreqOut,
  OUT BOOLEAN               *GearOut
  )
{
  MrcInput    *Inputs;
  MrcOutput   *Outputs;
  MrcDdrType  DdrType;
  UINT8       Gear;
#ifdef MRC_DEBUG_PRINT
  MrcDebug    *Debug;
#endif

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  DdrType = Outputs->DdrType;
#ifdef MRC_DEBUG_PRINT
  Debug   = &Outputs->Debug;
#endif

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SAGV point %u\n", SaGvPoint);
  if (FreqOut == NULL) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s %s is NULL\n", &gErrString, "FreqOut");
  } else if (DdrType >= MRC_DDR_TYPE_UNKNOWN) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s: DdrType is %d\n", gWrongInputParam, DdrType);
  } else {
    if (Inputs->SaGvFreq[SaGvPoint]) {
      *FreqOut = Inputs->SaGvFreq[SaGvPoint];
    } else {
      if (Inputs->Ulx) {
        *FreqOut = SagvFreqPorY[DdrType][SaGvPoint];
      } else if (Inputs->DtHalo) {
        if (Outputs->OcSupport) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Outputs->OcSupport = %d! \n", Outputs->OcSupport);
          if (Inputs->RealtimeMemoryOC) {
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Inputs->RealtimeMemoryOC = %d SagvFreqPorHRealTimeOverClock is used!! \n", Inputs->RealtimeMemoryOC);
            *FreqOut = SagvFreqPorHRealTimeOverClock[DdrType][SaGvPoint];
          } else {
             // This table is not used because SAGV is disabled when OC is enabled.
             MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Inputs->RealtimeMemoryOC = %d SagvFreqPorHOverClock is used!! \n", Inputs->RealtimeMemoryOC);
             *FreqOut = SagvFreqPorHOverClock[DdrType][SaGvPoint];
          }
        } else {
          *FreqOut = SagvFreqPorH[DdrType][SaGvPoint];
        }
      } else {
        *FreqOut = SagvFreqPor[DdrType][SaGvPoint];
      }
      MRC_DEBUG_ASSERT (*FreqOut != 0, Debug, "Invalid SAGV %s: Point %d %s: %d\n", "Freq", SaGvPoint, "Freq", *FreqOut);
    }
  }

  if (GearOut == NULL) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s %s is NULL\n", &gErrString, "GearOut");
  } else if (DdrType >= MRC_DDR_TYPE_UNKNOWN) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s: DdrType is %d\n", gWrongInputParam, DdrType);
  } else {
    if (Inputs->SaGvGear[SaGvPoint]) {
      *GearOut = (Inputs->SaGvGear[SaGvPoint] == 2);
    } else {
      if (Inputs->Ulx) {
        *GearOut = (SaGvGearPorY[DdrType][SaGvPoint] == 2);
        Gear = SaGvGearPorY[DdrType][SaGvPoint];
      } else if (Inputs->DtHalo) {
        if (Outputs->OcSupport) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Outputs->OcSupport = %d SaGvGearPorHOverClock is used!!!\n", Outputs->OcSupport);
          *GearOut = (SaGvGearPorHOverClock[DdrType][SaGvPoint] == 2);
          Gear = SaGvGearPorHOverClock[DdrType][SaGvPoint];
          if (Inputs->RealtimeMemoryOC) {
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Inputs->RealtimeMemoryOC = %d SaGvGearPorHRealTimeOverClock is used!! \n", Inputs->RealtimeMemoryOC);
            *GearOut = (SaGvGearPorHRealTimeOverClock[DdrType][SaGvPoint] == 2);
            Gear = SaGvGearPorHRealTimeOverClock[DdrType][SaGvPoint];
          } else {
            // This table is not used because SAGV is disabled when OC is enabled.
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Inputs->RealtimeMemoryOC = %d SaGvGearPorHOverClock is used!! \n", Inputs->RealtimeMemoryOC);
            *GearOut = (SaGvGearPorHOverClock[DdrType][SaGvPoint] == 2);
            Gear = SaGvGearPorHOverClock[DdrType][SaGvPoint];
          }
        } else {
          *GearOut = (SaGvGearPorH[DdrType][SaGvPoint] == 2);
          Gear = SaGvGearPorH[DdrType][SaGvPoint];
        }
      } else {
        *GearOut = (SaGvGearPor[DdrType][SaGvPoint] == 2);
        Gear = SaGvGearPor[DdrType][SaGvPoint];
      }
      MRC_DEBUG_ASSERT (Gear != 0, Debug, "Invalid SAGV %s: Point %d %s: %d\n", "Gear", SaGvPoint, "Gear", Gear);
    }
  }
}

/**
  This function returns MemoryProfileforRealtimeOC based on the current SAGV frequency

  @param[in] MrcData -        Include all the MRC general data.
  @param[in] Freq -             Current operating SAGV point freq
  @param[in] OriginalProfile - The original memory profile
  @retval Returns Memory Profile for RealtimeOC.
**/
MrcProfile
MrcGetMemoryProfileforRealtimeOC (
  IN  MrcParameters *const MrcData,
  IN  MrcFrequency         Freq,
  IN  MrcProfile           OriginalProfile
   )
{
  MrcInput  *Inputs;
  MrcOutput *Outputs;

  Inputs = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;

  if (Inputs->MemoryProfile == USER_PROFILE) {
    return USER_PROFILE;    //don't modify on user profile
  } else if (Freq > Outputs->MaxFreqOnStdProfile) {
    return OriginalProfile; //use the original profile(XMP_PROFILE_1 or XMP_PROFILE_2)
  } else {
    return STD_PROFILE;    //if the std profile can reach this frequency, use STD_PROFILE instead
  }
}


/**
  Read LPDDR information from MR5 and MR8 and print to the debug log.
  Also update the Manufacturer's ID in the SPD table, for BIOS Setup and SMBIOS table.

  @param[in] MrcData - include all the MRC general data.

  @retval none
**/
void
ShowLpddrInfo (
  IN  MrcParameters *const MrcData
  )
{
  MrcInput        *Inputs;
  MrcDebug        *Debug;
  MrcOutput       *Outputs;
  MrcIntOutput    *MrcIntData;
  MrcSaveData     *SaveData;
  MrcSpd          *SpdIn;
  UINT32          Controller;
  UINT32          Channel;
  UINT32          Rank;
  UINT8           MrrResult[4]; //For lp4/5 we only use first two bytes
  UINT32          MrAddr;
  UINT32          Device;
  UINT32          Index;
  BOOLEAN         VendorFound;
  UINT16          JedecId;
  UINT8           MaxDeviceNumber;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  MrcIntData = ((MrcIntOutput *) (MrcData->IntOutputs.Internal));
  Debug    = &Outputs->Debug;
  SaveData = &MrcData->Save.Data;
  VendorFound = FALSE;
  Index = 0;
  MaxDeviceNumber = (Outputs->LpByteMode) ? 2 : 1; //For ByteMode we have two x8 devices
  // LPDDR: Read MR5 and MR8
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
          continue;
        }
        MrAddr = 5; // MR5 - Manufacturer ID
        MrcIssueMrr (MrcData, Controller, Channel, Rank, MrAddr, MrrResult);
        for (Device = 0; Device < MaxDeviceNumber; Device++) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tDevice[%u]= 0x%02X", Device, MrrResult[Device]);
          VendorFound = FALSE;
          for (Index = 0; Index < ARRAY_COUNT (DramVendorList); Index++) {
            if (DramVendorList[Index].VendorId == MrrResult[Device]) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " %s\n", DramVendorList[Index].VendorName);
              VendorFound = TRUE;
              break;
            }
          }
          if (!VendorFound) {
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " Unknown\n");
          }
        }
        if (VendorFound) {
          // Patch SPD data with vendor ID code.
          // This is consumed by BIOS Setup and SMBIOS Type 17 table creation code.
          // If SAGV enabled, only do this on the last pass: SaveData->SaGvLast.
          if ((Inputs->SaGv != MrcSaGvEnabled) || (MrcIntData->SaGvPoint == SaveData->SaGvLast)) {
            JedecId = DramVendorList[Index].JedecId;
            SpdIn = &Inputs->Controller[Controller].Channel[Channel].Dimm[dDIMM0].Spd.Data;
            SpdIn->Lpddr.ManufactureInfo.ModuleId.IdCode.Data = JedecId;
            SpdIn->Lpddr.ManufactureInfo.DramIdCode.Data      = JedecId;
          }
        }
#ifdef MRC_DEBUG_PRINT
        MrAddr = 8; // MR8 - I/O Width, Density, Type
        MrcIssueMrr (MrcData, Controller, Channel, Rank, MrAddr, MrrResult);
        for (Device = 0; Device < MaxDeviceNumber; Device++) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tDevice[%u]= 0x%02X - %s\n", Device, MrrResult[Device],
            (MRC_BIT6 & MrrResult[Device]) ? "x16" : "x32");
        }
#endif // #ifdef MRC_DEBUG_PRINT
      } // for Rank
    } // for Channel
  } // for Controller
}
/**
  This function performs final MC/DDRIO configuration after all training steps are done, but before Normal mode.
  - Enable Scrambler
  - Enable ddr4_1dpc feature
  - Enable ECC
  - Enable Weaklock
  - Enable CMD tri-state
  - Enable LPDDR4/X DqsN Park mode
  - Disable unused leg segments

  @param[in, out] MrcData - Include all MRC global data.

  @retval Returns mrcSuccess or failure if DRAM width doesn't match.
**/
MrcStatus
MrcMcActivate (
  IN     MrcParameters *const MrcData
  )
{
  const MRC_FUNCTION  *MrcCall;
  const MrcInput      *Inputs;
  MrcOutput           *Outputs;
  MrcDdrType          DdrType;
  INT64               GetSetVal;
  INT64               GetSetDis;
  UINT32              Offset;
  UINT32              Data32;
  UINT32              GeneratedSeed;
  UINT32              i;
  UINT32              CCCBlock;
  UINT16              SAFE;
  UINT16              NS;
  UINT8               Controller;
  UINT8               Channel;
  UINT32              IpChannel;
#if 0
  MrcIntOutput        *MrcIntData;
  UINT8               Byte;
  UINT8               Rank;
  UINT8               MaxRcvEn;
  UINT8               RcvEnDrift;
  UINT8               RcvEnTurnOff;
  UINT8               RcvEn;
  UINT16              MaxRdDataValid;
  UINT16              RdDataValid;
  INT8                OdtTurnOff;
  INT64               OdtDelay;
  INT64               OdtDuration;
  INT64               RxClkStgNum;
  INT64               RxFifoRdEnRank;
  INT64               LpddrLongOdtEn;
  INT64               OdtSampExtEn;
  INT32               Temp;
  UINT32              SubCh;
  BOOLEAN             Ratio900To1000;
  BOOLEAN             Ratio800To900;
  BOOLEAN             Ratio700To800;
  UINT32              Ratio;
  DDRSCRAM_CR_DDRMISCCONTROL2_STRUCT  MiscControl2;
  DDRPHY_COMP_CR_VCCDLLREPLICACTRL1_STRUCT  CompVccDllReplicaCtrl1;
  DDRPHY_COMP_CR_VCCDLLREPLICACTRL2_STRUCT  VccDllReplicaCtrl2;
#endif
  BOOLEAN             Lpddr;
  BOOLEAN             Lpddr4;
  BOOLEAN             Ddr5;
  BOOLEAN             Ulx;
  BOOLEAN             UlxUlt;
  DDRSCRAM_CR_DDRSCRAMBLECH0_STRUCT          DdrScramble;
  DLLDDRCOMP_CR_DLLPITESTANDADC_STRUCT       CompDllPiTestAndAdc;
  DLLDDRCOMP_CR_DDRCRVCCDLLFFCONTROL_STRUCT  CompVccDllFfControl;
  MC0_CH0_CR_MC_INIT_STATE_STRUCT            McInitState;
  MC0_CH0_CR_SCHED_CBIT_STRUCT               SchedCbit;
  CH0CCC_CR_DDRCRCCCPERBITDESKEW2_STRUCT     CCCPerBitDeskew2;
  DDRPHY_COMP_CR_DDRCRCOMPOVR0_STRUCT        DdrCrCompOvr0;
//  MC0_QUEUE_CREDIT_C_STRUCT                  QueueCredit;
  DLLDDRCCC0_CR_DLLWEAKLOCK_STRUCT           CccWeakLock;
  UINT32                                     DllCccRegs[] = {DLLDDRCCC0_CR_DLLWEAKLOCK_REG, DLLDDRCCC1_CR_DLLWEAKLOCK_REG,
                                                             DLLDDRCCC2_CR_DLLWEAKLOCK_REG, DLLDDRCCC3_CR_DLLWEAKLOCK_REG};


#if 0
  MrcIntData    = ((MrcIntOutput *)(MrcData->IntOutputs.Internal));
#endif
  Inputs        = &MrcData->Inputs;
  MrcCall       = Inputs->Call.Func;
  Outputs       = &MrcData->Outputs;
  DdrType       = Outputs->DdrType;
  GeneratedSeed = 0;
  SAFE          = 0;
  GetSetDis     = 0;
  Lpddr         = Outputs->Lpddr;
  Lpddr4        = (DdrType == MRC_DDR_TYPE_LPDDR4);
  Ddr5          = (DdrType == MRC_DDR_TYPE_DDR5);
  Ulx           = Inputs->Ulx;
  UlxUlt        = Inputs->UlxUlt;
  //Vtt           = (Outputs->OdtMode == MrcOdtModeVtt);
  //Vddq          = (Outputs->OdtMode == MrcOdtModeVddq);

  if (Inputs->SafeMode) {
    SAFE = 0xFFFF;
  }
  NS = ~SAFE;

  MrcBeforeNormalModeTestMenu (MrcData);
  // Oem hook before normal mode configuration starts
  MrcInternalCheckPoint (MrcData, OemBeforeNormalMode, NULL);

  MrcPrintDimmOdtValues (MrcData);  // Print DIMM ODT table

  if (!Lpddr) {
    MrcSetMrShadows (MrcData);
  }

  if (Ddr5){
    // Use multicycle MPC command only during boot.
    // After boot, configure DRAM and MC for 1tCK MPC
    DisableMcMulticycleCs (MrcData);
  }

  // Configure Power Down CR
  MrcPowerDownConfig (MrcData);

  MrcFinalizeMc (MrcData);

  // Read LPDDR MR5 and MR8 info
  if (Lpddr) {// Full deswizzle table is not present on non-cold flows, so cannot parse MR read.
    ShowLpddrInfo (MrcData);
  }

  // Program DllWeaklock bit after training, when CKE is high
  if (Inputs->WeaklockEn && (!Inputs->SafeMode)) {
    MrcWeaklockEnDis (MrcData, MRC_ENABLE);
  }

  if (UlxUlt && Lpddr4 && !Inputs->A0 && Outputs->Frequency >= f3200) {
    for (i = 0; i < ARRAY_COUNT (DllCccRegs); i++) {
        CccWeakLock.Data = MrcReadCR (MrcData, DllCccRegs[i]);
        CccWeakLock.Bits.wl_wakecycles = 3;     // Max WakeCycles = 3
        MrcWriteCR (MrcData, DllCccRegs[i], CccWeakLock.Data);
      }
  }

  GetSetVal = 0;
  MrcGetSetNoScope (MrcData, GsmIocDisDataIdlClkGate, WriteCached, &GetSetVal);

  // Set the mc_refresh_stagger.Trefipulse_Stagger_Disable to 1.
  GetSetVal = 1;
  MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccTRefiPulseStaggerDis, WriteCached, &GetSetVal);

  // Configure DDR4_1DPC performance feature
  MrcConfigureDdr4OneDpc (MrcData);

  // Disable unused segments
  GetSetVal = 0;
  MrcGetSetChStrb (MrcData, MAX_CONTROLLER, MAX_CHANNEL, MAX_SDRAM_IN_DIMM, GsmIocTXDeskewForceOn, WriteCached, &GetSetVal);
  GetSetVal = 1;
  MrcGetSetChStrb (MrcData, MAX_CONTROLLER, MAX_CHANNEL, MAX_SDRAM_IN_DIMM, GsmIocRXDeskewForceOn, WriteCached, &GetSetVal);
  for (CCCBlock = 0; CCCBlock < MAX_CCC_PER_CONTROLLER * MAX_CONTROLLER; CCCBlock++) {
    Offset = OFFSET_CALC_CH (CH0CCC_CR_DDRCRCCCPERBITDESKEW2_REG, CH1CCC_CR_DDRCRCCCPERBITDESKEW2_REG, CCCBlock);
    CCCPerBitDeskew2.Data = MrcReadCR (MrcData, Offset);
    CCCPerBitDeskew2.Bits.txdeskewpoweren = 1;
    MrcWriteCR (MrcData, Offset, CCCPerBitDeskew2.Data);
  }

  // Enable Scrambling
  if ((Inputs->ScramblerSupport == TRUE) && (!Inputs->SafeMode)) {
    for (i = 0; i < MRC_NUM_SCRAM; i++) {
      Offset = OFFSET_CALC_CH (DDRSCRAM_CR_DDRSCRAMBLECH0_REG, DDRSCRAM_CR_DDRSCRAMBLECH1_REG, i);
      DdrScramble.Data = MrcReadCR (MrcData, Offset);
      DdrScramble.Bits.ScramEn  = 1;
      DdrScramble.Bits.ClockGateAB = NS;
      DdrScramble.Bits.ClockGateC  = NS;
      DdrScramble.Bits.EnableDbiAB = NS;
      MrcCall->MrcGetRandomNumber (&GeneratedSeed);
      DdrScramble.Bits.ScramKey = GeneratedSeed;
      MrcWriteCR (MrcData, Offset, DdrScramble.Data);
    }
  }

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (MrcControllerExist (MrcData, Controller)) {
//      Offset = OFFSET_CALC_CH (MC0_QUEUE_CREDIT_C_REG, MC1_QUEUE_CREDIT_C_REG, Controller);
//      QueueCredit.Data = MrcReadCR (MrcData, Offset);
//      QueueCredit.Bits.WPQ_count = 0x40;
//      MrcWriteCR (MrcData, Offset, QueueCredit.Data);
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        if (!(MrcChannelExist (MrcData, Controller, Channel))) {
          continue;
        }
        IpChannel = LP_IP_CH (Lpddr, Channel);

        // Enable the command tri state at the end of the training.
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, WriteNoCache, &GetSetDis);

        // Tell MC that we are in FSP-OP = 1
        if (Lpddr) {
          Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_MC_INIT_STATE_REG, MC1_CH0_CR_MC_INIT_STATE_REG, Controller, MC0_CH1_CR_MC_INIT_STATE_REG, Channel);
          McInitState.Data = MrcReadCR (MrcData, Offset);
          McInitState.Bits.LPDDR4_current_FSP = 1;
          MrcWriteCR (MrcData, Offset, McInitState.Data);
        }

        // Program 1x Refresh per technology during cold path.
        if (DdrType == MRC_DDR_TYPE_DDR4) {
          Data32 = RANK_TEMPERATURE_1XREF_DDR4;
          Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_DDR4_MPR_RANK_TEMPERATURE_REG, MC1_CH0_CR_DDR4_MPR_RANK_TEMPERATURE_REG, Controller, MC0_CH1_CR_DDR4_MPR_RANK_TEMPERATURE_REG, IpChannel);
        } else {
          Data32 = (DdrType == MRC_DDR_TYPE_LPDDR4) ? RANK_TEMPERATURE_1XREF_LPDDR4 : RANK_TEMPERATURE_1XREF_LPDDR5;
          Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_LPDDR_MR4_RANK_TEMPERATURE_REG, MC1_CH0_CR_LPDDR_MR4_RANK_TEMPERATURE_REG, Controller, MC0_CH1_CR_LPDDR_MR4_RANK_TEMPERATURE_REG, IpChannel);
        }
        MrcWriteCR (MrcData, Offset, Data32);

        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SCHED_CBIT_REG, MC1_CH0_CR_SCHED_CBIT_REG, Controller, MC0_CH1_CR_SCHED_CBIT_REG, IpChannel);
        SchedCbit.Data = MrcReadCR (MrcData, Offset);
        SchedCbit.Bits.dis_pt_it = Inputs->DisPgCloseIdleTimeout;
        SchedCbit.Bits.dis_deprd_opt = 1;
        MrcWriteCR (MrcData, Offset, SchedCbit.Data);
      }
    } // for Channel
  } // for Controller

  UpdateSampOdtTiming (MrcData, (SAFE) ? 10 : 1); // Use guardband of 1, as 0 is too aggressive sometimes

//@todo ICL
#if 0
  // Program RxClkStgNum
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (!MrcChannelExist (MrcData, Controller, Channel)) {
        continue;
      }
      // Read from Byte 0 as these should be the same across all bytes.
      MaxRcvEn   = 0;
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
          continue;
        }
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          MrcGetSetDdrIoGroupStrobe (MrcData, Channel, Rank, Byte, RecEnDelay, ReadFromCache, &GetSetVal);
          Temp = (INT32) GetSetVal;
          Temp = Temp / 64;
          RcvEn = (UINT8) Temp;
          MaxRcvEn = MAX (MaxRcvEn, RcvEn);
        }
      }
      RcvEnDrift   = (Lpddr) ? (UINT8) ((tDQSCK_DRIFT + Outputs->Qclkps - 1) / Outputs->Qclkps) : 1;
      RcvEnTurnOff = MaxRcvEn + (5 - 6) + 1 + 7 + 3 + 3 + 2 + (2 * RcvEnDrift);
      if (LpddrLongOdtEn == 1) {
        RcvEnTurnOff++;
      }

      for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
        MrcGetSetDdrIoGroupChannelStrobe (MrcData, Channel, Byte, McOdtDelay,     ReadFromCache, &OdtDelay);
        MrcGetSetDdrIoGroupChannelStrobe (MrcData, Channel, Byte, McOdtDuration,  ReadFromCache, &OdtDuration);
        MrcGetSetDdrIoGroupChannelStrobe (MrcData, Channel, Byte, GsmIocRxClkStg, ReadFromCache, &RxClkStgNum);

        OdtTurnOff = (INT8) (OdtDelay + OdtDuration + 14);
        OdtTurnOff = MIN (OdtTurnOff, DATA0CH0_CR_DDRCRDATACONTROL2_RxClkStgNum_MAX);

        RxClkStgNum = MAX (17, OdtTurnOff);
        MrcGetSetDdrIoGroupChannelStrobe (MrcData, Channel, Byte, GsmIocRxClkStg, WriteCached, &RxClkStgNum);
      }
    }
  }
#endif

// @todo TGL
#if 0
  // Calculate the DDRIO RdDataValid per channel/rank and save the max value.
  // This is based on the longest RxFIFO timing in the system.
  MaxRdDataValid = MrcIntData->MaxRdDataValid;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (!MrcChannelExist (MrcData, Controller, Channel)) {
        continue;
      }
      MrcGetSetMcCh (MrcData, Controller, Channel, RxFifoRdEnTclDelay,      ReadFromCache, &GetSetVal);
      RdDataValid = (UINT16) GetSetVal;
      MrcGetSetMcCh (MrcData, Controller, Channel, RxDqDataValidDclkDelay,  ReadFromCache, &GetSetVal);
      RdDataValid += (UINT16) GetSetVal;

      RxFifoRdEnRank = 0;
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
          continue;
        }
        MrcGetSetMcChRnk (MrcData, Controller, Channel, Rank, RxFifoRdEnFlybyDelay, ReadFromCache, &GetSetVal);
        RxFifoRdEnRank = MAX (GetSetVal, RxFifoRdEnRank);
      } // Rank
      RdDataValid += (UINT16) RxFifoRdEnRank;
      MrcIntData->MaxRdDataValid = MAX (MaxRdDataValid, RdDataValid);
    } // for Channel
  } // for Controller

  // If we're at the last point, or SAGV is not enabled, program the RX Grace counter
  if ((MrcIntData->SaGvPoint == MrcSaGvPointHigh) || (MrcData->Inputs.SaGv != MrcSaGvEnabled)) {
    MiscControl2.Data = MrcReadCR (MrcData, DDRSCRAM_CR_DDRMISCCONTROL2_REG);
    MiscControl2.Bits.rx_analogen_grace_cnt = MrcIntData->MaxRdDataValid;
    MrcWriteCR (MrcData, DDRSCRAM_CR_DDRMISCCONTROL2_REG, MiscControl2.Data);
  }
#endif

  CompVccDllFfControl.Data = MrcReadCR (MrcData, DLLDDRCOMP_CR_DDRCRVCCDLLFFCONTROL_REG);
//  CompVccDllFfControl.Bits.VccdllPiPwrSave = 1;
//  CompVccDllFfControl.Bits.VccdllMdllPwrSave = 1;
  MrcDccFsmFinalize (MrcData);

  if ((Lpddr) && (Outputs->Frequency < f3200) && Inputs->WeaklockEn) {
    GetSetVal = 1;
    MrcGetSetNoScope (MrcData, GsmIocEnableSpineGate, ForceWriteCached | PrintValue, &GetSetVal);
  }
  CompDllPiTestAndAdc.Data = MrcReadCR (MrcData, DLLDDRCOMP_CR_DLLPITESTANDADC_REG);
//  CompDllPiTestAndAdc.Bits.PhaseDrvPwrSavOn = 1;
  MrcWriteCR (MrcData, DLLDDRCOMP_CR_DLLPITESTANDADC_REG, CompDllPiTestAndAdc.Data);

  MrcWriteCR (MrcData, DLLDDRCOMP_CR_DDRCRVCCDLLFFCONTROL_REG, CompVccDllFfControl.Data);

//  CompVccDllReplicaCtrl1.Data = MrcReadCR (MrcData, DDRPHY_COMP_CR_VCCDLLREPLICACTRL1_REG);
//  CompVccDllReplicaCtrl1.Bits.DisableCCCPBDDLGating = 0;
//  CompVccDllReplicaCtrl1.Bits.DisableDataPBDDLGating = 0;
//  MrcWriteCR (MrcData, DDRPHY_COMP_CR_VCCDLLREPLICACTRL1_REG, CompVccDllReplicaCtrl1.Data);

  MrcFlushRegisterCachedData (MrcData);

  MrcVccDllOffsetCorrection (MrcData);

  // Oem hook when normal mode configuration is done
  MrcInternalCheckPoint (MrcData, OemAfterNormalMode, NULL);

  // Enable Self Refresh
  GetSetVal = 1;
  MrcGetSetMc (MrcData, MAX_CONTROLLER, GsmMccEnableSr, WriteNoCache, &GetSetVal);

  if (Ulx) {
    DdrCrCompOvr0.Data = 0x40C;
    MrcWriteCR (MrcData, DDRPHY_COMP_CR_DDRCRCOMPOVR0_REG, DdrCrCompOvr0.Data);
  }
  return mrcSuccess;
}

/**
  Program MC/CPGC engines to either Normal mode of operation
  or CPGC training mode.

  @param[in] MrcData    - The MRC general data.
  @param[in] NormalMode - TRUE for Normal mode, FALSE for CPGC mode

  @retval Returns mrcSuccess or mrcFail if CPGC Mode is locked.
**/
MrcStatus
MrcSetNormalMode (
  IN MrcParameters *const MrcData,
  IN BOOLEAN              NormalMode
  )
{
  MrcOutput     *Outputs;
  MrcInput      *Inputs;
  MrcIntOutput  *IntOutputs;
  MrcDebug      *Debug;
  INT64         GetSetVal;
  INT64         CmdStretch;
  UINT32        Channel;
  UINT32        Controller;
  UINT32        Offset;
  UINT32        Offset1;
  BOOLEAN       Lpddr;
  MC0_CH0_CR_REUT_CH_MISC_REFRESH_CTRL_STRUCT   ReutChMiscRefreshCtrl;
  MC0_NORMALMODE_CFG_STRUCT                     NormalModeCfg;
  MC0_MC_CPGC_CMI_STRUCT                        McCpgcCmi;
  MC0_CR_CPGC2_CREDIT_CFG_STRUCT                Cpgc20Credits;

  Outputs       = &MrcData->Outputs;
  Inputs        = &MrcData->Inputs;
  Lpddr         = Outputs->Lpddr;
  Debug         = &Outputs->Debug;
  IntOutputs    = (MrcIntOutput *) (MrcData->IntOutputs.Internal);

  if (IntOutputs->CpgcModeLocked) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Cannot set Normal Mode CPGC Mode is locked\n");
    return mrcFail;
  }

  if (NormalMode) {
    MrcSetCpgcInitMode (MrcData, !NormalMode);   // Disable CPGC engines before clearing CPGC_CMI.CPGC_ACTIVE
  }

  GetSetVal = 1;
  MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccBlockXarb, WriteNoCache, &GetSetVal);  // Block XARB when changing normalmode and cadb_enable
  if (MrcData->Inputs.DtHalo) {
    MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccBlockCke,  WriteNoCache, &GetSetVal);
  }

  NormalModeCfg.Data = 0;
  NormalModeCfg.Bits.normalmode = NormalMode;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (MrcControllerExist (MrcData, Controller)) {
      Offset = OFFSET_CALC_CH (MC0_MC_CPGC_CMI_REG, MC1_MC_CPGC_CMI_REG, Controller);
      McCpgcCmi.Data = MrcReadCR (MrcData, Offset);
      McCpgcCmi.Bits.CPGC_ACTIVE = NormalMode ? 0 : 1;
      MrcWriteCR(MrcData, Offset, McCpgcCmi.Data);
      Offset1 = OFFSET_CALC_CH (MC0_CR_CPGC2_CREDIT_CFG_REG, MC1_CR_CPGC2_CREDIT_CFG_REG, Controller);
      Cpgc20Credits.Data = MrcReadCR (MrcData, Offset1);
      if (!NormalMode) {
        if (Inputs->A0) {
          Cpgc20Credits.A0Bits.RD_CPL_CREDITS_INIT = 0x14;
          Cpgc20Credits.A0Bits.CREDITS_CONFIG_DONE = 1;
        } else {
          Cpgc20Credits.Bits.RD_CPL_CREDITS_INIT = 0x14;
          Cpgc20Credits.Bits.CREDITS_CONFIG_DONE = 1;
        }
      } else {
        if (Inputs->A0) {
          Cpgc20Credits.A0Bits.CREDITS_CONFIG_DONE = 0;
        } else {
          Cpgc20Credits.Bits.CREDITS_CONFIG_DONE = 0;
        }
      }
      MrcWriteCR (MrcData, Offset1, Cpgc20Credits.Data);
      for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
        if (MrcChannelExist (MrcData, Controller, Channel) && (!IS_MC_SUB_CH (Lpddr, Channel))) {
          // Set bus_retain_on_n_to_1_bubble when N:1 is used and we are in Training mode; otherwise clear it.
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdStretch, ReadUncached, &CmdStretch);
          GetSetVal = (!NormalMode && (CmdStretch == 3)) ? 1 : 0;
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccBusRetainOnBubble, WriteNoCache, &GetSetVal);
          if (NormalMode) {
            // Ensure panic_refresh_enable cleared after Memory Scrub
            Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_REUT_CH_MISC_REFRESH_CTRL_REG, MC1_CH0_CR_REUT_CH_MISC_REFRESH_CTRL_REG, Controller, MC0_CH1_CR_REUT_CH_MISC_REFRESH_CTRL_REG, Channel);
            ReutChMiscRefreshCtrl.Data = MrcReadCR (MrcData, Offset);
            ReutChMiscRefreshCtrl.Bits.Refresh_Rank_Mask  = 0;
            ReutChMiscRefreshCtrl.Bits.Panic_Refresh_Only = 0;
            MrcWriteCR (MrcData, Offset, ReutChMiscRefreshCtrl.Data);
          }
        }
      }
      Offset = OFFSET_CALC_CH (MC0_NORMALMODE_CFG_REG, MC1_NORMALMODE_CFG_REG, Controller);
      MrcWriteCR (MrcData, Offset, NormalModeCfg.Data);
    }
  }
  GetSetVal = NormalMode ? 0 : 1;
  MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccCpgcInOrder, WriteNoCache, &GetSetVal);

  GetSetVal = 0;
  MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccBlockXarb, WriteNoCache, &GetSetVal);  // Unblock XARB
  if (MrcData->Inputs.DtHalo) {
    MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccBlockCke,  WriteNoCache, &GetSetVal);  // Unblock CKE
  }

  if (!NormalMode) {
    MrcSetCpgcInitMode (MrcData, !NormalMode);   // Enable CPGC engines after setting CPGC_CMI.CPGC_ACTIVE
  }

  return mrcSuccess;
}

/**
  This function enables Normal Mode and configures the Power Down Modes.
  We also have special flow here for SAGV in S3/Warm boot modes.

  @param[in] MrcData - The MRC general data.

  @retval Always returns mrcSuccess.
**/
MrcStatus
MrcNormalMode (
  IN MrcParameters *const MrcData
  )
{
  const MRC_FUNCTION  *MrcCall;
  const MrcInput      *Inputs;
  MrcOutput           *Outputs;
  MrcIntOutput        *IntOutputs;
  MrcDebug            *Debug;
  MRC_BOOT_MODE       BootMode;
  INT64               GetSetVal;
  BOOLEAN             SaGvAndSelfRefresh;
  UINT32              Controller;
  BOOLEAN             MemInSr;
  UINT8               Channel;
  UINT32              IpChannel;
  UINT32              Offset;
  UINT32              MrParams[MAX_CONTROLLER][MAX_CHANNEL];
  UINT32              SecondCbitKeep[MAX_CONTROLLER][MAX_CHANNEL];
  MC0_CH0_CR_SCHED_SECOND_CBIT_STRUCT       SchedSecondCbit;
  MC0_CH0_CR_DDR_MR_PARAMS_STRUCT           DdrMrParams;
  UINT64                  Timeout;
  BOOLEAN                 Flag;
  MC0_STALL_DRAIN_STRUCT  StallDrain;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  MrcCall = Inputs->Call.Func;
  BootMode  = Inputs->BootMode;
  MemInSr   = (BootMode == bmWarm) || (BootMode == bmS3);
  IntOutputs = (MrcIntOutput *) (MrcData->IntOutputs.Internal);

  // Check if SAGV is enabled and memory is in Self-Refresh right now (Warm reset or S3 resume)
  SaGvAndSelfRefresh = (Inputs->SaGv == MrcSaGvEnabled) && (Inputs->BootMode != bmCold) && (Inputs->BootMode != bmFast);

  MrcCall->MrcSetMem ((UINT8 *) SecondCbitKeep, sizeof (SecondCbitKeep), 0);
  MrcCall->MrcSetMem ((UINT8 *) MrParams, sizeof (MrParams), 0);

  if (MemInSr) {
    // Disable MR4 reads before going to Normal Mode (which will exit SelfRefresh):
    // 1. SCHED_SECOND_CBIT.dis_srx_mr4 = 1
    // 2. SCHED_SECOND_CBIT.dis_SRX_MRS_MR4 = 1
    // 3. DDR_MR_PARAMS.MR4_PERIOD = 0
    // 4. DDR_MR_PARAMS.DDR4_TS_readout_en = 0
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (MrcData->Outputs.Lpddr, Channel)) {
          continue;
        }
        IpChannel = LP_IP_CH (MrcData->Outputs.Lpddr, Channel);
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SCHED_SECOND_CBIT_REG, MC1_CH0_CR_SCHED_SECOND_CBIT_REG, Controller, MC0_CH1_CR_SCHED_SECOND_CBIT_REG, IpChannel);
        SchedSecondCbit.Data = MrcReadCR (MrcData, Offset);
        SecondCbitKeep[Controller][IpChannel] = SchedSecondCbit.Data;     // Backup the current value
        SchedSecondCbit.Bits.dis_srx_mr4 = 1;
        SchedSecondCbit.Bits.dis_SRX_MRS_MR4 = 1;
        MrcWriteCR (MrcData, Offset, SchedSecondCbit.Data);

        Offset = OFFSET_CALC_MC_CH(MC0_CH0_CR_DDR_MR_PARAMS_REG, MC1_CH0_CR_DDR_MR_PARAMS_REG, Controller, MC0_CH1_CR_DDR_MR_PARAMS_REG, IpChannel);
        DdrMrParams.Data = MrcReadCR (MrcData, Offset);
        MrParams[Controller][IpChannel] = DdrMrParams.Data;               // Backup the current value
        DdrMrParams.Bits.MR4_PERIOD = 0;
        DdrMrParams.Bits.DDR4_TS_readout_en = 0;
        MrcWriteCR (MrcData, Offset, DdrMrParams.Data);
      } // Channel
    } // Controller
  } // MemInSr

  // Set the MC to ECC mode for all channels if needed.
  if (Outputs->EccSupport) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        if (!MrcChannelExist (MrcData, Controller, Channel)) {
          continue;
        }
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ECC support\n");
        GetSetVal = emBothActive;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccEccMode, WriteNoCache | PrintValue, &GetSetVal);
      }
    }
  }

  IntOutputs->CpgcModeLocked = FALSE; // Unlocking CPGC mode
  MrcSetNormalMode (MrcData, TRUE);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "CPGC Mode Unlocked\n");

  Flag = FALSE;
  // Poll until STALL_DRAIN_STRUCT.sr_state becomes zero (DDR is not in self-refresh)
  Timeout = MrcCall->MrcGetCpuTime () + MRC_WAIT_TIMEOUT; // 10 seconds timeout
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    Flag = FALSE;
    if (MrcControllerExist (MrcData, Controller)) {
      Offset = OFFSET_CALC_CH (MC0_STALL_DRAIN_REG, MC1_STALL_DRAIN_REG, Controller);
      do {
        StallDrain.Data = MrcReadCR (MrcData, Offset);
        Flag            = (StallDrain.Bits.sr_state == 1);
        if (Inputs->SimicsFlag == 1) {
          Flag = FALSE;
        }
      } while (Flag && (MrcCall->MrcGetCpuTime () < Timeout));
    }
  }

  if (Flag) {
    return mrcFail;
  }

  // Issue ZQ on both channels
  MrcIssueZQ (MrcData, MRC_ZQ_INIT);

  if (SaGvAndSelfRefresh) {
    // Program DRAM MRs to match the High point
    MrcProgramMrsFsm (MrcData);
  }

  // Restore MR4 settings
  if (MemInSr) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (MrcData->Outputs.Lpddr, Channel)) {
          continue;
        }
        IpChannel = LP_IP_CH (MrcData->Outputs.Lpddr, Channel);
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SCHED_SECOND_CBIT_REG, MC1_CH0_CR_SCHED_SECOND_CBIT_REG, Controller, MC0_CH1_CR_SCHED_SECOND_CBIT_REG, IpChannel);
        MrcWriteCR (MrcData, Offset, SecondCbitKeep[Controller][IpChannel]);

        Offset = OFFSET_CALC_MC_CH(MC0_CH0_CR_DDR_MR_PARAMS_REG, MC1_CH0_CR_DDR_MR_PARAMS_REG, Controller, MC0_CH1_CR_DDR_MR_PARAMS_REG, IpChannel);
        MrcWriteCR (MrcData, Offset, MrParams[Controller][IpChannel]);
      } // Channel
    } // Controller
  } // MemInSr

  // Ensure that pure_srx must be cleared so for FSM's to work.
  GetSetVal = 0;
  MrcGetSetMc (MrcData, MAX_CONTROLLER, GsmMccPureSrx, WriteNoCache, &GetSetVal);

  return mrcSuccess;
}

/**
  Clear Delta DQS before switching SA GV point

  @param[in] MrcData - include all the MRC general data.
void
MrcClearDeltaDqs (
  IN     MrcParameters *const MrcData
  )
{
  const MrcInput                         *Inputs;
  const MRC_FUNCTION                     *MrcCall;
  MrcOutput                              *Outputs;
  MrcDebug                               *Debug;
  UINT32                                 Offset;
  UINT32                                 Timeout;
  UINT8                                  Rank;
  BOOLEAN                                Busy;
  MCMISCS_DELTADQSCOMMON0_STRUCT         DeltaDqsCommon0;
  DDRDATA0CH0_CR_DELTADQSRANK0_STRUCT    DeltaDqsRank;
  DDRSCRAM_CR_DDRMISCCONTROL1_STRUCT     DdrMiscControl1;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  MrcCall = Inputs->Call.Func;

  Offset = MCMISCS_DELTADQSCOMMON0_REG;
  DeltaDqsCommon0.Data = MrcReadCR (MrcData, Offset);
  if (DeltaDqsCommon0.Bits.Lp4DeltaDQSTrainMode == 1) {
    Timeout = (UINT32) MrcCall->MrcGetCpuTime () + 10000; // 10 seconds timeout
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Clear Lp4DeltaDQSTrainMode\n");
    DeltaDqsCommon0.Bits.Lp4DeltaDQSTrainMode = 0;
    MrcWriteCR (MrcData, Offset, DeltaDqsCommon0.Data);
#ifdef CTE_FLAG
    MrcWait (MrcData, 25 * MRC_TIMER_1NS);
#else
    MrcWait (MrcData, 5 * MRC_TIMER_1US);
#endif
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Clear DeltaDQS registers\n");
    for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
      Offset = DDRDATA_CR_DELTADQSRANK0_REG +
               ((DDRDATA_CR_DELTADQSRANK1_REG - DDRDATA_CR_DELTADQSRANK0_REG) * Rank);
      if (Rank == 3) {
        Offset += (DDRDATA_CR_DELTADQSRANK1_REG - DDRDATA_CR_DELTADQSRANK0_REG);
      }
      DeltaDqsRank.Data = 0;
      MrcWriteCR (MrcData, Offset, DeltaDqsRank.Data);
    } // for Rank
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Force DeltaDQS update\n");
    Offset = DDRSCRAM_CR_DDRMISCCONTROL1_REG;
    DdrMiscControl1.Data = MrcReadCR (MrcData, Offset);
    DdrMiscControl1.Bits.ForceDeltaDQSUpdate = 1;
    MrcWriteCR (MrcData, Offset, DdrMiscControl1.Data);
    // Wait for DeltaDQS Update to complete
    // Poll on register
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Waiting for DeltaDQS Update to complete\n");
    do {
      DdrMiscControl1.Data = MrcReadCR (MrcData, Offset);
      Busy = (DdrMiscControl1.Bits.ForceDeltaDQSUpdate == 1);
    } while (Busy && ((UINT32) MrcCall->MrcGetCpuTime () < Timeout));
    if (Busy) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s DeltaDQS Update did not to complete\n", gErrString);
    }
  }
}
**/
MrcStatus
MrcEarlyOverrides (
  IN  MrcParameters *const  MrcData
  )
{
  const MRC_FUNCTION *MrcCall;
  MrcInput           *Inputs;
  MrcDebug           *Debug;
  UINT32             Data32;
  TrainingStepsEn    *TrainingEnables;
  TrainingStepsEn2   *TrainingEnables2;

  Inputs  = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;
  Debug   = &MrcData->Outputs.Debug;

  TrainingEnables  = &Inputs->TrainingEnables;
  TrainingEnables2 = &Inputs->TrainingEnables2;

  // Detect if we are running under Simics
  Data32 = MrcCall->MrcMmioRead32 (Inputs->PciEBaseAddress + 0xFC);
  if ((Data32 & 0xFF) == 0x04) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Simics detected (0x%08X)\n", Data32);
    Inputs->SimicsFlag = 1;
    if (Data32 & MRC_BIT16) {  // Disable most of the MRC logging
      Debug->Level = MSG_LEVEL_TIME;
    }
    // Most of the MRC training steps won't run under Simics, so only enable the required steps here
    MrcCall->MrcSetMem ((UINT8 *) TrainingEnables,  sizeof (TrainingStepsEn),  0);
    MrcCall->MrcSetMem ((UINT8 *) TrainingEnables2, sizeof (TrainingStepsEn2), 0);
  }

  return mrcSuccess;
}

/**
  This function will override MRC Inputs based on current safe configuration.
  Called if MrcSafeConfig is TRUE.
  These overrides don't depend on DDR type because we don't know it yet.
  Overrides that depend on DDR type will be done during SPD Processing in MrcMcCapabilityPreSpd() below in this file.

  @param[in]  MrcData - Pointer to global MRC data.

  @retval - mrcSuccess
**/
MrcStatus
MrcSafeMode (
  IN  MrcParameters *const  MrcData
  )
{
  MrcInput *Inputs;

  Inputs  = &MrcData->Inputs;

  Inputs->LpDqsOscEn = 0;
  Inputs->PowerDownMode     = 0;
  Inputs->WeaklockEn        = 0;
  Inputs->ScramblerSupport  = 0;
  Inputs->TatDelta          = 10;
  // We also disable periodic temperature reads in DDR_MR_PARAMS - see ChannelAddressDecodeConfiguration()
  // Done per DDR type in MrcMcCapabilityPreSpd() below in this file
  Inputs->TrainingEnables2.TXTCO      = 0;
  Inputs->TrainingEnables2.CLKTCO     = 0;
  Inputs->TrainingEnables2.CMDSR      = 0;
  Inputs->TrainingEnables2.CMDDSEQ    = 0;
  Inputs->TrainingEnables2.DIMMODTCA  = 0;
  Inputs->TrainingEnables2.TXTCODQS   = 0;
  Inputs->TrainingEnables2.CMDDRUD    = 0;
  Inputs->TrainingEnables2.VCCDLLBP   = 0;
  Inputs->TrainingEnables2.PVTTDNLP   = 0;
  Inputs->TrainingEnables2.RDVREFDC   = 0;
  Inputs->TrainingEnables2.VDDQT      = 0;
  Inputs->TrainingEnables.RDODTT      = 0;
  Inputs->TrainingEnables.WRSRT       = 0;
  Inputs->TrainingEnables.WRDSEQT     = 0;
  Inputs->TrainingEnables.RDEQT       = 0;
  Inputs->TrainingEnables.RDAPT       = 0;
  Inputs->TrainingEnables.RTL         = 0;
  Inputs->TrainingEnables.TAT         = 0;
  Inputs->TrainingEnables.MEMTST      = 0;
  Inputs->TrainingEnables.ALIASCHK    = 0;
  Inputs->TrainingEnables.RMC         = 0;
  Inputs->TrainingEnables.WRDSUDT     = 0;
  Inputs->TrainingEnables.ERDMPRTC2D  = 0;
  Inputs->TrainingEnables.EWRTC2D     = 0;
  Inputs->TrainingEnables.ERDTC2D     = 0;
  Inputs->TrainingEnables.DIMMODTT    = 0;
  Inputs->TrainingEnables.DIMMRONT    = 0;
  Inputs->TrainingEnables2.DCC        = 0;

  return mrcSuccess;
}

/**
  Program Row Hammer mitigation if enabled

  @param[in] MrcData - The MRC general data.

  @retval Returns MrcStatus
**/
MrcStatus
MrcRhPrevention (
  IN MrcParameters *const MrcData
  )
{
  const MrcInput     *Inputs;
  MrcDebug           *Debug;
  MrcOutput          *Outputs;
  MrcStatus          Status;
  MrcStatus          DimmStatus;
  UINT32             Controller;
  UINT32             Channel;
  UINT32             IpChannel;
  UINT8              Dimm;
  UINT32             Offset;
  BOOLEAN            Lpddr;
  MC0_CH0_CR_MCMNTS_SPARE_STRUCT              McmntsSpare;

  Inputs            = &MrcData->Inputs;
  Outputs           = &MrcData->Outputs;
  Debug             = &Outputs->Debug;
  Status            = mrcSuccess;
  Lpddr             = Outputs->Lpddr;

  if (!Inputs->RhPrevention) {
    return Status;
  }

  // Search for any RH free DIMMs and RH untested DIMMs per channel
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (MrcChannelExist (MrcData, Controller, Channel)) {
        for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
          DimmStatus = IsDimmPresent (MrcData, 0, Controller, Channel, Dimm);
          if (DimmStatus == mrcSuccess) {
            IpChannel = LP_IP_CH (Lpddr, Channel);
            Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_MCMNTS_SPARE_REG, MC1_CH0_CR_MCMNTS_SPARE_REG, Controller, MC0_CH1_CR_MCMNTS_SPARE_REG, IpChannel);
            McmntsSpare.Data = MrcReadCR (MrcData, Offset);
            switch(Inputs->RhRefreshSolution){
                case Refresh1x:
                    McmntsSpare.Bits.ForceX2Ref = 0;  // force 1X refresh
                    McmntsSpare.Bits.ForceX4Ref = 0;
                    McmntsSpare.Bits.ForceX8Ref = 0;
                    McmntsSpare.Bits.DisLowRefRate = 1;
                    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " M%dC%d:1x Refresh on\n", Controller, Channel);
                break;
                case Refresh2x:
                    McmntsSpare.Bits.ForceX2Ref = 1;  // force 2X refresh
                    McmntsSpare.Bits.ForceX4Ref = 0;
                    McmntsSpare.Bits.ForceX8Ref = 0;
                    McmntsSpare.Bits.DisLowRefRate = 0;
                    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " M%dC%d:2x Refresh on\n", Controller, Channel);
                break;
                case Refresh4x:
                    McmntsSpare.Bits.ForceX2Ref = 0;
                    McmntsSpare.Bits.ForceX4Ref = 1;  // force 4X refresh
                    McmntsSpare.Bits.ForceX8Ref = 0;
                    McmntsSpare.Bits.DisLowRefRate = 0;
                    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " M%dC%d:4x Refresh on\n", Controller, Channel);
                break;
                case RefreshNORMAL:
                    McmntsSpare.Bits.ForceX2Ref = 0;  // force Normal refresh
                    McmntsSpare.Bits.DisLowRefRate = 0;
                    McmntsSpare.Bits.ForceX4Ref = 0;
                    McmntsSpare.Bits.ForceX8Ref = 0;
                    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " M%dC%d:NORAML Refresh on\n", Controller, Channel);
                break;
                default:
                    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " M%dC%d: Inputs->RhSolution is not  supported! q\n", Controller, Channel);
                break;
            }
            MrcWriteCR (MrcData, Offset, McmntsSpare.Data);
            break;
          }  // IsDimmPresent
        }  // for Dimm
      }  // If Channel exists
    }  // for Channel
  }  // for Controler
  return Status;
}

/**
  SA GV flow for the cold boot

  @param[in] MrcData - include all the MRC general data.

  @retval mrcStatus if succeeded.
**/
MrcStatus
MrcSaGvSwitch (
  IN     MrcParameters *const MrcData
  )
{
  const MrcInput      *Inputs;
  MrcDebug            *Debug;
  const MRC_FUNCTION  *MrcCall;
  MrcIntOutput        *MrcIntData;
  MrcOutput           *Outputs;
  MrcSaveData         *SaveData;
  MrcStatus           Status;
  INT64               GetSetVal;
  UINT64              Timeout;
  UINT32              FreqIndex;
  BOOLEAN             Busy;
  MrcSaGvPoint        SaGvPointDelta;
  MrcSaGvPoint        RunSaGvPoint;

  Inputs   = &MrcData->Inputs;
  Outputs  = &MrcData->Outputs;
  SaveData = &MrcData->Save.Data;
  MrcCall  = Inputs->Call.Func;
  Debug    = &Outputs->Debug;
  Status   = mrcSuccess;
  MrcIntData = ((MrcIntOutput *) (MrcData->IntOutputs.Internal));

  SaGvPointDelta = 1;
  if ((Inputs->SaGv == MrcSaGvEnabled) && (MrcIntData->SaGvPoint == SaveData->SaGvLast)) {
    SaGvPointDelta = MrcSaGvPointMax - SaveData->SaGvLast;
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Last SAGV point %d detected\n", SaveData->SaGvLast);
  }

  for (RunSaGvPoint = MrcIntData->SaGvPoint; RunSaGvPoint < (MrcIntData->SaGvPoint + SaGvPointDelta); RunSaGvPoint++) {
    if (SaveData->DdrType == MRC_DDR_TYPE_LPDDR5) {
      GetSetVal = 1;
      MrcGetSetNoScope (MrcData, GsmIocDisableTxDqs, WriteCached, &GetSetVal);
      MrcGetSetChStrb (MrcData, MAX_CONTROLLER, MAX_CHANNEL, MAX_SDRAM_IN_DIMM, GsmIocDataDisableTxDqs, WriteCached, &GetSetVal);
    }

    // At this point the MC is in Normal mode with Refreshes enabled
    Timeout = MrcCall->MrcGetCpuTime () + MRC_WAIT_TIMEOUT; // 10 seconds timeout

    // Save the current point
    GetSetVal = 1;
    FreqIndex = RunSaGvPoint;
    MrcGetSetMcFreqIndex (MrcData, CONTROLLER_0, FreqIndex, GsmMccSaveFreqPoint, WriteNoCache, &GetSetVal);
    // Poll for acknowledgment
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Waiting for SAGV %d point save acknowledge\n", FreqIndex);
    do {
      MrcGetSetMcFreqIndex (MrcData, CONTROLLER_0, FreqIndex, GsmMccSaveFreqPoint, ReadNoCache, &GetSetVal);
      Busy = (GetSetVal == 1);
    } while (Busy && (MrcCall->MrcGetCpuTime () < Timeout));

    if (Busy) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,
      "%s,%s\n",gErrString, gTimeout);
      return mrcDeviceBusy;
    }
  }

  return Status;
}

/**
  SA GV flow for the Fixed mode.

  @param[in] MrcData  - include all the MRC general data.
  @param[in] SaGvMode - The SAGV mode to be fixed to.

  @retval mrcStatus if succeeded.
**/
MrcStatus
MrcSetSaGvFixed (
  IN  MrcParameters *const MrcData,
  IN  MrcSaGv              SaGvMode
  )
{
  const MrcInput      *Inputs;
  MrcDebug            *Debug;
  const MRC_FUNCTION  *MrcCall;
  MrcOutput           *Outputs;
  MrcStatus           Status;
  UINT32              Data32;
  UINT32              MailboxStatus;

  Inputs      = &MrcData->Inputs;
  Outputs     = &MrcData->Outputs;
  MrcCall     = Inputs->Call.Func;
  Debug       = &Outputs->Debug;
  Status      = mrcSuccess;


  // Set the fixed point via CPU Mailbox
  // Assumption here that MrcSaGv values for FixedLow, FixedMed,
  // and FixedHigh match the CPU_MAILBOX command encoding.
  Data32 = SaGvMode;
  MrcCall->MrcCpuMailboxWrite (MAILBOX_TYPE_PCODE, CPU_MAILBOX_CMD_SAGV_SET_POLICY, Data32, &MailboxStatus);
  MRC_DEBUG_MSG (
    Debug,
    MSG_LEVEL_NOTE,
    "CPU_MAILBOX_CMD_SAGV_SET_POLICY %s. MailboxStatus = %Xh\n",
    (MailboxStatus == PCODE_MAILBOX_CC_SUCCESS) ? "success" : "failed",
    MailboxStatus
    );

  return Status;
}

/**
  Energy Performance Gain.

  @param[in]  MrcData - Pointer to the MRC global data structure

  @retval - Status.
**/
MrcStatus
MrcEnergyPerfGain (
  IN MrcParameters *const MrcData
  )
{
  MrcStatus           Status;
  //const MrcInput      *Inputs;
  //MrcIntOutput        *MrcIntData;
  //MrcCpuModel         CpuModel;
  /*
  UINT32              MailboxStatus;
  UINT8               Index;
  UINT16              MilliWatt[2];
  UINT16              Data[2];
  */

  //Inputs   = &MrcData->Inputs;
  //MrcIntData  = ((MrcIntOutput *) (MrcData->IntOutputs.Internal));

  //CpuModel    = Inputs->CpuModel;

  Status  = mrcSuccess;

  //if ((Inputs->SaGv != MrcSaGvEnabled) || (MrcIntData->SaGvPoint == MrcSaGvPointHigh)) {
    /*
    // If enabled, set up EPG.
    if (Inputs->EpgEnable == 1) {
      for (Index = 0; Index < 2; Index++) {
        // Calculate the 3 parameters (mW):  (Idd3x * Vdd * number of DIMMs present in the system) / 1000.
        MilliWatt[Index] = (UINT16) ((((Index == 0) ? (Inputs->Idd3n) : (Inputs->Idd3p))
            * (Outputs->VddVoltage[Inputs->MemoryProfile]) * (Outputs->Controller[0].Channel[0].DimmCount
            + Outputs->Controller[0].Channel[1].DimmCount)) / 1000);
        // Convert to fixed point 8.8 value.  Integer8.8 = (milliwatts / 1000) * 2^8
        Data[Index] = MilliWatt[Index] * 256 / 1000;
        // Write to mailbox register.
        if (MrcCall->MrcCpuMailboxWrite != NULL) {
          MrcCall->MrcCpuMailboxWrite (MAILBOX_TYPE_PCODE,
            ((Index == 0) ? SET_EPG_BIOS_POWER_OVERHEAD_0_CMD : SET_EPG_BIOS_POWER_OVERHEAD_1_CMD),
            Data[Index], &MailboxStatus);
          MRC_DEBUG_MSG (
            Debug,
            MSG_LEVEL_NOTE,
            "SET_EPG_BIOS_POWER_OVERHEAD_%d_CMD %s. Value = %08Xh. MailboxStatus = %Xh\n",
            Index,
            (MailboxStatus == PCODE_MAILBOX_CC_SUCCESS) ? "success" : "failed",
            Data[Index],
            MailboxStatus);
        }  // Write to mailbox register.
      }  // for loop
    }  // EpgEnable
    */
  //}
  return Status;
}

/**
  this function is the last function that call from the MRC core.
    the function set DISB and set the MRC_Done.

  @param[in] MrcData - include all the MRC general data.

  @retval Always returns mrcSuccess.
**/
MrcStatus
MrcDone (
  IN     MrcParameters *const MrcData
  )
{
  const MrcInput      *Inputs;
  const MRC_FUNCTION  *MrcCall;
  MrcDebug            *Debug;
  MrcSaGv             SaGv;
  INT64               GetSetVal;
  UINT64              Timeout;
  UINT32              Controller;
  BOOLEAN             Flag;
  M_COMP_PCU_STRUCT   MCompPcu;
  UINT64                            BootGuardOperationMode;
  MC0_IBECC_DEBUG_PG_WAC_STRUCT     DebugPgWac;
  MC0_IBECC_DEBUG_PG_CP_STRUCT      DebugPgCp;
  UINT32                            Offset;
  UINT32                            HFSTS6;

  Inputs  = &MrcData->Inputs;
  Debug   = &MrcData->Outputs.Debug;
  MrcCall = Inputs->Call.Func;
  SaGv    = Inputs->SaGv;

  //if SAGV mode is fixed to one mode
  if ((SaGv != MrcSaGvDisabled) && (SaGv != MrcSaGvEnabled)) {
    MrcSetSaGvFixed (MrcData, SaGv);
  }

  GetSetVal = 1;
  MrcGetSetMc (MrcData, MAX_CONTROLLER, GsmMccEnableRefresh, WriteNoCache, &GetSetVal);

  // Enable Periodic Comp with periodic interval = 10uS*2^COMP_INT
  MCompPcu.Data = 0;
  MCompPcu.Bits.COMP_INTERVAL = COMP_INT;
  MrcWriteCR (MrcData, M_COMP_PCU_REG, MCompPcu.Data);

  // lock the MC and memory map registers.
  McRegistersLock (MrcData);

  MrcGetSetMc (MrcData, CONTROLLER_0, GsmMccMrcDone, WriteNoCache, &GetSetVal);

  // Wait for mc_init_done_ack
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Waiting for mc_init_done Acknowledge\n");

  Timeout = MrcCall->MrcGetCpuTime () + MRC_WAIT_TIMEOUT; // 10 seconds timeout
  do {
    Flag = 0;
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        MrcGetSetMc (MrcData, Controller, GsmMccMcInitDoneAck, ReadNoCache, &GetSetVal);
      }
    }
    Flag |= (GetSetVal == 0);
  } while (Flag && (MrcCall->MrcGetCpuTime () < Timeout));
  if (Flag) {
    return mrcFail;
  }

  BootGuardOperationMode = 0;
  HFSTS6 = 0;
  DebugPgCp.Data = 0;
  DebugPgWac.Data = 0;
  if ((Inputs->Ibecc == TRUE) && ((Inputs->IbeccOperationMode == 0) || (Inputs->IbeccOperationMode == 2)) && (Inputs->IbeccErrorInj == TRUE)) {
    // Check 'Bootguard Profile 4 or 5' is not running
    BootGuardOperationMode = MrcCall->MrcReadMsr64 (MSR_BOOT_GUARD_SACM_INFO) & (B_BOOT_GUARD_SACM_INFO_MEASURED_BOOT | B_BOOT_GUARD_SACM_INFO_VERIFIED_BOOT);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IBECC: Error Injection BootGuardOperationMode    = 0x%llx\n", BootGuardOperationMode);

    // Check 'End Of Manufacturing Field Programmable Fuses (FPF) SoC Configuration Lock' is not set
    Offset = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 22, 0, 0x6C);
    HFSTS6 = MrcCall->MrcMmioRead32 (Offset);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IBECC: Error Injection HFSTS6 & MRC_BIT30        = 0x%x\n", HFSTS6 & MRC_BIT30);

    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        // Poll IBECC_DEBUG_PG_CP register to check if BIT4 is set by pcode
        Offset = OFFSET_CALC_CH (MC0_IBECC_DEBUG_PG_CP_REG, MC1_IBECC_DEBUG_PG_CP_REG, Controller);
        Timeout = MrcCall->MrcGetCpuTime () + 1000;  // 1 sec timeout
        do {
          DebugPgCp.Data = MrcReadCR (MrcData, Offset);
        } while ((!((DebugPgCp.Data & MRC_BIT4) == MRC_BIT4)) && (MrcCall->MrcGetCpuTime () < Timeout));
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IBECC: Error Injection DebugPgCp.Data & MRC_BIT4 = 0x%x\n", DebugPgCp.Data & MRC_BIT4);

        if (((DebugPgCp.Data & MRC_BIT4) == MRC_BIT4) && (BootGuardOperationMode == 0) && ((HFSTS6 & MRC_BIT30) == 0)) {
          Offset = OFFSET_CALC_CH (MC0_IBECC_DEBUG_PG_WAC_REG, MC1_IBECC_DEBUG_PG_WAC_REG, Controller);
          DebugPgWac.Data = MrcReadCR64 (MrcData, Offset);
          DebugPgWac.Bits.SAI_MASKLow |= 0x1;
          MrcWriteCR64 (MrcData, Offset, DebugPgWac.Data);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IBECC: !!! WARNING !!! Error Injection is allowed\n");
        } else {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IBECC: Error Injection is not allowed\n");
        }
      }
    } // for Controller
  }

//  MrcWriteCR64 (MrcData, SSKPD_PCU_REG, 1); // We use this register to indicate "MRC done"


  return mrcSuccess;
}

/**
  Enables IBECC if supported

  @param[in] *MrcData - Pointer to the MRC Debug structure.

  @retval Returns mrcSuccess if the Ibecc is enabled
**/
MrcStatus
MrcIbecc (
  IN MrcParameters *MrcData
  )
{
  MrcDebug                  *Debug;
  const MrcInput            *Inputs;
  MrcOutput                 *Outputs;
  MrcMemoryMap              *MemoryMap;
  UINT32                    Offset;
  UINT8                     Controller;
  UINT8                     IbeccRegion;
  UINT8                     TotalMc;
  MC0_IBECC_CONTROL_STRUCT              IbeccControl;
  MC0_IBECC_ACTIVATE_STRUCT             IbeccActivate;
  MC0_IBECC_ECC_STORAGE_ADDR_STRUCT     EccStorage;
  MC0_IBECC_PROTECT_ADDR_RANGE_0_STRUCT IbeccAddressRange;

  Inputs    = &MrcData->Inputs;
  Outputs   = &MrcData->Outputs;
  Debug     = &Outputs->Debug;
  MemoryMap = &Outputs->MemoryMapData;
  TotalMc   = 0;

  if ((Inputs->Ibecc == TRUE)) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        TotalMc++;
      }
    }
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "TotalMc: %d\n", TotalMc);

    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        Offset = OFFSET_CALC_CH (MC0_IBECC_CONTROL_REG, MC1_IBECC_CONTROL_REG, Controller);
        IbeccControl.Data = MrcReadCR (MrcData, Offset);
        IbeccControl.Bits.RSB_ENABLE = 1;
        IbeccControl.Bits.OPERATION_MODE = Inputs->IbeccOperationMode;
        MrcWriteCR (MrcData, Offset, IbeccControl.Data);
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MC%d:\n", Controller);
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IbeccControl OPERATION_MODE: %d\n", IbeccControl.Bits.OPERATION_MODE);
        if ((Inputs->IbeccOperationMode == 0) || (Inputs->IbeccOperationMode == 2)) {
          // Specifies the Address Space that is reserved to store ECC data for all protected ranges
          Offset = OFFSET_CALC_CH (MC0_IBECC_ECC_STORAGE_ADDR_REG, MC1_IBECC_ECC_STORAGE_ADDR_REG, Controller);
          EccStorage.Data = MrcReadCR (MrcData, Offset);
          // TomMinusMe correspond to address bits 38:20 (Bits 19:0 are assumed to be 0), EccStorage.ADDRESS correspond to adderss bits 38:24 (Bits 23:0 are assumed to be 0)
          if (TotalMc) {
            EccStorage.Bits.ADDRESS = (MemoryMap->TomMinusMe/TotalMc) >> (24 - 20);
          }
          MrcWriteCR (MrcData, Offset, EccStorage.Data);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "EccStorage ADDRESS: 0x%x\n", EccStorage.Bits.ADDRESS);
        }
        if (Inputs->IbeccOperationMode == 0) {
          for (IbeccRegion = 0; IbeccRegion < MAX_IBECC_REGIONS; IbeccRegion++) {
            if (Inputs->IbeccProtectedRegionEnable[IbeccRegion] == 1) {
              Offset = OFFSET_CALC_CH (MC0_IBECC_PROTECT_ADDR_RANGE_0_REG, MC1_IBECC_PROTECT_ADDR_RANGE_0_REG, Controller);
              Offset += ((MC0_IBECC_PROTECT_ADDR_RANGE_1_REG - MC0_IBECC_PROTECT_ADDR_RANGE_0_REG) * IbeccRegion);
              IbeccAddressRange.Data = MrcReadCR(MrcData, Offset);
              IbeccAddressRange.Bits.BASE = (UINT32) Inputs->IbeccProtectedRegionBase[IbeccRegion];
              IbeccAddressRange.Bits.MASK = (UINT32) Inputs->IbeccProtectedRegionMask[IbeccRegion];
              IbeccAddressRange.Bits.RANGE_EN = 0x1;
              MrcWriteCR (MrcData, Offset, IbeccAddressRange.Data);
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Protected Region %d%: BASE = 0x%x, MASK = 0x%x\n", IbeccRegion, IbeccAddressRange.Bits.BASE, IbeccAddressRange.Bits.MASK);
            }
          }
        }

        Offset = OFFSET_CALC_CH (MC0_IBECC_ACTIVATE_REG, MC1_IBECC_ACTIVATE_REG, Controller);
        IbeccActivate.Data = MrcReadCR (MrcData, Offset);
        IbeccActivate.Bits.IBECC_EN = 1;
        MrcWriteCR (MrcData, Offset, IbeccActivate.Data);
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IbeccActivate IBECC_EN: %d\n", IbeccActivate.Bits.IBECC_EN);
      }
    } // Controller
  }

  return mrcSuccess;
}

/**
  Configure Parity Registers
  Trigger Memory Subsystem MBIST if in CPU BIOS Diagnostic Mode

  @param[in] *MrcData - Pointer to the MRC Debug structure.

  @retval Always returns mrcSuccess.
**/
MrcStatus
MrcMemSSFusa (
  IN MrcParameters *MrcData
)
{
  const MRC_FUNCTION        *MrcCall;
  const MrcInput            *Inputs;
  MrcOutput                 *Outputs;
  MrcDebug                  *Debug;
  UINT32                    Controller;
  UINT32                    Channel;
  UINT32                    Offset;
  UINT8                     Index;
  UINT32                    SubCh;
  UINT32                    McCh;
  UINT64                    Timeout;
  MC0_CH0_CR_WDB_MBIST_0_STRUCT MbistReg;
  MC0_IBECC_PARITY_CONTROL_STRUCT       IbeccParity;
  CMI_PARITY_CONTROL_STRUCT             CmiParity;
  MC0_PARITY_CONTROL_STRUCT             McParity;
#ifdef MRC_DEBUG_PRINT
  const char  *Header[] = {"WDB", "RDB"};
#endif

  MrcCall = MrcData->Inputs.Call.Func;
  Outputs = &MrcData->Outputs;
  Inputs = &MrcData->Inputs;
  Debug = &Outputs->Debug;

  if ((MrcCall->MrcReadMsr64 (MSR_CORE_CAPABILITIES) & B_MSR_CORE_CAPABILITIES_FUSA_SUPPORTED) == 0) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Non-FUSA SKU.\n");
  } else if (Inputs->McParity) {
    Offset = CMI_PARITY_CONTROL_REG;
    CmiParity.Data = MrcReadCR (MrcData, Offset);
    CmiParity.Bits.PARITY_EN = 1;
    MrcWriteCR (MrcData, Offset, CmiParity.Data);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "CmiParity PARITY_EN: %d\n", CmiParity.Bits.PARITY_EN);

    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        Offset = OFFSET_CALC_CH (MC0_PARITY_CONTROL_REG, MC1_PARITY_CONTROL_REG, Controller);
        McParity.Data = MrcReadCR (MrcData, Offset);
        McParity.Bits.PARITY_EN = 1;
        MrcWriteCR (MrcData, Offset, McParity.Data);
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%dParity PARITY_EN: %d\n", Controller, McParity.Bits.PARITY_EN);
        if (Inputs->IbeccParity) {
          Offset = OFFSET_CALC_CH (MC0_IBECC_PARITY_CONTROL_REG, MC1_IBECC_PARITY_CONTROL_REG, Controller);
          IbeccParity.Data = MrcReadCR (MrcData, Offset);
          IbeccParity.Bits.PARITY_EN = 1;
          MrcWriteCR (MrcData, Offset, IbeccParity.Data);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Ibecc%dParity PARITY_EN: %d\n", Controller, IbeccParity.Bits.PARITY_EN);
        }
      }
    }
  }

  if (Inputs->MemSSFusa) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
          SubCh = Channel % 2;
          McCh = Channel / 2;

          // RDB MBIST
          if (SubCh == 0) {
            Offset = OFFSET_CALC_MC_CH (
              MC0_CH0_CR_RDB_MBIST_REG,
              MC1_CH0_CR_RDB_MBIST_REG, Controller,
              MC0_CH1_CR_RDB_MBIST_REG, McCh);

            MbistReg.Data = MrcReadCR (MrcData, Offset);
            MbistReg.Bits.RUN_BUSY = 1;
            MrcWriteCR (MrcData, Offset, MbistReg.Data);

            // Polling Register
            Timeout = MrcCall->MrcGetCpuTime () + 1000;  // 1 sec timeout
            do {
              MbistReg.Data = MrcReadCR (MrcData, Offset);
            } while ((MbistReg.Bits.RUN_BUSY == 1) && (MrcCall->MrcGetCpuTime () < Timeout));

            MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Mc%d.Ch%d MBIST RDB: \nRUN_BUSY: %x\nComplete: %x\nPASS: %x\n",
              Controller, McCh, MbistReg.Bits.RUN_BUSY, MbistReg.Bits.Complete, MbistReg.Bits.PASS);
          }

          // WDB MBIST
          Offset = OFFSET_CALC3 (
            MC0_CH0_CR_WDB_MBIST_0_REG,
            MC1_CH0_CR_WDB_MBIST_0_REG, Controller,
            MC0_CH1_CR_WDB_MBIST_0_REG, McCh,
            MC0_CH0_CR_WDB_MBIST_1_REG, SubCh);

          MbistReg.Data = MrcReadCR (MrcData, Offset);
          MbistReg.Bits.RUN_BUSY = 1;
          MrcWriteCR (MrcData, Offset, MbistReg.Data);

          // Polling Register
          Timeout = MrcCall->MrcGetCpuTime () + 1000;  // 1 sec timeout
          do {
            MbistReg.Data = MrcReadCR (MrcData, Offset);
          } while ((MbistReg.Bits.RUN_BUSY == 1) && (MrcCall->MrcGetCpuTime () < Timeout));

          MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Mc%d.Ch%d.SubCh%d MBIST WDB: \nRUN_BUSY: %x\nComplete: %x\nPASS: %x\n",
            Controller, McCh, SubCh, MbistReg.Bits.RUN_BUSY, MbistReg.Bits.Complete, MbistReg.Bits.PASS);
        } // Channel

        // IBECC MBIST
        if (Inputs->Ibecc) {
          for (Index = 0; Index < 2; Index++) {
            Offset = OFFSET_CALC_CH (
              MC0_IBECC_MBIST_POST_CTRL_WDB_REG,
              MC1_IBECC_MBIST_POST_CTRL_WDB_REG, Controller);
            Offset += (MC0_IBECC_MBIST_POST_CTRL_RDB_REG - MC0_IBECC_MBIST_POST_CTRL_WDB_REG) * Index;
            MbistReg.Data = MrcReadCR (MrcData, Offset);
            MbistReg.Bits.RUN_BUSY = 1;
            MrcWriteCR (MrcData, Offset, MbistReg.Data);

            // Polling Register
            Timeout = MrcCall->MrcGetCpuTime () + 1000;  // 1 sec timeout
            do {
              MbistReg.Data = MrcReadCR (MrcData, Offset);
            } while ((MbistReg.Bits.RUN_BUSY == 1) && (MrcCall->MrcGetCpuTime () < Timeout));

            MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "MC%d IBECC MBIST %s: \nRUN_BUSY: %x\nComplete: %x\nPASS: %x\n",
              Controller, Header[Index], MbistReg.Bits.RUN_BUSY, MbistReg.Bits.Complete, MbistReg.Bits.PASS);
          }
        }
      }
    } // Controller
  }
  return mrcSuccess;
}

/**
  Enable Mem-SS Parity if in CPU BIOS Diagnostic Mode

  @param[in] *MrcData - Pointer to the MRC Debug structure.

  @retval Always returns mrcSuccess.
**/
MrcStatus
MrcCheckTheChecker (
  IN MrcParameters *MrcData
)
{
  MrcDebug                  *Debug;
  const MrcInput            *Inputs;
  MrcOutput                 *Outputs;
  UINT32                    Offset;
  UINT8                     Controller;
  CMI_PARITY_CONTROL_STRUCT             CmiParity;
  MC0_PARITY_CONTROL_STRUCT             McParity;
  MC0_IBECC_PARITY_CONTROL_STRUCT       IbeccParity;
  UINT32                                FusaMcaReporting;

  Inputs = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug = &Outputs->Debug;

  if (Inputs->MemSSFusa) {
    Offset = R_SA_IOP_FUSA_MCA_REPORTING_EN_0_0_0_MCHBAR_IMPH;
    FusaMcaReporting = MrcReadCR (MrcData, Offset);
    FusaMcaReporting |= MRC_BIT0;
    MrcWriteCR (MrcData, Offset, FusaMcaReporting);

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Enable CMI Parity\n");
    Offset = CMI_PARITY_CONTROL_REG;
    CmiParity.Data = MrcReadCR (MrcData, Offset);
    CmiParity.Bits.PARITY_EN = 1;
    CmiParity.Bits.ADDR_PARITY_GEN_MASK = 0xFF;
    CmiParity.Bits.ADDR_PARITY_CHK_MASK = 0xFF;
    CmiParity.Bits.DIS_PARITY_LOG = 0;
    CmiParity.Bits.DIS_PARITY_PCH_EVENT = 0;
    MrcWriteCR (MrcData, Offset, CmiParity.Data);
    CmiParity.Data = MrcReadCR (MrcData, Offset);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "CmiParity PARITY_EN: %d\n", CmiParity.Bits.PARITY_EN);

    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Enable MC%d Parity\n", Controller);
        Offset = OFFSET_CALC_CH (MC0_PARITY_CONTROL_REG, MC1_PARITY_CONTROL_REG, Controller);
        McParity.Data = MrcReadCR (MrcData, Offset);
        McParity.Bits.PARITY_EN = 1;
        McParity.Bits.RDATA_PARITY_EN = 1;
        McParity.Bits.WDATA_PARITY_EN = 3;
        McParity.Bits.WBE_PARITY_EN = 1;
        McParity.Bits.ADDR_PARITY_EN = 1;
        McParity.Bits.DIS_PARITY_LOG = 0;
        McParity.Bits.DIS_PARITY_PCH_EVENT = 0;
        MrcWriteCR (MrcData, Offset, McParity.Data);
        McParity.Data = MrcReadCR (MrcData, Offset);
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%dParity PARITY_EN: %d\n", Controller, McParity.Bits.PARITY_EN);

        if ((Inputs->Ibecc == TRUE)) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Enable IBECC%d Parity\n", Controller);
          Offset = OFFSET_CALC_CH (MC0_IBECC_PARITY_CONTROL_REG, MC1_IBECC_PARITY_CONTROL_REG, Controller);
          IbeccParity.Data = MrcReadCR (MrcData, Offset);
          IbeccParity.Bits.PARITY_EN = 1;
          IbeccParity.Bits.ADDR_PARITY_GEN_EN = 1;
          IbeccParity.Bits.WDATA_PARITY_GEN_EN = 1;
          IbeccParity.Bits.WBE_PARITY_GEN_EN = 1;
          IbeccParity.Bits.WDATA_PARITY_CHK_EN = 1;
          IbeccParity.Bits.WBE_PARITY_CHK_EN = 1;
          IbeccParity.Bits.RDATA_PARITY_CHK_EN = 1;
          IbeccParity.Bits.DIS_PARITY_LOG = 0;
          IbeccParity.Bits.DIS_PARITY_PCH_EVENT = 0;
          MrcWriteCR (MrcData, Offset, IbeccParity.Data);
          IbeccParity.Data = MrcReadCR (MrcData, Offset);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Ibecc%dParity PARITY_EN: %d\n", Controller, IbeccParity.Bits.PARITY_EN);
        }
      }
    }
  }
  return mrcSuccess;
}

/**
  Print the MRC version to the MRC output device.

  @param[in] Debug   - Pointer to the MRC Debug structure.
  @param[in] Version - The MRC version.

  @retval Nothing.
**/
void
MrcVersionPrint (
  IN MrcParameters     *MrcData,
  IN const MrcVersion  *Version
  )
{
#ifdef MRC_DEBUG_PRINT
  MrcDebug *Debug;

  Debug    = &MrcData->Outputs.Debug;
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "*********************************************************************\n");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "** Copyright (c) 2011- 2020 Intel Corporation. All rights reserved. **\n");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "** Tigerlake memory detection and initialization code.             **\n");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "** Major version number is:   %2u                                   **\n", Version->Major);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "** Minor version number is:   %2u                                   **\n", Version->Minor);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "** Rev version number is:     %2u                                   **\n", Version->Rev);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "** Build number is:           %2u                                   **\n", Version->Build);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "*********************************************************************\n");
#endif
  return;
}

/**
  This function return the MRC version.

  @param[in] MrcData - Include all MRC global data.
  @param[out] Version - Location to store the MRC version.

  @retval Nothing.
**/
void
MrcVersionGet (
  IN  const MrcParameters *const MrcData,
  OUT MrcVersion *const Version
  )
{
  const MrcInput     *Inputs;
  const MRC_FUNCTION *MrcCall;

  if (Version != NULL) {
    Inputs  = &MrcData->Inputs;
    MrcCall = Inputs->Call.Func;
    MrcCall->MrcCopyMem ((UINT8 *) Version, (UINT8 *) &cVersion.Version, sizeof (MrcVersion));
  }
}

/**
  This function set the MRC vertion to MCDECS_SPARE register.
  The function need to be call by the wrapper after MrcStartMemoryConfiguration function where the MC CLK enable.
  The function write:
  Major number to bits 16-23
  Minor number to bits 8-15
  Build number to bits 0 - 7

  @param[in] MrcData - Include all MRC global data.

  @retval Nothing.
**/
MrcStatus
MrcSetMrcVersion (
  IN     MrcParameters *const MrcData
  )
{
  MrcVersion const         *Version;
  MC0_MRC_REVISION_STRUCT  MrcRevision;

  Version = &MrcData->Outputs.Version;
  MrcRevision.Data = (((UINT32) Version->Major) << 24) |
                     (((UINT32) Version->Minor) << 16) |
                     (((UINT32) Version->Rev)   << 8)  |
                     (((UINT32) Version->Build));

  MrcWriteCR (MrcData, MC0_MRC_REVISION_REG, MrcRevision.Data);
  return mrcSuccess;
}

/**
  This function locks the memory controller and memory map registers.

  @param[in] MrcData - Include all MRC global data.

  @retval Nothing.
**/
void
McRegistersLock (
  IN     MrcParameters *const MrcData
  )
{
  const MrcInput                                 *Inputs;
  const MRC_FUNCTION                             *MrcCall;
  MrcDebug                                       *Debug;
  UINT32                                         Offset;
  UINT32                                         PciEBaseAddress;
  DPR_0_0_0_PCI_STRUCT                           Dpr;

  Debug   = &MrcData->Outputs.Debug;
  Inputs  = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;
  PciEBaseAddress = Inputs->PciEBaseAddress;

  // Lock PRMRR.  Convert from MB to Address.
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MrcSetLockPrmrr: 0x%x\n", MrcCall->MrcSetLockPrmrr);
  MrcCall->MrcSetLockPrmrr (MrcCall->MrcLeftShift64 (MrcData->Outputs.MemoryMapData.PrmrrBase, 20), Inputs->PrmrrSize << 20);
  // Lock TME.
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MrcTmeInit: 0x%x\n", MrcCall->MrcTmeInit);
  MrcCall->MrcTmeInit (Inputs->TmeEnable, Inputs->TmeExcludeBase, Inputs->TmeExcludeSize);

  // Lock DPR register
  Offset        = PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, DPR_0_0_0_PCI_REG);
  Dpr.Data      = MrcCall->MrcMmioRead32 (Offset);
  Dpr.Bits.LOCK = 1;
  MrcCall->MrcMmioWrite32 (Offset, Dpr.Data);

  // Lock the HostBridge memory map registers.
  MrcCall->MrcHostBridgeMemoryMapLock();

  // Lock the Ia/Gt exclusion
  MrcCall->MrcSetIaGtImrExclusionLock ();

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nMemory map registers are locked\n");

  return;
}

/**
  This function returns the recommended MRC boot mode.

  @param[in] MrcData - The global host structure

  @retval bmWarm if we are in self refresh and the DISB bit is set, otherwise returns bmCold.
**/
MRC_BOOT_MODE
MrcGetBootMode (
  IN MrcParameters * const MrcData
  )
{
  MRC_BOOT_MODE BootMode;
  MrcInput     *Inputs;
  MRC_FUNCTION *MrcCall;
  UINT32       RegisterVal32;

  Inputs    = &MrcData->Inputs;
  MrcCall   = Inputs->Call.Func;

//@todo ICL PCH may have changed this
  RegisterVal32 = MrcCall->MrcMmioRead32((UINTN)PCH_PWRM_BASE_ADDRESS + R_PCH_PWRM_GEN_PMCON_A);
  if (((RegisterVal32 & B_PCH_PWRM_GEN_PMCON_A_MEM_SR_MRC) != 0) && ((RegisterVal32 & B_PCH_PWRM_GEN_PMCON_A_DISB_MRC) != 0))  {
    BootMode = bmWarm;
  } else {
    BootMode = bmCold;
  }

  return BootMode;
}

/**
  This function sets the DISB bit in General PM Configuration.

  @param[in] MrcData - The global host structure

  @retval Nothing.
**/
void
MrcSetDISB (
  IN MrcParameters *const MrcData
  )
{
  MrcInput      *Inputs;
  MRC_FUNCTION  *MrcCall;
  UINT32        RegOffset;
  UINT8         RegisterVal;
  UINT8         Rw1cBits;

  Inputs    = &MrcData->Inputs;
  MrcCall   = Inputs->Call.Func;

  RegOffset = PCH_PWRM_BASE_ADDRESS + R_PCH_PWRM_GEN_PMCON_A;
  // The bits we care about are between Bit 16-23.  There are many RW/1C bits which we would like to avoid.
  // Thus we will read/write a UINT8 at the register offset +2 Bytes.
  RegOffset += 2;

  RegisterVal = MrcCall->MrcMmioRead8 (RegOffset);

  // Bit 23 is DISB.  So we want to set this.  Bit 23 of the register is bit 7 at RegOffset+2
  RegisterVal |=  MRC_BIT7;

  // Bit 18 and Bit 16 are RW/1C.  So we will set these bits to 0 before writing the register.
  // Bit 18 is Bit 2 of the Byte.
  // Bit 16 is Bit 0 of the Byte.
  Rw1cBits = MRC_BIT0 | MRC_BIT2;
  // Invert the mask so RW/1C bits are 0 and the rest are 1's.  Then AND this with the value to be written.
  Rw1cBits = ~Rw1cBits;
  RegisterVal &= Rw1cBits;

  MrcCall->MrcMmioWrite8 (RegOffset, RegisterVal);
}

/**
  This function resets the DISB bit in General PM Configuration.

  @param[in] MrcData - The global host structure

  @retval Nothing.
**/
void
MrcResetDISB (
  IN MrcParameters *const MrcData
  )
{
  MrcInput      *Inputs;
  MRC_FUNCTION  *MrcCall;
  UINT32        RegOffset;
  UINT8         RegisterVal;
  UINT8         Rw1cBits;

  Inputs    = &MrcData->Inputs;
  MrcCall   = Inputs->Call.Func;

  RegOffset = PCH_PWRM_BASE_ADDRESS + R_PCH_PWRM_GEN_PMCON_A;
  // The bits we care about are between Bit 16-23.  There are many RW/1C bits which we would like to avoid.
  // Thus we will read/write a UINT8 at the register offset +2 Bytes.
  RegOffset += 2;

  RegisterVal = MrcCall->MrcMmioRead8 (RegOffset);

  // Bit 18 and Bit 16 are RW/1C.  So we will set these bits to 0 before writing the register.
  // Bit 18 is Bit 2 of the Byte.
  // Bit 16 is Bit 0 of the Byte.
  Rw1cBits = MRC_BIT0 | MRC_BIT2;
  // Bit 23 is DISB.  So we want to clear this.  Bit 23 of the register is bit 7 at RegOffset+2
  Rw1cBits |=  MRC_BIT7;
  // Invert the mask so RW/1C bits and DISB are 0 and the rest are 1's.  Then AND this with the value to be written.
  Rw1cBits = ~Rw1cBits;

  RegisterVal &= Rw1cBits;

  MrcCall->MrcMmioWrite8 (RegOffset, RegisterVal);
}

/**
  This function reads the CAPID0 register and sets the memory controller's capability.

  @param[in, out] MrcData - All the MRC global data.

  @retval Returns mrcSuccess if the memory controller's capability has been determined, otherwise returns mrcFail.
**/
MrcStatus
MrcMcCapability (
  IN OUT MrcParameters *const MrcData
  )
{
  MrcInput                  *Inputs;
  MrcDebug                  *Debug;
  const MRC_FUNCTION        *MrcCall;
  MrcSaveData               *Save;
  MrcOutput                 *Outputs;
  MrcControllerOut          *ControllerOut;
  MrcChannelOut             *ChannelOut;
  MrcDimmOut                *DimmOut;
  MrcDdrType                DdrType;
  MrcProfile                Profile;
  UINT8                     MaxChannel;
  UINT32                    DimmCount;
  UINT32                    Max;
  UINT32                    Size;
  UINT32                    ChannelNum;
  UINT32                    DimmNum;
  UINT32                    ChDimmCount;
  UINT32                    Offset;
  UINT16                    NModeMinimum;
  UINT8                     Controller;
  UINT8                     Channel;
  UINT8                     Dimm;
  BOOLEAN                   Cmd2N;
  BOOLEAN                   UlxUlt;
  BOOLEAN                   Lpddr4;
  BOOLEAN                   Lpddr5;
  BOOLEAN                   Ddr4;
  BOOLEAN                   Ddr5;
  BOOLEAN                   EccSupport;
  BOOLEAN                   IgnoreNonEccDimm;
  const char                *StrDdrType;
  CAPID0_A_0_0_0_PCI_STRUCT Capid0A;
  CAPID0_B_0_0_0_PCI_STRUCT Capid0B;
  CAPID0_C_0_0_0_PCI_STRUCT Capid0C;
  CAPID0_E_0_0_0_PCI_STRUCT Capid0E;
  DEVEN_0_0_0_PCI_STRUCT    Deven;

  Inputs      = &MrcData->Inputs;
  MrcCall     = Inputs->Call.Func;
  Outputs     = &MrcData->Outputs;
  Save        = &MrcData->Save.Data;
  Debug       = &Outputs->Debug;
  ChDimmCount = MAX_DIMMS_IN_CHANNEL;
  Profile     = Inputs->MemoryProfile;
  DdrType     = Outputs->DdrType;
  UlxUlt      = (Inputs->UlxUlt);
  MaxChannel  = Outputs->MaxChannels;
  Ddr4        = (DdrType == MRC_DDR_TYPE_DDR4);
  Ddr5        = (DdrType == MRC_DDR_TYPE_DDR5);
  Lpddr4      = (DdrType == MRC_DDR_TYPE_LPDDR4);
  Lpddr5      = (DdrType == MRC_DDR_TYPE_LPDDR5);

  // Obtain the capabilities of the memory controller.
  Offset       = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_A_0_0_0_PCI_REG);
  Capid0A.Data = MrcCall->MrcMmioRead32 (Offset);

  Offset       = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_B_0_0_0_PCI_REG);
  Capid0B.Data = MrcCall->MrcMmioRead32 (Offset);

  Offset       = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_C_0_0_0_PCI_REG);
  Capid0C.Data = MrcCall->MrcMmioRead32 (Offset);

  Offset       = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_E_0_0_0_PCI_REG);
  Capid0E.Data = MrcCall->MrcMmioRead32 (Offset);

  Save->McCapId.A = Capid0A.Data;
  Save->McCapId.B = Capid0B.Data;
  Save->McCapId.C = Capid0C.Data;
  Save->McCapId.E = Capid0E.Data;

  Offset     = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, DEVEN_0_0_0_PCI_REG);
  Deven.Data = MrcCall->MrcMmioRead32 (Offset);

  // Check that current DDR type is allowed on this CPU
  StrDdrType = NULL;
  if (Lpddr4 && (Capid0C.Bits.LPDDR4_EN == 0)) {
    StrDdrType = gDdrTypeStr[MRC_DDR_TYPE_LPDDR4];
  } else if (Lpddr5 && (Capid0E.Bits.LPDDR5_EN == 0)) {
    StrDdrType = gDdrTypeStr[MRC_DDR_TYPE_LPDDR5];
  } else if (Ddr4 && (Capid0C.Bits.DDR4_EN == 0)) {
    StrDdrType = gDdrTypeStr[MRC_DDR_TYPE_DDR4];
  } else if (Ddr5 && (Capid0E.Bits.DDR5_EN == 0)) {
    StrDdrType = gDdrTypeStr[MRC_DDR_TYPE_DDR5];
  }

  if (StrDdrType != NULL) {
    // MRC detected a memory technology and CAPID value shows the memory tech is not supported by this CPU.
    // e.g. LPDDR4 memory detected but CPU only supports DDR4.
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "ERROR: %s is not supported on this CPU\n", StrDdrType);
    return mrcDimmNotSupport;
  }

  // Determine Vccddq Limit
  Outputs->VccddqLimit = (UINT16) Capid0E.Bits.VDDQ_VOLTAGE_MAX;
  if (Inputs->SimicsFlag == 1) {
    Outputs->VccddqLimit = 1200 / 5;
  }

  if (!(Lpddr4 || Lpddr5 || Ddr4 || Ddr5)) {
    // MRC detected memory technology besides what is supported by CPU.
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "ERROR: CPU only supports %s or %s or %s or %s; none of which has been detected!\n",
      gDdrTypeStr[MRC_DDR_TYPE_LPDDR4], gDdrTypeStr[MRC_DDR_TYPE_LPDDR5], gDdrTypeStr[MRC_DDR_TYPE_DDR4], gDdrTypeStr[MRC_DDR_TYPE_DDR5]);
    return mrcDimmNotSupport;
  }

  // Determine if the internal graphics engine is supported.
  if ((Capid0A.Bits.IGD == 0) && (Deven.Bits.D2EN > 0)) {
    Outputs->GraphicsStolenSize = Inputs->GraphicsStolenSize;
    Outputs->GraphicsGttSize    = Inputs->GraphicsGttSize;
    Outputs->GtPsmiRegionSize   = Inputs->GtPsmiRegionSize;
  } else {
    Outputs->GraphicsStolenSize = 0;
    Outputs->GraphicsGttSize    = 0;
    Outputs->GtPsmiRegionSize   = 0;
  }

  MRC_DEBUG_MSG (
    Debug,
    MSG_LEVEL_NOTE,
    "Memory allocated for IGD = %uMB and for GTT = %uMB.\n",
    Outputs->GraphicsStolenSize,
    Outputs->GraphicsGttSize
    );

  // Determine the maximum size of memory per channel, based on CAPID
  switch (Capid0A.Bits.DDRSZ) {
    case tcs64GB:
      Outputs->MrcTotalChannelLimit = (64 * 1024);
      break;

    case tcs8GB:
      Outputs->MrcTotalChannelLimit = (8 * 1024);
      break;

    case tcs4GB:
      Outputs->MrcTotalChannelLimit = (4 * 1024);
      break;

    case tcs2GB:
    default:
      Outputs->MrcTotalChannelLimit = (2 * 1024);
      break;
  }

  MRC_DEBUG_MSG (
    Debug,
    MSG_LEVEL_NOTE,
    "Maximum size of memory allowed on a channel = %uMB.\n",
    Outputs->MrcTotalChannelLimit
    );

  // Determine how many dimms are supported per channel on this memory controller,
  // based on fuse and how many channels have DIMMs installed.
  DimmCount     = (Capid0A.Bits.DDPCD == 0) ? MAX_DIMMS_IN_CHANNEL : 1;

  if ((Inputs->Force1Dpc == TRUE) || UlxUlt) {
    // Only 1DPC is supported on ULX / ULT platform
    DimmCount = 1;
  }

  MRC_DEBUG_MSG (
    Debug,
    MSG_LEVEL_NOTE,
    "Number of channels supported = %u\nNumber of DIMMs per channel supported = %u\n",
    MaxChannel,
    DimmCount
    );

  // Determine the minimum NMode supported on this memory controller.
  NModeMinimum = (Capid0A.Bits.D1NM == 0) ? 1 : 2;

  // Determine the ECC capability of the memory controller.
  IgnoreNonEccDimm = (Capid0A.Bits.FDEE == 0) ? FALSE : TRUE;

  // Set EccSupport flag to TRUE if we must NOT ignore ECC DIMMs
  if (IgnoreNonEccDimm == TRUE) {
    Outputs->EccSupport = TRUE;
    EccSupport = TRUE; // FDEE has presedence over ECCDIS
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ALL DIMMs MUST be ECC capable\n");
  } else {
    EccSupport = ((Capid0A.Bits.ECCDIS > 0) || (Outputs->EccSupport == FALSE)) ? FALSE : TRUE;
  }
  // Now copy ECC and NMode information to the channel and DIMM results.
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (MrcControllerExist (MrcData, Controller)) {
      ControllerOut = &Outputs->Controller[Controller];
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        if (MrcChannelExist (MrcData, Controller, Channel)) {
          ChannelOut = &ControllerOut->Channel[Channel];
          Cmd2N = (NModeMinimum == 2);
          if ((Inputs->MemoryProfile == STD_PROFILE) && !Outputs->Gear2) {
            // Okay to use Outputs->Frequency here as we don't have frequency switching in DDR4,
            // and LPDDR4 doesn't support stretched commands.
            if ((Ddr4 && (Outputs->Frequency > f2133)) ||
                (Ddr4 && !UlxUlt && (Outputs->Frequency >= f1333))
               ) {
              Cmd2N = TRUE;
            }
          }
          if (Cmd2N) {
            ChannelOut->Timing[Profile].NMode = MAX (2, ChannelOut->Timing[Profile].NMode);
          }
          for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
            DimmOut = &ChannelOut->Dimm[Dimm];
            if (DimmOut->Status == DIMM_PRESENT) {
              DimmOut->Timing[Profile].NMode = ChannelOut->Timing[Profile].NMode;
              MRC_DEBUG_MSG (
                Debug,
                MSG_LEVEL_NOTE,
                "  %s %u/%u/%u NMode = %u\n",
                CcdString,
                Controller,
                Channel,
                Dimm,
                DimmOut->Timing[Profile].NMode
              );
              if (EccSupport == TRUE) {
                if (DimmOut->EccSupport == FALSE) {
                  if (IgnoreNonEccDimm == TRUE) {
                    DimmOut->Status = DIMM_DISABLED;
                    MRC_DEBUG_MSG (
                      Debug,
                      MSG_LEVEL_NOTE,
                      "  %s %u/%u/%u Disabling non-ECC capable DIMM\n",
                      CcdString,
                      Controller,
                      Channel,
                      Dimm
                    );
                  } else {
                    Outputs->EccSupport = FALSE; // Final ECCSupport must be disabled if one DIMM is NOT capable
                  }
                }
              } else {
                DimmOut->EccSupport = FALSE;
                Outputs->EccSupport = FALSE; // Final ECCSupport must be disabled if ECCDIS is set
              }
            }
          }
        }
      }
    }
  }

  // Make sure we have the same NMode limit on both channels
  Cmd2N = FALSE;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerOut = &Outputs->Controller[Controller];
    for (Channel = 0; Channel < MaxChannel; Channel++) {
      if (ControllerOut->Channel[Channel].Timing[Profile].NMode == 2) {
        Cmd2N = TRUE;
        break;
      }
    }
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      ControllerOut->Channel[Channel].Timing[Profile].NMode = (Cmd2N) ? 2 : 1;
    }
  }

  // Update Final SdramCount
  // SdramCount = Number of bytes lanes per channel
  // DDR4  x64 bit bus / x8 bits per bytelane = 8 bytelanes
  // DDR5  x32 bit bus / x8 bits per bytelane = 4 bytelanes
  // LPDDR x16 bit bus / x8 bits per bytelane = 2 bytelanes
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (MrcControllerExist (MrcData, Controller)) {
      ControllerOut = &Outputs->Controller[Controller];
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        ChannelOut = &ControllerOut->Channel[Channel];
        if (MrcChannelExist (MrcData, Controller, Channel)) {
          for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
            DimmOut = &ChannelOut->Dimm[Dimm];
            if (DimmOut->Status == DIMM_PRESENT) {
              Outputs->SdramCount = (DimmOut->PrimaryBusWidth / 8);
              break;
            }
          }
        }
      }
    }
  }
  if (Outputs->EccSupport == TRUE) {
    Outputs->SdramCount++;
  }

  // Determine the size of memory in each channel.
  // Also determine the channel with the largest amount.
  Max = ChannelNum = Outputs->MemoryMapData.TotalPhysicalMemorySize = 0;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (MrcControllerExist (MrcData, Controller)) {
      ControllerOut = &Outputs->Controller[Controller];
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        ChannelOut = &ControllerOut->Channel[Channel];
        Size        = 0;
        if (MrcChannelExist (MrcData, Controller, Channel)) {
          for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
            DimmOut = &ChannelOut->Dimm[Dimm];
            if (DimmOut->Status == DIMM_PRESENT) {
              Size += DimmOut->DimmCapacity;
            }
          }
          ChannelOut->Capacity = Size;
          if (Size > Max) {
            Max         = Size;
            ChannelNum  = Channel;
            ChDimmCount = ChannelOut->DimmCount;
          } else if ((Size == Max) && (DimmCount == 1)) {
            // Choose channel with least amount of DIMMs if 2DPC is disabled
            if (ChannelOut->DimmCount < ChDimmCount) {
              ChDimmCount = ChannelOut->DimmCount;
              ChannelNum  = Channel;
            }
          }
        } // ChannelExist

        Outputs->MemoryMapData.TotalPhysicalMemorySize += ChannelOut->Capacity;
        // Program ValidByteMask here
        ChannelOut->ValidByteMask = (1 << Outputs->SdramCount) - 1;
      }
    }
  }

  if (DimmCount == 1) {
    // Determine which DIMMs are supported on this memory controller.
    // If fused for one DIMM per channel, we pick the DIMM in a channel with the most memory.
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        ControllerOut = &Outputs->Controller[Controller];
        for (Channel = 0; Channel < MaxChannel; Channel++) {
          ChannelOut = &ControllerOut->Channel[Channel];
          Max                   = Size = DimmNum = 0;
          if (ChannelOut->Status == CHANNEL_PRESENT) {
            for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
              DimmOut = &ChannelOut->Dimm[Dimm];
              if (DimmOut->Status == DIMM_PRESENT) {
                Size = DimmOut->DimmCapacity;
                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "C%uD%uDimmCapacity = 0x%x\n", Channel, Dimm, DimmOut->DimmCapacity);
                if (Size > Max) {
                  Max     = Size;
                  DimmNum = Dimm;
                }
              }
            }

            for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
              DimmOut = &ChannelOut->Dimm[Dimm];
              if ((DimmOut->Status == DIMM_PRESENT) && (Dimm != DimmNum)) {
                DimmOut->Status = DIMM_DISABLED;
              }
            }

            MRC_DEBUG_MSG (
              Debug,
              MSG_LEVEL_NOTE,
              "Controller configured to one DIMM per channel, we've selected channel %u, Dimm %u.\n",
              Channel,
              DimmNum
              );
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ValidRankBitMask = 0x%x\n", ChannelOut->ValidRankBitMask);
          }
        }
      }
    }
  }

  Inputs->Ibecc = (Inputs->Ibecc == TRUE) && (Capid0E.Bits.IBECC_DIS == 0) && (!Ddr5);

  return mrcSuccess;
}

/**
  This function reads the CAPID0 register and sets the following values
  according to memory controller's capability and user input:
    Outputs->RefClk
    Outputs->FreqMax
    Outputs->Capable100
    Outputs->MemoryClockMax

  @param[in, out] MrcData - All the MRC global data.

  @retval Always returns mrcSuccess.
**/
MrcStatus
MrcMcCapabilityPreSpd (
  IN OUT MrcParameters *const MrcData
  )
{
  const MrcInput                *Inputs;
  const MRC_FUNCTION            *MrcCall;
  MrcDebug                      *Debug;
  MrcOutput                     *Outputs;
  MrcIntOutput                  *IntOutputs;
  MrcFrequency                  FreqMax;
  MrcFrequency                  FreqMaxAtGear1;
  MrcRefClkSelect               RefClk;
  MrcClockRatio                 MaxRatio;
  MrcClockRatio                 MaxRatioAtGear1;
  MrcDdrType                    DdrType;
  BOOLEAN                       RefClk100En;
  UINT32                        MaxFreqCap;
  UINT32                        MaxFreqCapAtGear1;
  UINT32                        Offset;
  UINT32                        Divisor;
  UINT32                        MaxFreq;
  UINT32                        MaxFreqAtGear1;
  BOOLEAN                       Lpddr;
  BOOLEAN                       Lpddr5;
  BOOLEAN                       OverclockCapable;
  BOOLEAN                       MrcSafe;
  CAPID0_A_0_0_0_PCI_STRUCT     Capid0A;
  CAPID0_B_0_0_0_PCI_STRUCT     Capid0B;
  CAPID0_C_0_0_0_PCI_STRUCT     Capid0C;
  CAPID0_E_0_0_0_PCI_STRUCT     Capid0E;

  IntOutputs = ((MrcIntOutput *) (MrcData->IntOutputs.Internal));
  Inputs     = &MrcData->Inputs;
  MrcCall    = Inputs->Call.Func;
  Outputs    = &MrcData->Outputs;
  Debug      = &Outputs->Debug;
  DdrType    = Outputs->DdrType;
  Lpddr5     = (DdrType == MRC_DDR_TYPE_LPDDR5);
  Lpddr      = Outputs->Lpddr;
  MrcSafe    = (Inputs->MrcSafeConfig == 1);

  // Obtain the capabilities of the memory controller.
  Offset       = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_A_0_0_0_PCI_REG);
  Capid0A.Data = MrcCall->MrcMmioRead32 (Offset);

  Offset       = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_B_0_0_0_PCI_REG);
  Capid0B.Data = MrcCall->MrcMmioRead32 (Offset);

  Offset       = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_C_0_0_0_PCI_REG);
  Capid0C.Data = MrcCall->MrcMmioRead32 (Offset);

  Offset       = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_E_0_0_0_PCI_REG);
  Capid0E.Data = MrcCall->MrcMmioRead32 (Offset);

  MRC_DEBUG_MSG (
    Debug,
    MSG_LEVEL_NOTE,
    "CAPID0_A: %08Xh\nCAPID0_B: %08Xh\nCAPID0_C: %08Xh\nCAPID0_E: %08Xh\n",
    Capid0A.Data,
    Capid0B.Data,
    Capid0C.Data,
    Capid0E.Data
    );

  // Determine the maximum memory frequency supported and the memory reference clock.
  switch (DdrType) {
    case MRC_DDR_TYPE_LPDDR5:
      MaxFreqCap = Capid0E.Bits.MAX_DATA_RATE_LPDDR5;
      break;

    case MRC_DDR_TYPE_LPDDR4:
      MaxFreqCap = Capid0C.Bits.MAX_DATA_RATE_LPDDR4;
      break;

    case MRC_DDR_TYPE_DDR5:
      MaxFreqCap = Capid0E.Bits.MAX_DATA_RATE_DDR5;
      break;

    default:
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Invalid DDR Type detected. Using Type DDR4\n");
      /*FALLTHROUGH*/
    case MRC_DDR_TYPE_DDR4:
      MaxFreqCap = Capid0C.Bits.MAX_DATA_RATE_DDR4;
      break;
  }

  MaxFreqCapAtGear1 = Capid0C.Bits.Max_Data_Rate_At_GEAR1;
  MaxFreq = MaxFreqCap * 266666;
  MaxFreq = UDIVIDEROUND (MaxFreq, 1000);
  MaxFreqAtGear1 = MaxFreqCapAtGear1 * 266666;
  MaxFreqAtGear1 = UDIVIDEROUND (MaxFreqAtGear1, 1000);

  // Print DMFC decoding. 0 means Unlimited
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DMFC: %u\n", MaxFreq);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Max_Data_Rate_At_GEAR1: %u\n", MaxFreqAtGear1);

  OverclockCapable = ((Capid0A.Bits.DDR_OVERCLOCK > 0) ? TRUE : FALSE) && Outputs->OcSupport;
  RefClk100En      = (BOOLEAN) Capid0B.Bits.PLL_REF100_CFG;
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR_OVERCLOCK: %d, PLL_REF100_CFG: %d\n", OverclockCapable, RefClk100En);

  // Determine correct RefClk
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MrcMcCapabilityPreSpd Inputs->RefClk = %d\n", Inputs->RefClk);
  RefClk  = Inputs->RefClk;
  if (!RefClk100En) {
    RefClk = MRC_REF_CLOCK_133;
    if (Lpddr5) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "LPDDR5 uses RefClk100 but it is disabled\n");
      return mrcFail;
    }
  } else {
    Outputs->Capable100 = TRUE;
    if (Lpddr5) {
      // Force to RefClk100
      RefClk = MRC_REF_CLOCK_100;
    } else if (OverclockCapable && (Inputs->MemoryProfile == STD_PROFILE)) {
      // If we are using standard memory profile, DIMMS should run at RefClk 133.
      //RefClk = MRC_REF_CLOCK_133;  remove this for setting RefClk in menu when STD_PROFILE is used.
    }
    // Otherwise, we keep what was requested via the input parameter
  }
  Outputs->RefClk = RefClk;
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MrcMcCapabilityPreSpd Outputs->RefClk = %d\n", Outputs->RefClk);
  // Now use the RefClk to determine the Max Ratio/Freq
  // Start by using FreqMax to determine what is the max frequency is based on the RefClk we found.
  // If OverclockCapable is set, this will be our limit.
  if (OverclockCapable) {
    FreqMax = FreqMaxAtGear1 = (RefClk == MRC_REF_CLOCK_100) ? MAX_FREQ_OC_100 : MAX_FREQ_OC_133;
  } else {
    FreqMax = MaxFreq;
    FreqMaxAtGear1 = MaxFreqAtGear1;
  }
  Outputs->FreqMax = ((Inputs->FreqMax > fNoInit) && (Inputs->FreqMax < fInvalid)) ? Inputs->FreqMax : FreqMax;

  if ((Capid0C.Bits.SPARE_15 == 0) && (Inputs->A0) && (Inputs->FreqMax == fNoInit)) {
    Outputs->FreqMax = f2133;
  }

  if ((MrcSafe || Lpddr) && (Inputs->FreqMax == fNoInit)) {
    switch (Outputs->DdrType) {
      case MRC_DDR_TYPE_DDR4:
        if (Inputs->SimicsFlag == 1) {
          Outputs->FreqMax = f1600;
        } else {
          if (MrcSafe) {
            Outputs->FreqMax = f2133;
          }
        }
        break;
      case MRC_DDR_TYPE_LPDDR4:
        if (Inputs->SimicsFlag == 1) {
          Outputs->FreqMax = f1600;
        }
        break;
      case MRC_DDR_TYPE_LPDDR5:
        Outputs->FreqMax = f4800;
        break;
      case MRC_DDR_TYPE_DDR5:
        Outputs->FreqMax = f3200;
      default:
        break;
    }
  }

  if (!OverclockCapable) {
    // Use the ratio limit from CAPID to determine the MaxFreq
    MaxRatio = (MrcClockRatio) ((MaxFreqCap == 0) ? CAPID0_C_0_0_0_PCI_MAX_DATA_RATE_DDR4_MAX : MaxFreqCap);
    MaxRatioAtGear1 = (MrcClockRatio) ((MaxFreqCapAtGear1 == 0) ? CAPID0_C_0_0_0_PCI_MAX_DATA_RATE_DDR4_MAX : MaxFreqCapAtGear1);
    // CAPID is using 200/266, while MC_BIOS_REQ is using 100/133, hence double the CAPID value
    MaxRatio *= 2;
    MaxRatioAtGear1 *= 2;
    // CAPID is fused base off of 133 ref clk.  So first we will calculate the frequency max, then we will limit
    // it to 100 RefClk if it is selected.  This is done below because we need to know the Gear ratio as well.
    FreqMax  = MrcRatioToFrequency (MrcData, MaxRatio, MRC_REF_CLOCK_133, BCLK_DEFAULT);
    FreqMaxAtGear1  = MrcRatioToFrequency (MrcData, MaxRatioAtGear1, MRC_REF_CLOCK_133, BCLK_DEFAULT);
  }
  // Now check if the CPU is the limiter of the frequency, and apply that limit over user/DIMM request.
  if (FreqMax < Outputs->FreqMax) {
    Outputs->FreqMax  = FreqMax;
  }

  if (Inputs->SaGv != MrcSaGvDisabled) {
    MrcGetSagvConfig (MrcData, IntOutputs->SaGvPoint, &FreqMax, &Outputs->Gear2);
    Outputs->FreqMax = MIN (FreqMax, Outputs->FreqMax);
  } else {
    // Set Gear by the input parameter if not auto, otherwise default to G1 up to 2133 MHz.
    if (Inputs->GearRatio) {
      Outputs->Gear2 = (Inputs->GearRatio == 2) ? 1 : 0;
    } else {
      // No DIMM is POR below 2133.  Default to G2 based on FreqMax
      Outputs->Gear2 = (Outputs->FreqMax >= 2133) ? 1 : 0;
      if (MrcSafe) {
        Outputs->Gear2 = 0;
      }
    }
  }
  Outputs->HighGear = ((Outputs->Gear2) ? 2 : 1);

  // Apply the CAPID limitation for Gear1
  if (!Outputs->Gear2) {
    Outputs->FreqMax = MIN (Outputs->FreqMax, FreqMaxAtGear1);
  }

  if (Outputs->Gear2) {
    Outputs->Gear2Ever = TRUE;
  }
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "HighGear %d\nGear2Ever %d\n", Outputs->HighGear, Outputs->Gear2Ever);

  if (Inputs->DtHalo && !Outputs->OcSupport && (Outputs->DdrType == MRC_DDR_TYPE_DDR4)
      && !Inputs->OverrideDowngradeForMixedMemory && Outputs->IsMixedMemory) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mixed memory modules, limit max freq to 2933\n");
    Outputs->FreqMax = MIN(Outputs->FreqMax, f2933);
  }

  if (RefClk == MRC_REF_CLOCK_100) {
    // FreqMax at this point is still in terms of the 133.  Convert to to 100
    // If we have a gear ratio enabled, the frequency max has to be a ratio of the Gear ratio.
    // I.E.  If Gear2 FreqMax must be an even ratio of 200/266
    Divisor = (100 * ((Outputs->Gear2) ? 2 : 1));
    Outputs->FreqMax /= Divisor;
    Outputs->FreqMax *= Divisor;
  }
  Outputs->MemoryClockMax = ConvertFreq2Clock (MrcData, Outputs->FreqMax);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Outputs->MemoryClockMax: %u, Outputs->FreqMax : %u, Gear%d\n", Outputs->MemoryClockMax, Outputs->FreqMax, Outputs->Gear2 ? 2 : 1);

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "The maximum memory frequency allowed is %u, tCK=%ufs\n", Outputs->FreqMax, Outputs->MemoryClockMax);
  MRC_DEBUG_MSG (
    Debug,
    MSG_LEVEL_NOTE,
    "%uMHz reference clock is selected\n",
    (Outputs->RefClk == MRC_REF_CLOCK_133) ? 133 : 100
    );

  return mrcSuccess;
}

/**
  This function reads the input data structure and sets the appropriate overrides in the output structure.

  @param[in, out] MrcData - All the MRC global data.

  @retval Returns mrcSuccess if the timing overrides have been conpleted.
**/
MrcStatus
MrcSetOverrides (
  IN OUT MrcParameters *const MrcData
  )
{
  MrcInput      *Inputs;
  MrcOutput     *Outputs;
  MrcDebug      *Debug;
  const UINT16  *RcompTarget;
  const MrcControllerOut  *ControllerOut;
  const MrcChannelOut     *ChannelOut;
  MrcDdrType    DdrType;
  MrcFrequency  DdrFrequency;
  MrcStatus     Status;
  MrcFrequency  LowFreq;
  UINT32        Controller;
  UINT16        ReqRdOdt;
  UINT16        ValidRdOdt;
  UINT8         Index;
  UINT8         NewMode;
  UINT8         RankMask;
  UINT8         NumRanks;
  UINT8         Channel;
  UINT8         RankMaskCh;
  BOOLEAN       IsDualRank;
  BOOLEAN       lDramDqOdtEn;
  BOOLEAN       UlxUlt;
  BOOLEAN       Lpddr;
  BOOLEAN       Lpddr5;
  BOOLEAN       Ddr4;
  BOOLEAN       Ddr5;
  BOOLEAN       SafeMode;
  BOOLEAN       Is2Dpc;
  Inputs      = &MrcData->Inputs;
  Outputs     = &MrcData->Outputs;
  Debug       = &Outputs->Debug;
  DdrType     = Outputs->DdrType;
  UlxUlt      = (Inputs->UlxUlt);
  RankMask    = Outputs->ValidRankMask;
  Status      = mrcSuccess;
  RcompTarget = NULL;

  Outputs->EccSupport      = Inputs->EccSupport != 0;
  Outputs->VddVoltageDone  = FALSE;
  IsDualRank = FALSE;
  Is2Dpc  = FALSE;
  Lpddr   = Outputs->Lpddr;
  Lpddr5  = (DdrType == MRC_DDR_TYPE_LPDDR5);
  Ddr4    = (DdrType == MRC_DDR_TYPE_DDR4);
  Ddr5    = (DdrType == MRC_DDR_TYPE_DDR5);
  DdrFrequency = Outputs->Frequency;
  SafeMode = (Inputs->SafeMode != 0);
  if (Inputs->DramDqOdt == MrcAuto) {
    switch (DdrType) {
      case MRC_DDR_TYPE_LPDDR4:
        if (DdrFrequency == f1067) {
          lDramDqOdtEn = FALSE;
        } else {
          lDramDqOdtEn = TRUE;
        }
        break;

      case MRC_DDR_TYPE_DDR4:
      case MRC_DDR_TYPE_LPDDR5:
      default:  // For non-supported DRAM types, enable DQ ODT
        lDramDqOdtEn = TRUE;
        break;
    }
  } else {
    lDramDqOdtEn = (Inputs->DramDqOdt == MrcEnable) ? TRUE : FALSE;
  }
  Outputs->DramDqOdtEn  = lDramDqOdtEn;

  // Configure LowFrequency
  switch (DdrType) {
    case MRC_DDR_TYPE_LPDDR5:
      LowFreq = f2200;
      break;

    case MRC_DDR_TYPE_LPDDR4:
      LowFreq = f1067;
      break;

    default:
      LowFreq = fInvalid;
      break;
  }
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "LPDDR Low Frequency: %d\n", LowFreq);
  Outputs->LowFrequency = LowFreq;

  // Configure RxPath
  if ((Inputs->RxMode != 0xFF) && (Inputs->RxMode < MrcRxModeMax)) {
    NewMode = Inputs->RxMode;
  } else {
    switch (DdrType) {
      case MRC_DDR_TYPE_LPDDR4:
        if (Inputs->SimicsFlag == 1) {
          NewMode = MrcRxModeMatchedP;
        } else {
          NewMode = MrcRxModeUnmatchedRxWRload;
        }
        break;

      case MRC_DDR_TYPE_LPDDR5:
        NewMode = MrcRxModeUnmatchedRxWRload;
        break;

      case MRC_DDR_TYPE_DDR4:
      default:
        NewMode = MrcRxModeMatchedN;
        break;
    }
  }
  Outputs->RxMode = NewMode;
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RxMode: %s\nLowFrequency: %u\n", gIoRxModeStr[NewMode], LowFreq);

  // If RcompResistors are not zero, then user is overriding default termination
  if (Inputs->RcompResistor == 0) {
    Inputs->RcompResistor = 100; // All platform designs default to 100 Ohm.
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Updating Rcomp Resistors: %u\n", Inputs->RcompResistor);
  }

  // Determine RcompTargets based on CPU type and DDR Type
  switch (DdrType) {
    case MRC_DDR_TYPE_DDR4:
      RcompTarget = (UlxUlt)? ((Inputs->DdrMemoryDown)? RcompTargetUDdr4_MD : RcompTargetUDdr4 ): RcompTargetHDdr4;
      if (Inputs->P0){
        RcompTarget = RcompTargetHDdr4_P0;
      }
      break;

    case MRC_DDR_TYPE_LPDDR5:
      RcompTarget = RcompTargetLpddr5;
      break;

    case MRC_DDR_TYPE_LPDDR4:
      if (Outputs->Lp4x) {
        RcompTarget = RcompTargetLpddr4x;
      } else {
        RcompTarget = RcompTargetLpddr4;
      }
      break;

    case MRC_DDR_TYPE_DDR5:
      RcompTarget = RcompTargetHDdr5;
      break;

    default:
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s %s: %d\n", gErrString, gUnsupportedTechnology, DdrType);
      Status = mrcFail;
      break;
  }
#ifdef MRC_DEBUG_PRINT
  if ((Inputs->RcompTarget[0] == 0) || (Inputs->RcompTarget[1] == 0) || (Inputs->RcompTarget[2] == 0) ||
      (Inputs->RcompTarget[3] == 0) || (Inputs->RcompTarget[4] == 0)) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Updating Rcomp Targets:\n");
  }
#endif // MRC_DEBUG_PRINT
  for (Index = 0; Index < MAX_RCOMP_TARGETS; Index++) {
    if ((Inputs->RcompTarget[Index] == 0) && (RcompTarget != NULL)) {
      Inputs->RcompTarget[Index] = RcompTarget[Index];
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " RcompTarget[%s]: %u\n", GlobalCompOffsetStr[Index], Inputs->RcompTarget[Index]);
    }
  }

  // Determine the IO ODT Termination mode:
  //  Technology  DT/HALO(2 DPC)  DT/HALO(1 DPC)  ULX/ULT
  //-----------------------------------------------------
  //  LP5           VSS             VSS             VSS
  //  Lp4           VSS             VSS             VSS
  //  Ddr4          VDDq            VTT             VTT
  //  Ddr5          VDDq            VTT            Not supported
  if (Outputs->OdtMode == MrcOdtModeDefault) {
    switch (DdrType) {
      case MRC_DDR_TYPE_DDR4:
      case MRC_DDR_TYPE_DDR5:
        if (UlxUlt) {
          if (DdrType == MRC_DDR_TYPE_DDR4) {
            for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
              for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
                if (MrcChannelExist(MrcData, Controller, Channel)) {
                  RankMaskCh = Outputs->Controller[Controller].Channel[Channel].ValidRankBitMask;
                  IsDualRank |= (((RankMaskCh & 0xC) == 0xC) || ((RankMaskCh & 0x3) == 0x3)) ? TRUE : FALSE;
                }
              }
            }
            Outputs->OdtMode = MrcOdtModeVtt;
            MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "%s:%dxR:%s\n", gDdrTypeStr[Outputs->DdrType], (IsDualRank ? 2 : 1), gIoOdtModeStr[Outputs->OdtMode]);
          } else { // DDR5 unsupported
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s %s: %d\n", gErrString, gUnsupportedTechnology, DdrType);
            Status = mrcFail;
            break;
          }
        } else {
          for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
            ControllerOut = &Outputs->Controller[Controller];
            for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
              ChannelOut = &ControllerOut->Channel[Channel];
              if (MrcChannelExist(MrcData, Controller, Channel)) {
                if (ChannelOut->DimmCount == 2) {
                  Is2Dpc = TRUE;
                }
              }
            }
          }
          // DT/HALO
          if (Is2Dpc || Outputs->OcSupport) {  //2DPC or Overclocking
            Outputs->OdtMode = MrcOdtModeVddq;
          } else {
            Outputs->OdtMode = MrcOdtModeVtt;
          }
        }
        if (Inputs->SafeMode) {
          Outputs->OdtMode = MrcOdtModeVddq;
        }
        break;

      case MRC_DDR_TYPE_LPDDR4:
      case MRC_DDR_TYPE_LPDDR5:
        Outputs->OdtMode = MrcOdtModeVss;
        break;

      default:
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s %s: %d\n", gErrString, gUnsupportedTechnology, DdrType);
        Status = mrcFail;
        break;
    }
  }
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDRIO ODT Mode: %s\n", gIoOdtModeStr[Outputs->OdtMode]);

  // If we are LPDDR4, we need to check that the request CPU ODT matches one of the MR values for SOC_ODT.
  ReqRdOdt  = Inputs->RcompTarget[RdOdt];
  ValidRdOdt = MrcCheckForSocOdtEnc (MrcData, ReqRdOdt);
  if (ValidRdOdt != ReqRdOdt) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_WARNING, "RdOdt target of %d is not supported by the memory.  Updated to %d.  Please Update RcompTarget[RdOdt] to a correct value\n", ReqRdOdt, ValidRdOdt);
    Inputs->RcompTarget[RdOdt] = ValidRdOdt;
  }

  // If we have ECT disabled, set the ECT done flag so Reset Flows will behave normally for LPDDR systems.
  if ((Inputs->TrainingEnables.ECT == 0) || (Inputs->SimicsFlag == 1)) {
    Outputs->LpddrEctDone = TRUE;
  }

  // Assign Vccdq voltage to match DRAM Vddq.
  if (SafeMode) {
    if (Lpddr5) {
      Outputs->VccddqVoltage = VDD_0_80;
    } else {
      Outputs->VccddqVoltage = Outputs->Vdd2Mv;
    }
  } else {
    if (Ddr4) {
      Outputs->VccddqVoltage = VDD_1_20;
    } else if (Ddr5) {
      Outputs->VccddqVoltage = VDD_1_10;
    } else if (Lpddr) {
      if (DdrFrequency < f2667) {
        Outputs->VccddqVoltage = VDD_0_65;
      } else if ((DdrFrequency >= f2667) && (DdrFrequency <= f4267)) {
        Outputs->VccddqVoltage = (UINT32) (((((VDD_0_70 - VDD_0_65) * 100) / (f4267 - f2667)) * DdrFrequency) / 100) + VDDQ_VF_CURVE_LINEAR_POINT_700;
      } else if ((DdrFrequency > f4267) && (DdrFrequency <= f5400)) {
        Outputs->VccddqVoltage = (UINT32) (((((VDD_0_80 - VDD_0_70) * 100) / (f5400 - f4267)) * DdrFrequency) / 100) + VDDQ_VF_CURVE_LINEAR_POINT_800;
      } else {
        if (Lpddr5) {
          NumRanks = MrcCountBitsEqOne (RankMask);
          if (NumRanks > 1) {
            Outputs->VccddqVoltage = VDD_1_00;
          } else {
            Outputs->VccddqVoltage = VDD_0_80;
          }
        } else {
          Outputs->VccddqVoltage = VDD_0_70;
        }
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Set Vddq - Freq=%d out of boundary\n", DdrFrequency);
      }
    } else { //Lpddr
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Set Vddq - Unknown DdrType\n");
    }
  }

  if (Inputs->VddqVoltageOverride) {
    Outputs->VccddqVoltage = Inputs->VddqVoltageOverride;
  }

  return Status;
}

/**
  This function get the current value of the sticky scratchpad register.

  @param[in] MrcData - include all the MRC data.

  @retval The current value of the sticky scratchpad register.
**/
UINT64
MrcWmRegGet (
  IN     MrcParameters *const MrcData
  )
{
  return (MrcReadCR64 (MrcData, SSKPD_PCU_REG));
}

/**
  This function Set a newvalue of the sticky scratchpad register by set new givin Bit(s)

  @param[in] MrcData   - include all the MRC data.
  @param[in] SskpdBits - Bit(s) Need to Set

**/
void
MrcWmRegSetBits (
  IN     MrcParameters *const MrcData,
  IN     UINT64        SskpdBits
)
{
  UINT64 Sskpd;

  Sskpd = MrcReadCR64 (MrcData, SSKPD_PCU_REG);
  MrcWriteCR64(MrcData, SSKPD_PCU_REG, (Sskpd | SskpdBits));
}

/**
  This function determines if Write0 feature is supported for MC subchannel

  @param[in] MrcData - The global host structure
  @param[in]  Controller  - Controller to work on.
  @param[in]  Channel     - The subchannel to work on
  @retval boolean value indicating whether write0 is supported per channel or not
**/
BOOLEAN
MrcDetectWrite0PerChannel (
  IN     MrcParameters *const MrcData,
  IN     UINT32   Controller,
  IN     UINT32   Channel
)
{
  UINT32                  Rank;
  UINT8                   MrrResult[4];
  UINT32                  Device;
  UINT8                   MaxDeviceNumber;
  MrcOutput               *Outputs;
  MrcDebug                *Debug;
  LPDDR5_MODE_REGISTER_21_TYPE         Mr21[4];

  Outputs       = &MrcData->Outputs;
  Debug         = &Outputs->Debug;
  MaxDeviceNumber = (Outputs->LpByteMode) ? 2 : 1; //For ByteMode we have two x8 devices

  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
      continue;
    }
    MrcIssueMrr (MrcData, Controller, Channel, Rank, WRITE0_MR, MrrResult);
    for (Device = 0; Device < MaxDeviceNumber; Device++) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tDevice[%u]= 0x%02X\n", Device, MrrResult[Device]);
      Mr21[Device].Data8 = MrrResult[Device];
      if (Mr21[Device].Bits.Wxfs != 0x1) { //MR21 - Bits 2:2 Write0 support
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tWrite0 feature is not supported for device[%u]\n", Device);
        return FALSE; //If we encounter any device not supporting Write0 we should return false for the entire channel
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tWrite0 feature is supported for device[%u]\n", Device);
    } //Device
  } //Rank
  return TRUE;
}

/**
  This function sets MR21.WXFE for all devices in MC subchannel

  @param[in] MrcData - The global host structure
  @param[in]  Controller  - Controller to work on.
  @param[in]  Channel     - The subchannel to work on
**/
void
MrcSetWrite0Mr21PerChannel (
  IN     MrcParameters *const MrcData,
  IN     UINT32   Controller,
  IN     UINT32   Channel
)
{
  UINT32                  Rank;
  UINT32                  Device;
  UINT8                   MaxDeviceNumber;
  MrcOutput               *Outputs;
  MrcChannelOut           *ChannelOut;
  UINT8                   MrrResult[4];
  LPDDR5_MODE_REGISTER_21_TYPE         Mr21[4];

  Outputs         = &MrcData->Outputs;
  ChannelOut      = &Outputs->Controller[Controller].Channel[Channel];
  MaxDeviceNumber = (Outputs->LpByteMode) ? 2 : 1; //For ByteMode we have two x8 devices

  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
      continue;
    }
    MrcIssueMrr (MrcData, Controller, Channel, Rank, WRITE0_MR, MrrResult); //We need to read mode again otherwise we override another bits
    for (Device = 0; Device < MaxDeviceNumber; Device++) {
      Mr21[Device].Data8 = MrrResult[Device];
      Mr21[Device].Bits.Wxfe = 0x1;
      MrcIssueMrw (MrcData, Controller, Channel, Rank, WRITE0_MR, Mr21[Device].Data8, TRUE);
      ChannelOut->Dimm[dDIMM0].Rank[Rank % MAX_RANK_IN_DIMM].MR[WRITE0_MR] = Mr21[Device].Data8;
    } //Device
  } //Rank
}
/**
  This function determines if Write0 feature is supported for all DRAM

  @param[in] MrcData - The global host structure

  @retval mrcSuccess.
**/
MrcStatus
MrcWrite0 (
  IN     MrcParameters *const MrcData
  )
{
  MrcDebug                *Debug;
  MrcInput                *Inputs;
  MrcOutput               *Outputs;
  BOOLEAN                 Write0Enabled[MAX_CONTROLLER][MAX_CHANNEL];
  BOOLEAN                 GlobalWrite0En;
  UINT32                  Controller;
  UINT32                  Channel;
  UINT32                  IpChannel;
  INT64                   GetSetVal;
  //MC0_CH0_CR_WCK_CONFIG_STRUCT         WckConfig;
  //MC0_CH0_CR_SC_GS_CFG_STRUCT          SchedulerConfig;
  DDRSCRAM_CR_DDRSCRAMBLECH0_STRUCT    DdrScramCh0;
  DDRSCRAM_CR_DDRMISCCONTROL7_STRUCT   MiscControl7;
  UINT32          Offset;
  Inputs        = &MrcData->Inputs;
  Outputs       = &MrcData->Outputs;
  Debug         = &Outputs->Debug;
  GlobalWrite0En = FALSE;
  if (Outputs->DdrType != MRC_DDR_TYPE_LPDDR5) {
    return mrcSuccess;
  }
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) { //this is per MC subchannel
      Write0Enabled[Controller][Channel] = MrcDetectWrite0PerChannel (MrcData, Controller, Channel);
    }
  }

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
     for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      IpChannel = LP_IP_CH (TRUE, Channel);
      if (Write0Enabled[Controller][IpChannel * 2] && Write0Enabled[Controller][IpChannel * 2 + 1]) {
        //subch 0 and 1 must be identical //subch 2 and 3 must be identical
        Offset = OFFSET_CALC_CH (
                  DDRSCRAM_CR_DDRSCRAMBLECH0_REG,
                  DDRSCRAM_CR_DDRSCRAMBLECH1_REG,
                  Channel + MAX_CHANNEL * Controller //PHY reg needs to set for all 4 subchannels in 2 MC [0-7]
                  );
        DdrScramCh0.Data = MrcReadCR (MrcData, Offset);
        if (DdrScramCh0.Bits.Write0En != 0x1) {
          DdrScramCh0.Bits.Write0En = 0x1;
          MrcWriteCR (MrcData, Offset, DdrScramCh0.Data);
        }
        GetSetVal = 0x0;
        MrcGetSetChStrb (MrcData, Controller, Channel, MAX_SDRAM_IN_DIMM, GsmIocDataInvertNibble, ReadCrWriteCached, &GetSetVal);
        GlobalWrite0En = TRUE; //If any pair of [0;1] or [2;3] supports Write X
      } else if (Write0Enabled[Controller][IpChannel * 2] != Write0Enabled[Controller][IpChannel * 2 + 1]) { //asymmetry
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "SubChannel[%u] and SubChannel[%u] should both support Write0\n", IpChannel * 2, IpChannel * 2 + 1);
      }
    } //Channel
  } //Controller
  if (GlobalWrite0En) {
    MiscControl7.Data = MrcReadCR (MrcData, DDRSCRAM_CR_DDRMISCCONTROL7_REG);
    if (Inputs->R0) {
      if (MiscControl7.R0Bits.DataInvertNibble != 0x0) {
        MiscControl7.R0Bits.DataInvertNibble = 0x0;
        MrcWriteCR (MrcData, DDRSCRAM_CR_DDRMISCCONTROL7_REG, MiscControl7.Data);
      }
    } else {
      if (MiscControl7.Bits.DataInvertNibble != 0x0) {
        MiscControl7.Bits.DataInvertNibble = 0x0;
        MrcWriteCR (MrcData, DDRSCRAM_CR_DDRMISCCONTROL7_REG, MiscControl7.Data);
      }
    }
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tGlobal Write0 feature is enabled\n");
  }
  MRC_DEBUG_ASSERT (Outputs->OdtMode != MrcOdtModeVtt, Debug, "OdtMode != MrcOdtModeVtt\n");
  return mrcSuccess;
}

/**
  This function fills in the MRS FSM to finalize the SAGV configuration for normal operation.

  @param[in] MrcData - The global host structure

  @retval mrcSuccess.
**/
MrcStatus
MrcSaGvFinal (
  IN     MrcParameters *const MrcData
  )
{
  const MrcInput          *Inputs;
  MrcDebug                *Debug;
  MrcOutput               *Outputs;
  const MrcControllerOut  *ControllerOut;
  const MrcChannelOut     *ChannelOut;
  const MrcRankOut        *RankOut;
  MrcDdrType              DdrType;
  MRC_FUNCTION            *MrcCall;
  UINT32                  Controller;
  UINT32                  Channel;
  UINT32                  IpChannel;
  UINT32                  Rank;
  UINT32                  Dimm;
  UINT32                  SubCh;
  UINT32                  Offset;
  UINT8                   VrefCode;
  UINT8                   Byte;
  UINT8                   RankMod2;
  BOOLEAN                 FsmSaved;
  BOOLEAN                 SaGv;
  BOOLEAN                 Lpddr4;
  BOOLEAN                 Is2Dpc;
  MC0_CH0_CR_LPDDR_MR_CONTENT_STRUCT  LpddrMrContent;
  MC0_CH0_CR_DDR4_MR0_MR1_CONTENT_STRUCT  Mr0Mr1Content;
  MC0_CH0_CR_DDR4_MR2_MR3_CONTENT_STRUCT  Mr2Mr3Content;
  MC0_CH0_CR_DDR4_MR4_MR5_CONTENT_STRUCT  Mr4Mr5Content;
  MC0_CH0_CR_DDR4_MR6_MR7_CONTENT_STRUCT  Mr6Mr7Content;
  MC0_CH0_CR_DDR4_MR6_VREF_DIMM1_VALUES_0_STRUCT  Mr6VrefValues;
  MC0_CH0_CR_MRS_FSM_CONTROL_STRUCT MrsFsmControl;
  MC0_CH0_CR_LPDDR4_DISCRETE_MR_VALUES_0_STRUCT Lpddr4DiscreteMrValue;
  MC0_CH0_CR_DDR4_ECC_DEVICE_VALUES_STRUCT EccPdaContent;
#ifdef MRC_DEBUG_PRINT
  UINT8                   Mr;
  static const UINT8      Lpddr4MrIndex[8]   = {mrIndexMR3, mrIndexMR11, mrIndexMR12, mrIndexMR14, mrIndexMR1, mrIndexMR2, mrIndexMR22, mrIndexMR23};
  static const UINT8      Lpddr4MrAddress[8] = {mrMR3, mrMR11, mrMR12, mrMR14, mrMR1, mrMR2, mrMR22, mrMR23};
#endif

  Inputs        = &MrcData->Inputs;
  MrcCall       = MrcData->Inputs.Call.Func;
  Outputs       = &MrcData->Outputs;
  Debug         = &Outputs->Debug;
  DdrType       = Outputs->DdrType;
  Lpddr4        = (DdrType == MRC_DDR_TYPE_LPDDR4);
  SaGv          = (Inputs->SaGv == MrcSaGvEnabled);

  if ((Outputs->DdrType == MRC_DDR_TYPE_LPDDR5) || (Outputs->DdrType == MRC_DDR_TYPE_DDR5)) {
    if (SaGv) {
      return MrcFinalizeMrSeq (MrcData, TRUE);
    } else {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SAGV is disabled\n");
    }
  }



  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerOut = &Outputs->Controller[Controller];
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (!MrcChannelExist (MrcData, Controller, Channel)) {
        continue;
      }
      MrsFsmControl.Data = 0;
      ChannelOut = &ControllerOut->Channel[Channel];
      Is2Dpc   = (ChannelOut->DimmCount == 2);
      FsmSaved = FALSE;
      // In the MC, Channel 1/3 are treated as ranks 2/3.  Convert to MC IP layout:
      // Channel 0/2 -> IpChannel 0/1 SubCh 0
      // Channel 1/3 -> IpChannel 0/1 SubCh 1
      IpChannel = LP_IP_CH (Lpddr4, Channel);
      SubCh     = Channel % 2;
      if (Lpddr4) {
        for (Rank = 0; Rank < MAX_RANK_IN_DIMM; Rank++) {
          RankOut = &ChannelOut->Dimm[dDIMM0].Rank[Rank];
          if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
#ifdef MRC_DEBUG_PRINT
            for (Mr = 0; Mr < ARRAY_COUNT(Lpddr4MrIndex); Mr++) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.C%u.R%u.MR[%u] = 0x%04X\n", Controller, Channel, Rank, Lpddr4MrAddress[Mr], RankOut->MR[Lpddr4MrIndex[Mr]]);
            }
#endif
            // The following configuration is per rank configurations.
            Lpddr4DiscreteMrValue.Data = 0;
            Lpddr4DiscreteMrValue.Bits.PDDS     = (RankOut->MR[mrIndexMR3]  >> 3) & 0x7;
            Lpddr4DiscreteMrValue.Bits.DQ_ODT   =  RankOut->MR[mrIndexMR11]       & 0x7;
            Lpddr4DiscreteMrValue.Bits.CA_ODT   = (RankOut->MR[mrIndexMR11] >> 4) & 0x7;
            Lpddr4DiscreteMrValue.Bits.CA_VREF  =  RankOut->MR[mrIndexMR12]       & 0x7F;
            Lpddr4DiscreteMrValue.Bits.DQ_VREF  =  RankOut->MR[mrIndexMR14]       & 0x7F;
            Lpddr4DiscreteMrValue.Bits.CODT     =  RankOut->MR[mrIndexMR22]       & 0x3F;
            Offset = OFFSET_CALC4 (
                      MC0_CH0_CR_LPDDR4_DISCRETE_MR_VALUES_0_REG, MC1_CH0_CR_LPDDR4_DISCRETE_MR_VALUES_0_REG, Controller,
                      MC0_CH1_CR_LPDDR4_DISCRETE_MR_VALUES_0_REG, IpChannel,
                      MC0_CH0_CR_LPDDR4_DISCRETE_MR_VALUES_2_REG, SubCh,
                      MC0_CH0_CR_LPDDR4_DISCRETE_MR_VALUES_1_REG, Rank
                      );
            MrcWriteCR64 (MrcData, Offset, Lpddr4DiscreteMrValue.Data);
            // Choose to use the System Definition for the register mapping instead of IpChannel
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.C%u.R%u: LPDDR4_DISCRETE_MR_VALUES = 0x%016llX\n", Controller, Channel, Rank, Lpddr4DiscreteMrValue.Data);

            // The following items are per MC channel (Common to both Ch 0/1 and 2/3 respectively)
            // Cannot support Ch 1 or 3 only configurations.
            if (!FsmSaved && (!IS_MC_SUB_CH (Lpddr4, Channel))) {
              LpddrMrContent.Data = 0;
              LpddrMrContent.Bits.MR1  = RankOut->MR[mrIndexMR1];
              LpddrMrContent.Bits.MR2  = RankOut->MR[mrIndexMR2];
              LpddrMrContent.Bits.MR3  = RankOut->MR[mrIndexMR3];
              LpddrMrContent.Bits.MR11 = RankOut->MR[mrIndexMR11];
              LpddrMrContent.Bits.MR12 = RankOut->MR[mrIndexMR12];
              LpddrMrContent.Bits.MR13 = RankOut->MR[mrIndexMR13];
              LpddrMrContent.Bits.MR22 = RankOut->MR[mrIndexMR22];
              LpddrMrContent.Bits.MR23 = RankOut->MR[mrIndexMR23];
              Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_LPDDR_MR_CONTENT_REG, MC1_CH0_CR_LPDDR_MR_CONTENT_REG, Controller, MC0_CH1_CR_LPDDR_MR_CONTENT_REG, IpChannel);
              MrcWriteCR64 (MrcData, Offset, LpddrMrContent.Data);
              // Choose to use the System Definition for the register mapping instead of IpChannel
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.C%u: LPDDR_MR_CONTENT = 0x%016llX\n", Controller, Channel, LpddrMrContent.Data);

              MrsFsmControl.Bits.LPDDR_Restore_MR = 0x1FF;
              MrsFsmControl.Bits.LPDDR4_split_transition = 1;
              MrsFsmControl.Bits.GV_auto_enable = 1;
              MrsFsmControl.Bits.Clear_VRCG = 1;
              MrsFsmControl.Bits.LPDDR4_switch_FSP = 1;
              MrsFsmControl.Bits.do_dq_osc_start = (Inputs->LpDqsOscEn) ? 1 : 0;
              MrsFsmControl.Bits.tVREFDQ = DIVIDECEIL (MRC_LP4_tFC_LONG_NS * 1000, Outputs->tCKps);  // tVREFDQ is in tCK units
              FsmSaved = TRUE;
            } // !FsmSaved && !IS_MC_SUB_CH
          } // RankExist
        } // For Rank
      } else {
        // DDR4
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
            RankMod2 = Rank % 2;
            Dimm = RANK_TO_DIMM_NUMBER (Rank);
            RankOut = &ChannelOut->Dimm[Dimm].Rank[RankMod2];

            // Per-device registers restore
            Mr6VrefValues.Data = 0;
            // ECC stores both ranks of the DIMM in the same register.
            if (RankMod2 == 0) {
              EccPdaContent.Data = 0;
            }
            for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
              VrefCode = RankOut->Ddr4PdaMr6[Byte] & 0x7F;
              MRC_DEBUG_MSG (
                Debug,
                MSG_LEVEL_NOTE,
                "Mc%u.C%u.R%d.S%u: Vref offset = %d (0 = 820mV) Code = 0x%X \n",
                Controller,
                Channel,
                Rank,
                Byte,
                MrcVrefDqToOffsetDdr4 (VrefCode),
                VrefCode
              );
              if (Byte < 8) {
                Mr6VrefValues.Data |= MrcCall->MrcLeftShift64 ((UINT64) VrefCode, Byte * MC0_CH0_CR_DDR4_MR6_VREF_DIMM1_VALUES_0_Byte1_OFF);
              } else {
                // ECC Byte
                if (RankMod2 == 0) {
                  EccPdaContent.Bits.VREF_Rank0 = VrefCode;
                } else {
                  EccPdaContent.Bits.VREF_Rank1 = VrefCode;
                }
              }
            }
            Offset = OFFSET_CALC4 (
                      MC0_CH0_CR_DDR4_MR6_VREF_VALUES_0_REG, MC1_CH0_CR_DDR4_MR6_VREF_VALUES_0_REG, Controller,
                      MC0_CH1_CR_DDR4_MR6_VREF_VALUES_0_REG, Channel,
                      MC0_CH0_CR_DDR4_MR6_VREF_DIMM1_VALUES_0_REG, Dimm,
                      MC0_CH0_CR_DDR4_MR6_VREF_VALUES_1_REG, RankMod2
                      );
            MrcWriteCR64 (MrcData, Offset, Mr6VrefValues.Data);
            MRC_DEBUG_MSG (
              Debug,
              MSG_LEVEL_NOTE,
              "Mc%u.C%u.D%u,R%u: DDR4_MR6_VREF_VALUES = 0x%08X%08X\n",
              Controller,
              Channel,
              Dimm,
              Rank,
              Mr6VrefValues.Data32[1],
              Mr6VrefValues.Data32[0]
              );
            if (Outputs->EccSupport) {
              Offset = OFFSET_CALC3 (
                        MC0_CH0_CR_DDR4_ECC_DEVICE_VALUES_REG, MC1_CH0_CR_DDR4_ECC_DEVICE_VALUES_REG, Controller,
                        MC0_CH1_CR_DDR4_ECC_DEVICE_VALUES_REG, Channel,
                        MC0_CH0_CR_DDR4_ECC_DEVICE_DIMM1_VALUES_REG, Dimm
                        );
              MrcWriteCR64 (MrcData, Offset, EccPdaContent.Data);
              MRC_DEBUG_MSG (
                Debug,
                MSG_LEVEL_NOTE,
                "Mc%u.C%u.D%u: DDR4_ECC_DEVICE_VALUES = 0x%08X%08X\n",
                Controller,
                Channel,
                Dimm,
                EccPdaContent.Data32[1],
                EccPdaContent.Data32[0]
                );
            }

            if (!FsmSaved) {
              Mr0Mr1Content.Data = 0;
              Mr2Mr3Content.Data = 0;
              Mr4Mr5Content.Data = 0;
              Mr6Mr7Content.Data = 0;
              Mr0Mr1Content.Bits.MR0 = RankOut->MR[0];
              Mr0Mr1Content.Bits.MR1 = RankOut->MR[1];
              Mr2Mr3Content.Bits.MR2 = RankOut->MR[2];
              Mr2Mr3Content.Bits.MR3 = RankOut->MR[3];
              MrsFsmControl.Bits.DDR4_Restore_MR = 0xF; // Restore MR0..MR3

              Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_DDR4_MR0_MR1_CONTENT_REG, MC1_CH0_CR_DDR4_MR0_MR1_CONTENT_REG, Controller, MC0_CH1_CR_DDR4_MR0_MR1_CONTENT_REG, Channel);
              MrcWriteCR (MrcData, Offset, Mr0Mr1Content.Data);

              Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_DDR4_MR2_MR3_CONTENT_REG, MC1_CH0_CR_DDR4_MR2_MR3_CONTENT_REG, Controller, MC0_CH1_CR_DDR4_MR2_MR3_CONTENT_REG, Channel);
              MrcWriteCR (MrcData, Offset, Mr2Mr3Content.Data);
              MRC_DEBUG_MSG (
                Debug,
                MSG_LEVEL_NOTE,
                "Mc%u.C%u: MR0_MR1_CONTENT = 0x%08X, MR2_MR3_CONTENT = 0x%08X\n",
                Controller,
                Channel,
                Mr0Mr1Content.Data,
                Mr2Mr3Content.Data
                );

              Mr4Mr5Content.Bits.MR4 = RankOut->MR[4];
              Mr4Mr5Content.Bits.MR5 = RankOut->MR[5];
              Mr6Mr7Content.Bits.MR6 = RankOut->MR[6];
              MrsFsmControl.Bits.DDR4_Restore_MR = 0x7F; // Restore MR0..MR6
              MrsFsmControl.Bits.DDR4_Restore_MR6_Per_Device = 1;
              MrsFsmControl.Bits.vref_time_per_byte = 1;
              MrsFsmControl.Bits.tVREFDQ = DIVIDECEIL (tVREF_DQ_PS, Outputs->Dclkps);
              if (Inputs->DtHalo && Is2Dpc) {
                MrsFsmControl.Bits.TwoDPC_support = 1;
              }

              Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_DDR4_MR4_MR5_CONTENT_REG, MC1_CH0_CR_DDR4_MR4_MR5_CONTENT_REG, Controller, MC0_CH1_CR_DDR4_MR4_MR5_CONTENT_REG, Channel);
              MrcWriteCR (MrcData, Offset, Mr4Mr5Content.Data);

              Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_DDR4_MR6_MR7_CONTENT_REG, MC1_CH0_CR_DDR4_MR6_MR7_CONTENT_REG, Controller, MC0_CH1_CR_DDR4_MR6_MR7_CONTENT_REG, Channel);
              MrcWriteCR (MrcData, Offset, Mr6Mr7Content.Data);
              MRC_DEBUG_MSG (
                Debug,
                MSG_LEVEL_NOTE,
                "Mc%u.C%u: MR4_MR5_CONTENT = 0x%08X, MR6_MR7_CONTENT = 0x%08X\n",
                Controller,
                Channel,
                Mr4Mr5Content.Data,
                Mr6Mr7Content.Data
                );
              FsmSaved = TRUE;
            } // !FsmSaved
          } // RankExist
        } // Rank
      } // DDR4

      if (SaGv && (!IS_MC_SUB_CH (Lpddr4, Channel))) {
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_MRS_FSM_CONTROL_REG, MC1_CH0_CR_MRS_FSM_CONTROL_REG, Controller, MC0_CH1_CR_MRS_FSM_CONTROL_REG, IpChannel);
        MrcWriteCR64 (MrcData, Offset, MrsFsmControl.Data);
        // Choose to use the System Definition for the register mapping instead of IpChannel
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.C%u: MRS_FSM_CONTROL = 0x%08X%08X\n\n", Controller, Channel, MrsFsmControl.Data32[1], MrsFsmControl.Data32[0]);
      }
    } // for Channel
  } // Controller
#ifdef MRC_DEBUG_PRINT
  if (DdrType == MRC_DDR_TYPE_DDR4) {
    for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
      if (((1 << Rank) & Outputs->ValidRankMask) == 0) {
        // Skip if this rank is not present on any of the channels
        continue;
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Rank %d\tMc0\tMc1", Rank);
      RankMod2 = Rank % 2;
      for (Mr = 0; Mr <= 6; Mr++) {
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nMR[%d]:", Mr);
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          ControllerOut = &Outputs->Controller[Controller];
          for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
            ChannelOut = &ControllerOut->Channel[Channel];
            RankOut = &ChannelOut->Dimm[RANK_TO_DIMM_NUMBER (Rank)].Rank[RankMod2];
            if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
              if (Controller == 0) {
                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\t");
              }
              continue;
            }
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\t0x%04X", RankOut->MR[Mr]);
          } // for Channel
        } // for Controller
      } // for Mr
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
    } // for Rank
  } // if DDR4
#endif

  // Disable high current VRCG mode at the end of the training
  if (Lpddr4) {
    MrcSetFspVrcg (MrcData, ALL_RANK_MASK, LpVrcgNormal, MRC_IGNORE_ARG_8, MRC_IGNORE_ARG_8);
  }

  return mrcSuccess;
}

/**
  Gets pointers to functions inside of core.

  @param[in]  MrcData                     - All the MRC global data.
  @param[out] CallChannelExist            - Pointer to the function MrcChannelExist
  @param[out] CallPrintf                  - Pointer to the function MrcPrintf
  @param[out] CallChangeMargin            - Pointer to the function ChangeMargin
  @param[out] CallSignExtend              - Pointer to the function MrcSignExtend
  @param[out] CallShiftPIforCmdTraining   - Pointer to the function ShiftPIforCmdTraining
  @param[out] CallMrcUpdateVref           - Pointer to the function MrcUpdateVref

  @retval Returns mrcSuccess if the function succeeds.
**/
MrcStatus
MrcGetCoreFunction (
  IN const MrcParameters *const MrcData,
  OUT UINTN                    *CallChannelExist,
  OUT UINTN                    *CallPrintf,
  OUT UINTN                    *CallChangeMargin,
  OUT UINTN                    *CallSignExtend,
  OUT UINTN                    *CallShiftPIforCmdTraining,
  OUT UINTN                    *CallMrcUpdateVref
  )
{
  *CallChannelExist            = (UINTN) &MrcChannelExist;
  *CallPrintf                  = (UINTN) &MrcPrintf;
  *CallChangeMargin            = (UINTN) &ChangeMargin;
  *CallSignExtend              = (UINTN) &MrcSE;
  *CallShiftPIforCmdTraining   = (UINTN) &ShiftPIforCmdTraining;
  *CallMrcUpdateVref           = (UINTN) &MrcUpdateVref;
  return (mrcSuccess);
}

#ifdef MRC_DEBUG_PRINT
/**
  Print the input parameters to the debug message output port.

  @param[in] MrcData - The MRC global data.

  @retval mrcSuccess
**/
MrcStatus
MrcPrintInputParameters (
  IN MrcParameters *const MrcData
  )
{
  MrcDebug                *Debug;
  const MrcInput          *Inputs;
  const MrcControllerIn   *ControllerIn;
  const MrcChannelIn      *ChannelIn;
  const MrcDimmIn         *DimmIn;
  const MrcTiming         *Timing;
  const TrainingStepsEn   *TrainingSteps;
  const TrainingStepsEn2  *TrainingSteps2;
  const UINT8             *Buffer;
  UINT16                  Line;
  UINT16                  Address;
  UINT16                  Offset;
  UINT8                   Controller;
  UINT8                   Channel;
  UINT8                   Dimm;
  UINT8                   Iteration;
  UINT8                   Bit;
  UINT8                   Byte;
  UINT32                  Index;
  CHAR8                   HexDump[16 * 3 + 16 + 1];
  CHAR8                   *p;
  UINT8                   Data8;

  Inputs  = &MrcData->Inputs;
  Debug   = &MrcData->Outputs.Debug;

  // The following are system level definitions. All memory controllers in the system are set to these values.
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Debug.Stream: %Xh\n", Debug->Stream);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Debug.Level: %Xh\n", Debug->Level);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "FreqMax: %u\n", Inputs->FreqMax);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "GearRatio: %u\nRatio: %u\n", Inputs->GearRatio, Inputs->Ratio);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RefClk: %uMHz\n", (Inputs->RefClk == MRC_REF_CLOCK_100) ? 100 : 133);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "BClk: %uHz\n", Inputs->BClkFrequency);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MemoryProfile: %u\nRealtimeMemoryOC: %u\n", Inputs->MemoryProfile, Inputs->RealtimeMemoryOC);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "OcSupport: %s\n", Inputs->OcSupport? "enabled": "disabled");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "OverrideDowngradeForMixedMemory: %s\n", Inputs->OverrideDowngradeForMixedMemory? "enabled": "disabled");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "BoardType: %u\nCmdRanksTerminated: %Xh\n", Inputs->BoardType, Inputs->CmdRanksTerminated);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DqPinsInterleaved: %u\nSeparateCkeDelayDdr4: %u\n", Inputs->DqPinsInterleaved, Inputs->SeparateCkeDelayDdr4);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "CpuModel: %Xh\nCpuStepping: %Xh\n", Inputs->CpuModel, Inputs->CpuStepping);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "GraphicsStolenSize: %Xh\n", Inputs->GraphicsStolenSize);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "GraphicsGttSize: %Xh\n", Inputs->GraphicsGttSize);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Iteration: %Xh\n", Inputs->Iteration);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "VddVoltage: %u mV\n", Inputs->VddVoltage);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "BootMode: %Xh\n", Inputs->BootMode);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "TxtFlag: %Xh\nSimicsFlag: %Xh\n", Inputs->TxtFlag, Inputs->SimicsFlag);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MobilePlatform: %Xh\n", Inputs->MobilePlatform);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "EccSupport: %Xh\nCleanMemory: 0x%X\n", Inputs->EccSupport, Inputs->CleanMemory);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Ibecc: %Xh\nIbeccOperationMode: 0x%X\n", Inputs->Ibecc, Inputs->IbeccOperationMode);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IbeccParity: 0x%X\nMcParity: %Xh\n", Inputs->IbeccParity, Inputs->McParity);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "GfxIsVersatileAcceleration: %Xh\n", Inputs->GfxIsVersatileAcceleration);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ScramblerSupport: %Xh\nLpFreqSwitch: %Xh\n", Inputs->ScramblerSupport, Inputs->LpFreqSwitch);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MemSSFusa: %Xh\nRemapEnable: %Xh\n", Inputs->MemSSFusa, Inputs->RemapEnable);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "PowerDownMode: %Xh\n", Inputs->PowerDownMode);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "PwdwnIdleCounter: %Xh\nDisPgCloseIdleTimeout: %Xh\n", Inputs->PwdwnIdleCounter, Inputs->DisPgCloseIdleTimeout);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RankInterleave: %Xh\n", Inputs->RankInterleave);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "EnhancedInterleave: %Xh\n", Inputs->EnhancedInterleave);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "WeaklockEn: %Xh\n", Inputs->WeaklockEn);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "EnCmdRate: %Xh\n", Inputs->EnCmdRate);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "BaseAddresses\n");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "  PciE: %Xh\n", Inputs->PciEBaseAddress);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "  MchBar: %Xh\n", Inputs->MchBarBaseAddress);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "  Smbus: %Xh\n", Inputs->SmbusBaseAddress);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MeStolenSize: %Xh\n", Inputs->MeStolenSize);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MmioSize: %Xh\n", Inputs->MmioSize);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "TsegSize: %Xh\n", Inputs->TsegSize);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DprSize: %Xh\n", Inputs->DprSize);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "PrmrrSize: %Xh\n", Inputs->PrmrrSize);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "VddSettleWaitTime: %Xh\n", Inputs->VddSettleWaitTime);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "VccIomV: %d\n", Inputs->VccIomV);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RmtPerTask: %d\nTrainTrace: %d\n", Inputs->RmtPerTask, Inputs->TrainTrace);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MarginLimitCheck: %d\nMarginLimitL2: %d\n", Inputs->MarginLimitCheck, Inputs->MarginLimitL2);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "AutoSelfRefreshSupport: %u\n", Inputs->AutoSelfRefreshSupport);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ExtTemperatureSupport: %u\n", Inputs->ExtTemperatureSupport);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RhPrevention: %u\nRhSolution: %u\n", Inputs->RhPrevention, Inputs->RhSolution);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RhRefreshSolution: %u\n", Inputs->RhRefreshSolution);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RefreshWm: %Xh\n", Inputs->RefreshWm);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RefreshPanicWm: %Xh\n", Inputs->RefreshPanicWm);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RefreshHpWm: %Xh\n", Inputs->RefreshHpWm);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RetrainOnFastFail: %u\nLpDdrDqDqsReTraining (LpDqsOscEn) : %Xh\n",
     Inputs->RetrainOnFastFail, Inputs->LpDqsOscEn);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "NewFeatureEnable1: %u\nNewFeatureEnable2: %u\n", Inputs->NewFeatureEnable1, Inputs->NewFeatureEnable2);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MrcSafeConfig: %Xh\nSafeMode: %Xh\n", Inputs->MrcSafeConfig, Inputs->SafeMode);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "VddqVoltageOverride(# of 1mV): %u\n", Inputs->VddqVoltageOverride);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ChHashOverride: %Xh\n", Inputs->ChHashOverride);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ChHashEnable: %Xh\n", Inputs->ChHashEnable);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ChHashMask: %Xh\n", Inputs->ChHashMask);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ChHashInterleaveBit: %Xh\nExtendedBankHashing: %Xh\nPerBankRefresh: %Xh\n", Inputs->ChHashInterleaveBit, Inputs->ExtendedBankHashing, Inputs->PerBankRefresh);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ProbelessTrace: %u\n", Inputs->ProbelessTrace);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Force1Dpc: %u\n", Inputs->Force1Dpc);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ForceSingleRank: %u\n", Inputs->ForceSingleRank);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "VttCompForVsshi: %u\nLp5CccConfig: 0x%x\nCmdMirror: 0x%x\n", Inputs->VttCompForVsshi, Inputs->Lp5CccConfig, Inputs->CmdMirror);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Ddr4OneDpc: %u\nRxMode: %u\n", Inputs->Ddr4OneDpc, Inputs->RxMode);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "PowerTrainingMode: %s optimization\n", Inputs->PowerTrainingMode ? "margin" : "power");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "BdatEnable: %u\nBdatTestType: %u\n", Inputs->BdatEnable, Inputs->BdatTestType);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Lp5CccConfig: %Xh\n", Inputs->Lp5CccConfig);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s", PrintBorder);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "*****    MRC TRAINING STEPS     *****\n");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s", PrintBorder);
  TrainingSteps = &Inputs->TrainingEnables;
  TrainingSteps2 = &Inputs->TrainingEnables2;
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "TrainingSteps: 0x%x TrainingSteps2: 0x%0x\n", *TrainingSteps, *TrainingSteps2);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.SOT: %u\n", TrainEnString, TrainingSteps->SOT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.ERDMPRTC2D: %u\n", TrainEnString, TrainingSteps->ERDMPRTC2D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.ECT: %u\n", TrainEnString, TrainingSteps->ECT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.PDA: %u\n", TrainEnString, TrainingSteps2->PDA);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RCVET: %u\n", TrainEnString, TrainingSteps->RCVET);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RDMPRT: %u\n", TrainEnString, TrainingSteps->RDMPRT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.JWRL: %u\n", TrainEnString, TrainingSteps->JWRL);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.EWRTC2D: %u\n", TrainEnString, TrainingSteps->EWRTC2D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.ERDTC2D: %u\n", TrainEnString, TrainingSteps->ERDTC2D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.WRTC1D: %u\n", TrainEnString, TrainingSteps->WRTC1D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.WRVC1D: %u\n", TrainEnString, TrainingSteps->WRVC1D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RDTC1D: %u\n", TrainEnString, TrainingSteps->RDTC1D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DDR4MAP: %u\n", Inputs->DDR4MAP);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s2.DIMMODTCAT: %u\n%s.DIMMODTT: %u\n", TrainEnString, TrainingSteps2->DIMMODTCA, TrainEnString, TrainingSteps->DIMMODTT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.DIMMRONT: %u\n", TrainEnString, TrainingSteps->DIMMRONT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.WRDSEQT: %u\n", TrainEnString, TrainingSteps->WRDSEQT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.WRDSUDT: %u\n", TrainEnString, TrainingSteps->WRDSUDT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.WRSRT: %u\n", TrainEnString, TrainingSteps->WRSRT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RDODTT: %u\n", TrainEnString, TrainingSteps->RDODTT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RDEQT: %u\n", TrainEnString, TrainingSteps->RDEQT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RDAPT: %u\n", TrainEnString, TrainingSteps->RDAPT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.CMDVC: %u\n", TrainEnString, TrainingSteps->CMDVC);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.WRTC2D: %u\n", TrainEnString, TrainingSteps->WRTC2D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RDTC2D: %u\n", TrainEnString, TrainingSteps->RDTC2D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.WRVC2D: %u\n", TrainEnString, TrainingSteps->WRVC2D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RDVC2D: %u\n", TrainEnString, TrainingSteps->RDVC2D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.LCT: %u\n", TrainEnString, TrainingSteps->LCT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RTL: %u\n", TrainEnString, TrainingSteps->RTL);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.TAT: %u\n", TrainEnString, TrainingSteps->TAT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RMT: %u\n", TrainEnString, TrainingSteps->RMT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.MEMTST: %u\n", TrainEnString, TrainingSteps->MEMTST);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.ALIASCHK: %u\n", TrainEnString, TrainingSteps->ALIASCHK);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RCVENC1D: %u\n", TrainEnString, TrainingSteps->RCVENC1D);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RMC: %u\n%s.DCC: %u\n", TrainEnString, TrainingSteps->RMC, TrainEn2String, TrainingSteps2->DCC);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RDVC1D: %u\n%s.TXTCO: %u\n%s.CLKTCO: %u\n", TrainEn2String, TrainingSteps2->RDVC1D,
                 TrainEn2String, TrainingSteps2->TXTCO, TrainEn2String, TrainingSteps2->CLKTCO);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.CMDSR: %u\n%s.CMDDSEQ: %u\n%s.DIMMODTCA: %u\n%s.TXTCODQS: %u\n", TrainEn2String, TrainingSteps2->CMDSR,
                 TrainEn2String, TrainingSteps2->CMDDSEQ, TrainEn2String, TrainingSteps2->DIMMODTCA, TrainEn2String, TrainingSteps2->TXTCODQS);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.CMDDRUD: %u\n%s.VCCDLLBP: %u\n%s.PVTTDNLP: %u\n", TrainEn2String, TrainingSteps2->CMDDRUD,
                 TrainEn2String, TrainingSteps2->VCCDLLBP, TrainEn2String, TrainingSteps2->PVTTDNLP);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.RDVREFDC: %u\n%s.VDDQT: %u\n%s.RMTBIT: %u\n", TrainEn2String, TrainingSteps2->RDVREFDC, TrainEn2String, TrainingSteps2->VDDQT,
                 TrainEn2String, TrainingSteps2->RMTBIT);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.WRITE0: %u\n",TrainEn2String, TrainingSteps2->WRITE0);
  // SAGV Inputs
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SAGV Inputs\nPoints\tFreq\tGears\n");
  for (Index = 0; Index < MAX_SAGV_POINTS; Index++) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%u\t%u\t%u\n", Index, Inputs->SaGvFreq[Index], Inputs->SaGvGear[Index]);
  }

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n%s", PrintBorder);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "*****      MRC TIMING DATA      *****\n");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s", PrintBorder);

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerIn = &Inputs->Controller[Controller];
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Controller[%u] ChannelCount: %Xh\n", Controller, ControllerIn->ChannelCount);
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      ChannelIn = &ControllerIn->Channel[Channel];
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Channel[%u].Status: %Xh\n", Channel, ChannelIn->Status);
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Channel[%u].DimmCount: %Xh\n", Channel, ChannelIn->DimmCount);

      for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
        DimmIn = &ChannelIn->Dimm[Dimm];
        Timing = &DimmIn->Timing;
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u Status: %Xh\n", CcdString, Controller, Channel, Dimm, DimmIn->Status);
        if (Inputs->MemoryProfile == USER_PROFILE) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tCK    : %u\n", CcdString, Controller, Channel, Dimm, Timing->tCK);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u NMode  : %u\n", CcdString, Controller, Channel, Dimm, Timing->NMode);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tCL    : %u\n", CcdString, Controller, Channel, Dimm, Timing->tCL);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tCWL   : %u\n", CcdString, Controller, Channel, Dimm, Timing->tCWL);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tFAW   : %u\n", CcdString, Controller, Channel, Dimm, Timing->tFAW);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tRAS   : %u\n", CcdString, Controller, Channel, Dimm, Timing->tRAS);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tRCDtRP: %u\n", CcdString, Controller, Channel, Dimm, Timing->tRCDtRP);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tREFI  : %u\n", CcdString, Controller, Channel, Dimm, Timing->tREFI);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tRFC   : %u\n", CcdString, Controller, Channel, Dimm, Timing->tRFC);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tRRD   : %u\n", CcdString, Controller, Channel, Dimm, Timing->tRRD);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tRTP   : %u\n", CcdString, Controller, Channel, Dimm, Timing->tRTP);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tWR    : %u\n", CcdString, Controller, Channel, Dimm, Timing->tWR);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tWTR   : %u\n", CcdString, Controller, Channel, Dimm, Timing->tWTR);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tWTR_L : %u\n", CcdString, Controller, Channel, Dimm, Timing->tWTR_L);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tWTR_S : %u\n", CcdString, Controller, Channel, Dimm, Timing->tWTR_S);
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u tCCD_L : %u\n", CcdString, Controller, Channel, Dimm, Timing->tCCD_L);
        }
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s %u/%u/%u SpdAddress: %Xh\n", CcdString, Controller, Channel, Dimm, DimmIn->SpdAddress);
        Buffer = (UINT8 *) &DimmIn->Spd.Data;
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SPD:           00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F\n");
        for (Line = 0; Line < (sizeof (MrcSpd) / 16); Line++) {
          Address = Line * 16;
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " % 4Xh(% 5u): ", Address, Address);
          p = HexDump;
          for (Offset = 0; Offset < 16; Offset++) {
            p += MrcSPrintf (MrcData, p, sizeof (HexDump) - (p - HexDump), "%02X ", Buffer[Address + Offset]) - 1;
          }
          for (Offset = 0; Offset < 16; Offset++) {
            Data8 = Buffer[Address + Offset];
            *p++ = isprint (Data8) ? Data8 : '.';
          }
          *p = '\0';
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s\n", HexDump);
        }
      }
    }
  }

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s", PrintBorder);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "*****    THERMAL OVERWRITE    *******\n");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s", PrintBorder);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.EnablePwrDn     : %Xh\n",   ThermEnString, Inputs->EnablePwrDn);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.EnablePwrDnLpddr: %Xh\n",   ThermEnString, Inputs->EnablePwrDnLpddr);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s.Refresh2X       : %Xh\n",   ThermEnString, Inputs->Refresh2X);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SrefCfgEna      : %Xh\n",      Inputs->SrefCfgEna);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SrefCfgIdleTmr  : %Xh\n",      Inputs->SrefCfgIdleTmr);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ThrtCkeMinDefeat: %Xh\n",      Inputs->ThrtCkeMinDefeat);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ThrtCkeMinTmr   : %Xh\n",      Inputs->ThrtCkeMinTmr);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ThrtCkeMinDefeatLpddr: %Xh\n", Inputs->ThrtCkeMinDefeatLpddr);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ThrtCkeMinTmrLpddr   : %Xh\n", Inputs->ThrtCkeMinTmrLpddr);

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s", PrintBorder);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "*****   DQDQS SWIZZLING    *******\n");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s", PrintBorder);
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerIn = &Inputs->Controller[Controller];
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      ChannelIn = &ControllerIn->Channel[Channel];
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.Ch%u:", Controller, Channel);
      for (Iteration = 0; Iteration < (sizeof (ChannelIn->DqsMapCpu2Dram) / sizeof (ChannelIn->DqsMapCpu2Dram[0])); Iteration++) {
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " %u", ChannelIn->DqsMapCpu2Dram[Iteration]);
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, " DqMapCpu2Dram: ");
      for (Byte = 0; Byte < MAX_BYTE_IN_LP_CHANNEL; Byte++) {
        for (Bit = 0; Bit < MAX_BITS; Bit++) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%d ", ChannelIn->DqMapCpu2Dram[Byte][Bit]);
        }
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
    }
  }

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RcompResistor: %u\n",  Inputs->RcompResistor);
  for (Index = 0; Index < MAX_RCOMP_TARGETS; Index++) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "RcompTarget[%s]: %u\n", GlobalCompOffsetStr[Index], Inputs->RcompTarget[Index]);
  }

  return mrcSuccess;
}

/**
  Print the specified memory to the serial message debug port.

  @param[in] Debug - Serial message debug structure.
  @param[in] Start - The starting address to dump.
  @param[in] Size  - The amount of data in bytes to dump.

  @retval Nothing.
**/
void
MrcPrintMemory (
  IN MrcDebug *const    Debug,
  IN const UINT8 *const Start,
  IN const UINT32       Size
  )
{
  const UINT8  *Address;
  const UINT8  *End;
  UINT32       Line;
  UINT32       Offset;
  union {
    UINT64     Data64[2];
    UINT32     Data32[4];
    UINT16     Data16[8];
    UINT8      Data8[16];
  } Buffer;

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "          ");
  for (Offset = 0; Offset < 16; Offset++) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%02X ", ((UINTN) Start + Offset) % 16);
  }
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
  End = Start + Size;
  for (Line = 0; Line < ((Size / 16) + 1); Line++) {
    Address = Start + (Line * 16);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "% 8X: ", Address);
    for (Offset = 0; Offset < 16; Offset++) {
      Buffer.Data8[Offset] = ((Address + Offset) < End) ? Address[Offset] : 0;
    }
    for (Offset = 0; Offset < 16; Offset++) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, ((Address + Offset) < End) ? "%02X " : "   ", Buffer.Data8[Offset]);
    }
    for (Offset = 0; (Offset < 16) && ((Address + Offset) < End); Offset++) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%c", isprint (Buffer.Data8[Offset]) ? Buffer.Data8[Offset] : '.');
    }
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
  }
  return;
}
#endif


/**
  Sets CpuModel and CpuStepping in MrcData based on CpuModelStep.

  @param[out] MrcData     - The Mrc Host data structure
  @param[in]  CpuModel    - The CPU Family Model.
  @param[in]  CpuStepping - The CPU Stepping.

  @retval mrcSuccess if the model and stepping is found.  Otherwise mrcFail
**/
MrcStatus
MrcSetCpuInformation (
  OUT MrcParameters  *MrcData,
  IN  MrcCpuModel    CpuModel,
  IN  MrcCpuStepping CpuStepping
  )
{
  const MRC_FUNCTION  *MrcCall;
  MrcInput            *Inputs;
  MrcDebug            *Debug;
  MrcStatus           Status;
  char                *Step;
  UINT64              Revision;
  UINT16              DeviceId;

  Inputs  = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;
  Debug   = &MrcData->Outputs.Debug;
  Status  = mrcFail;

  Inputs->CpuFamily   = cfMax;
  Inputs->TestEngine  = MrcTeMax;
  Step = NULL;

  //MRC host structure is Byte set to 0.  So Inputs->[DtHalo,Mobile] is FALSE by default
  switch (CpuModel) {
    case cmTGL_ULX_ULT:
      Inputs->CpuModel = cmTGL_ULX_ULT;
      Inputs->CpuFamily = cfTgl;
      Inputs->TestEngine = MrcTeCpgc20;
      Inputs->UlxUlt = TRUE;
      DeviceId = (UINT16) (MrcPciRead32 (MrcData, HOST_BRIDGE_BUS, HOST_BRIDGE_DEVICE, HOST_BRIDGE_FUNCTION, HOST_BRIDGE_DEVID) >> 16);
      Inputs->Ulx = (DeviceId == 0x9A12) || (DeviceId == 0x9A02);
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "TigerLake %s:", Inputs->Ulx ? "ULX" : "ULT");

      switch (CpuStepping) {
        case csTglA0:
          Inputs->CpuStepping = csTglA0;
          Inputs->A0 = TRUE;
          Step = "A0";
          break;

        case csTglB0:
          Inputs->CpuStepping = csTglB0;
          Inputs->B0 = TRUE;
          Step = "B0";
          break;

        case csTglC0:
          Inputs->CpuStepping = csTglC0;
          Inputs->C0 = TRUE;
          Step = "C0";
          break;

        default:
          Inputs->CpuStepping = csTglUlxUltLast;
          break;
      }
      Status = mrcSuccess;
      break;

    case cmTGL_DT_HALO:
      Inputs->CpuModel = cmTGL_DT_HALO;
      Inputs->CpuFamily = cfTgl;
      Inputs->TestEngine = MrcTeCpgc20;
      Inputs->DtHalo = TRUE;
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "TigerLake DT/HALO:");

      switch (CpuStepping) {
        case csTglP0:
          Inputs->CpuStepping = csTglP0;
          Inputs->P0 = TRUE;
          Step = "P0";
          break;

        case csTglR0:
          Inputs->CpuStepping = csTglR0;
          Inputs->R0 = TRUE;
          Step = "R0";
          break;

        default:
          Inputs->CpuStepping = csTglDtHaloLast;
          break;
      }

      Status = mrcSuccess;
      break;
  }

  if (Status == mrcSuccess) {
    if (Step != NULL) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " Stepping %s\n", Step);
    } else {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_WARNING, "\nWARNING: Unknown CPU stepping, using MRC for last known step = %Xh\n", Inputs->CpuStepping);
    }
  }

  Revision = MrcCall->MrcReadMsr64 (MRC_MSR_IA32_BIOS_SIGN_ID);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Microcode Update: 0x%08X\n", (UINT32) (MrcCall->MrcRightShift64 (Revision, 32)));

  return Status;
}

/**
  This function reads the CAPID0 register and determines if Input parameters are to be overwritten.

  @param[in, out] MrcData - All the MRC global data.
**/
VOID
MrcMcEarlyCapabilityCheck (
  IN OUT MrcParameters *const MrcData
  )
{
  MrcInput                  *Inputs;
  MrcDebug                  *Debug;
  const MRC_FUNCTION        *MrcCall;
  UINT32                    Offset;
  CAPID0_C_0_0_0_PCI_STRUCT Capid0C;

  Inputs      = &MrcData->Inputs;
  MrcCall     = Inputs->Call.Func;
  Debug       = &MrcData->Outputs.Debug;

  // Obtain the capabilities of the memory controller.
  Offset       = Inputs->PciEBaseAddress + MrcCall->MrcGetPcieDeviceAddress (0, 0, 0, CAPID0_C_0_0_0_PCI_REG);
  Capid0C.Data = MrcCall->MrcMmioRead32 (Offset);


  if ((Inputs->SaGv == MrcSaGvEnabled) && Capid0C.Bits.QCLK_GV_DIS) {
    Inputs->SaGv = MrcSaGvDisabled;
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "!!!CAPID shows SAGV not supported, disabling corresponding Input parameter!!!\n");
  }
}

#ifdef MRC_DEBUG_PRINT
/**
  Map TestResult to its matching string for FuSa test

  @param[in] TestResult

  @retval matching string in related to the TestResult value
 */
static
CHAR8*
TestResultString (
  IN UINT8 TestResult
)
{
  static char ResultString[][15] = {
    "TEST_DEV_NA",
    "TEST_NOTRUN",
    "TEST_FAIL",
    "TEST_PASS",
    "Illegal state"
  };

  UINT32 ResultIndex;
  switch (TestResult) {
    case FUSA_TEST_DEVICE_NOTAVAILABLE:
      ResultIndex = 0;
      break;
    case FUSA_TEST_NOTRUN:
      ResultIndex = 1;
      break;
    case FUSA_TEST_FAIL:
      ResultIndex = 2;
      break;
    case FUSA_TEST_PASS:
      ResultIndex = 3;
      break;
    default:
      ResultIndex = 4;
      break;
  }
  return &(ResultString[ResultIndex][0]);
}
#endif

/**
  Read MCA Status from MSR

  @param[in] *MrcData   - Pointer to the MRC Debug structure.
  @param[in] Opmode     - Operation Mode: 0 - Clear, 1 - Parity, 2 - Correctable, 3 - Uncorrectable


  @retval Nothing.
**/
BOOLEAN
MrcGetSetMcaStatus (
  IN     MrcParameters *MrcData,
  IN     MrcMcaMode    OpMode
)
{
  const MRC_FUNCTION                     *MrcCall;
  MrcDebug                               *Debug;
  const MrcInput                         *Inputs;
  MrcOutput                              *Outputs;
  UINT64                                 McaStatus;
  UINT32                                 McacodStatus;
  UINT32                                 MscodStatus;
  UINT32                                 MscodCheck;
  BOOLEAN                                MsrResult;

  Inputs     = &MrcData->Inputs;
  Outputs    = &MrcData->Outputs;
  Debug      = &Outputs->Debug;
  MrcCall    = Inputs->Call.Func;
  MscodCheck = (OpMode == McaUncorrectable) ? 0x0002 : ((OpMode == McaCorrectable) ? 0x0010 : 0x0001);

  MsrResult = FALSE;

  switch (OpMode) {
    case McaClear:
      MrcCall->MrcWriteMsr64 (MRC_MSR_MCA6_STATUS, 0);
      break;

    case McaParity:
    case McaUncorrectable:
    case McaCorrectable:
      McaStatus = MrcCall->MrcReadMsr64 (MRC_MSR_MCA6_STATUS);
      McacodStatus = (UINT32) (McaStatus & MRC_MSR_MCA6_STATUS_MCACOD_MASK);
      MscodStatus = ((UINT32) (McaStatus & MRC_MSR_MCA6_STATUS_MSCOD_MASK)) >> 16;
      MsrResult = (BOOLEAN) ((McacodStatus == 0x008F) && (MscodStatus == MscodCheck));
      break;

    default:
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Invalid mode.\n");
      break;
  }
  return MsrResult;
}

/**
  Generate traffic

  @param[in] *MrcData   - Pointer to the MRC Debug structure.
  @param[in] Controller - Controller to configure.
  @param[in] McCount    - Controller number to calculate address.
  @param[in] Opmode     - Operation Mode: 0 - Read, 1 - Write, 2 - Read then Write, 3 - Write then Read
  @param[in] Loop       - Loop to hit all channels

  @retval Nothing.
**/
void
MrcGenerateTraffic (
  IN     MrcParameters        *MrcData,
  IN     UINT8                Controller,
  IN     UINT8                McCount,
  IN     MrcGenTrafficMode    OpMode,
  IN     BOOLEAN              Loop
)
{
  MrcInput                               *Inputs;
  INT64                                  LsbMaskBit;
  UINT8                                  MemLoop;
  UINT32                                 MemoryData;
  EFI_PHYSICAL_ADDRESS                   MemoryAddress;
  EFI_PHYSICAL_ADDRESS                   BaseAddress;
  UINT32                                 McInterleaveSize;
  UINT32                                 ChInterleaveSize;

  Inputs       = &MrcData->Inputs;
  // Use a random address to test, start at 256MB
  BaseAddress  = 0x10000000;

  MemoryData = 0;
  McInterleaveSize = (MRC_BIT6 << ((Inputs->MsHashEnable) ? Inputs->MsHashInterleaveBit : 0));
  MrcGetSetMc (MrcData, Controller, GsmMccLsbMaskBit, ReadNoCache, &LsbMaskBit);
  ChInterleaveSize = (MRC_BIT6 << LsbMaskBit);

  // Loop to hit targeted address due to address interleave
  for (MemLoop = 0; MemLoop < 8; MemLoop++) {
    MemoryAddress = BaseAddress + McCount * McInterleaveSize + MemLoop * ChInterleaveSize;
    if (OpMode == TrafficRead) {
      MemoryData = *(volatile UINT32*) (UINTN) MemoryAddress;
    } else if (OpMode == TrafficWrite) {
      *(volatile UINT32*) (UINTN) MemoryAddress = MemoryData;
    } else if (OpMode == TrafficWriteRead) {
      *(volatile UINT32*) (UINTN) MemoryAddress = MemoryData;
      MemoryData = *(volatile UINT32*) (UINTN) MemoryAddress;
    } else {
      MemoryData = *(volatile UINT32*) (UINTN) MemoryAddress;
      *(volatile UINT32*) (UINTN) MemoryAddress = MemoryData;
    }
    if (Loop == FALSE) {
      break;
    }
  }
}

/**
  Init MemSS CTC Test and Run IBECC CTC

  @param[in] *MrcData         - Pointer to the MRC Debug structure.
  @param[in] *pFusaTestResult - Pointer to the FUSA Test Result structure.

  @retval Always returns mrcSuccess.
**/
MrcStatus
MrcRunCtc (
  IN     MrcParameters *MrcData,
  OUT    FUSA_TEST_RESULT *pFusaTestResult
)
{
  const MRC_FUNCTION                     *MrcCall;
  MrcDebug                               *Debug;
  const MrcInput                         *Inputs;
  MrcOutput                              *Outputs;
  UINT32                                 InjOffset;
  UINT32                                 LogOffset;
  UINT8                                  Controller;
  UINT8                                  Channel;
  UINT8                                  TotalMc;
  UINT8                                  TestCount;
  UINT8                                  SubTestCount;
  UINT8                                  TotalSubTest;
  UINT8                                  TestIndex;
  UINT8                                  SubTestIndex;
  BOOLEAN                                MsrResult;
  MC0_IBECC_PARITY_ERR_INJ_STRUCT        IbeccParityErrInj;
  MC0_IBECC_ECC_INJ_ADDR_BASE_STRUCT     IbeccEccInjAddrBase;
  MC0_IBECC_ECC_INJ_ADDR_MASK_STRUCT     IbeccEccInjAddrMask;
  MC0_IBECC_ECC_INJ_CONTROL_STRUCT       IbeccEccInjControl;
  MC0_IBECC_PARITY_ERR_LOG_STRUCT        IbeccParityErrLog;
  MC0_IBECC_ECC_ERROR_LOG_STRUCT         IbeccEccErrLog;
  UINT32                                 MemoryAddress;
  BOOLEAN                                TestDone;
  UINT8                                  McCount;
  UINT32                                 McInterleaveSize;
  FUSA_TEST_RESULT                       FspDxCtcTestResult[16];
  FUSA_TEST_RESULT                       *TestResultPtr;
  static const UINT8  McTestList[] = {BeErrEn, DataErrEn, AddrErrEn, DataChErrEn};
  static const UINT8  IbeccTestList[] = {BeErrEn, DataErrEn, IbeccCorr, IbeccUncorr};
  static const UINT8  TotalChecks[] = {11, 11, 8, 8, 8, 8, 8, 8, 8, 8, 18, 18, 1, 1, 1, 1};
  static const UINT8  McSubTestCount[] = {2, 8, 1, 8};
  static const UINT8  IbeccSubTestCount[] = {2, 16, 1, 1};
  Outputs          = &MrcData->Outputs;
  Inputs           = &MrcData->Inputs;
  Debug            = &Outputs->Debug;
  MrcCall          = Inputs->Call.Func;
  McInterleaveSize = MRC_BIT6;

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MrcRunCtc Entry\n");

  McInterleaveSize = (MRC_BIT6 << ((Inputs->MsHashEnable) ? Inputs->MsHashInterleaveBit : 0));
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "McInterleaveSize: 0x%x\n", McInterleaveSize);

  McCount = 0;
  MsrResult = FALSE;
  // Use a random address to test, set ECC Address at 256MB
  MemoryAddress = 0x10000000;

  TotalMc = 0;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (MrcControllerExist (MrcData, Controller)) {
      TotalMc++;
    }
  }

  // Initialize Test Result
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Initialize Test Results\n");
  for (TestCount = 0; TestCount < ARRAY_COUNT (FspDxCtcTestResult); TestCount++) {
    FspDxCtcTestResult[TestCount].TestNumber = TestCount;
    FspDxCtcTestResult[TestCount].TotalChecks = TotalChecks[TestCount];
    FspDxCtcTestResult[TestCount].TestResult = FUSA_TEST_DEVICE_NOTAVAILABLE;
    MrcCall->MrcSetMem ((UINT8 *) FspDxCtcTestResult[TestCount].CheckResults, sizeof (FspDxCtcTestResult[TestCount].CheckResults), FUSA_TEST_NOTRUN);
  }

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (MrcControllerExist (MrcData, Controller)) {
      // MC Test
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MC%d Test\n", Controller);
      for (TestCount = 0; TestCount < ARRAY_COUNT (McTestList); TestCount++) {
        TestDone = FALSE;
        TotalSubTest = McSubTestCount[TestCount];
        for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
          if (!TestDone && MrcChannelExist (MrcData, Controller, Channel)) {
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Channel %d\n", Channel);
            // CMI test only required to run on one channel
            TestDone = (McTestList[TestCount] != DataChErrEn) ? TRUE : FALSE;
            for (SubTestCount = 0; SubTestCount < TotalSubTest; SubTestCount++) {
              // Read Result
              if (McTestList[TestCount] == DataChErrEn) {
                TestIndex = FusaTestNumMc0CmiCh0Data + (Controller * MAX_CHANNEL) + Channel;
                SubTestIndex = SubTestCount;
              } else {
                TestIndex = FusaTestNumMc0Cmi + Controller;
                if (McTestList[TestCount] == AddrErrEn) {
                  SubTestIndex = McAddrErr0;
                } else if (McTestList[TestCount] == BeErrEn) {
                  SubTestIndex = McBeErr0 + SubTestCount;
                } else {
                  SubTestIndex = McDataErr0 + SubTestCount;
                }
              }
              FspDxCtcTestResult[TestIndex].CheckResults[SubTestIndex] = FUSA_TEST_PASS;
              // Set the Test Result to Pass for available tests
              FspDxCtcTestResult[TestIndex].TestResult = FUSA_TEST_PASS;
            }
          }
        }
      }

      // Ibecc Test
      if (Inputs->Ibecc == TRUE) {
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IBECC%d Test\n", Controller);
        for (TestCount = 0; TestCount < ARRAY_COUNT (IbeccTestList); TestCount++) {
          TotalSubTest = IbeccSubTestCount[TestCount];
          // IBECC Parity Checker
          if ((IbeccTestList[TestCount] == BeErrEn) || (IbeccTestList[TestCount] == DataErrEn)) {
            InjOffset = OFFSET_CALC_CH (MC0_IBECC_PARITY_ERR_INJ_REG, MC1_IBECC_PARITY_ERR_INJ_REG, Controller);
            LogOffset = OFFSET_CALC_CH (MC0_IBECC_PARITY_ERR_LOG_REG, MC1_IBECC_PARITY_ERR_LOG_REG, Controller);
            // Configure Error Injection Register
            for (SubTestCount = 0; SubTestCount < TotalSubTest; SubTestCount++) {
              IbeccParityErrInj.Data = 0;
              if (IbeccTestList[TestCount] == BeErrEn) {
                IbeccParityErrInj.Bits.BE_ERR_EN = MRC_BIT0 << SubTestCount;
                IbeccParityErrInj.Bits.ERR_INJ_MASK = 0x1;
                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IBECC%d BE:%x\n", Controller, IbeccParityErrInj.Bits.BE_ERR_EN);
              } else {
                IbeccParityErrInj.Bits.DATA_ERR_EN = MRC_BIT0 << (SubTestCount % 8);
                IbeccParityErrInj.Bits.ERR_INJ_MASK = MRC_BIT0 << (SubTestCount / 8);
                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IBECC%d DATA:%x\n", Controller, IbeccParityErrInj.Bits.DATA_ERR_EN);
              }
              MrcWriteCR (MrcData, InjOffset, IbeccParityErrInj.Data);

              // Generate transaction
              MrcGenerateTraffic (MrcData, Controller, McCount, (IbeccParityErrInj.Bits.ERR_INJ_MASK == 1) ? TrafficWrite : TrafficRead, FALSE);

              // Read Result
              MsrResult = MrcGetSetMcaStatus (MrcData, McaParity);
              TestIndex = FusaTestNumIbecc0Cmi + Controller;
              SubTestIndex = ((IbeccTestList[TestCount] == BeErrEn) ? IbeccBeErr0 : IbeccDataWrErr0) + SubTestCount;
              FspDxCtcTestResult[TestIndex].CheckResults[SubTestIndex] = MsrResult ? FUSA_TEST_PASS : FUSA_TEST_FAIL;
              if (!MsrResult) {
                FspDxCtcTestResult[TestIndex].TestResult = FUSA_TEST_FAIL;
              } else if (FspDxCtcTestResult[TestIndex].TestResult != FUSA_TEST_FAIL) {
                // If there is already other subtest that failed, do not update it to pass.
                FspDxCtcTestResult[TestIndex].TestResult = FUSA_TEST_PASS;
              }

              // Clear Error Status and Injection Register
              IbeccParityErrLog.Data = MrcReadCR64 (MrcData, LogOffset);
              IbeccParityErrLog.Bits.ERR_STS = 1;
              MrcWriteCR64 (MrcData, LogOffset, IbeccParityErrLog.Data);
              IbeccParityErrInj.Data = 0;
              MrcWriteCR (MrcData, InjOffset, IbeccParityErrInj.Data);
              MrcGetSetMcaStatus (MrcData, McaClear);
            }
          } else {
            // IBECC ECC Checker
            InjOffset = OFFSET_CALC_CH (MC0_IBECC_ECC_INJ_ADDR_BASE_REG, MC1_IBECC_ECC_INJ_ADDR_BASE_REG, Controller);
            IbeccEccInjAddrBase.Data = 0;
            IbeccEccInjAddrBase.Bits.ADDRESSLow = ((MemoryAddress) >> MC0_IBECC_ECC_INJ_ADDR_MASK_ADDRESS_OFF) / TotalMc;
            MrcWriteCR64 (MrcData, InjOffset, IbeccEccInjAddrBase.Data);
            InjOffset = OFFSET_CALC_CH (MC0_IBECC_ECC_INJ_ADDR_MASK_REG, MC1_IBECC_ECC_INJ_ADDR_MASK_REG, Controller);
            IbeccEccInjAddrMask.Bits.ADDRESSHigh = 0x3F;
            IbeccEccInjAddrMask.Bits.ADDRESSLow = 0x3FFFFFF;
            MrcWriteCR64 (MrcData, InjOffset, IbeccEccInjAddrMask.Data);
            InjOffset = OFFSET_CALC_CH (MC0_IBECC_ECC_INJ_CONTROL_REG, MC1_IBECC_ECC_INJ_CONTROL_REG, Controller);
            if (IbeccTestList[TestCount] == IbeccUncorr) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Uncorrectable\n");
              IbeccEccInjControl.Bits.ECC_INJECT = 0x5;
            } else {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Correctable\n");
              IbeccEccInjControl.Bits.ECC_INJECT = 0x1;
            }
            MrcWriteCR (MrcData, InjOffset, IbeccEccInjControl.Data);
            // Generate traffic
            MrcGenerateTraffic (MrcData, Controller, McCount, TrafficWriteRead, FALSE);

            // Read Result
            LogOffset = OFFSET_CALC_CH (MC0_IBECC_ECC_ERROR_LOG_REG, MC1_IBECC_ECC_ERROR_LOG_REG, Controller);
            IbeccEccErrLog.Data = MrcReadCR64 (MrcData, LogOffset);
            MsrResult = MrcGetSetMcaStatus (MrcData, IbeccTestList[TestCount] == IbeccUncorr ? McaUncorrectable : McaCorrectable);
            TestIndex = Controller + ((IbeccTestList[TestCount] == IbeccUncorr) ? FusaTestNumIbecc0EccUncorrError : FusaTestNumIbecc0EccCorrError);
            FspDxCtcTestResult[TestIndex].CheckResults[0] = MsrResult ? FUSA_TEST_PASS : FUSA_TEST_FAIL;
            if (!MsrResult) {
              FspDxCtcTestResult[TestIndex].TestResult = FUSA_TEST_FAIL;
            } else if (FspDxCtcTestResult[TestIndex].TestResult != FUSA_TEST_FAIL) {
              // If there is already other subtest that failed, do not update it to pass.
              FspDxCtcTestResult[TestIndex].TestResult = FUSA_TEST_PASS;
            }

            // Clear Error Status and Injection Register
            IbeccEccErrLog.Data = MrcReadCR64 (MrcData, LogOffset);
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IbeccEccErrLog: 0x%lx\n", IbeccEccErrLog);
            IbeccEccErrLog.Bits.CERRSTS = 1;
            IbeccEccErrLog.Bits.MERRSTS = 1;
            MrcWriteCR64 (MrcData, LogOffset, IbeccEccErrLog.Data);
            IbeccEccInjControl.Data = 0;
            MrcWriteCR (MrcData, InjOffset, IbeccEccInjControl.Data);
            MrcGetSetMcaStatus (MrcData, McaClear);

            // Write to the address again after disable Error Injection to clear the error
            MrcGenerateTraffic (MrcData, Controller, McCount, TrafficWrite, FALSE);

            // Clear Error Status because the partial write will trigger read, and the error will be flagged again
            IbeccEccErrLog.Data = MrcReadCR64 (MrcData, LogOffset);
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "IbeccEccErrLog: 0x%lx\n", IbeccEccErrLog);
            IbeccEccErrLog.Bits.CERRSTS = 1;
            IbeccEccErrLog.Bits.MERRSTS = 1;
            MrcWriteCR64 (MrcData, LogOffset, IbeccEccErrLog.Data);
            MrcGetSetMcaStatus (MrcData, McaClear);
          }
        }
      }
      McCount++;
    }
  }

  // Print Test Result
  for (TestCount = 0; TestCount < ARRAY_COUNT (FspDxCtcTestResult); TestCount++) {
    TestResultPtr = &FspDxCtcTestResult[TestCount];
    FspDxCtcTestResult[TestCount].Crc32 = MrcCall->MrcAsmCrc32Calc (
      (UINT8 *) TestResultPtr,
      sizeof (FUSA_TEST_RESULT) - 4,
      0xffffffffU
    );
#ifdef MRC_DEBUG_PRINT
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "FspDxCtcTestResult[%d] TotalChecks: %d TestCount: %d TestResult: %s\n", TestCount, FspDxCtcTestResult[TestCount].TotalChecks, FspDxCtcTestResult[TestCount].TestNumber, TestResultString (FspDxCtcTestResult[TestCount].TestResult));
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Crc: 0x%x\n", FspDxCtcTestResult[TestCount].Crc32);
    for (SubTestCount = 0; SubTestCount < FspDxCtcTestResult[TestCount].TotalChecks; SubTestCount++) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "CheckResults[%d]: %s\n", SubTestCount, TestResultString (FspDxCtcTestResult[TestCount].CheckResults[SubTestCount]));
    }
#endif
  }
  MrcCall->MrcCopyMem ((UINT8 *) pFusaTestResult, (UINT8 *) &FspDxCtcTestResult[0], sizeof (FspDxCtcTestResult));
  return mrcSuccess;
}

