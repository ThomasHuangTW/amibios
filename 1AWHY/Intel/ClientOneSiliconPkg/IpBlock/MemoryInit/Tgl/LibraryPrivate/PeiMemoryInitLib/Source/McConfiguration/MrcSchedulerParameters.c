/** @file
  This module configures the memory controller scheduler.

@copyright
  INTEL CONFIDENTIAL
  Copyright 1999 - 2020 Intel Corporation.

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

// Include files
#include "MrcSchedulerParameters.h"
#include "MrcTimingConfiguration.h"
#include "MrcChipApi.h"

/// Defines
#define MRC_SC_PH_THROT_CR_COUNT  (4)

/// Enumerations
typedef enum {
  MrcSptLoadSameRank,
  MrcSptUnloadedSameRank,
  MrcSptLoadedDiffRank,
  MrcSptUnloadedDiffRank,
  MrcSptMax
} MRC_SC_PH_THROT_TYPE;

/// Static data
static const  UINT8 ScPhThrottlingPor[MRC_SC_PH_THROT_CR_COUNT][MrcSptMax] = {
  {16, 2, 22, 6}, // SC_PH_THROTTLING_0
  {8 , 2, 16, 4}, // SC_PH_THROTTLING_1
  {4 , 2, 12, 2}, // SC_PH_THROTTLING_2
  {0 , 0,  0, 0}  // SC_PH_THROTTLING_3
};

/**
  This function configures the memory controller MC0_CH0_CR_SPID_LOW_POWER_CTL register using
  the register definition compatible with TGL A0

  @param[in] MrcData    - Include all MRC global data.
  @param[in] Controller - The target controller to configure
  @param[in] IpChannel  - The target IP Channel to configure.

  @retval Nothing.
**/
void
ConfigA0SpidLowPowerCtl (
  IN MrcParameters *const MrcData,
  IN UINT32         Controller,
  IN UINT32         IpChannel
  )
{
  const MrcInput                       *Inputs;
  BOOLEAN                              SafeMode;
  UINT32                               Offset;
  MC0_CH0_CR_SPID_LOW_POWER_CTL_STRUCT SpidLowPowerCtl;
  BOOLEAN                              Ddr4;

  Inputs        = &MrcData->Inputs;
  SafeMode      = (Inputs->SafeMode == TRUE);
  Ddr4          = (MrcData->Outputs.DdrType == MRC_DDR_TYPE_DDR4);

  Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SPID_LOW_POWER_CTL_REG, MC1_CH0_CR_SPID_LOW_POWER_CTL_REG, Controller, MC0_CH1_CR_SPID_LOW_POWER_CTL_REG, IpChannel);
  SpidLowPowerCtl.Data = MrcReadCR (MrcData, Offset);
  SpidLowPowerCtl.A0Bits.ckevalid_enable = SafeMode ? 0 : 1;
  // Safe mode values are CR default
  if (!SafeMode) {
    SpidLowPowerCtl.A0Bits.raise_cke_after_exit_latency = 0;
    SpidLowPowerCtl.A0Bits.idle_length = 3;
    SpidLowPowerCtl.A0Bits.powerdown_length = 8;
    SpidLowPowerCtl.A0Bits.selfrefresh_length = 8;
    SpidLowPowerCtl.A0Bits.powerdown_enable = 1;
    SpidLowPowerCtl.A0Bits.selfrefresh_enable = 1;
  }
  SpidLowPowerCtl.A0Bits.powerdown_latency   = 7;
  SpidLowPowerCtl.A0Bits.selfrefresh_latency = SafeMode ? 5 : 6;
  SpidLowPowerCtl.A0Bits.idle_latency        = 2;
  if (Ddr4 || SafeMode) {
    SpidLowPowerCtl.A0Bits.powerdown_enable   = 0;
    SpidLowPowerCtl.A0Bits.selfrefresh_enable = 0;
  }
  MrcWriteCR (MrcData, Offset, SpidLowPowerCtl.Data);
}

/**
  This function configures the memory controller MC0_CH0_CR_SPID_LOW_POWER_CTL register using
  the register definition compatible with TGL B0 and TGL P0.

  @param[in] MrcData    - Include all MRC global data.
  @param[in] Controller - The target controller to configure
  @param[in] IpChannel  - The target IP Channel to configure.

  @retval Nothing.
**/
void
ConfigSpidLowPowerCtl (
  IN MrcParameters *const MrcData,
  IN UINT32        Controller,
  IN UINT32        IpChannel
  )
{
  const MrcInput                       *Inputs;
  BOOLEAN                              SafeMode;
  UINT32                               Offset;
  MC0_CH0_CR_SPID_LOW_POWER_CTL_STRUCT SpidLowPowerCtl;
  BOOLEAN Lpddr5;
  Inputs        = &MrcData->Inputs;
  SafeMode      = (Inputs->SafeMode == TRUE);
  Lpddr5        = (MrcData->Outputs.DdrType == MRC_DDR_TYPE_LPDDR5);

  Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SPID_LOW_POWER_CTL_REG, MC1_CH0_CR_SPID_LOW_POWER_CTL_REG, Controller, MC0_CH1_CR_SPID_LOW_POWER_CTL_REG, IpChannel);
  SpidLowPowerCtl.Data = MrcReadCR (MrcData, Offset);
  // Safe mode values are CR default
  if (!SafeMode) {
    SpidLowPowerCtl.Bits.selfrefresh_enable = 1;
    SpidLowPowerCtl.Bits.powerdown_enable = 1;
    SpidLowPowerCtl.Bits.idle_enable = 0;
    SpidLowPowerCtl.Bits.ckevalid_enable = 1;
    SpidLowPowerCtl.Bits.ckevalid_length = 8;
    SpidLowPowerCtl.Bits.selfrefresh_length =  Lpddr5 ? 8 : 1;
    SpidLowPowerCtl.Bits.selfrefresh_latency = 1;
    SpidLowPowerCtl.Bits.powerdown_length =  Lpddr5 ? 8 : 1;
    SpidLowPowerCtl.Bits.powerdown_latency = Lpddr5 ? 2 : 7;
    SpidLowPowerCtl.Bits.raise_cke_after_exit_latency = 0;
  } else {
    SpidLowPowerCtl.Bits.ckevalid_enable = 0;
    SpidLowPowerCtl.Bits.powerdown_enable = 0;
    SpidLowPowerCtl.Bits.selfrefresh_enable = 0;
    SpidLowPowerCtl.Bits.powerdown_latency = 7;
    SpidLowPowerCtl.Bits.selfrefresh_latency = 5;
  }
  if (!Inputs->A0 && !Inputs->DtHalo && (MrcData->Outputs.DdrType == MRC_DDR_TYPE_DDR4)) {
    SpidLowPowerCtl.Bits.selfrefresh_enable = 0;
    SpidLowPowerCtl.Bits.powerdown_enable = 0;
  }

  MrcWriteCR (MrcData, Offset, SpidLowPowerCtl.Data);
}

