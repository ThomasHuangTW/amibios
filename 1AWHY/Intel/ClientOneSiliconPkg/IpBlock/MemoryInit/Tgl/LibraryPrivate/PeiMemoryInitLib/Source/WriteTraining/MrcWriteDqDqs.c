/** @file
  The third stage of the write training is determining the PI setting for
  each byte strobe to make sure that data is sent at the optimal location.
  In order to do that a pattern of alternating zeros and ones is written to
  a block of the memory, and then read out.  By identifying the location
  where it is farthest away from where errors are shown the DQS will be
  aligned to the center of the eye.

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
#include "MrcWriteDqDqs.h"
#include "MrcMemoryApi.h"
#include "MrcDdr4.h"
#include "MrcLpddr4.h"
#include "MrcLpddr5.h"
#include "MrcLpddr5Registers.h"
#include "MrcCpgcOffsets.h"
#include "MrcCpgcApi.h"
#include "Cpgc20TestCtl.h"
#include "MrcGears.h"
#include "MrcChipApi.h"
#include "MrcReadDqDqs.h"

/**
  Display DqVref value for Lpddr5 (used now for MR14/15 only)

  @param[in] MrcData       - Include all MRC global data.
  @param[in] MrIndex       - Index into internal MR array.
**/
void
DisplayMRContentFromHost (
  IN MrcParameters *const MrcData,
  IN MrcModeRegisterIndex         MrIndex
)
{
  MrcChannelOut   *ChannelOut;
  MrcOutput       *Outputs;
  UINT8  Controller;
  UINT8  Channel;
  UINT8  Rank;
  UINT8  Data;
  Outputs = &MrcData->Outputs;

  if ((MrIndex < mrIndexMR0) || (MrIndex >= mrIndexMax)) {
    MRC_DEBUG_MSG (&Outputs->Debug, MSG_LEVEL_NOTE, "\nMrIndex argument is out of bounds\n");
  }

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (MrcRankExist (MrcData, Controller, Channel, Rank) == 0) {
          continue;
        }
        Data = (UINT8) ChannelOut->Dimm[dDIMM0].Rank[Rank % MAX_RANK_IN_DIMM].MR[MrIndex];
        MRC_DEBUG_MSG (&Outputs->Debug, MSG_LEVEL_NOTE, "\nMC%u.C%u.R%u MR%d: 0x%X", Controller, Channel, Rank, (MrIndex + 1), Data); //(MrIndex + 1) works for MR14/15 only
      }
    } // Ch
  } // Controller
  MRC_DEBUG_MSG (&Outputs->Debug, MSG_LEVEL_NOTE, "\n");
}

/**
  This function executes the write timing centering.
  Center Tx DQS-DQ using moderate pattern with 1D eye.

  @param[in] MrcData  - Include all MRC global data.

  @retval MrcStatus   - If it succeeded, returns mrcSuccess
**/
MrcStatus
MrcWriteTimingCentering (
  IN     MrcParameters *const MrcData
  )
{
  MRC_MarginTypes MarginParam;
  MrcStatus       Status;
  INT64           RdRdsg;
  INT64           RdRddg;
  UINT8           ResetPerbit;
  UINT8           LoopCount;
  UINT8           StepSize;

  ResetPerbit = 0;
  StepSize = 0;
  LoopCount = 10;

  if (MrcData->Outputs.DdrType == MRC_DDR_TYPE_LPDDR4) {
    MarginParam = WrTLp4;
  } else if (MrcData->Outputs.DdrType == MRC_DDR_TYPE_LPDDR5) {
    MarginParam = WrTLp5;
    StepSize = 2;
  } else {
    MarginParam = WrT;
  }

  MrcRelaxReadToReadSameRank (MrcData, TRUE, &RdRdsg, &RdRddg);

  Status = DQTimeCentering1D (MrcData, MarginParam, ResetPerbit, StepSize, LoopCount, TRUE, FALSE);

  MrcRelaxReadToReadSameRank (MrcData, FALSE, &RdRdsg, &RdRddg);

  return Status;
}

/**
  This function is exclusively called for Lp5 to train tCWL before WriteTimeCentering2D call.
  Center Tx WCK-DQ using moderate pattern with 1D eye.

  @param[in] MrcData  - Include all MRC global data.

  @retval MrcStatus   - If it succeeded, returns mrcSuccess
**/
MrcStatus
MrcWeakWriteTimingCentering (
  IN     MrcParameters *const MrcData
) {

  MrcStatus       Status;
  INT64           RdRdsg;
  INT64           RdRddg;
  MrcOutput         *Outputs;
  Outputs = &MrcData->Outputs;

  MrcRelaxReadToReadSameRank (MrcData, TRUE, &RdRdsg, &RdRddg);

  Status = DQTimeCentering1D (MrcData, WrTLp5, 0, 2, 1, TRUE, FALSE);

  MrcRelaxReadToReadSameRank (MrcData, FALSE, &RdRdsg, &RdRddg);
  Outputs->Lp5WeakWrTimingDone = TRUE;
  return Status;
}

/**
  This function executes the write Voltage centering
  Center Tx DQ Vref using moderate pattern with 1D eye using PDA mode.

  @param[in] MrcData  - Include all MRC global data.

  @retval MrcStatus   - If it succeeded, returns mrcSuccess
**/
MrcStatus
MrcWriteVoltageCentering (
  IN     MrcParameters *const MrcData
  )
{
  MrcStatus Status;
  UINT8     LoopCount;

  INT64     RdRdsg;
  INT64     RdRddg;
  BOOLEAN   Lpddr5;
  Lpddr5 = (MrcData->Outputs.DdrType == MRC_DDR_TYPE_LPDDR5);

  LoopCount   = 10;
  if (Lpddr5) {
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
  }
  MrcRelaxReadToReadSameRank (MrcData, TRUE, &RdRdsg, &RdRddg);

  Status = DQTimeCentering1D (MrcData, WrV, 0, 0, LoopCount, TRUE, FALSE);

  MrcRelaxReadToReadSameRank (MrcData, FALSE, &RdRdsg, &RdRddg);
  if (Lpddr5) {
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
  }

  return Status;
}

/**
  this function executes the write timing centering in 2D.
    Final write timing centering using 2D algorithm and per bit optimization.

    @param[in] MrcData - Include all MRC global data.

    @retval MrcStatus -  If it succeeded, returns mrcSuccess

  **/
MrcStatus
MrcWriteTimingCentering2D (
  IN     MrcParameters *const MrcData
  )
{
  const MrcInput  *Inputs;
  MrcDebug        *Debug;
  MrcOutput       *Outputs;
  MrcStatus       Status;
  UINT8           EnPerBit;
  UINT8           EnRxDutyCycle;
  UINT8           ResetPerBit;
  UINT8           LoopCount;
  UINT8           En2D;
  //INT64           GetSetVal;

  Inputs = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug = &Outputs->Debug;
  Status = mrcSuccess;
  LoopCount = 15;
  EnRxDutyCycle = 0;

  if (!Inputs->WrTPbdDis) {
    EnPerBit = 1;
    ResetPerBit = 0;
    En2D = 0;

    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "Calling with EnRxDutyCycle = %d, EnPerBit = %d, ResetPerBit = %d En2D = %d\n",
      EnRxDutyCycle,
      EnPerBit,
      ResetPerBit,
      En2D
    );

    Status = DataTimeCentering2D (
      MrcData,
      Outputs->MarginResult,
      Outputs->McChBitMask,
      WrT,
      EnPerBit,
      EnRxDutyCycle,
      ResetPerBit,
      LoopCount,
      En2D,
      MRC_PRINTS_ON
    );

    if (Inputs->DqBitDccRerunInWrTPbd && (Status == mrcSuccess) && Outputs->Gear2) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nDQ BIT DCC Init Sweep being called within WrTPbd\n");
      //if ((Inputs->CpuModel == cmICL_ULX_ULT) && (Inputs->CpuStepping == csIclA0)) {
      //  GetSetVal = 0;
      //  MrcGetSetDdrIoGroupController0 (MrcData, GsmMccEnableDclk, WriteNoCache | PrintValue, &GetSetVal);
      //}

      //@todo Status = MrcDccDqBitInitSweep (MrcData);

      //if ((Inputs->CpuModel == cmICL_ULX_ULT) && (Inputs->CpuStepping == csIclA0)) {
      //  GetSetVal = 1;
      //  MrcGetSetDdrIoGroupController0 (MrcData, GsmMccEnableDclk, WriteNoCache | PrintValue, &GetSetVal);
      //  MrcResetSequence (MrcData);
      //}

      if (Status == mrcSuccess) {
        MRC_DEBUG_MSG (
          Debug,
          MSG_LEVEL_NOTE,
          "Repeat Calling with EnRxDutyCycle = %d, EnPerBit = %d, ResetPerBit = %d En2D = %d\n",
          EnRxDutyCycle,
          EnPerBit,
          ResetPerBit,
          En2D
        );

        Status = DataTimeCentering2D (
          MrcData,
          Outputs->MarginResult,
          Outputs->McChBitMask,
          WrT,
          EnPerBit,
          EnRxDutyCycle,
          ResetPerBit,
          LoopCount,
          En2D,
          MRC_PRINTS_ON
        );
      }
    }
    //MrcPerBitDeskew (MrcData, Outputs->MarginResult, WrT);
  }

  if (mrcSuccess == Status) {
    EnPerBit = 0;
    ResetPerBit = 0;
    En2D = 1;
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "\nCalling with EnRxDutyCycle = %d, EnPerBit = %d, ResetPerBit = %d En2D = %d\n",
      EnRxDutyCycle,
      EnPerBit,
      ResetPerBit,
      En2D
    );

    Status = DataTimeCentering2D (
      MrcData,
      Outputs->MarginResult,
      Outputs->McChBitMask,
      WrT,
      EnPerBit,
      EnRxDutyCycle,
      ResetPerBit,
      LoopCount,
      En2D,
      MRC_PRINTS_ON
    );
  }

  return Status;
}