/**
  This function configures the memory controller scheduler.

  @param[in] MrcData - Include all MRC global data.

  @retval Nothing.
**/
void
MrcSchedulerParametersConfig (
  IN MrcParameters *const MrcData
  )
{
  const MrcInput  *Inputs;
  MrcOutput       *Outputs;
  MrcDebug        *Debug;
  MrcIntOutput    *MrcIntData;
  MrcChannelOut   *ChannelOut;
  MrcDimmOut      *DimmOut;
  MrcTiming       *Timing;
  MrcDdrType      DdrType;
  INT64           GetSetVal;
  INT64           Nto1Ratio;
  INT64           FreqPoint;
  INT64           CmdStretch;
  INT64           DramTechnology;
  INT64           tCKCKEH;
  INT64           tCSCKEH;
  INT64           CmdTristateDis;
  INT64           tCPDED;
  INT64           tCKE;
  UINT32          Offset;
  UINT32          Channel;
  UINT32          IpChannel;
  UINT32          Controller;
  UINT32          tCL;
  UINT32          tCWL;
  UINT32          BurstLength;
  UINT32          NMode;
  UINT32          CmdMirror;
  UINT32          MaxRowSize;
  UINT8           AddressMirror;
  UINT8           X8Device;
  UINT8           RowMsb;
  UINT8           Dimm;
  UINT8           Gear2;
  UINT8           Index;
  BOOLEAN         Lpddr4;
  BOOLEAN         Lpddr5;
  BOOLEAN         Lpddr;
  BOOLEAN         Ddr4;
  BOOLEAN         Ddr5;
  BOOLEAN         EnableMcOdtCtrl;
  BOOLEAN         SafeMode;
  MC0_MCDECS_CBIT_STRUCT                  McdecsCbit;
  MC0_CH0_CR_SCHED_CBIT_STRUCT            SchedCbit;
  MC0_CH0_CR_SCHED_SECOND_CBIT_STRUCT     SchedSecondCbit;
  MC0_CH0_CR_SCHED_THIRD_CBIT_STRUCT      SchedThirdCbit;
  MC0_CH0_CR_SC_WDBWM_STRUCT              ScWdbWm;
  MC0_SC_QOS_STRUCT                       ScQos;
  MC0_SC_QOS2_STRUCT                      ScQos2;
  MC0_CH0_CR_SC_PCIT_STRUCT               ScPcit;
  MC0_CH0_CR_WCK_CONFIG_STRUCT            WckConfig;
  MC0_MCDECS_SECOND_CBIT_STRUCT           McdecsSecondCbit;
  MC0_CH0_CR_SC_BLOCKING_RULES_CFG_STRUCT ScBlockingRulesCfg;
  MC0_CH0_CR_SC_PH_THROTTLING_0_STRUCT    ScPhThrottling;
  MC0_CH0_CR_SC_PR_CNT_CONFIG_STRUCT      ScPrCntCfg;
  MC0_CH0_CR_MCMNTS_SPARE_STRUCT          McmntsSpare;
  MC0_CH0_CR_SC_WPQ_THRESHOLD_STRUCT      ScWpqThreshold;
  MC0_QUEUE_CREDIT_C_STRUCT               QueueCredit;
  MC0_CH0_CR_WMM_READ_CONFIG_STRUCT       WmmReadConfig;
  MC0_CH0_CR_XARB_CFG_BUBBLE_INJ_STRUCT   XarbBubbleInjCfg;
  MC0_CH0_CR_TC_LPDDR4_MISC_STRUCT        TcLpddr4Misc;
  MC0_CH0_CR_MCSCHEDS_GLOBAL_DRIVER_GATE_CFG_STRUCT GlobalDriverGateCfg;
  MC0_CH0_CR_LP4_DQS_OSCILLATOR_PARAMS_STRUCT       Lp4DqsOsclParams;

  MrcIntData    = ((MrcIntOutput *) (MrcData->IntOutputs.Internal));
  Inputs        = &MrcData->Inputs;
  Outputs       = &MrcData->Outputs;
  Debug         = &Outputs->Debug;
  DdrType       = Outputs->DdrType;
  AddressMirror = 0;
  X8Device      = 0;
  Lpddr4        = (DdrType == MRC_DDR_TYPE_LPDDR4);
  Lpddr5        = (DdrType == MRC_DDR_TYPE_LPDDR5);
  Ddr4          = (DdrType == MRC_DDR_TYPE_DDR4);
  Ddr5          = (DdrType == MRC_DDR_TYPE_DDR5);
  Lpddr         = Outputs->Lpddr;
  SafeMode      = (Inputs->SafeMode == TRUE);
  Gear2         = (Outputs->Gear2) ? 1 : 0; // Don't assume TRUE == 1 FALSE == 0.
  NMode         = MrcGetNMode (MrcData);
  CmdMirror     = Inputs->CmdMirror;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (!(MrcControllerExist (MrcData, Controller))) {
      continue;
    }
    Offset = OFFSET_CALC_CH (MC0_MCDECS_CBIT_REG, MC1_MCDECS_CBIT_REG, Controller);
    McdecsCbit.Data = MrcReadCR (MrcData, Offset);
    McdecsCbit.Bits.dis_single_ch_sr        = 0;
    McdecsCbit.Bits.dis_other_ch_stolen_ref = 0;
    McdecsCbit.Bits.Dis_EFLOW_fwd_data_hack = 1;
    MrcWriteCR (MrcData, Offset, McdecsCbit.Data);

    Offset = OFFSET_CALC_CH (MC0_BC_CR_SCHED_CBIT_REG, MC1_BC_CR_SCHED_CBIT_REG, Controller);
    SchedCbit.Data = 0;

    // ZQ Command Serialize Options:
    //   DDR5 do not serialize ZQ commands.
    //   DDR4 do not serialize ZQ commands.
    //   LPDDR4 is always serialized regardless of layout.
    SchedCbit.Bits.serialize_zq = (Lpddr5) ? 0 : Inputs->SharedZqPin;

    // Determine if we are enabling MC control over DRAM ODT pin.  LPDDR4 has no ODT pin,
    // so we do not enable MC control of the ODT pin for this technology.
    if (!Lpddr && Outputs->DramDqOdtEn) {
      EnableMcOdtCtrl = 1;
    } else {
      EnableMcOdtCtrl = 0;
    }
    // Field is a disable.  So use negative logic on the Enable variable.
    SchedCbit.Bits.dis_odt = !EnableMcOdtCtrl;
    SchedCbit.Bits.dis_clk_gate = (SafeMode ? 1 : 0);
    MrcWriteCrMulticast (MrcData, Offset, SchedCbit.Data);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SCHED_CBIT = %08Xh\n", SchedCbit.Data);

    Offset = OFFSET_CALC_CH (MC0_BC_CR_SC_WDBWM_REG, MC1_BC_CR_SC_WDBWM_REG, Controller);
    ScWdbWm.Data = 0;
    ScWdbWm.Bits.WMM_entry_wm = 0x38;
    ScWdbWm.Bits.WMM_exit_wm = 0x28;
    ScWdbWm.Bits.WIM_wm = SafeMode ? 0x3c : 0x3b;
    ScWdbWm.Bits.Write_Isoc_CAS_count = SafeMode ? 0x40 : 0x10;
    ScWdbWm.Bits.Read_CAS_count   = 0x10;
    ScWdbWm.Bits.Write_CAS_count  = (Ddr4) ? 0x18 : 0x10;
    ScWdbWm.Bits.Write_CAS_count_for_VC1  = 0x40;
    ScWdbWm.Bits.Write_threshold_for_lp_read_bklr = 0x16;
    MrcWriteCR64 (MrcData, Offset, ScWdbWm.Data);

    Offset = OFFSET_CALC_CH (MC0_SC_QOS_REG, MC1_SC_QOS_REG, Controller);
    ScQos.Data = 0;
    ScQos.Bits.Isoch_time_window = 0x384;
    ScQos.Bits.Write_starvation_window = 0x5A;
    ScQos.Bits.Read_starvation_window = 0x5A;
    ScQos.Bits.VC0_read_count = 0x16;
    ScQos.Bits.VC1_Read_starvation_en = 1;
    ScQos.Bits.Write_starvation_in_Isoc_en = 1;
    ScQos.Bits.Read_starvation_in_Isoch_en = 1;
    ScQos.Bits.VC0_counter_disable = 0;
    ScQos.Bits.Force_MCVC1Demote = 0;
    ScQos.Bits.MC_Ignore_VC1Demote = 0;
    ScQos.Bits.allow_cross_vc_blocking = 1;
    MrcWriteCR64 (MrcData, Offset, ScQos.Data);

    Offset = OFFSET_CALC_CH (MC0_SC_QOS2_REG, MC1_SC_QOS2_REG, Controller);
    ScQos2.Data = MrcReadCR64(MrcData, Offset);
    ScQos2.Bits.Isoc_during_demote_window = 0x00;
    ScQos2.Bits.Isoc_during_demote_period_x8 = 0x00;
    ScQos2.Bits.RW_Read_starvation_window = 0x5A;
    MrcWriteCR64 (MrcData, Offset, ScQos2.Data);

    Offset = OFFSET_CALC_CH (MC0_BC_CR_SCHED_SECOND_CBIT_REG, MC1_BC_CR_SCHED_SECOND_CBIT_REG, Controller);
    SchedSecondCbit.Data = 0;
    if (Inputs->A0 || Inputs->B0 || Inputs->P0) {
      SchedSecondCbit.Bits.disable_wr_on_SAGV_exit_for_DCC = 1;
    } else {
      SchedSecondCbit.Bits.disable_wr_on_SAGV_exit_for_DCC = 0;
    }
    SchedSecondCbit.Bits.DisWrActThrottleOnAnyRead = 1;
    SchedSecondCbit.Bits.dis_ignore_1st_trefi = 1;

    SchedSecondCbit.Bits.enable_fdata_nak = 1;
    MrcWriteCrMulticast (MrcData, Offset, SchedSecondCbit.Data);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SCHED_SECOND_CBIT = %08Xh\n", SchedSecondCbit.Data);

    Offset = OFFSET_CALC_CH (MC0_BC_CR_SC_PCIT_REG, MC1_BC_CR_SC_PCIT_REG, Controller);
    ScPcit.Data = 0;
    ScPcit.Bits.PCIT = 0x40;
    ScPcit.Bits.PCIT_GT = (SafeMode) ? 0 : 0x60;
    MrcWriteCrMulticast (MrcData, Offset, ScPcit.Data);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "SC_PCIT = %08Xh\n", ScPcit.Data);
    Offset = OFFSET_CALC_CH (MC0_QUEUE_CREDIT_C_REG, MC1_QUEUE_CREDIT_C_REG, Controller);
    QueueCredit.Data = MrcReadCR (MrcData, Offset);
    QueueCredit.Bits.RPQ_count = 33;
    QueueCredit.Bits.WPQ_count = 64;
    MrcWriteCR (MrcData, Offset, QueueCredit.Data);

    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (Lpddr, Channel)) {
        // For LPDDR4/5, only program register on even channels.
        continue;
      }
      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
      Timing = &ChannelOut->Timing[Inputs->MemoryProfile];
      IpChannel = LP_IP_CH (Lpddr, Channel);
      // Set the Command N mode and Command Rate Limit
      // Command stretch:
      //   00 - 1N
      //   01 - 2N
      //   10 - 3N
      //   11 - N:1
      // DDR4 Gear2: When command stretch is set to 1N or 2N, MC will generate a command "like" 2N and 4N respectively
      Nto1Ratio = 1;    // This was called Command Rate Limit before
      if (Ddr5) {
        if (NMode == 1) {
          CmdStretch = Outputs->Gear2 ? 0 : 3;  // Use N:1 Mode in Gear1 and 1N mode in Gear2
        } else {
          CmdStretch = NMode - 1;
        }
      } else if (Lpddr) {
        CmdStretch = 0;
      } else {
        CmdStretch = (Outputs->Gear2) ? 1 : 2;     // DDR4: 3N Mode for Gear1, 2N Mode for Gear2
      }

      DramTechnology = DdrType;  // Matches MRC_DDR_TYPE_xxx encoding
      AddressMirror = 0;
      X8Device      = 0;
      RowMsb        = 0;
      MaxRowSize = MRC_BIT0;
      for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
        if (MrcRankExist (MrcData, Controller, Channel, Dimm * MAX_RANK_IN_DIMM)) {
          DimmOut = &ChannelOut->Dimm[Dimm];
          if (DimmOut->AddressMirrored) {
            AddressMirror |= (1 << Dimm);
          }
          if ((DimmOut->SdramWidth == 8) && (Ddr4)) {
            X8Device |= (1 << Dimm);
          }
          //check if RowSizes of DIMMs in channel are same. If not, the Maximum Rowsize of DIMM in channel will be used.
          if (DimmOut->RowSize > MaxRowSize) {
            MaxRowSize = DimmOut->RowSize;
          }
          switch (MaxRowSize) {
            case MRC_BIT15:
              //MSB Row Bit[14]
              RowMsb = 0x0;
              break;
            case MRC_BIT16:
              //MSB Row Bit[15]
              RowMsb = 0x1;
              break;
            case MRC_BIT17:
              //MSB Row Bit[16]
              RowMsb = 0x2;
              break;
            case MRC_BIT18:
              //MSB Row Bit[17]
              RowMsb = 0x3;
              break;
            default:
              RowMsb = 0;
              break;
          }
        }
      }
      if (Lpddr4 && CmdMirror) {
        Offset = (CmdMirror >> (Controller * MAX_CHANNEL + Channel)) & 0x3;
        AddressMirror = (UINT8) Offset | ((UINT8) Offset << 2); //This is to make sure all ranks on the channels match
      }

      // Use max values to be safe, because we don't know yet the final delta between CS/CK and CKE in DDRIO.
      tCKCKEH = 7;
      tCSCKEH = 7;

      // @todo: Move this to MrcMemoryApi: MrcGetCpded()
      switch (DdrType) {
        case MRC_DDR_TYPE_LPDDR4:
        case MRC_DDR_TYPE_LPDDR5:
          // tCPDED is unused in CNL, MC is using tCKE for this parameter. Use default value (1)
          tCPDED = 1;
          break;

        case MRC_DDR_TYPE_DDR4:
          tCPDED = 4;
          Offset = DIVIDECEIL (10000000, Timing->tCK); //femtoseconds
          tCKCKEH = MAX ((UINT32) tCKCKEH, Offset);
          break;

        case MRC_DDR_TYPE_DDR5:
          // DDR5 tCPDED = MAX (5ns, 8nCK)
          tCPDED = PicoSecondsToClocks (5000, Outputs->MemoryClock);
          tCPDED = MAX (tCPDED, 8);
          break;

        default:
          MRC_DEBUG_ASSERT ((1 == 0), Debug, "Unsupported DDR Type: %u\n", DdrType);
          tCPDED = 0;
          break;
      }

      // Disable command tri state before training.
      CmdTristateDis = 1;

      FreqPoint = MrcIntData->SaGvPoint;

      GetSetVal = AddressMirror;
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccAddrMirror,     WriteToCache | PrintValue, &GetSetVal);
      GetSetVal = X8Device;
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccX8Device,       WriteToCache | PrintValue, &GetSetVal);
      GetSetVal = Gear2;
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccGear2,          WriteToCache | PrintValue, &GetSetVal);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdGapRatio,    WriteToCache | PrintValue, &Nto1Ratio);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccDramType,       WriteToCache | PrintValue, &DramTechnology);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdStretch,     WriteToCache | PrintValue, &CmdStretch);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, WriteToCache | PrintValue, &CmdTristateDis);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccFreqPoint,      WriteToCache | PrintValue, &FreqPoint);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctCPDED,          WriteToCache | PrintValue, &tCPDED);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctCKCKEH,         WriteToCache | PrintValue, &tCKCKEH);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctCSCKEH,         WriteToCache | PrintValue, &tCSCKEH);
      GetSetVal = RowMsb;
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccRowMsb,         WriteToCache | PrintValue, &GetSetVal);
      if (Lpddr) {
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccLpddrPasrRowMsb, WriteToCache | PrintValue, &GetSetVal);
      }
      MrcFlushRegisterCachedData (MrcData);

      // Configure WCK parameters
      if (Lpddr5) {
        tCL = Timing->tCL;
        tCWL = Timing->tCWL;
        BurstLength = Outputs->BurstLength;
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_WCK_CONFIG_REG, MC1_CH0_CR_WCK_CONFIG_REG, Controller, MC0_CH1_CR_WCK_CONFIG_REG, IpChannel);
        WckConfig.Data = MrcReadCR64 (MrcData, Offset);
        // Ranks must be present incrementally.  Thus we can check the bit mask > 1 to determine that we have more than 1 rank present.
        WckConfig.Bits.LP5_WCK_MODE = (SafeMode) ? 0 : (ChannelOut->ValidRankBitMask > 1) ? 1 : 2;
        WckConfig.Bits.tWCKOFF = 15;//4; // @todo Spec is unclear. 4:1
        WckConfig.Bits.WCK_OFF_IDLE_TIMER = 0x100; // @todo what is the value
        if (Inputs->A0) {
          WckConfig.Bits.WCK_MRR_SHORTER_BL_DIS = 1;
        }
        WckConfig.Bits.tWCKPST = 3; // To be modified based on the Mr10.Bits.WckPstLen
        // Table 130 - WCK2CK SYNC Off Timing
        // New WCK = RL + BL + RD (tWCKPST / tCK)
        // tWCKPST is 2.5 tWCK
        WckConfig.Bits.RD_WCK_ASYNC_GAP = (tCL + BurstLength) * 4;
        // New WCK = WL + BL + RD (tWCKPST / tCK)
        WckConfig.Bits.WR_WCK_ASYNC_GAP = (tCWL + BurstLength) * 4;
        MrcWriteCR64 (MrcData, Offset, WckConfig.Data);

        if (Inputs->DtHalo) {
          Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_TC_LPDDR4_MISC_REG, MC1_CH0_CR_TC_LPDDR4_MISC_REG, Controller, MC0_CH1_CR_TC_LPDDR4_MISC_REG, IpChannel);
          TcLpddr4Misc.Data = MrcReadCR (MrcData, Offset);
          // tPREMRR: enforces safety /timing of any cmd to MRR (specified in tCKs in LP4 , WCK in LP5)
          // For LP5: the formula here is : RL + (BL/N_max) + RD (tWCKPST/tCK) + 2    [READ --> MRR]
          // For Other techs : this needs to be programmed to 16 (Default)
          if (Lpddr5) {
            TcLpddr4Misc.Bits.tPREMRR = Timing->tCL + 4 + DIVIDEROUND (WckConfig.Bits.tWCKPST, Timing->tCK) + 2;
          } else {
            TcLpddr4Misc.Bits.tPREMRR = 16;
          }
          MrcWriteCR (MrcData, Offset, TcLpddr4Misc.Data);
        }

      }

      // Set Opportunistic Read for Write Major Mode
      Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_WMM_READ_CONFIG_REG, MC1_CH0_CR_WMM_READ_CONFIG_REG, Controller, MC0_CH1_CR_WMM_READ_CONFIG_REG, IpChannel);
      WmmReadConfig.Data = MrcReadCR (MrcData, Offset);
      if (!SafeMode) {
        WmmReadConfig.Bits.MAX_RPQ_CAS = 0x4;
      }
      MrcWriteCR (MrcData, Offset, WmmReadConfig.Data);

      for (Index = 0; Index < MRC_SC_PH_THROT_CR_COUNT; Index++) {
        ScPhThrottling.Data = 0;
        ScPhThrottling.Bits.loaded_same_rank        = ScPhThrottlingPor[Index][MrcSptLoadSameRank];
        ScPhThrottling.Bits.unloaded_same_rank      = ScPhThrottlingPor[Index][MrcSptUnloadedSameRank];
        ScPhThrottling.Bits.loaded_different_rank   = ScPhThrottlingPor[Index][MrcSptLoadedDiffRank];
        ScPhThrottling.Bits.unloaded_different_rank = ScPhThrottlingPor[Index][MrcSptUnloadedDiffRank];
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SC_PH_THROTTLING_0_REG, MC1_CH0_CR_SC_PH_THROTTLING_0_REG, Controller, MC0_CH1_CR_SC_PH_THROTTLING_0_REG, IpChannel);
        Offset += (MC0_CH0_CR_SC_PH_THROTTLING_1_REG - MC0_CH0_CR_SC_PH_THROTTLING_0_REG) * Index;
        MrcWriteCR (MrcData, Offset, ScPhThrottling.Data);
      }

      if (!SafeMode) {
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SC_PR_CNT_CONFIG_REG, MC1_CH0_CR_SC_PR_CNT_CONFIG_REG, Controller, MC0_CH1_CR_SC_PR_CNT_CONFIG_REG, IpChannel);
        ScPrCntCfg.Data = MrcReadCR64 (MrcData, Offset);
        ScPrCntCfg.Bits.Ring = 0x40;
        ScPrCntCfg.Bits.SA = 0x100;
        ScPrCntCfg.Bits.VC0_latency_guard_timer_x16     = (VC_LATENCY_GUARD_TIMER_PS * 2) / (Outputs->Dclkps * 16);
        ScPrCntCfg.Bits.VC1_latency_guard_timer_x8      = (VC_LATENCY_GUARD_TIMER_PS * 2) / (Outputs->Dclkps * 8);
        ScPrCntCfg.Bits.VC1_Isoc_latency_guard_timer_x8 = (VC_ISOC_LATENCY_GUARD_TIMER_PS) / (Outputs->Dclkps * 8);
        MrcWriteCR64 (MrcData, Offset, ScPrCntCfg.Data);

        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SC_WPQ_THRESHOLD_REG, MC1_CH0_CR_SC_WPQ_THRESHOLD_REG, Controller, MC0_CH1_CR_SC_WPQ_THRESHOLD_REG, IpChannel);
        ScWpqThreshold.Data = MrcReadCR (MrcData, Offset);
        ScWpqThreshold.Bits.Low_WM = 0x0A;
        MrcWriteCR (MrcData, Offset, ScWpqThreshold.Data);

        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_MCMNTS_SPARE_REG, MC1_CH0_CR_MCMNTS_SPARE_REG, Controller, MC0_CH1_CR_MCMNTS_SPARE_REG, IpChannel);
        McmntsSpare.Data = MrcReadCR (MrcData, Offset);
        McmntsSpare.Bits.Decoder_EBH = MrcEnableExtendedBankHashing(MrcData, Controller) ? 3 : 0;
        if (Lpddr5) {
          McmntsSpare.Bits.Background_ZQ_Mode = 0x1;
        }
        MrcWriteCR (MrcData, Offset, McmntsSpare.Data);
      }

      Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_XARB_CFG_BUBBLE_INJ_REG, MC1_CH0_CR_XARB_CFG_BUBBLE_INJ_REG, Controller, MC0_CH1_CR_XARB_CFG_BUBBLE_INJ_REG, IpChannel);
      XarbBubbleInjCfg.Data = MrcReadCR (MrcData, Offset);
      XarbBubbleInjCfg.Bits.bubble_inj_enable_any_cas_switch = 0;
      XarbBubbleInjCfg.Bits.bubble_inj_enable_read_switch = 0;
      XarbBubbleInjCfg.Bits.bubble_inj_enable_write_switch = 0;
      MrcWriteCR (MrcData, Offset, XarbBubbleInjCfg.Data);

      if (Inputs->A0) {
        ConfigA0SpidLowPowerCtl (MrcData, Controller, IpChannel);
      } else {
        // B0 and P0
        ConfigSpidLowPowerCtl (MrcData, Controller, IpChannel);
      }

      Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SCHED_THIRD_CBIT_REG, MC1_CH0_CR_SCHED_THIRD_CBIT_REG, Controller, MC0_CH1_CR_SCHED_THIRD_CBIT_REG, IpChannel);
      SchedThirdCbit.Data = MrcReadCR (MrcData, Offset);
      SchedThirdCbit.Bits.preempt_vc1_during_demote = 0;
      SchedThirdCbit.Bits.ipq_ignore_write_ph = 0;
      SchedThirdCbit.Bits.pe_read_for_pe_blkr = 1;
      SchedThirdCbit.Bits.lp_read_blkr = 1;
      SchedThirdCbit.Bits.dis_lpmode_on_sagv = 1;
      if (SafeMode) {
        SchedThirdCbit.Bits.dis_wdb_clk_gate = 1;
        SchedThirdCbit.Bits.dis_mnt_clk_gate = 1;
        SchedThirdCbit.Bits.dis_scheds_clk_gate = 1;
      }
      if (Lpddr4) {
        SchedThirdCbit.Bits.dis_cke_off_in_refresh = 0;
      }
      MrcWriteCR (MrcData, Offset, SchedThirdCbit.Data);

      Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SC_BLOCKING_RULES_CFG_REG, MC1_CH0_CR_SC_BLOCKING_RULES_CFG_REG, Controller, MC0_CH1_CR_SC_BLOCKING_RULES_CFG_REG, IpChannel);
      ScBlockingRulesCfg.Data = MrcReadCR (MrcData, Offset);
      if (!SafeMode) {
        ScBlockingRulesCfg.Bits.med_wm_allowed_preempt_priorities = 4;
        ScBlockingRulesCfg.Bits.high_wm_allowed_preempt_priorities = 4;
        ScBlockingRulesCfg.Bits.low_wm_allowed_preempt_priorities = 6;
        ScBlockingRulesCfg.Bits.dis_legacy_pe_blkr = 1;
        ScBlockingRulesCfg.Bits.dis_legacy_ph_blkr = 1;
      }
      MrcWriteCR (MrcData, Offset, ScBlockingRulesCfg.Data);

      if (Lpddr5) {
        MrcGetSetMcCh (MrcData, Controller, IpChannel, GsmMctCKE, ReadFromCache, &tCKE);
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_MCSCHEDS_GLOBAL_DRIVER_GATE_CFG_REG, MC1_CH0_CR_MCSCHEDS_GLOBAL_DRIVER_GATE_CFG_REG, Controller, MC0_CH1_CR_MCSCHEDS_GLOBAL_DRIVER_GATE_CFG_REG, IpChannel);
        GlobalDriverGateCfg.Data = MrcReadCR (MrcData, Offset);
        GlobalDriverGateCfg.Bits.GLB_GRACE_CNT = (UINT32) tCKE + 0xF;
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Setting GLB_GRACE_CNT = %08Xh\n", GlobalDriverGateCfg.Bits.GLB_GRACE_CNT);
        MrcWriteCR (MrcData, Offset, GlobalDriverGateCfg.Data);

        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_MCMNTS_GLOBAL_DRIVER_GATE_CFG_REG, MC1_CH0_CR_MCMNTS_GLOBAL_DRIVER_GATE_CFG_REG, Controller, MC0_CH1_CR_MCMNTS_GLOBAL_DRIVER_GATE_CFG_REG, IpChannel);
        GlobalDriverGateCfg.Data = MrcReadCR (MrcData, Offset);
        GlobalDriverGateCfg.Bits.GLB_GRACE_CNT = (UINT32) tCKE + 0xF;
        MrcWriteCR (MrcData, Offset, GlobalDriverGateCfg.Data);
      }

      if (Lpddr) {
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_LP4_DQS_OSCILLATOR_PARAMS_REG, MC1_CH0_CR_LP4_DQS_OSCILLATOR_PARAMS_REG, Controller, MC0_CH1_CR_LP4_DQS_OSCILLATOR_PARAMS_REG, IpChannel);
        Lp4DqsOsclParams.Data = MrcReadCR (MrcData, Offset);
        Lp4DqsOsclParams.Bits.disable_PMreqWaitForMR19 = 1;
        MrcWriteCR (MrcData, Offset, Lp4DqsOsclParams.Data);
      }
    } // Channel

    Offset = OFFSET_CALC_CH (MC0_MCDECS_SECOND_CBIT_REG, MC1_MCDECS_SECOND_CBIT_REG, Controller);
    McdecsSecondCbit.Data = MrcReadCR (MrcData, Offset);
    if (Inputs->A0) {
      McdecsSecondCbit.Bits.dis_spid_cmd_clk_gate = 0;
    }
    MrcWriteCR (MrcData, Offset, McdecsSecondCbit.Data);

  } // Controller
  if (Outputs->DdrType == MRC_DDR_TYPE_DDR4) {
    MrcSetOdtMatrix (MrcData, 1);
  }

  return;
}