/**
  Check Margin Limits by utilizing box test.

  @param[in, out] MrcData - Include all MRC global data.

  @retval MrcStatus -  mrcSuccess if succeeded
**/
MrcStatus
MrcMarginLimitCheck (
  IN OUT MrcParameters *const MrcData
  )
{
  const MrcInput      *Inputs;
  MrcDebug            *Debug;
  const MRC_FUNCTION  *MrcCall;
  MrcOutput           *Outputs;
  MrcStatus           Status;
  MrcStatus           Pass;
  INT64               GetSetDis;
  INT64               CmdTriStateSave[MAX_CONTROLLER][MAX_CHANNEL];
  UINT8               LoopCount;
  UINT8               Controller;
  UINT8               Channel;
  BOOLEAN             Lpddr;
  UINT8               McChBitMask;
  UINT8               Rank;
  UINT8               RankMask;
  UINT8               Param;
  UINT8               ParamV;
  UINT8               MarginLevel;
  UINT8               MarginLevelMask;
  UINT8               TimingSign;
  UINT8               VoltageSign;
  UINT8               SignalIdx;
  MarginCheckPoint    MarginCheckL1Table[MAX_MARGIN_CHECK];
  MarginCheckPoint    MarginCheckL2Table[MAX_MARGIN_CHECK];
  MarginCheckPoint    MarginPoint;
  MarginCheckPoint    *MarginPointTemp;
  BOOLEAN             MarginCheckBoth;
  MarginCheckMode     MarginCheckResult;
  UINT8               MaxChannels;
  UINT8               FailResultsT[MAX_MARGIN_CHECK][MAX_RANK_IN_CHANNEL][MAX_EDGES];
  UINT8               FailResultsV[MAX_MARGIN_CHECK][MAX_RANK_IN_CHANNEL][MAX_EDGES];

#ifdef MRC_DEBUG_PRINT
  // Margin check strings are used for debug printing
  // Note: The order needs to same as MarginCheckMode Enum
  static const char *MarginCheckStr[] = {
    "Pass",
    "L1",
    "L2",
    "L1/L2"
  };
#endif

  Inputs = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;
  Outputs = &MrcData->Outputs;
  Debug = &Outputs->Debug;
  MaxChannels = Outputs->MaxChannels;
  Lpddr = Outputs->Lpddr;
  Status = mrcSuccess;
  GetSetDis = 0;
  MrcCall->MrcSetMem ((UINT8 *) FailResultsT, sizeof (FailResultsT), 0);
  MrcCall->MrcSetMem ((UINT8 *) FailResultsV, sizeof (FailResultsV), 0);
  MrcCall->MrcSetMem ((UINT8 *) CmdTriStateSave, sizeof (CmdTriStateSave), 0);
  MrcCall->MrcSetMem ((UINT8 *) MarginCheckL1Table, sizeof (MarginCheckL1Table), 0);
  MrcCall->MrcSetMem ((UINT8 *) MarginCheckL2Table, sizeof (MarginCheckL2Table), 0);


  MarginCheckBoth = (Inputs->MarginLimitCheck == MARGIN_CHECK_BOTH);

  // Enable command tri state during Margin Check
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (Lpddr, Channel)) {
        // For LPDDR4/5, only program register on even channels.
        continue;
      }
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, ReadFromCache, &CmdTriStateSave[Controller][Channel]);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, WriteCached, &GetSetDis);
    }
  }

  // Setup Loop Count
  LoopCount = (Inputs->RMTLoopCount != 0) ? Inputs->RMTLoopCount : 17;

  // Setup L1 Table
  MarginCheckL1Table[0].TimingType = RdT;
  MarginCheckL1Table[0].VoltageType = RdV;
  MarginCheckL1Table[1].TimingType = WrT;
  MarginCheckL1Table[1].VoltageType = WrV;
  MarginCheckL1Table[2].TimingType = CmdT;
  MarginCheckL1Table[2].VoltageType = CmdV;

  for (SignalIdx = 0; SignalIdx < MAX_MARGIN_CHECK; SignalIdx++) {
    Param = MarginCheckL1Table[SignalIdx].TimingType;
    ParamV = MarginCheckL1Table[SignalIdx].VoltageType;
    MarginCheckL1Table[SignalIdx].TimingMargin = (UINT8) MrcGetUpmPwrLimit(MrcData, Param, LoopCount, RetrainLimit) - (Lpddr ? 4 : 5);
    MarginCheckL1Table[SignalIdx].VoltageMargin = (UINT8) MrcGetUpmPwrLimit(MrcData, ParamV, LoopCount, RetrainLimit) - (Lpddr ? 4 : 5);
  }

#ifdef MRC_DEBUG_PRINT
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "L1 limits:\n");
  for (SignalIdx = 0; SignalIdx < MAX_MARGIN_CHECK; SignalIdx++) {
    Param = MarginCheckL1Table[SignalIdx].TimingType;
    ParamV = MarginCheckL1Table[SignalIdx].VoltageType;
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " %s:\t%d\t%s:\t%d\n",
      gMarginTypesStr[Param], MarginCheckL1Table[SignalIdx].TimingMargin,
      gMarginTypesStr[ParamV], MarginCheckL1Table[SignalIdx].VoltageMargin
    );
  }
#endif // MRC_DEBUG_PRINT

  // Setup L2 table
  for (SignalIdx = 0; SignalIdx < MAX_MARGIN_CHECK; SignalIdx++) {
    MarginCheckL2Table[SignalIdx].TimingType = MarginCheckL1Table[SignalIdx].TimingType;
    MarginCheckL2Table[SignalIdx].TimingMargin = (INT8) ((MarginCheckL1Table[SignalIdx].TimingMargin * Inputs->MarginLimitL2) / 100);
    MarginCheckL2Table[SignalIdx].VoltageType = MarginCheckL1Table[SignalIdx].VoltageType;
    MarginCheckL2Table[SignalIdx].VoltageMargin = (INT8) ((MarginCheckL1Table[SignalIdx].VoltageMargin * Inputs->MarginLimitL2) / 100);
  }

  for (SignalIdx = 0; SignalIdx < MAX_MARGIN_CHECK; SignalIdx++) {
    Param = MarginCheckL1Table[SignalIdx].TimingType;
    // Note: The following statement depends on the order of MarginCheckL1Table.
    if (Param == RdT) {
      // Test Margin for RdT/RdV, WrT/WrV
      // SOE=1, EnCADB=0, EnCKE=0 SOE=1 sets bit12 of REUT_CH_ERR_CTL
      SetupIOTestBasicVA (MrcData, Outputs->McChBitMask, LoopCount, NSOE, 0, 0, 8, PatWrRd, 0, 0);
    } else if (Param == CmdT) {
      SetupIOTestCADB (MrcData, Outputs->McChBitMask, LoopCount, NSOE, 1, 0);
    }

    for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
      // Select rank for REUT test
      RankMask = 1 << Rank;

      McChBitMask = 0;
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          McChBitMask |= SelectReutRanks (MrcData, Controller, Channel, RankMask, FALSE, 0);
        }
      }

      // Continue with next rank if this rank is not present on any channel
      if (McChBitMask == 0) {
        continue;
      }

      for (MarginLevel = MARGIN_CHECK_L2; MarginLevel > MARGIN_CHECK_DISABLE; MarginLevel--) {

        // check wether to run margin level
        MarginLevelMask = 1 << (MarginLevel - 1);
        if ((MarginLevelMask & Inputs->MarginLimitCheck) == 0) {
          continue;
        }

        // MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Rank%d MarginLevel: %d\n", Rank, MarginLevel);
        if (MarginLevel == MARGIN_CHECK_L2) {
          MarginPointTemp = &MarginCheckL2Table[SignalIdx];
        } else {
          MarginPointTemp = &MarginCheckL1Table[SignalIdx];
        }

        MrcCall->MrcCopyMem ((UINT8 *) &MarginPoint, (UINT8 *) MarginPointTemp, sizeof (MarginPoint));

        for (TimingSign = 0; TimingSign < 2; TimingSign++) {
          // Skip testing point on L1 check if L2 check passed
          if ((MarginLevel == MARGIN_CHECK_L1) && (FailResultsT[SignalIdx][Rank][TimingSign] != MARGIN_CHECK_L2 && MarginCheckBoth)) {
            continue;
          }
          MarginPoint.TimingMargin = MarginPointTemp->TimingMargin * ((TimingSign * 2) - 1);
          // test margin point
          if (Param == CmdT) {
            Pass = MrcCmdPointTest (MrcData, McChBitMask, RankMask, &MarginPoint, MarginPoint.TimingType);
          } else {
            Pass = MrcDataPointTest (MrcData, McChBitMask, RankMask, &MarginPoint, MarginPoint.TimingType);
          }
          if (Pass != mrcSuccess) {
            FailResultsT[SignalIdx][Rank][TimingSign] = ((MarginLevel == MARGIN_CHECK_L1) && MarginCheckBoth) ? MARGIN_CHECK_BOTH : MarginLevel;
          }
        } // TimingSign

        for (VoltageSign = 0; VoltageSign < 2; VoltageSign++) {
          // Skip testing point on L1 check if L2 check passed
          if ((MarginLevel == MARGIN_CHECK_L1) && (FailResultsV[SignalIdx][Rank][VoltageSign] != MARGIN_CHECK_L2 && MarginCheckBoth)) {
            continue;
          }
          MarginPoint.VoltageMargin = MarginPointTemp->VoltageMargin * ((VoltageSign * 2) - 1);
          // test margin point
          if (Param == CmdT) {
            Pass = MrcCmdPointTest (MrcData, McChBitMask, RankMask, &MarginPoint, MarginPoint.VoltageType);
          } else {
            Pass = MrcDataPointTest (MrcData, McChBitMask, RankMask, &MarginPoint, MarginPoint.VoltageType);
          }
          if (Pass != mrcSuccess) {
            FailResultsV[SignalIdx][Rank][VoltageSign] = ((MarginLevel == MARGIN_CHECK_L1) && MarginCheckBoth) ? MARGIN_CHECK_BOTH : MarginLevel;
          }
        } // VoltageSign
      } // MarginLevel
    }  // Rank
  }  // Param

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Margin Check level\nParams: \tRdT/RdV\t\t\t\tWrT/WrV\t\t\t\tCmdT/CmdV\n");
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\t\t+V\t-V\t+T\t-T\t+V\t-V\t+T\t-T\t+V\t-V\t+T\t-T");

  MarginCheckResult = 0;

  // Find the Worst level result
  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    if (((1 << Rank) & Outputs->ValidRankMask) == 0) {
      // Skip if this rank is not present on any of the channels
      continue;
    }

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nR%d\t\t", Rank);

    for (SignalIdx = 0; SignalIdx < MAX_MARGIN_CHECK; SignalIdx++) {
      for (TimingSign = 0; TimingSign < 2; TimingSign++) {
        if (MarginCheckResult < FailResultsT[SignalIdx][Rank][TimingSign]) {
          MarginCheckResult = FailResultsT[SignalIdx][Rank][TimingSign];
        }
      }  // TimingSign
      for (VoltageSign = 0; VoltageSign < 2; VoltageSign++) {
        if (MarginCheckResult < FailResultsV[SignalIdx][Rank][VoltageSign]) {
          MarginCheckResult = FailResultsV[SignalIdx][Rank][VoltageSign];
        }
      }// VoltageSign
      MRC_DEBUG_MSG (Debug,
        MSG_LEVEL_NOTE,
        "%s\t%s\t%s\t%s\t",
        MarginCheckStr[FailResultsV[SignalIdx][Rank][1]],
        MarginCheckStr[FailResultsV[SignalIdx][Rank][0]],
        MarginCheckStr[FailResultsT[SignalIdx][Rank][1]],
        MarginCheckStr[FailResultsT[SignalIdx][Rank][0]]);
    }  // SignalIdx
  }  // Rank

  // Determine if a reset w/ full training boot required
  Status = (MarginCheckResult == Inputs->MarginLimitCheck) ? mrcResetFullTrain : mrcSuccess;


  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nmargin check result:%s Frequency %d \n", MarginCheckStr[MarginCheckResult], Outputs->Frequency);

  if (Status == mrcResetFullTrain) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Margin Check Failed - reset and full train boot required\n");
  }

  // Restore command tri state setting
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (Lpddr, Channel)) {
        // For LPDDR4/5, only program register on even channels.
        continue;
      }
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, WriteCached, &CmdTriStateSave[Controller][Channel]);
    }
  }

  return Status;
}

/**
  Measure margins across various parameters

  @param[in, out] MrcData - Include all MRC global data.

  @retval MrcStatus -  mrcSuccess if succeeded
**/
MrcStatus
MrcRankMarginTool (
  IN OUT MrcParameters *const MrcData
  )
{
  static const UINT16 mode = 0;
  const MrcInput      *Inputs;
  MrcIntOutput        *MrcIntData;
  MrcDebug            *Debug;
  const MRC_FUNCTION  *MrcCall;
  MrcOutput           *Outputs;
  MrcControllerOut    *ControllerOut;
  MrcChannelOut       *ChannelOut;
  MrcCommandMargin    *CommandOut;
  MrcRecvEnMargin     *RecvEnOut;
  MrcWrLevelMargin    *WrLevelOut;
  MrcStatus           Status;
  UINT32              BERStats[4];
  UINT16              MarginResultEvenOddUI[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES];
  UINT8               Rank;
  UINT8               Param;
  UINT8               RankMask;
  UINT8               Controller;
  UINT8               Channel;
  UINT8               Byte;
  UINT8               Bit;
  UINT8               LcLoop;
  UINT8               BMap[MAX_SDRAM_IN_DIMM];
  UINT8               McChBitMask;
  UINT8               MaxMargin;
  UINT8               DqLoopCount;
  UINT8               CmdLoopCount;
  UINT8               MaxChannels;
  UINT8               EvenOddUIErr;
  INT8                VrefOffsets[2];
  BOOLEAN             Lpddr;
  BOOLEAN             Lpddr5;
  MC0_CH0_CR_CADB_CFG_STRUCT  CadbConfig;

  BOOLEAN             SkipVref;
  BOOLEAN             SkipPrint;

  Inputs      = &MrcData->Inputs;
  MrcIntData  = (MrcIntOutput *) MrcData->IntOutputs.Internal;
  MrcCall     = Inputs->Call.Func;
  Outputs     = &MrcData->Outputs;
  Debug       = &Outputs->Debug;
  Status      = mrcSuccess;
  Lpddr       = Outputs->Lpddr;
  Lpddr5      = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5);
  MaxChannels = Outputs->MaxChannels;
  MrcCall->MrcSetMem ((UINT8 *) BERStats, sizeof (BERStats), 0);
  MrcCall->MrcSetMem ((UINT8 *) VrefOffsets, sizeof (VrefOffsets), 0);
  EvenOddUIErr = MrcIntData->EvenOddUIErr;

  if (Outputs->DdrType == MRC_DDR_TYPE_DDR4) {
    Status = MrcResetSequence (MrcData); // Make sure a DDR4 DLL reset is triggered before RMT
  }

  // New local variable for Even and Odd UI errors so that it doesnt clober the last MarginResult from previous training.
  // initialize
  if (EvenOddUIErr!= 0) {
    for (Controller = 0;  Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (MrcRankExist (MrcData, Controller, Channel, Rank)) {

            MarginResultEvenOddUI[LastRcvEna][Rank][Controller][Channel][0][0] = Outputs->MarginResult[LastRcvEna][Rank][Controller][Channel][0][0];
            MarginResultEvenOddUI[LastRcvEna][Rank][Controller][Channel][0][1] = Outputs->MarginResult[LastRcvEna][Rank][Controller][Channel][0][1];

            MarginResultEvenOddUI[LastWrLevel][Rank][Controller][Channel][0][0] = Outputs->MarginResult[LastWrLevel][Rank][Controller][Channel][0][0];
            MarginResultEvenOddUI[LastWrLevel][Rank][Controller][Channel][0][1] = Outputs->MarginResult[LastWrLevel][Rank][Controller][Channel][0][1];

            MarginResultEvenOddUI[LastRxT][Rank][Controller][Channel][0][0] = Outputs->MarginResult[LastRxT][Rank][Controller][Channel][0][0];
            MarginResultEvenOddUI[LastRxT][Rank][Controller][Channel][0][1] = Outputs->MarginResult[LastRxT][Rank][Controller][Channel][0][1];

            MarginResultEvenOddUI[LastTxT][Rank][Controller][Channel][0][0] = Outputs->MarginResult[LastTxT][Rank][Controller][Channel][0][0];
            MarginResultEvenOddUI[LastTxT][Rank][Controller][Channel][0][1] = Outputs->MarginResult[LastTxT][Rank][Controller][Channel][0][1];

            MarginResultEvenOddUI[LastRxV][Rank][Controller][Channel][0][0] = Outputs->MarginResult[LastRxV][Rank][Controller][Channel][0][0];
            MarginResultEvenOddUI[LastRxV][Rank][Controller][Channel][0][1] = Outputs->MarginResult[LastRxV][Rank][Controller][Channel][0][1];

            MarginResultEvenOddUI[LastCmdT][Rank][Controller][Channel][0][0] = Outputs->MarginResult[LastCmdT][Rank][Controller][Channel][0][0];
            MarginResultEvenOddUI[LastCmdT][Rank][Controller][Channel][0][1] = Outputs->MarginResult[LastCmdT][Rank][Controller][Channel][0][1];

            MarginResultEvenOddUI[LastCmdV][Rank][Controller][Channel][0][0] = Outputs->MarginResult[LastCmdV][Rank][Controller][Channel][0][0];
            MarginResultEvenOddUI[LastCmdV][Rank][Controller][Channel][0][1] = Outputs->MarginResult[LastCmdV][Rank][Controller][Channel][0][1];
          } //RankExist
        } // Rank
      } // Ch
    } //Controller
  } //EvenOddUI

  for (LcLoop = 0; LcLoop < (sizeof (BMap) / sizeof (BMap[0])); LcLoop++) {
    BMap[LcLoop] = LcLoop;
  }

  if (Inputs->BootMode == bmFast) {
    // Go to CPCG mode
    MrcSetNormalMode (MrcData, FALSE);
  }

#if DATA_EYE_MARGIN_SUPPORT
  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    MaxMargin = GetVrefOffsetLimits (MrcData, WrV);
    EyeMargin (MrcData, 1 << Rank, WrT, WrV, 0, 0, -MAX_POSSIBLE_TIME, MAX_POSSIBLE_TIME, MaxMargin, 15, 1);
    MaxMargin = GetVrefOffsetLimits (MrcData, RdV);
    EyeMargin (MrcData, 1 << Rank, RdT, RdV, 0, 0, -MAX_POSSIBLE_TIME, MAX_POSSIBLE_TIME, MaxMargin, 15, 1);
  }
#endif

#if CMD_EYE_MARGIN_SUPPORT
  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    for (Param = 0; Param < MrcIterationCmd; Param++) {
      EyeMargin (MrcData, 1 << Rank, CmdT, CmdV, Param, 0x1F, -63, 63, 64, 10, 1);
    } // Param
  } // Rank
#endif

  DqLoopCount = 17;
  CmdLoopCount = 17;


  // Data Margins
  // SOE=1, EnCADB=0, EnCKE=0 SOE=1 sets bit12 of REUT_CH_ERR_CTL
  // @todo Update with McChBitMask
  SetupIOTestBasicVA (MrcData, Outputs->ValidChBitMask, DqLoopCount, NSOE, 0, 0, 8, PatWrRd, 0, 0);

  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    // Select rank for REUT test
    RankMask  = 1 << Rank;
    McChBitMask = 0;
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        McChBitMask |= SelectReutRanks (MrcData, Controller, Channel, RankMask, FALSE, 0);
      }
    }
    // Continue with next rank if this rank is not present on any channel
    if (!(McChBitMask)) {
      continue;
    }

    for (Param = RcvEna; Param <= WrLevel; Param++) {
      if ((Param == WrDqsT) || ((Param == WrLevel) && Lpddr5)) {
        continue;
      } else if ((EvenOddUIErr != 0) && ((Param != RdT) && (Param != WrT))) { // Skip all other parameters for RMT even odd
        continue;
      }
      // For Write/Read timing margining, we want to run traffic with Rd->Rd turnaround times of 4 and 5.
      // This statement depends on the order of MRC_MarginTypes.  If this enum's order changes, this
      // statement must change.
      if (Param == RcvEna) {
        Outputs->DQPat = Lpddr ? RdRdTA_All : RdRdTA;
      } else {
        Outputs->DQPat = BasicVA;
      }
      if ((Param == RdV) || (Param == WrV)) {
        MaxMargin = GetVrefOffsetLimits (MrcData, Param);
      } else {
        MaxMargin = MAX_POSSIBLE_TIME;
      }

      if (EvenOddUIErr != 0) {
        Status = MrcGetBERMarginByte (
          MrcData,
          MarginResultEvenOddUI,
          McChBitMask,
          RankMask,
          RankMask,
          (Param == RcvEna) ? RcvEnaX : Param,
          mode,
          BMap,
          0,
          MaxMargin,
          0,
          BERStats
        );
        // Put worst case margin into the given Rank
        GetMarginCh (MrcData, MarginResultEvenOddUI, (Param == RcvEna) ? RcvEnaX : Param, RankMask, Rank);
      } else {
        Status = MrcGetBERMarginByte (
          MrcData,
          Outputs->MarginResult,
          McChBitMask,
          RankMask,
          RankMask,
          (Param == RcvEna) ? RcvEnaX : Param,
          mode,
          BMap,
          0,
          MaxMargin,
          0,
          BERStats
        );
        // Put worst case margin into the given Rank
        GetMarginCh (MrcData, Outputs->MarginResult, (Param == RcvEna) ? RcvEnaX : Param, RankMask, Rank);
      }
    } //Margin Param
  } // Rank

  if (EvenOddUIErr == 0) { //We skip CCC margining for RMT even odd
    SetupIOTestCADB (MrcData, Outputs->McChBitMask, CmdLoopCount, NSOE, 1, 0);

    for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
      // Select rank for REUT test
      RankMask  = 1 << Rank;
      McChBitMask = 0;
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          McChBitMask |= SelectReutRanks (MrcData, Controller, Channel, RankMask, FALSE, 0);
        }
      }
      // Continue with next rank if this rank is not present on any channel
      if (!(McChBitMask)) {
        continue;
      }

      // Run test for Command Timing
      SkipVref  = TRUE;
      SkipPrint = TRUE;
      MrcBlockTrainResetToggle (MrcData, FALSE);
      if (Lpddr) {
        CmdLinearFindEdgesLpddr (MrcData, MrcIterationClock, McChBitMask, RankMask, 0x1F, 0x1, !SkipPrint); // 1F means all CMD groups
      } else {
        CmdLinearFindEdges (MrcData, MrcIterationClock, McChBitMask, RankMask, 3, -64, 64, 6, 1, VrefOffsets, SkipPrint, SkipVref);
      }
      // Restore centered value
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
            ShiftPIforCmdTraining (MrcData, Controller, Channel, MrcIterationClock, RankMask, MRC_IGNORE_ARG_8, 0, 0);
          }
        }
      }
      Status = MrcResetSequence (MrcData);
      MrcBlockTrainResetToggle (MrcData, TRUE);

       // Run test for Cmd Voltage
      MaxMargin = GetVrefOffsetLimits (MrcData, CmdV);
      Status = MrcGetBERMarginCh (
        MrcData,
        Outputs->MarginResult,
        McChBitMask,
        (Lpddr) ? RankMask : 0xFF,
        RankMask,
        CmdV,
        mode,
        0,
        MaxMargin,
        0,
        BERStats
      );

      Status = MrcResetSequence (MrcData);
    } // Rank
  } // CCC margining

  for (Rank = 0; Rank < MAX_RANK_IN_DIMM; Rank++) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      ControllerOut = &Outputs->Controller[Controller];
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
          ChannelOut        = &ControllerOut->Channel[Channel];
          CommandOut        = &ChannelOut->Command[Rank];
          CommandOut->Left  = (UINT8) (Outputs->MarginResult[LastCmdT][Rank][Controller][Channel][0][0] / 10);
          CommandOut->Right = (UINT8) (Outputs->MarginResult[LastCmdT][Rank][Controller][Channel][0][1] / 10);
          CommandOut->Low   = (UINT8) (Outputs->MarginResult[LastCmdV][Rank][Controller][Channel][0][0] / 10);
          CommandOut->High  = (UINT8) (Outputs->MarginResult[LastCmdV][Rank][Controller][Channel][0][1] / 10);
          RecvEnOut         = &ChannelOut->ReceiveEnable[Rank];
          RecvEnOut->Left   = (UINT8) (Outputs->MarginResult[LastRcvEna][Rank][Controller][Channel][0][0] / 10);
          RecvEnOut->Right  = (UINT8) (Outputs->MarginResult[LastRcvEna][Rank][Controller][Channel][0][1] / 10);
          WrLevelOut        = &ChannelOut->WriteLevel[Rank];
          WrLevelOut->Left  = (UINT8) (Outputs->MarginResult[LastWrLevel][Rank][Controller][Channel][0][0] / 10);
          WrLevelOut->Right = (UINT8) (Outputs->MarginResult[LastWrLevel][Rank][Controller][Channel][0][1] / 10);
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            for (Bit = 0; Bit < MAX_BITS; Bit++) {
              ChannelOut->RxDqPb[Rank][Byte][Bit].Left      = (UINT8) (Outputs->MarginResult[LastRxT][Rank][Controller][Channel][0][0] / 10);
              ChannelOut->RxDqPb[Rank][Byte][Bit].Right     = (UINT8) (Outputs->MarginResult[LastRxT][Rank][Controller][Channel][0][1] / 10);
              ChannelOut->TxDqPb[Rank][Byte][Bit].Left      = (UINT8) (Outputs->MarginResult[LastTxT][Rank][Controller][Channel][0][0] / 10);
              ChannelOut->TxDqPb[Rank][Byte][Bit].Right     = (UINT8) (Outputs->MarginResult[LastTxT][Rank][Controller][Channel][0][1] / 10);
              ChannelOut->RxDqVrefPb[Rank][Byte][Bit].Low   = (UINT8) (Outputs->MarginResult[LastRxV][Rank][Controller][Channel][0][0] / 10);
              ChannelOut->RxDqVrefPb[Rank][Byte][Bit].High  = (UINT8) (Outputs->MarginResult[LastRxV][Rank][Controller][Channel][0][1] / 10);
              ChannelOut->TxDqVrefPb[Rank][Byte][Bit].Low   = (UINT8) (Outputs->MarginResult[LastTxV][Rank][Controller][Channel][0][0] / 10);
              ChannelOut->TxDqVrefPb[Rank][Byte][Bit].High  = (UINT8) (Outputs->MarginResult[LastTxV][Rank][Controller][Channel][0][1] / 10);
            } // Bit
          } // Byte
        } // MrcRankExist
      } // Channel
    } // Controller
  } // for Rank

  // Disable CADB Deselects after RMT
  CadbConfig.Data = 0;
  Cadb20ConfigRegWrite (MrcData, CadbConfig);

  if (Lpddr5) {
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
  }