/**
  Set ODT Logic behavior for DDR4.

  @param[in, out] MrcData - Include all MRC global data.
  @param[in]      Profile - Behavior type. Currently Profile 1 is supported (DDR3-like)

  @retval none
**/
void
MrcSetOdtMatrix (
  IN OUT MrcParameters *const MrcData,
  IN UINT8                    Profile
  )
{
  MrcDebug      *Debug;
  MrcOutput     *Outputs;
  MrcChannelOut *ChannelOut;
  INT64         EnableOdtMatrix;
  UINT32        Controller;
  UINT32        Offset;
  UINT8         Channel;
  UINT8         Dimm;
  MC0_CH0_CR_SC_ODT_MATRIX_STRUCT  OdtMatrix;

  Outputs       = &MrcData->Outputs;
  Debug         = &Outputs->Debug;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (!MrcChannelExist (MrcData, Controller, Channel)) {
        continue;
      }
      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
      OdtMatrix.Data = 0;
      switch (Profile) {
        case 1:
          // DDR3 like behavior: put OdtNom on rank 0 of the other DIMM
          // DDR4 difference is that ODT pin is not asserted on the target rank
          if (ChannelOut->DimmCount == 2) {
            OdtMatrix.Bits.Write_Rank_0 = 0x4;
            OdtMatrix.Bits.Write_Rank_1 = 0x4;
            OdtMatrix.Bits.Write_Rank_2 = 0x1;
            OdtMatrix.Bits.Write_Rank_3 = 0x1;
            OdtMatrix.Bits.Read_Rank_0  = 0x4;
            OdtMatrix.Bits.Read_Rank_1  = 0x4;
            OdtMatrix.Bits.Read_Rank_2  = 0x1;
            OdtMatrix.Bits.Read_Rank_3  = 0x1;
          } else {
            for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
              if (ChannelOut->Dimm[Dimm].RankInDimm > 1) {
                if (Dimm == 0) {
                  OdtMatrix.Bits.Write_Rank_0 = 0x1;
                  OdtMatrix.Bits.Write_Rank_1 = 0x2;
                } else {
                  OdtMatrix.Bits.Write_Rank_2 = 0x4;
                  OdtMatrix.Bits.Write_Rank_3 = 0x8;
                }
              }
            }
          }
          break;

        case 0:
          // set odt pins to zero.
          break;

        default:
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "MrcSetOdtMatrix : Unknown Odt Matrix Profile\n");
          break;
      } // switch Profile

      Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SC_ODT_MATRIX_REG, MC1_CH0_CR_SC_ODT_MATRIX_REG, Controller, MC0_CH1_CR_SC_ODT_MATRIX_REG, Channel);
      MrcWriteCR (MrcData, Offset, OdtMatrix.Data);

      EnableOdtMatrix = 1;
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccEnableOdtMatrix, WriteCached, &EnableOdtMatrix);
    } // Channel
  } // Controller
}