#ifdef MRC_DEBUG_PRINT
  if (EvenOddUIErr == 0) { //Composite UI Errors
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Rank Margin Testing for Composite UI errors: DQ LC = %d, Cmd LC = %d\n\n", DqLoopCount, CmdLoopCount);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%sRMT\nParams:\t\t%s", gStartTagStr, GsmGtDebugStrings[RecEnDelay]);
    if (!Lpddr5) {
      MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t\t%s", GsmGtDebugStrings[TxDqsDelay]);
    }
     MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "\t%s\t%s\t  %s\t  %s\t %s\t %s\n",
      "RxDqsDelay", GsmGtDebugStrings[TxDqDelay], GsmGtDebugStrings[RxVref], GsmGtDebugStrings[TxVref],
      GsmGtDebugStrings[ClkGrpPi], GsmGtDebugStrings[CmdVref]
    );
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.C%u.R%u:\t", Controller, Channel, Rank);
            MRC_DEBUG_MSG (
              Debug,
              MSG_LEVEL_NOTE,
              "%4d %4d",
              (((INT16)Outputs->MarginResult[LastRcvEna][Rank][Controller][Channel][0][0]) * 4) / -10,
              (Outputs->MarginResult[LastRcvEna][Rank][Controller][Channel][0][1] * 4) / 10
              );
            if (!Lpddr5) {
              MRC_DEBUG_MSG (
                Debug,
                MSG_LEVEL_NOTE,
                "\t%4d %4d",
                ((INT16) Outputs->MarginResult[LastWrLevel][Rank][Controller][Channel][0][0]) / -10,
                Outputs->MarginResult[LastWrLevel][Rank][Controller][Channel][0][1] / 10
                );
            }
            MRC_DEBUG_MSG (
              Debug,
              MSG_LEVEL_NOTE,
              "\t%4d %4d\t%4d %4d\t%4d %4d\t%4d %4d\t%4d %4d\t%4d %4d\n",
              ((INT16) Outputs->MarginResult[LastRxT][Rank][Controller][Channel][0][0]) / -10,
              Outputs->MarginResult[LastRxT][Rank][Controller][Channel][0][1] / 10,
              ((INT16) Outputs->MarginResult[LastTxT][Rank][Controller][Channel][0][0]) / -10,
              Outputs->MarginResult[LastTxT][Rank][Controller][Channel][0][1] / 10,
              ((INT16) Outputs->MarginResult[LastRxV][Rank][Controller][Channel][0][0]) / -10,
              Outputs->MarginResult[LastRxV][Rank][Controller][Channel][0][1] / 10,
              ((INT16) Outputs->MarginResult[LastTxV][Rank][Controller][Channel][0][0]) / -10,
              Outputs->MarginResult[LastTxV][Rank][Controller][Channel][0][1] / 10,
              ((INT16) Outputs->MarginResult[LastCmdT][Rank][Controller][Channel][0][0]) / -10,
              Outputs->MarginResult[LastCmdT][Rank][Controller][Channel][0][1] / 10,
              ((INT16) Outputs->MarginResult[LastCmdV][Rank][Controller][Channel][0][0]) / -10,
              Outputs->MarginResult[LastCmdV][Rank][Controller][Channel][0][1] / 10
            );
          }
        } // Rank
      } // Ch
    } //Controller
  } else { // Even or Odd UI Err Print
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Rank Margin Testing for %s UI errors: DQ LC = %d, Cmd LC = %d\n\n", (EvenOddUIErr == 2) ? "EVEN" : "ODD", DqLoopCount, CmdLoopCount);
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "%s\nParams:\t\t%s\t%s\n",
      (EvenOddUIErr == 2) ? "START_RMT_EVEN" : "START_RMT_ODD", "RxDqsDelay", GsmGtDebugStrings[TxDqDelay]
    );

    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.C%u.R%u:\t", Controller, Channel, Rank);
            MRC_DEBUG_MSG (
              Debug,
              MSG_LEVEL_NOTE,
              "%4d %4d\t%4d %4d\n",
              ((INT16) MarginResultEvenOddUI[LastRxT][Rank][Controller][Channel][0][0]) / -10,
              MarginResultEvenOddUI[LastRxT][Rank][Controller][Channel][0][1] / 10,
              ((INT16) MarginResultEvenOddUI[LastTxT][Rank][Controller][Channel][0][0]) / -10,
              MarginResultEvenOddUI[LastTxT][Rank][Controller][Channel][0][1] / 10
            );
          }
        } // Rank
      } // Ch
    } //Controller
  } // Even or Odd UI Err Print
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%sRMT\n", gStopTagStr);
#endif

  if (Inputs->BootMode == bmFast) {
    // Go to Normal mode
    MrcSetNormalMode (MrcData, TRUE);
  }
  if (Lpddr5) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%sTxVref\n", gStartTagStr);
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%sTxVref\n", gStopTagStr);
  }

  return Status;
}

/**
  Measure even UI error and odd UI error margins across various RxDqs and TxDq

  @param[in, out] MrcData - Include all MRC global data.

  @retval MrcStatus -  mrcSuccess if succeeded
**/
MrcStatus
MrcRmtEvenOdd (
  IN OUT MrcParameters *const MrcData
  )
{
  MrcIntOutput  *MrcIntData;
  MrcStatus     Status;
  UINT8         EvenOddRmt;

  MrcIntData  = (MrcIntOutput *) MrcData->IntOutputs.Internal;
  Status      = mrcSuccess;

  // Save the initial value of EvenOddUIErr
  EvenOddRmt = MrcIntData->EvenOddUIErr;
  MrcIntData->EvenOddUIErr = 2;
  Status = MrcRankMarginTool (MrcData);
  MrcIntData->EvenOddUIErr = 1;
  Status |= MrcRankMarginTool (MrcData);

  // Restore the initial value of EvenOddUIErr so that MrcRankMarginTool will run composite UI Err
  MrcIntData->EvenOddUIErr = EvenOddRmt;

  return Status;
}

/**
  Measure margins across various parameters

  @param[in, out] MrcData - Include all MRC global data.

  @retval MrcStatus -  mrcSuccess if succeeded
**/
MrcStatus
MrcRankMarginToolBit (
  IN OUT MrcParameters *const MrcData
  )
{
  const MrcInput      *Inputs;
  MrcDebug            *Debug;
  MrcOutput           *Outputs;
  MrcControllerOut    *ControllerOut;
  MrcChannelOut       *ChannelOut;
  MrcStatus           Status;
  UINT8               PerBitMarginResult[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_BITS][MAX_EDGES];
  UINT16              MarginBit[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_BITS][MAX_EDGES];
  UINT16              MarginByte[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES];
  UINT8               Rank;
  UINT8               RankMask;
  UINT8               Param;
  UINT8               Controller;
  UINT8               Channel;
  UINT8               Byte;
  UINT8               Bit;
  UINT16              *BitResult;
  UINT8               Edge;
  UINT8               McChBitMask;
  UINT8               LoopCount;
  UINT8               ResultType;
  UINT8               MaxMargin;
  UINT8               MaxChannels;
  BOOLEAN             Lpddr5;
#ifdef MRC_DEBUG_PRINT
  UINT8               BitIndex;
#endif

  Inputs      = &MrcData->Inputs;
  Outputs     = &MrcData->Outputs;
  Debug       = &Outputs->Debug;
  MaxChannels = Outputs->MaxChannels;
  Lpddr5 = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5);
  Status      = mrcSuccess;

  if (Inputs->BootMode == bmFast) {
    // Set CPGC mode
    MrcSetNormalMode (MrcData, FALSE);
  }

  if (Inputs->RMTLoopCount != 0) {
    LoopCount  = Inputs->RMTLoopCount;
  } else {
    LoopCount  = 17;
  }

  // Data Margins
  // SOE=1, EnCADB=0, EnCKE=0 SOE=1 sets bit12 of REUT_CH_ERR_CTL
  SetupIOTestBasicVA (MrcData, Outputs->McChBitMask, LoopCount, NSOE, 0, 0, 8, PatWrRd, 0, 0);

  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    // Select rank for REUT test
    RankMask  = 1 << Rank;
    McChBitMask = 0;
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        McChBitMask |= SelectReutRanks (MrcData, Controller, Channel, RankMask, FALSE, 0);
      }
    }
    // Continue with next rank if this rank is not present on any channel
    if (!(McChBitMask)) {
      continue;
    }

    for (Param = RdT; Param < WrLevel; Param++) {
      if (Param == WrDqsT) {
        continue;
      }

      ResultType = GetMarginResultType (Param);
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            for (Edge = 0; Edge < MAX_EDGES; Edge++) {
              MarginByte[Controller][Channel][Byte][Edge] = Outputs->MarginResult[ResultType][Rank][Controller][Channel][Byte][Edge];
            }
          }
        }
      }
      // For Write/Read timing margining, we want to run traffic with Rd->Rd turnaround times of 4 and 5.
      // This statement depends on the order of MRC_MarginTypes.  If this enum's order changes, this
      // statement must change.
      if (Param == RcvEna) {
        Outputs->DQPat = (Outputs->Lpddr) ? RdRdTA_All : RdRdTA;
      } else if (Param == WrT) {
        Outputs->DQPat = BasicVA;
      }
      if ((Param == RdV) || (Param == WrV)) {
        MaxMargin = GetVrefOffsetLimits (MrcData, Param);
      } else {
        MaxMargin = MAX_POSSIBLE_TIME;
      }

      MrcGetMarginBit (MrcData, McChBitMask, Rank, MarginBit, MarginByte, Param, 0, MaxMargin, MRC_PRINTS_OFF);

      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        ControllerOut = &Outputs->Controller[Controller];
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
            continue;
          }
          ChannelOut = &ControllerOut->Channel[Channel];
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            if (!MrcByteExist (MrcData, Controller, Channel, Byte)) {
              continue;
            }
            for (Bit = 0; Bit < MAX_BITS; Bit++) {
              for (Edge = 0; Edge < MAX_EDGES; Edge++) {
                PerBitMarginResult[ResultType][Rank][Controller][Channel][Byte][Bit][Edge] = (UINT8) MarginBit[Controller][Channel][Byte][Bit][Edge];
              }
              BitResult = &MarginBit[Controller][Channel][Byte][Bit][0];
              switch (Param) {
                case WrV:
                  ChannelOut->TxDqVrefPb[Rank][Byte][Bit].High = (UINT8) BitResult[1];
                  ChannelOut->TxDqVrefPb[Rank][Byte][Bit].Low  = (UINT8) BitResult[0];
                  break;

                case WrT:
                  ChannelOut->TxDqPb[Rank][Byte][Bit].Right = (UINT8) BitResult[1];
                  ChannelOut->TxDqPb[Rank][Byte][Bit].Left  = (UINT8) BitResult[0];
                  break;

                case RdV:
                  ChannelOut->RxDqVrefPb[Rank][Byte][Bit].High = (UINT8) BitResult[1];
                  ChannelOut->RxDqVrefPb[Rank][Byte][Bit].Low  = (UINT8) BitResult[0];
                  break;

                case RdT:
                  ChannelOut->RxDqPb[Rank][Byte][Bit].Right = (UINT8) BitResult[1];
                  ChannelOut->RxDqPb[Rank][Byte][Bit].Left  = (UINT8) BitResult[0];
                  break;

                default:
                  break;
              } // switch (Param)
            } // for Bit
          } // for Byte
        } // for Channel
      } // for Controller
    } // for Param
  } // Rank

#ifdef MRC_DEBUG_PRINT
  // Print test results
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Rank Margin Testing Per-Bit: DQ LC = %u\n\n", LoopCount);
  if (Lpddr5) {
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
  }
  MRC_DEBUG_MSG (
    Debug,
    MSG_LEVEL_NOTE,
    "%sRMTBIT\nParams:\t\t\t%s\t%s\t%s\t\t%s\n",
    gStartTagStr, "RxDqsDelay", GsmGtDebugStrings[TxDqDelay], GsmGtDebugStrings[RxVref], GsmGtDebugStrings[TxVref]
  );
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            if (!MrcByteExist (MrcData, Controller, Channel, Byte)) {
              continue;
            }
            for (Bit = 0; Bit < MAX_BITS; Bit++) {
              BitIndex = (MAX_BITS * Byte) + Bit;
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.C%u.R%u.B%s%u:\t\t", Controller, Channel, Rank, (((BitIndex / 10) > 0) ? "" : "0"), BitIndex);
              MRC_DEBUG_MSG (
                Debug,
                MSG_LEVEL_NOTE,
                "%4d %4d\t%4d %4d\t%4d %4d\t%4d %4d\n",
                -((INT16) PerBitMarginResult[LastRxT][Rank][Controller][Channel][Byte][Bit][0]),
                PerBitMarginResult[LastRxT][Rank][Controller][Channel][Byte][Bit][1],
                -((INT16) PerBitMarginResult[LastTxT][Rank][Controller][Channel][Byte][Bit][0]),
                PerBitMarginResult[LastTxT][Rank][Controller][Channel][Byte][Bit][1],
                -((INT16) PerBitMarginResult[LastRxV][Rank][Controller][Channel][Byte][Bit][0]),
                PerBitMarginResult[LastRxV][Rank][Controller][Channel][Byte][Bit][1],
                -((INT16) PerBitMarginResult[LastTxV][Rank][Controller][Channel][Byte][Bit][0]),
                PerBitMarginResult[LastTxV][Rank][Controller][Channel][Byte][Bit][1]
              );
            } // Bit
          } // Byte
        }
      } // Rank
    } // Ch
  } // Controller
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%sRMTBIT\n", gStopTagStr);
#endif

  if (Inputs->BootMode == bmFast) {
    // Set Normal Operation Mode
    MrcSetNormalMode (MrcData, TRUE);
  }
  if (Lpddr5) {
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
  }

  return Status;
}


/**
  Perform Write Voltage Centering in 2D.
  Note: This function currently only supports param = WrV

  @param[in, out] MrcData       - Include all MRC global data.
  @param[in]      Rank          - Desired rank to execute.

  @retval MrcStatus -  if it succeded returns mrcSuccess
  @todo - Need option for loopcount
**/
MrcStatus
WriteVoltageCentering2D (
  IN OUT MrcParameters *const MrcData,
  IN UINT8                    Rank
  )
{
  const MrcInput     *Inputs;
  MrcDebug           *Debug;
  const MRC_FUNCTION *MrcCall;
  MrcOutput          *Outputs;
  MrcChannelOut      *ChannelOut;
  MrcStatus          Status;
  UINT16             (*marginch)[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES];
  UINT8  ResultType;
  UINT8  ResultTypeT;
  UINT8  loopcount;
  UINT8  param;
  UINT8  paramT;
  UINT8  Controller;
  UINT8  Channel;
  UINT8  byte;
  UINT8  tim;
  UINT8  McChBitMask;
  UINT8  MaxChannels;
  UINT8  MaxTscale;
  UINT8  RankMask;
  INT8   SumEH;
  INT8   SumEHSign;
  INT8   TimePoints[3];
  UINT8  EHWeights[sizeof (TimePoints)];
  UINT16 mode;
  INT16  center;
  INT16  cache;
  INT32  height;
  UINT32 value0[MAX_CONTROLLER][MAX_CHANNEL];
  UINT32 BERStats[4];
  UINT32 TimScale[MAX_CONTROLLER][MAX_CHANNEL];
  INT16  centersum[MAX_CONTROLLER][MAX_CHANNEL];
  UINT32 MinHalfMargin[MAX_CONTROLLER][MAX_CHANNEL];
  UINT8  MaxMargin;
  BOOLEAN Lpddr5;
  BOOLEAN IsCachedOffset;
  Inputs      = &MrcData->Inputs;
  MrcCall     = Inputs->Call.Func;
  Outputs     = &MrcData->Outputs;
  Debug       = &Outputs->Debug;
  marginch    = &Outputs->MarginResult;
  MaxChannels = Outputs->MaxChannels;
  Lpddr5 = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5);
  Status     = mrcSuccess;
  MaxTscale  = 12;
  SumEH      = 0;
  MrcCall->MrcSetMem ((UINT8 *) BERStats, sizeof (BERStats), 0);
  MrcCall->MrcSetMem ((UINT8 *) EHWeights, sizeof (EHWeights), 1);
  MrcCall->MrcSetMem ((UINT8 *) centersum, sizeof (centersum), 0);
  MrcCall->MrcSetMem ((UINT8 *) value0, sizeof (value0), 0);
  MrcCall->MrcSetMem ((UINT8 *) MinHalfMargin, sizeof (MinHalfMargin), 0xFF);
  IsCachedOffset = TRUE; //for 2D centering we use relative offset values for WrV
  cache = 0;
  loopcount = 17;
  TimePoints[0] = -4;
  TimePoints[1] = 4;
  TimePoints[2] = 0;

  if (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5) {
    RankMask = (1 << Rank) & (Outputs->ValidRankMask);
    if (!RankMask) {
      MRC_DEBUG_MSG(Debug, MSG_LEVEL_ERROR, "WriteVoltageCentering2D Called with no valid Ranks\n");
      return mrcWriteVoltage2DError;
    }
  } else {
    RankMask = 0xFF;
  }
  // No input for param so set it to WrV
  param = WrV;
  MaxMargin = GetVrefOffsetLimits (MrcData, param);

  // Assume rank0 is always popuplated
  if (param == WrV) {
    paramT = WrT;
  } else {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Error Handler: Unknown Margin Parameter\n");
    Status = mrcFail;
    return Status;
  }

  ResultType  = GetMarginResultType (param);
  ResultTypeT = GetMarginResultType (paramT);


  SetupIOTestBasicVA (MrcData, Outputs->McChBitMask, loopcount, NSOE, 0, 0, 8, PatWrRd, 0, 0);

  // Calculate SumEH for use in weighting equations
  for (tim = 0; tim < sizeof (TimePoints); tim++) {
    SumEH += EHWeights[tim];
  }

  // The following function sets Channel bit mask for all populated channels
  McChBitMask = 0;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if (!MrcChannelExist(MrcData, Controller, Channel)) {
        continue;
      }

      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
      McChBitMask |= SelectReutRanks(MrcData, Controller, Channel, ChannelOut->ValidRankBitMask & RankMask, FALSE, 0);
    }
  } // Controller


    // ####################################################
    // #############  Initialize EW/EH variables   ########
    // ####################################################
  Status = GetMarginCh (MrcData, Outputs->MarginResult, paramT, RankMask, Rank);

  //
  // Update TimScale with results
  //

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      TimScale[Controller][Channel] = 0;
      if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
        continue;
      }

      TimScale[Controller][Channel] = ((*marginch)[ResultTypeT][Rank][Controller][Channel][0][0] + (*marginch)[ResultTypeT][Rank][Controller][Channel][0][1]) / 20;
      //
      // It is possible TimScale[Controller][Channel] is 0.
      //
      if (!TimScale[Controller][Channel] || (TimScale[Controller][Channel] > MaxTscale)) {
        TimScale[Controller][Channel] = MaxTscale;
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.Ch%u TimScale is %d\n", Controller, Channel, TimScale[Controller][Channel]);
    } // Channel
  } // Controller

  Status = GetMarginCh (MrcData, Outputs->MarginResult, param, RankMask, Rank);

  // ####################################################
  // ######   Measure Eye Height at all Timing Points  #####
  // ####################################################

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Rank%u\n", Rank);
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
        continue;
      }
      MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "Mc%u.Ch%u:\t\t\t\t\t", Controller, Channel);
    }
  }

  MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\n");
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
        continue;
      }
      MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "WrTime\tLow\tHigh\tHeight\tCenter\t\t");
    }
  } // Controller

    // Loop through all the Time Points to Test
  for (tim = 0; tim < sizeof (TimePoints); tim++) {
    // Setup Timing Offset for this point
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
          continue;
        }
        value0[Controller][Channel] = (INT32)(TimePoints[tim] * TimScale[Controller][Channel]) / MaxTscale;
        // There is no multicast per channel...
        for (byte = 0; byte < Outputs->SdramCount; byte++) {
          Status = ChangeMargin(MrcData, paramT, value0[Controller][Channel], 0, 0, Controller, Channel, Rank, byte, 0, 1, 0);
        }
      } // Channel
    } // Controller

      // Run Margin Test
    mode = 0;
    Status = MrcGetBERMarginCh (
      MrcData,
      Outputs->MarginResult,
      McChBitMask,
      RankMask,
      RankMask,
      param,
      mode,
      1,
      MaxMargin,
      0,
      BERStats
    );

    // Store Results
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, Outputs->MaxChannels))) {
          MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t\t\t\t\t");
          continue;
        }

        MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "%d\t", value0[Controller][Channel]);

        height  = ((*marginch)[ResultType][Rank][Controller][Channel][0][1] + (*marginch)[ResultType][Rank][Controller][Channel][0][0]) / 10;
        center  = ((*marginch)[ResultType][Rank][Controller][Channel][0][1] - (*marginch)[ResultType][Rank][Controller][Channel][0][0]);
        MRC_DEBUG_MSG(
          Debug,
          MSG_LEVEL_NOTE,
          "%d\t%d\t%d\t%d\t",
          (*marginch)[ResultType][Rank][Controller][Channel][0][0] / 10,
          (*marginch)[ResultType][Rank][Controller][Channel][0][1] / 10,
          height,
          center / 20
        );

        // Calculate weight for this point
        centersum[Controller][Channel] += EHWeights[tim] * center;
        // MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "+----->centersum[%d][%d] = %d, \n", Controller, Channel, centersum[Controller][Channel]);

        // Determine the smallest half margin
        MinHalfMargin[Controller][Channel] = MIN(MinHalfMargin[Controller][Channel], (*marginch)[ResultType][Rank][Controller][Channel][0][0]);
        MinHalfMargin[Controller][Channel] = MIN(MinHalfMargin[Controller][Channel], (*marginch)[ResultType][Rank][Controller][Channel][0][1]);
        MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t");
      } // Channel
    } // Controller
  } // time points loop

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nWtdCntr ");
  // ####################################################
  // ###########   Center Results per Mc/Ch    #############
  // ####################################################
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
        MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t\t\t\t\t");
        continue;
      }

      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];

      // Calculate CenterPoint.  Round to Nearest Int
      SumEHSign           = (centersum[Controller][Channel] < 0) ? (-1) : 1;

      centersum[Controller][Channel] = (centersum[Controller][Channel] + 10 * SumEH * SumEHSign) / (20 * SumEH);
      if (Lpddr5) {
        cache = ChannelOut->Dimm[dDIMM0].Rank[Rank].MR[mrIndexMR14]; //read the host structure
        MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\nSaturation debug: Channel[%d].Dimm[%d].Rank[%d].MR[%d] = 0x%x\n", Channel, dDIMM0, Rank, mrIndexMR14, cache);
        centersum[Controller][Channel] = SaturateWrV(MrcData, centersum[Controller][Channel], cache, IsCachedOffset, TRUE); //WrV center value should not exceed 225mV for lp5
      }
      // Apply new centerpoint
      // Only Byte 0 on Channel 0 is needed to update DIMM Vref
      Status = ChangeMargin(MrcData, param, centersum[Controller][Channel], 0, 0, Controller, Channel, RankMask, 0, 0, 1, TRUE);

      MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t%d\t\t\t\t\t", centersum[Controller][Channel]);

      // Update MrcData for future tests
      (*marginch)[ResultType][Rank][Controller][Channel][0][0] = ((*marginch)[ResultType][Rank][Controller][Channel][0][0]) + (UINT16)(10 * (centersum[Controller][Channel]));
      (*marginch)[ResultType][Rank][Controller][Channel][0][1] = ((*marginch)[ResultType][Rank][Controller][Channel][0][1]) - (UINT16)(10 * (centersum[Controller][Channel]));
    } // Channel
  } // Controller


  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");

  // Clean up
  Status  = ChangeMargin (MrcData, paramT, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0);

  return Status;
}