/**
  Configure DDR4_1DPC performance feature.

  @param[in] MrcData - Include all MRC global data.

  @retval Nothing.
**/
void
MrcConfigureDdr4OneDpc (
  IN MrcParameters *const MrcData
  )
{
  const MrcInput  *Inputs;
  MrcOutput       *Outputs;
  MrcDebug        *Debug;
  MrcChannelOut   *ChannelOut;
  MrcDimmOut      *DimmOut;
  UINT32          Controller;
  UINT32          Channel;
  UINT32          Dimm;
  UINT32          DimmMask;
  UINT32          Offset;
  INT64           GetSetVal;
  INT64           GetSetEn;
  MC0_CH0_CR_SC_ODT_MATRIX_STRUCT  OdtMatrix;
  MC0_CH0_CR_MRS_FSM_CONTROL_STRUCT MrsFsmControl;

  Inputs   = &MrcData->Inputs;
  Outputs  = &MrcData->Outputs;
  Debug    = &Outputs->Debug;
  GetSetEn = 1;
  if (Outputs->DdrType != MRC_DDR_TYPE_DDR4) { // This is DDR4-only feature
    return;
  }

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (!MrcChannelExist (MrcData, Controller, Channel)) {
        continue;
      }
      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
      if (ChannelOut->DimmCount != 1) {  // Must be 1DPC
        continue;
      }
      for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
        DimmOut = &ChannelOut->Dimm[Dimm];
        if ((DimmOut->Status != DIMM_PRESENT) || (DimmOut->RankInDimm != 2)) { // Must be 2R DIMM
          continue;
        }
        DimmMask = 1 << Dimm;
        if ((Inputs->Ddr4OneDpc & DimmMask) == 0) { // If feature is disabled for this DIMM
          continue;
        }
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u C%d DIMM%d: Enabling ddr4_1dpc\n", Controller, Channel, Dimm);
        // We have a single 2R DIMM on this channel and going to enable ddr4_1dpc feature on this channel

        // Force CKE on all ranks, to avoid CKE going down during enabling of this feature
        GetSetVal = 0x0F;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCkeOn, WriteNoCache | PrintValue, &GetSetVal);

        // Enable remapped rank in MC_INIT_STATE.Rank_occupancy, to avoid CKE going down during this flow
        GetSetVal = (Dimm == 0) ? 0x0B : 0x0D; // '1011' or '1101'
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccRankOccupancy, WriteCached | PrintValue, &GetSetVal);


        GetSetVal = DimmMask;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccDdr4OneDpc, WriteCached | PrintValue, &GetSetVal);

        // 1. MC_INIT_STATE.Rank_occupancy must be '1001'
        GetSetVal = 9;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccRankOccupancy, WriteCached | PrintValue, &GetSetVal);

        // 2. Rank Interleave must be on
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccRankInterleave,  WriteToCache | PrintValue, &GetSetEn);

        // 3. If Address Mirror enabled on this DIMM, must enable it on the other DIMM as well
        if (DimmOut->AddressMirrored) {
          GetSetVal = 3;
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccAddrMirror, WriteToCache | PrintValue, &GetSetVal);
        }

        // 4. In TC_RDRD, TC_RDWR, TC_WRRD and TC_WRWR configure to the *_dd field the same value as to the _dr field.
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdr, ReadFromCache | PrintValue, &GetSetVal);
        if (Outputs->Gear2) {
          if (((Inputs->CpuModel == cmTGL_ULX_ULT) && (Inputs->CpuStepping <= csTglB0)) ||
              ((Inputs->CpuModel == cmTGL_DT_HALO) && ((Inputs->CpuStepping == csTglP0) || (Inputs->CpuStepping == csTglR0)))) {
            GetSetVal = MAX (GetSetVal, 8);
            MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdr, WriteCached   | PrintValue, &GetSetVal);
          }
        }
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdd, WriteCached   | PrintValue, &GetSetVal);

        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDWRdr, ReadFromCache | PrintValue, &GetSetVal);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDWRdd, WriteCached   | PrintValue, &GetSetVal);

        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctWRRDdr, ReadFromCache | PrintValue, &GetSetVal);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctWRRDdd, WriteCached   | PrintValue, &GetSetVal);

        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctWRWRdr, ReadFromCache | PrintValue, &GetSetVal);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctWRWRdd, WriteCached   | PrintValue, &GetSetVal);

        // Must update the XARB bubble injector when TAT values change
        // This will read TAT values from the CRs, hence using WriteCached in the block above, to avoid extra register cache flush
        SetTcBubbleInjector (MrcData, Controller, Channel);

        // 5. In ODT_MATRIX configure the fields according to the rank occupancy (i.e. if ranks 0,1 exist set the matrix fields for ranks 0,3 instead)
        // Note that inside each field you still indicate which ODT pins are required to be set, so set bits 0,1 and not 0,3
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_SC_ODT_MATRIX_REG, MC1_CH0_CR_SC_ODT_MATRIX_REG, Controller, MC0_CH1_CR_SC_ODT_MATRIX_REG, Channel);
        OdtMatrix.Data = MrcReadCR (MrcData, Offset);
        if (Dimm == 0) {
          OdtMatrix.Bits.Write_Rank_3 = OdtMatrix.Bits.Write_Rank_1;
        } else { // DIMM1
          OdtMatrix.Bits.Write_Rank_0 = OdtMatrix.Bits.Write_Rank_2;
        }
        OdtMatrix.Bits.Write_Rank_1 = 0;
        OdtMatrix.Bits.Write_Rank_2 = 0;
        MrcWriteCR (MrcData, Offset, OdtMatrix.Data);

        // 6. If DIMM0: Roundtrip latency of Rank 3 should be set to the roundtrip latency of Rank 1
        //    If DIMM1: Roundtrip latency of Rank 0 should be set to the roundtrip latency of Rank 2
        if (Dimm == 0) {
          MrcGetSetMcChRnk (MrcData, Controller, Channel, 1, RoundTripDelay, ReadFromCache | PrintValue, &GetSetVal);
          MrcGetSetMcChRnk (MrcData, Controller, Channel, 3, RoundTripDelay, WriteToCache  | PrintValue, &GetSetVal);
        } else { // DIMM1
          MrcGetSetMcChRnk (MrcData, Controller, Channel, 2, RoundTripDelay, ReadFromCache | PrintValue, &GetSetVal);
          MrcGetSetMcChRnk (MrcData, Controller, Channel, 0, RoundTripDelay, WriteToCache  | PrintValue, &GetSetVal);
        }

        // 7. When MRH is used (DDR_MR_COMMNAD_0_0_0_MCHBAR), it should be programmed to access either rank 0 or rank 3 (and not 1 or 2).
        // See MrcRunMrh() and MrcDdr4PdaCmd()

        // 8. sc_gs_cfg_training.reset_on_command = 0
        // We don't use this feature, so it's stays zero

        // 9. sc_gs_cfg.x8_device should be the same for both DIMMs
        GetSetVal = (DimmOut->SdramWidth == 8) ? 3 : 0;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccX8Device, WriteToCache | PrintValue, &GetSetVal);

        // Adjust CKE mask to 1001. MC is using ranks 0 and 3 when ddr4_1dpc is enabled.
        GetSetVal = 9;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCkeOverride, WriteNoCache | PrintValue, &GetSetVal);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCkeOn, WriteNoCache | PrintValue, &GetSetVal);

        // Set the sc_gs_cfg_training.reset_on_command to zero.
        GetSetVal = 0;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccResetOnCmd, WriteCached   | PrintValue, &GetSetVal);

        // Set the mc_refresh_stagger.ref_stagger_mode to 1.
        GetSetVal = 1;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccRefStaggerMode, WriteCached   | PrintValue, &GetSetVal);

        // Set mrs_fsm_control.twodpc_support to 0.
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_MRS_FSM_CONTROL_REG, MC1_CH0_CR_MRS_FSM_CONTROL_REG, Controller, MC0_CH1_CR_MRS_FSM_CONTROL_REG, Channel);
        MrsFsmControl.Data = MrcReadCR64 (MrcData, Offset);
        MrsFsmControl.Bits.TwoDPC_support = 0;
        MrcWriteCR64 (MrcData, Offset, MrsFsmControl.Data);
      } // for Dimm
    } // for Channel
  } // for Controller
  MrcFlushRegisterCachedData (MrcData);
}