/**
  Perform Write Voltage Centering in 2D.
  Note: This function currently only supports param = WrV

  @param[in] MrcData       - Include all MRC global data.

  @retval MrcStatus       - if it succeded return mrcSuccess
**/
MrcStatus
MrcWriteVoltageCentering2D (
  IN     MrcParameters *const MrcData
  )
{
  MrcOutput *Outputs;
  MrcStatus Status;
  UINT8     RankMask;
  UINT8     Rank;
  UINT8     RankLimit;

  Outputs   = &MrcData->Outputs;
  Status    = mrcSuccess;
  RankLimit = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5) ? MAX_RANK_IN_CHANNEL : 1;

  if (Outputs->DdrType == MRC_DDR_TYPE_DDR4) {
    return MrcWriteVoltageCentering2D_DDR4 (MrcData);
  }
  if (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5) {
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
  }

  for (Rank = 0; Rank < RankLimit; Rank++) {
    RankMask = (0x1 << Rank) & Outputs->ValidRankMask;
    if (RankMask) {
      Status |= WriteVoltageCentering2D(
        MrcData,
        Rank
      );
    }
  }
  if (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5) {
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
  }
  return Status;
}

/**
  Perform Write Voltage Centering in 2D For DDR4 PDA mode.
  Note: This function currently only supports param = WrV

  @param[in,out] MrcData     - Include all MRC global data.
  @param[in,out] MarginByte  - Pointer to Marging Results data structure
  @param[in]     McChBitMask - Channel bit mask.
  @param[in]     Rank        - The particular rank being centered
  @param[in]     LoopCount   - Loop count
  @param[in]     En2D        - Option to only run center at nominal Vref point

  @retval MrcStatus - If it succeded return mrcSuccess
**/
MrcStatus
WriteVoltageCentering2D_DDR4 (
  IN OUT MrcParameters *const MrcData,
  IN OUT UINT16               MarginByte[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN     UINT8                McChBitMask,
  IN     UINT8                Rank,
  IN     UINT8                LoopCount,
  IN     UINT8                En2D
  )
{
  static const INT8                       TimePoints[] = { 0, -8, 8 };
  static const UINT8                      EHWeights[sizeof (TimePoints)] = { 1, 1, 1 };
  static const UINT8                      paramT = WrT;
  static const UINT8                      paramV = WrV;
  const MrcInput                          *Inputs;
  MrcDebug                                *Debug;
  const MRC_FUNCTION                      *MrcCall;
  MrcOutput                               *Outputs;
  MrcChannelOut                           *ChannelOut;
#ifdef MRC_DEBUG_PRINT
  MrcRankOut                              *RankOut;
#endif
  MrcStatus                               Status;
  UINT8                                   ResultType;
  UINT8                                   Controller;
  UINT8                                   Channel;
  UINT8                                   Byte;
  UINT8                                   RankMask;
  UINT8                                   lcloop;
  UINT8                                   tim;
#ifdef MRC_DEBUG_PRINT
  UINT8                                   Edge;
#endif
  UINT8                                   BMap[MAX_SDRAM_IN_DIMM];
  INT8                                    SumEH;
  INT8                                    SumEHSign;
  UINT8                                   MaxTscale;
  UINT16                                  mode;
  INT16                                   center[MAX_CONTROLLER][MAX_CHANNEL][MAX_RANK_IN_CHANNEL][MAX_SDRAM_IN_DIMM];
  INT32                                   value0[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  UINT32                                  BERStats[4];
  UINT16                                  TimScale[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  INT16                                   CenterSumByte[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  INT16                                   CenterRank;
  UINT16                                  EyeShape[sizeof(TimePoints)][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES];
  UINT8                                   MaxVrefOffset;
  UINT8                                   MaxChannels;

  MaxVrefOffset = GetVrefOffsetLimits (MrcData, paramV);
  Inputs      = &MrcData->Inputs;
  MrcCall     = Inputs->Call.Func;
  Outputs     = &MrcData->Outputs;
  Debug       = &Outputs->Debug;
  MaxChannels = Outputs->MaxChannels;
  Status    = mrcSuccess;
  SumEH     = 0;
  MaxTscale = 12;
  CenterRank = 0;
  MrcCall->MrcSetMem ((UINT8 *) BERStats, sizeof (BERStats), 0);
  for (lcloop = 0; lcloop < (sizeof (BMap) / sizeof (BMap[0])); lcloop++) {
    BMap[lcloop] = lcloop;
  }
  if (Outputs->Ddr4PdaEnable == FALSE) {
      Outputs->Ddr4PdaEnable = TRUE;
  }

  RankMask = (1 << Rank) & (Outputs->ValidRankMask);
  if (!RankMask) {
    MRC_DEBUG_MSG(Debug, MSG_LEVEL_ERROR, "WriteVoltageCentering2D Called with no valid Ranks\n");
    return mrcWriteVoltage2DError;
  }

  SetupIOTestBasicVA (MrcData, McChBitMask, LoopCount, ABGSOE, 0, 0, 8, PatWrRd, 0, 0);

  // Calculate SumEH for use in weighting equations
  for (tim = 0; tim < sizeof (TimePoints); tim++) {
    SumEH += EHWeights[tim];

    // Loop once at nominal Vref point
    if (En2D == 0) {
      tim = sizeof (TimePoints);
    }
  }

  // SumEH is used as divisor, make sure is never 0
  if (SumEH == 0) {
    SumEH = 1;
  }

  // Select rank for REUT test
  McChBitMask = 0;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
      McChBitMask |= SelectReutRanks(MrcData, Controller, Channel, ChannelOut->ValidRankBitMask & RankMask, FALSE, 0);
    }
  } // Controller


  // ####################################################
  // ################  Initialize EW/EH variables  ######
  // ####################################################
  Status      = GetMarginByte (MrcData, Outputs->MarginResult, paramT, Rank, RankMask);
  ResultType  = GetMarginResultType (paramT);

#ifdef MRC_DEBUG_PRINT
  if (En2D) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n### Measure Eye Height, per BYTE, at ALL (2D) Timing Points - RankBitMask = 0x%X\n", RankMask);
  } else {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n### Measure Eye Height, per BYTE, at NOMINAL Timing - RankBitMask = 0x%X\n", RankMask);
  }


  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t\t");
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
        continue;
      }

      MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "MC%u.Ch%u", Controller, Channel);
      if (Channel == 0) {
        for (Byte = 0; Byte < Outputs->SdramCount - 1; Byte++) {
          MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "        ");
        }
      }
    }
  } // Controller

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nByte    ");
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t");
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
        continue;
      }

      for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
        MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "%d       ", Byte);
      }
    }
  } // Controller

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nTScale\t");
#endif // MRC_DEBUG_PRINT

  // Update TimScale to have the appropriate eye width (read from last saved parameters)
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t");
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
        continue;
      }

      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];

      for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
        if (En2D > 0) {
          TimScale[Controller][Channel][Byte] =
             (
              MarginByte[ResultType][0][Controller][Channel][Byte][0] +
              MarginByte[ResultType][0][Controller][Channel][Byte][1]
              ) /
             20;
        } else {
          TimScale[Controller][Channel][Byte] = 1;
        }

        // It is possible sumT is 0.
        if (!(TimScale[Controller][Channel][Byte]) || (TimScale[Controller][Channel][Byte] > MaxTscale)) {
          TimScale[Controller][Channel][Byte] = MaxTscale;
        }

        MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "%d\t", TimScale[Controller][Channel][Byte]);
      }
    } // Channel
  } // Controller

  Status      = GetMarginByte (MrcData, Outputs->MarginResult, paramV, 0, RankMask);
  ResultType  = GetMarginResultType (paramV);

  // ####################################################
  // ######   Measure Eye Height at all Timing Points  #####
  // ####################################################

  // Loop through all the Time Points to Test
  for (tim = 0; tim < sizeof (TimePoints); tim++) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\nWrTime\t");

    // Setup Timing Offset for this point
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t");
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
          continue;
        }

        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          value0[Controller][Channel][Byte] = (INT32)(TimePoints[tim] * TimScale[Controller][Channel][Byte]) / MaxTscale;
          Status = ChangeMargin(MrcData, paramT, value0[Controller][Channel][Byte], 0, 0, Controller, Channel, 0, Byte, 0, 1, 0);
          MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "%d\t", value0[Controller][Channel][Byte]);
        }
      } // Channel
    } // Controller

    // Run Margin Test
    mode = 0;
    Status = MrcGetBERMarginByte (
              MrcData,
              Outputs->MarginResult,
              McChBitMask,
              RankMask,
              RankMask,
              paramV,
              mode,
              BMap,
              1,
              MaxVrefOffset,
              0,
              BERStats
              );

    // condense the results to FirstRank
    GetMarginByte (MrcData, Outputs->MarginResult, paramV, Rank, RankMask);

#ifdef MRC_DEBUG_PRINT
    for (Edge = 0; Edge < MAX_EDGES; Edge++) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, (Edge == 0) ? "\nLo\t" : "\nHi\t");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t");
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
            continue;
          }

          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            MRC_DEBUG_MSG(
               Debug,
               MSG_LEVEL_NOTE,
               "%d\t",
               MarginByte[ResultType][Rank][Controller][Channel][Byte][Edge]
               );
          }
        } // Channel
      } // Controller
    }

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nCenter\t");
#endif // MRC_DEBUG_PRINT

    // Store Results
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t");
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels)) {

          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            center[Controller][Channel][Rank][Byte] = (MarginByte[ResultType][Rank][Controller][Channel][Byte][1] -
                                           MarginByte[ResultType][Rank][Controller][Channel][Byte][0]);
            if (tim == 0) {
              CenterSumByte[Controller][Channel][Byte] = 0;
            }

            // Calculate weight for this point
            CenterSumByte[Controller][Channel][Byte] += EHWeights[tim] * center[Controller][Channel][Rank][Byte];

            MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "%d\t", center[Controller][Channel][Rank][Byte] / 20);

            // Record edges for use in per bit margining
            EyeShape[tim][Controller][Channel][Byte][0] = MarginByte[ResultType][Rank][Controller][Channel][Byte][0];
            EyeShape[tim][Controller][Channel][Byte][1] = MarginByte[ResultType][Rank][Controller][Channel][Byte][1];
          } // Byte
        } // MC_CH_MASK_CHECK
      } // Channel
    } // Controller


    // Loop once at nominal Vref point
    if (En2D == 0) {
      tim = sizeof (TimePoints);
    }
  }

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\nWtdCntr\t");
  // ####################################################
  // ###########   Center Results per Byte   ############
  // ####################################################
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t");
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
        continue;
      }

      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];

      // Calculate CenterPoint.  Round to Nearest Int
      // @todo: might need to ajust because now step is 7.8mV
      CenterRank = 0;
      for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
        SumEHSign = (CenterSumByte[Controller][Channel][Byte] < 0) ? (-1) : 1;

        CenterSumByte[Controller][Channel][Byte] = (CenterSumByte[Controller][Channel][Byte] + 10 * (SumEHSign * SumEH)) / (20 * SumEH);
        CenterRank += CenterSumByte[Controller][Channel][Byte];
        MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "%d\t", CenterSumByte[Controller][Channel][Byte]);
        // Update the Eye Edges
        for (tim = 0; tim < sizeof(TimePoints); tim++) {
          EyeShape[tim][Controller][Channel][Byte][0] = EyeShape[tim][Controller][Channel][Byte][0] + (10 * CenterSumByte[Controller][Channel][Byte]);
          EyeShape[tim][Controller][Channel][Byte][1] = EyeShape[tim][Controller][Channel][Byte][1] - (10 * CenterSumByte[Controller][Channel][Byte]);

          // Loop once at nominal Vref point
          if (En2D == 0) {
            tim = sizeof(TimePoints);
          }
        }

        // Update MrcData for future tests (MarginResult points back to MrcData)
        // EyeShape for Vref 0 is assumed to have the best shape for future tests.
        MarginByte[ResultType][Rank][Controller][Channel][Byte][0] = EyeShape[0][Controller][Channel][Byte][0];
        MarginByte[ResultType][Rank][Controller][Channel][Byte][1] = EyeShape[0][Controller][Channel][Byte][1];
      } // For Byte
      CenterRank /= Outputs->SdramCount;
      // Set WrV Offset average across Byte (Non-PDA). Do not update cache
      ChangeMargin(MrcData, WrV, CenterRank, 0, 0,  Controller, Channel, RankMask, 0, 0, 0, 1);
      // Set WrV Offset per byte using PDA. Update cache
      for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
        ChangeMargin(MrcData, WrV, CenterSumByte[Controller][Channel][Byte], 0, 0, Controller, Channel, RankMask, 1 << Byte, 0, 1, 1);
      }
      // Update WrV Non-PDA cached value
      UpdatePdaCenter (MrcData, Controller, Channel, RankMask);
    } // Channel
  } // Controller


#ifdef MRC_DEBUG_PRINT
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nWrVref\t");
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "\t");
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if (!(MC_CH_MASK_CHECK(McChBitMask, Controller, Channel, MaxChannels))) {
        continue;
      }
      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
      RankOut = &ChannelOut->Dimm[RANK_TO_DIMM_NUMBER(Rank)].Rank[Rank % 2];
      for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
        MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "%d\t", MrcVrefDqToOffsetDdr4(RankOut->Ddr4PdaMr6[Byte] & 0x7F));
      }
    } // Channel
  } // Controller

  //
  // MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
  // MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nPerByte Margins after per BYTE Centering\nLo-Hi   ");
  //
#endif // MRC_DEBUG_PRINT

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
  //
  // Clean up after test
  //
  Status  = ChangeMargin (MrcData, paramT, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0);
  return Status;
}

/**
  Perform Write Voltage Centering in 2D.
  Note: This function currently only supports param = WrV

  @param[in] MrcData       - Include all MRC global data.

  @retval MrcStatus       - if it succeded return mrcSuccess
**/
MrcStatus
MrcWriteVoltageCentering2D_DDR4 (
  IN     MrcParameters *const MrcData
  )
{
  MrcOutput *Outputs;
  MrcStatus Status;
  UINT8     LoopCount;
  UINT8     En2D;
  UINT8     RankMask;
  UINT8     Rank;

  Outputs   = &MrcData->Outputs;
  Status    = mrcSuccess;

    LoopCount   = 15;
    En2D        = 1;

    for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
      RankMask = (0x1 << Rank) & Outputs->ValidRankMask;
      if (RankMask) {
        Status = WriteVoltageCentering2D_DDR4 (
          MrcData,
          Outputs->MarginResult,
          Outputs->ValidChBitMask,
          Rank,
          LoopCount,
          En2D
          );
      }
    }
  return Status;
}

/**
  Perform Write Timing Linear Centering in different Write Vref points.

  @param[in] MrcData       - Include all MRC global data.
  @param[in] Prints        - Debug prints enable/disable

  @retval MrcStatus       - if it success return mrcSuccess
**/
MrcStatus
EarlyWriteTimingCentering2D (
  IN     MrcParameters *const MrcData,
  IN     BOOLEAN              Prints
  )
{
  MrcOutput         *Outputs;
  MrcStatus         Status;
  UINT8             LoopCount;
  UINT8             Dimm;
  UINT8             RankMask;
  INT8              Points2DMin;
  INT8              Points2DMax;
  UINT8             StepSize;
  BOOLEAN           Lpddr5;

  Outputs   = &MrcData->Outputs;
  Status    =  mrcSuccess;
  Lpddr5  = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5);

  Points2DMin     = -18;
  Points2DMax     = 18;
  StepSize = (MrcData->Inputs.MemoryProfile != STD_PROFILE) ? 1 : 3;

    LoopCount   = 4; // small loopcount also sets a good starting TxVref value for the Wr1D training

  if (Lpddr5) {
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
  }
  for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
    RankMask = DIMM_TO_RANK_MASK (Dimm) & Outputs->ValidRankMask;
    if (RankMask) {
      Status |= EarlyLinearCentering2D (
                MrcData,
                Outputs->ValidChBitMask,
                RankMask,
                WrT,
                WrV,
                Points2DMin,
                Points2DMax,
                StepSize,
                LoopCount,
                0, // test type - normal reads
                Prints
                );
    }
  }

  if (Lpddr5) {
    DisplayMRContentFromHost (MrcData, mrIndexMR14);
    DisplayMRContentFromHost (MrcData, mrIndexMR15);
  }
  return Status;
}

/**
  Perform Write Timing Linear Centering in different Write Vref points.

  @param[in] MrcData       - Include all MRC global data.

  @retval MrcStatus       - if it success return mrcSuccess
**/
MrcStatus
MrcEarlyWriteTimingCentering2D (
  IN     MrcParameters *const MrcData
  )
{
  MrcOutput *Outputs;
  MrcStatus Status;
  INT64     RdRdsg;
  INT64     RdRddg;

  Outputs = &MrcData->Outputs;
  Outputs->EarlyRx2DDone = FALSE;

  MrcRelaxReadToReadSameRank (MrcData, TRUE, &RdRdsg, &RdRddg);
  Status = EarlyWriteTimingCentering2D (MrcData, TRUE);
  MrcRelaxReadToReadSameRank (MrcData, FALSE, &RdRdsg, &RdRddg);

  if (Status != mrcSuccess) {
    Outputs->EarlyRx2DDone = TRUE;
    Status = EarlyReadTimingCentering2D (MrcData, ERTC2D_NORMAL, TRUE);

    if (Status == mrcSuccess) {
      MrcRelaxReadToReadSameRank (MrcData, TRUE, &RdRdsg, &RdRddg);
      Status = EarlyWriteTimingCentering2D (MrcData, TRUE);
      MrcRelaxReadToReadSameRank (MrcData, FALSE, &RdRdsg, &RdRddg);
    }
  }

  return Status;
}


/*
  Program MR23 (LPDDR4) or MR37 (LPDDR5) with  WCK2DQI interval timer run time

  @param[in] MrcData         - Include all MRC global data
  @param[in] DqioDuration    - DqioDuration
  @retval mrcSuccess         - if it success return mrcSuccess
  @retval mrcDeviceBusy      - timed out waiting for MRH
*/
MrcStatus
MrcSetWck2DqiMR(
 IN     MrcParameters *const MrcData,
 IN     UINT8               DqioDuration
 )
 {
  UINT32          Controller;
  UINT8           Channel;
  UINT8           Rank;
  UINT32          MrAddr;
  UINT16          *MrPtr;
  BOOLEAN         Lpddr4;
  MrcStatus       Status;
  MrcOutput       *Outputs;
  MrcDebug        *Debug;
  UINT8           mrIndex;
  Outputs         = &MrcData->Outputs;
  Lpddr4          = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR4);
  Status          = mrcSuccess;
  Debug           = &Outputs->Debug;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (!(MrcChannelExist (MrcData, Controller, Channel))) {
        continue;
      }
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (!(MrcRankExist (MrcData, Controller, Channel, Rank))) {
          continue;
        }
        MrPtr = Outputs->Controller[Controller].Channel[Channel].Dimm[Rank / MAX_RANK_IN_DIMM].Rank[Rank % MAX_RANK_IN_DIMM].MR;
        if (Lpddr4) {
          mrIndex = mrIndexMR23;
          MrAddr = 23;
        } else { // Lpddr5
          mrIndex = mrIndexMR37;
          MrAddr = 37;
        }
        MrPtr[mrIndex] = DqioDuration;
        // Set Interval timer run time setting
        Status = MrcIssueMrw (
                      MrcData,
                      Controller,
                      Channel,
                      Rank,
                      MrAddr,
                      (UINT8) MrPtr[mrIndex],
                      TRUE    // DebugPrint
                      );
        if (Status != mrcSuccess) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "MC%u:Ch%u:R:%u unable to set MR%d\n", Controller, Channel, Rank, MrAddr);
        }
      } // for Rank
    } // for Channel
  } // for Controller
  return Status;
 }
/**
  Perform LP4 Re-Training.

  @param[in] MrcData       - Include all MRC global data.

  @retval MrcStatus        - if it success return mrcSuccess
**/
MrcStatus
MrcWriteDqDqsReTraining (
  IN     MrcParameters *const MrcData
  )
{
  MrcStatus                                       Status;
  MrcOutput                                       *Outputs;
  MrcDebug                                        *Debug;
  UINT32                                          Offset;
  UINT32                                          Controller;
  UINT8                                           Channel;
  UINT8                                           IpChannel;
  UINT8                                           Rank;
  UINT8                                           MaxDevice;
  UINT8                                           MaxByte;
  UINT8                                           Device;
  UINT8                                           Byte;
  UINT16                                          ROCount;
  UINT16                                          ROPITicks;
  UINT8                                           MrrOscLsbResult[4];
  UINT8                                           MrrOscMsbResult[4];
  UINT32                                          MrAddr;
  UINT32                                          Lp4ReTrainDuration;
  UINT8                                           DqioDuration;
  UINT16                                          RORunTime;
  BOOLEAN                                         Lp4ReTrainingStatus;
  BOOLEAN                                         Lpddr;
  BOOLEAN                                         Lpddr4;
  DATA0CH0_CR_DDRCRWRRETRAINRANK0_STRUCT          WrRetrain;
  DATA0CH0_CR_DDRCRWRRETRAINCONTROLSTATUS_STRUCT  WrRetrainStatus;
  MC0_CH0_CR_LP4_DQS_OSCILLATOR_PARAMS_STRUCT     Lp4DqsOsclParams;
  DDRSCRAM_CR_DDRMISCCONTROL2_STRUCT              MiscControl2;
  MC0_CH0_CR_LPDDR_MR_CONTENT_STRUCT              LpddrMrContent;


  Outputs             = &MrcData->Outputs;
  Debug               = &Outputs->Debug;
  Status              = mrcSuccess;
  Lpddr               = Outputs->Lpddr;
  Lpddr4              = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR4);
  DqioDuration = 0;
  ROPITicks = 0;
  WrRetrain.Data = 0;
  Offset = 0;
  MaxDevice = (Outputs->LpByteMode) ? 2 : 1;
  MaxByte = (Outputs->LpByteMode) ? 1 : 2;
  Status = GetDqioDuration(MrcData, &DqioDuration);

  if (Status == mrcSuccess) {
    if (DqioDuration == 64) {
      RORunTime = 2048;
    } else {
      RORunTime = DqioDuration*16;
    }
    // TGL is in steps of UI/128
    Lp4ReTrainDuration = RORunTime*128;

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "DqioDuration = %d\nRORunTime = %d\nLp4ReTrainDuration = %d\n", DqioDuration, RORunTime, Lp4ReTrainDuration);
    Status = MrcSetWck2DqiMR(MrcData, DqioDuration);

    for (Controller = 0; (Controller < MAX_CONTROLLER) && (Status == mrcSuccess); Controller++) {
      for (Channel = 0; (Channel < Outputs->MaxChannels) && (Status == mrcSuccess); Channel++) {
        if (!(MrcChannelExist (MrcData, Controller, Channel))) {
          continue;
        }
        for (Rank = 0; (Rank < MAX_RANK_IN_CHANNEL) && (Status == mrcSuccess); Rank++) {
          if (!(MrcRankExist (MrcData, Controller, Channel, Rank))) {
            continue;
          }
          // Issue MPC MRC_LP4_MPC_START_DQS_OSC/MRC_LP5_MPC_START_WCK2DQI_OSC
          Status = MrcIssueMpc (
                      MrcData,
                      Controller,
                      Channel,
                      Rank,
                      (Lpddr4 ? MRC_LP4_MPC_START_DQS_OSC : MRC_LP5_MPC_START_WCK2DQI_OSC),
                      TRUE
                      );

          MrcWait (MrcData, MRC_TIMER_1US);
        } // for Rank
        for (Device = 0; Device < MaxDevice; Device++) {
          Offset = OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRCRWRRETRAINCONTROLSTATUS_REG, DATA0CH1_CR_DDRCRWRRETRAINCONTROLSTATUS_REG, Controller, DATA2CH0_CR_DDRCRWRRETRAINCONTROLSTATUS_REG, Channel);
          Offset += ((DATA1CH0_CR_DDRCRWRRETRAINCONTROLSTATUS_REG - DATA0CH0_CR_DDRCRWRRETRAINCONTROLSTATUS_REG) * Device);
          for (Byte = 0; Byte < MaxByte; Byte++) {
            Offset += ((DATA1CH0_CR_DDRCRWRRETRAINCONTROLSTATUS_REG - DATA0CH0_CR_DDRCRWRRETRAINCONTROLSTATUS_REG) * Byte);
            WrRetrainStatus.Data = MrcReadCR (MrcData, Offset);
            WrRetrainStatus.Bits.Duration = RORunTime / 16;
            MrcWriteCR (MrcData, Offset, WrRetrainStatus.Data);
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Byte%d WrRetrainControl.Data: 0x%x\n", Byte, WrRetrainStatus.Data);
          }
        } // for Device
      } // for Channel
    } // for Controller
    MrcWait (MrcData, (250 * MRC_TIMER_1NS));
    if (Status == mrcSuccess) {
      Lp4ReTrainingStatus = TRUE;
      for (Controller = 0; (Controller < MAX_CONTROLLER) && (Lp4ReTrainingStatus == TRUE); Controller++) {
        for (Channel = 0; (Channel < Outputs->MaxChannels) && (Lp4ReTrainingStatus == TRUE); Channel++) {
          if (!(MrcChannelExist (MrcData, Controller, Channel))) {
            continue;
          }
          for (Device = 0; Device < MaxDevice; Device++) {
            for (Rank = 0; Rank < (MAX_RANK_IN_CHANNEL); Rank++) {
              if (!(MrcRankExist (MrcData, Controller, Channel, Rank))) {
                continue;
              }
              Offset = DATA0CH0_CR_DDRCRWRRETRAINRANK3_REG +
                     ((DATA0CH1_CR_DDRCRWRRETRAINRANK3_REG - DATA0CH0_CR_DDRCRWRRETRAINRANK3_REG) * Controller) +
                     ((DATA2CH0_CR_DDRCRWRRETRAINRANK3_REG - DATA0CH0_CR_DDRCRWRRETRAINRANK3_REG) * Channel) +
                     ((DATA0CH0_CR_DDRCRWRRETRAINRANK0_REG - DATA0CH0_CR_DDRCRWRRETRAINRANK1_REG) * (3 - Rank));
              Offset += ((DATA1CH0_CR_DDRCRWRRETRAINRANK0_REG - DATA0CH0_CR_DDRCRWRRETRAINRANK0_REG) * Device);
              WrRetrain.Data = 0;
              // LPDDR4:MR18 LPDDR5:MR35
              MrAddr = (Lpddr4) ? 18 : 35;
              MrcIssueMrr (MrcData, Controller, Channel, Rank, MrAddr, MrrOscLsbResult);
              // LPDDR4:MR19 LPDDR5:MR36
              MrAddr = (Lpddr4) ? 19 : 36;
              MrcIssueMrr (MrcData, Controller, Channel, Rank, MrAddr, MrrOscMsbResult);
              ROCount = (MrrOscMsbResult[Device] << 8) | MrrOscLsbResult[Device];
              MRC_DEBUG_MSG (
                Debug,
                MSG_LEVEL_NOTE,
                "Mc%d Ch%d R%d: MR%d Device%d= 0x%02X\nMR%d Device%d = 0x%02X\nROCount = %d\n",
                Controller,
                Channel,
                Rank,
                (Lpddr4) ? 18 : 35,
                Device,
                MrrOscLsbResult[Device],
                (Lpddr4) ? 19 : 36,
                Device,
                MrrOscMsbResult[Device],
                ROCount
                );
              // Max value for ROCount is 4095
              if (ROCount <= 4095) {
                ROPITicks = 0;
                if (ROCount > 0) {
                  ROPITicks = (UINT16) (Lp4ReTrainDuration / ROCount);
                }

                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "ROPITicks = %d\n", ROPITicks);
                if (ROPITicks <= DATA0CH0_CR_DDRCRWRRETRAINRANK3_ROCount_MAX) {
                    // Set the corresponding ROCount bit field
                  WrRetrain.Bits.InitPiCode = ROPITicks;
                } else {
                  MRC_DEBUG_MSG (
                    Debug,
                    MSG_LEVEL_ERROR,
                    "ROPITicks %d is greater than %d\n",
                    ROPITicks,
                    DATA0CH0_CR_DDRCRWRRETRAINRANK3_ROCount_MAX
                    );
                  Lp4ReTrainingStatus = FALSE;
                  break;
                } // (ROPITicks <= DATA0CH0_CR_DDRCRWRRETRAINRANK3_ROCount_MAX)
              } else {
                MRC_DEBUG_MSG (
                  Debug,
                  MSG_LEVEL_ERROR,
                  "ROCount %d is greater than %d\n",
                  ROCount,
                  4095
                  );
                Lp4ReTrainingStatus = FALSE;
                break;
              } // (ROCount > 4095)

              if (Lp4ReTrainingStatus == TRUE) {
                // Write the new RO values back to their corresponding offsets.
                for (Byte = 0; Byte < MaxByte; Byte++) {
                  Offset += ((DATA1CH0_CR_DDRCRWRRETRAINRANK0_REG - DATA0CH0_CR_DDRCRWRRETRAINRANK0_REG) * Byte);
                  MrcWriteCR (MrcData, Offset, WrRetrain.Data);
                  MRC_DEBUG_MSG (
                    Debug,
                    MSG_LEVEL_NOTE,
                    "Mc%d Ch%d R%d Dev%d Byte%d: RoCountTrain=%08X\n",
                    Controller,
                    Channel,
                    Rank,
                    Device,
                    Byte,
                    ROPITicks
                    );
                }
              } else {
                Status = mrcFail;
                break;
              } // (Lp4ReTrainingStatus == TRUE)
            } // for Rank
          } // for Device
        } // for Channel
      } // for Controller

      // After all RO values are written, set up the OSC Params per channel
      if (Lp4ReTrainingStatus == TRUE) {
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
            if (!(MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (Lpddr, Channel)) {
              continue;
            }
            IpChannel = LP_IP_CH (Lpddr, Channel);
            Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_LP4_DQS_OSCILLATOR_PARAMS_REG, MC1_CH0_CR_LP4_DQS_OSCILLATOR_PARAMS_REG, Controller, MC0_CH1_CR_LP4_DQS_OSCILLATOR_PARAMS_REG, IpChannel);
            Lp4DqsOsclParams.Data = MrcReadCR (MrcData, Offset);
            Lp4DqsOsclParams.Bits.DQSOSCL_PERIOD          = ZQCS_PERIOD_LPDDR * 128;
            Lp4DqsOsclParams.Bits.DIS_SRX_DQSOSCL         = 0;
            Lp4DqsOsclParams.Bits.disable_wr_on_pkgc_exit = 1;
            Lp4DqsOsclParams.Bits.disable_wr_on_SR_exit   = 1;
            MrcWriteCR (MrcData, Offset, Lp4DqsOsclParams.Data);
            MRC_DEBUG_MSG (
              Debug,
              MSG_LEVEL_NOTE,
              "Mc%d Ch%d Lp4DqsOsclParams=%08X\n",
              Controller,
              IpChannel,
              Lp4DqsOsclParams.Data
              );
            if (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5) {
              Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_LPDDR_MR_CONTENT_REG, MC1_CH0_CR_LPDDR_MR_CONTENT_REG, Controller, MC0_CH1_CR_LPDDR_MR_CONTENT_REG, IpChannel);
              LpddrMrContent.Data = MrcReadCR (MrcData, Offset);
              LpddrMrContent.Bits.MR23 = (DqioDuration >= 35) ? 192 : ((DqioDuration >= 22) ? 128 : 64);
              MrcWriteCR64 (MrcData, Offset, LpddrMrContent.Data);
            }
          } // for Channel
          // Write every Byte in the phy to reset its Status.
          for (Device = 0; Device < MAX_SDRAM_IN_DIMM - 1; Device++) {
            Offset = OFFSET_CALC_MC_CH (DATA0CH0_CR_DDRCRWRRETRAINCONTROLSTATUS_REG, DATA0CH1_CR_DDRCRWRRETRAINCONTROLSTATUS_REG, Controller, DATA1CH0_CR_DDRCRWRRETRAINCONTROLSTATUS_REG, Device);
            WrRetrainStatus.Data = MrcReadCR (MrcData, Offset);
            WrRetrainStatus.Bits.ResetStatus = 1;
            MrcWriteCR (MrcData, Offset, WrRetrainStatus.Data);
          }
        } // for Controller
        Offset = DDRSCRAM_CR_DDRMISCCONTROL2_REG;
        MiscControl2.Data = MrcReadCR (MrcData, Offset);
        MiscControl2.Bits.lpdeltadqstrainmode = 1;
        MrcWriteCR (MrcData, Offset, MiscControl2.Data);
      } else {
        Status = mrcFail;
      } // (Lp4ReTrainingStatus == TRUE)
    } // (Status == mrcSuccess)
  } // (Status == mrcSuccess)
  return Status;
}
