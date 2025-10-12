/** @file
  This file include all the common tolls for the mrc algo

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
// Include files
#include "MrcCommon.h"
#include "MrcDdrCommon.h"
#include "MrcReadDqDqs.h"
#include "MrcMaintenance.h"
#include "MrcCpgcApi.h"
#include "Cpgc20.h"
#include "Cpgc20Patterns.h"
#include "Cpgc20TestCtl.h"
#include "MrcMemoryApi.h"
#include "MrcCpgcOffsets.h"
#include "MrcLpddr4.h"
#include "MrcLpddr5.h"
#include "MrcLpddr5Registers.h"
#include "MrcWriteLeveling.h"
#include "MrcDdr4.h"
#include "MrcDdr5.h"
#include "MrcGears.h"
#include "MrcChipApi.h"
#include "MrcCrosser.h"
#include "MrcInterpreter.h"

/// Local Defines
#define MRC_CHNG_MAR_GRP_NUM  (2)
#define MRC_1D_ERROR_LEN      ((206 * 2) + 1)

#define MRC_LP5_TXDQ_CENTER         (585)
#define MRC_LP5_TXDQ_RANGE          (200)


#define MRC_EXIT_VALUE (0xFF)

#ifdef MRC_DEBUG_PRINT
const char  CcdString[] = "Controller, Channel, Dimm";
const char  RcvEnDelayString[] = "RcvEnDelay";
const char  WrVDelayString[] = "WriteVoltage";
const char  RdVDelayString[] = "ReadVoltage";
const char  DqsDelayString[] = "DqsDelay";
const char  TxDqDelayString[] = "TxDqDelay";
const char  CmdVDelayString[] = "CmdVoltage";
#endif
///
/// Global Constant
///

/// Bank Array Function parameter is a constant, but due to compiler type mismatch
/// with GetSet function, cannot define as constant.
/// Set the bank mapping so that bank groups are toggled before banks (we will use logical banks 0 and 1 only).
/// Only update the first two Banks in the mapping.
/// Logical Bank:         0  1  2 ... 15
///                       --------------
/// Physical Bank Group:  0  1  X      X
/// Physical Bank:        0  0  X      X
MRC_BG_BANK_PAIR Ddr4RdMprBankL2p[2] = {{0, 0}, {1, 0}};

/// Set the bank mapping so that bank groups are toggled before banks (can use logical banks 0 to 7).
/// 8 banks case (x8 or x16):
/// Logical Bank:         0  1  2  3  4  5  6  7
///                       ----------------------
/// Physical Bank:        0  0  1  1  2  2  3  3
/// Physical Bank Group:  0  1  0  1  0  1  0  1
MRC_BG_BANK_PAIR Ddr4x16BankMapB2B[MAX_DDR4_x16_BANKS] = {
  { 0,0 }, { 1,0 }, { 0,1 }, { 1,1 }, { 0,2 }, { 1,2 }, { 0,3 }, { 1,3 }
};

/// Set the bank mapping so that bank groups are toggled before banks (can use logical banks 0 to 15).
/// 16 banks case (x8):
/// Logical Bank:         0  1  2  3  4  5  6  7  8  9  10 11 12 13 14 15
///                       -----------------------------------------------
/// Physical Bank:        0  0  0  0  1  1  1  1  2  2  2  2  3  3  3  3
/// Physical Bank Group:  0  1  2  3  0  1  2  3  0  1  2  3  0  1  2  3
MRC_BG_BANK_PAIR Ddr4x8BankMapB2B[MAX_DDR4_x8_BANKS] = {
  { 0,0 }, { 1,0 }, { 2,0 }, { 3,0 }, { 0,1 }, { 1,1 }, { 2,1 }, { 3,1 },
  { 0,2 }, { 1,2 }, { 2,2 }, { 3,2 }, { 0,3 }, { 1,3 }, { 2,3 }, { 3,3 }
};

/// Galois MPR Bit Mask for LFSR Assignment: 0 - LFSR0, 1 - LFSR1
/// Vicim bit is associated with LFSR0
/// Aggressor bit is associated with LFSR1
UINT8 GaloisMprBitMask[8] = {0xFE, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xBF, 0x7F};

/// Galois Starting Seeds
static const UINT32 DataGaloisSeeds[MRC_NUM_MUX_SEEDS] = {0x5A, 0x3C, 0xF0};

/**
  Verify that the indicated socket is present and enabled.

  @param[in] MrcData    - Pointer to the MRC global data area.
  @param[in] Socket     - Zero based CPU socket number.

  @retval Success if present and enabled, otherwise SocketNotSupported.
**/
MrcStatus
IsSocketPresent (
  const MrcParameters * const MrcData,
  const UINT32                Socket
  )
{
  return ((Socket < MAX_CPU_SOCKETS) ? mrcSuccess : mrcSocketNotSupported);
}

/**
  Verify that the indicated controller is present and enabled.

  @param[in] MrcData    - Pointer to the MRC global data area.
  @param[in] Socket     - Zero based CPU socket number.
  @param[in] Controller - Zero based memory controller number.

  @retval Success if present and enabled, otherwise ControllerNotSupported.
**/
MrcStatus
IsControllerPresent (
  const MrcParameters * const MrcData,
  const UINT32                Socket,
  const UINT32                Controller
  )
{
  MrcStatus Status;

  Status = IsSocketPresent (MrcData, Socket);
  if (Status == mrcSuccess) {
    return (((Controller < MAX_CONTROLLER) &&
    (MrcData->Outputs.Controller[Controller].Status == CONTROLLER_PRESENT)) ?
            mrcSuccess : mrcControllerNotSupported);
  }
  return (Status);
}

/**
  Verify that the indicated channel is present and enabled.

  @param[in] MrcData    - Pointer to the MRC global data area.
  @param[in] Socket     - Zero based CPU socket number.
  @param[in] Controller - Zero based memory controller number.
  @param[in] Channel    - Zero based memory channel number.

  @retval Success if present and enabled, otherwise ChannelNotSupported.
**/
MrcStatus
IsChannelPresent (
  const MrcParameters * const MrcData,
  const UINT32                Socket,
  const UINT32                Controller,
  const UINT32                Channel
  )
{
  MrcStatus Status;

  Status = IsControllerPresent (MrcData, Socket, Controller);
  if (Status == mrcSuccess) {
    return (((Channel < MAX_CHANNEL) &&
    (MrcData->Outputs.Controller[Controller].Channel[Channel].Status == CHANNEL_PRESENT)) ?
            mrcSuccess : mrcChannelNotSupport);
  }
  return (Status);
}

/**
  Verify that the indicated DIMM is present and enabled.

  @param[in] MrcData    - Pointer to the MRC global data area.
  @param[in] Socket     - Zero based CPU socket number.
  @param[in] Controller - Zero based memory controller number.
  @param[in] Channel    - Zero based memory channel number.
  @param[in] Dimm       - Zero based memory DIMM number.

  @retval Success if present and enabled, otherwise DimmNotSupported.
**/
MrcStatus
IsDimmPresent (
  const MrcParameters * const MrcData,
  const UINT32                Socket,
  const UINT32                Controller,
  const UINT32                Channel,
  const UINT32                Dimm
  )
{
  MrcStatus Status;

  Status = IsChannelPresent (MrcData, Socket, Controller, Channel);
  if (Status == mrcSuccess) {
    return (((Dimm < MAX_DIMMS_IN_CHANNEL) &&
    (MrcData->Outputs.Controller[Controller].Channel[Channel].Dimm[Dimm].Status == DIMM_PRESENT)) ?
            mrcSuccess : mrcDimmNotSupport);
  }
  return (Status);
}

/**
  Verify that the indicated rank is present and enabled.

  @param[in] MrcData    - Pointer to the MRC global data area.
  @param[in] Socket     - Zero based CPU socket number.
  @param[in] Controller - Zero based memory controller number.
  @param[in] Channel    - Zero based memory channel number.
  @param[in] Dimm       - Zero based memory DIMM number.
  @param[in] Rank       - Zero based memory rank number in the DIMM.

  @retval Success if present and enabled, otherwise RankNotSupported.
**/
MrcStatus
IsRankPresent (
  const MrcParameters * const MrcData,
  const UINT32                Socket,
  const UINT32                Controller,
  const UINT32                Channel,
  const UINT32                Dimm,
  const UINT32                Rank
  )
{
  MrcStatus Status;

  Status = IsDimmPresent (MrcData, Socket, Controller, Channel, Dimm);
  if (Status == mrcSuccess) {
    return (((Rank < MAX_RANK_IN_DIMM) &&
             (((UINT32) MrcData->Outputs.Controller[Controller].Channel[Channel].Dimm[Dimm].RankInDimm - 1) >= Rank)) ?
             mrcSuccess : mrcRankNotSupported);
  }
  return (Status);
}

/**
  Return the rank mask if the rank exists in the Controller/Channel.

  @param[in] MrcData    - Pointer to MRC global data.
  @param[in] Controller - Controller to work on.
  @param[in] Channel    - Channel to work on.
  @param[in] Rank       - Rank to check.

  @retval Bit mask of Rank requested if the Rank exists in the system.
**/
UINT8
MrcRankExist (
  IN MrcParameters *const MrcData,
  IN const UINT32         Controller,
  IN const UINT32         Channel,
  IN const UINT32         Rank
  )
{
  MrcOutput *Outputs;

  Outputs = &MrcData->Outputs;

  if ((Controller < MAX_CONTROLLER) && (Channel < Outputs->MaxChannels) && (Rank < MAX_RANK_IN_CHANNEL)) {
    return ((MRC_BIT0 << Rank) & MrcData->Outputs.Controller[Controller].Channel[Channel].ValidRankBitMask);
  } else {
    return 0;
  }
}

/**
  Checks if a given sub-channel is populated in a given channel

  @param[in] MrcData    - Pointer to MRC global data.
  @param[in] Channel    - Channel to work on.
  @param[in] SubChannel - Sub-Channel to work on.

  @retval TRUE if exists, FALSE otherwise.
**/
BOOLEAN
MrcSubChannelExist (
  IN MrcParameters *const MrcData,
  IN const UINT32         Channel,
  IN const UINT32         SubChannel
  )
{
  MrcOutput     *Outputs;
  MrcChannelOut *ChannelOut;

  Outputs     = &MrcData->Outputs;
  ChannelOut  = &Outputs->Controller[0].Channel[Channel];

  if ((SubChannel == 0) || !Outputs->EnhancedChannelMode) {
    // If channel is present, then subch 0 is always present
    // In x64 channel mode both subch are present
    return (ChannelOut->Status == CHANNEL_PRESENT);
  } else {
    return (Outputs->EnhancedChannelMode && ((1 << SubChannel) & ChannelOut->ValidSubChBitMask));
  }
}

/**
  This function checks if the requested byte in the channel exists.

  @param[in]  MrcData - Pointer to MRC global data.
  @param[in]  Channel - Channel to check.
  @param[in]  Byte    - Byte to check.

  @retval BOOLEAN - TRUE if exists, FALSE otherwise.
**/
BOOLEAN
MrcByteInChannelExist (
  IN  MrcParameters *const  MrcData,
  IN  const UINT32          Channel,
  IN  const UINT32          Byte
  )
{
  MrcOutput     *Outputs;
  MrcChannelOut *ChannelOut;

  if (Channel < MAX_CHANNEL) {
    Outputs     = &MrcData->Outputs;
    ChannelOut  = &Outputs->Controller[0].Channel[Channel];
    return ((1 << Byte) & ChannelOut->ValidByteMask) != 0;
  }
  return FALSE;
}

/**
  This function checks if the requested byte in the channel exists.

  @param[in] MrcData    - Pointer to MRC global data.
  @param[in] Controller - Controller  to check.
  @param[in] Channel    - Channel to check.
  @param[in] Byte       - Byte to check.

  @retval BOOLEAN - TRUE if exists, FALSE otherwise.
**/
BOOLEAN
MrcByteExist (
  IN  MrcParameters *const  MrcData,
  IN  const UINT32          Controller,
  IN  const UINT32          Channel,
  IN  const UINT32          Byte
  )
{
  MrcOutput     *Outputs;
  MrcChannelOut *ChannelOut;

  Outputs     = &MrcData->Outputs;
  ChannelOut  = &Outputs->Controller[Controller].Channel[Channel];

  return ((1 << Byte) & ChannelOut->ValidByteMask) != 0;
}

/**
  Return the number of ranks in specific dimm.

  @param[in] MrcData    - Pointer to MRC global data.
  @param[in] Controller - Controller to work on.
  @param[in] Channel    - Channel to work on.
  @param[in] Dimm       - Dimm in channel to return.

  @retval The number of ranks in the dimm.
**/
UINT8
MrcGetRankInDimm (
  IN MrcParameters *const MrcData,
  IN const UINT8          Controller,
  IN const UINT8          Channel,
  IN const UINT8          Dimm
  )
{
  return MrcData->Outputs.Controller[Controller].Channel[Channel].Dimm[Dimm].RankInDimm;
}

/**
  Returns whether Controller is or is not present.

  @param[in] MrcData    - Pointer to MRC global data.
  @param[in] Controller - Controller to test.

  @retval BOOLEAN - TRUE if exists, FALSE otherwise.
**/
BOOLEAN
MrcControllerExist (
  IN MrcParameters *const MrcData,
  IN const UINT32         Controller
  )
{
  if (Controller < MAX_CONTROLLER) {
    if (MrcData->Outputs.Controller[Controller].Status == CONTROLLER_PRESENT) {
      return TRUE;
    }
  }
  return FALSE;
}

/**
  Returns whether Channel is or is not present.

  @param[in] MrcData    - Pointer to MRC global data.
  @param[in] Controller - Controller of the channel.
  @param[in] Channel    - Channel to test.

  @retval TRUE  - if there is at least one enabled DIMM in the channel.
  @retval FALSE - if there are no enabled DIMMs in the channel.
**/
BOOLEAN
MrcChannelExist (
  IN MrcParameters *const MrcData,
  IN const UINT32         Controller,
  IN const UINT32         Channel
  )
{
  if ((Channel < MAX_CHANNEL) && (Controller < MAX_CONTROLLER)) {
    if (MrcData->Outputs.Controller[Controller].Channel[Channel].Status == CHANNEL_PRESENT) {
      return TRUE;
    }
  }
  return FALSE;
}

/**
  This function disable channel parameters.
  After this function the MRC don't use with the channel.

  @param[in] MrcData           - Include all MRC global data.
  @param[in] ChannelToDisable  - Channel to disable.
  @param[in] SkipDimmCapacity  - Switch to skip setting the DimmCapacity to 0 for the dimms in the channel disabled.

  @retval Nothing
**/
void
MrcChannelDisable (
  IN MrcParameters *const MrcData,
  IN const UINT8          ChannelToDisable,
  IN const UINT8          SkipDimmCapacity
  )
{
  MrcChannelOut *ChannelOut;
  MrcDimmOut    *DimmOut;
  UINT32        Dimm;

  ChannelOut = &MrcData->Outputs.Controller[0].Channel[ChannelToDisable];
  if (ChannelOut->Status == CHANNEL_PRESENT) {
    ChannelOut->Status            = CHANNEL_DISABLED;
    ChannelOut->ValidRankBitMask  = 0;
    for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
      DimmOut = &ChannelOut->Dimm[Dimm];
      if (DimmOut->Status == DIMM_PRESENT) {
        DimmOut->Status     = DIMM_DISABLED;
        DimmOut->RankInDimm = 0;
        if (!SkipDimmCapacity) {
          DimmOut->DimmCapacity = 0;
        }
      }
    }
  }
}

/**
This function sets Comp Overrides for feed forward codes

@params[in] MrcData - Pointer to MRC global data.
@params[in] Set     - Value on the overrides.

**/
void
ProgramCompOverrides (
  IN  MrcParameters *const  MrcData,
  IN  BOOLEAN               Set,
  OUT UINT32        *const  DdrCrCompOvr1Orig
  )
{
  DDRPHY_COMP_CR_DDRCRCOMPOVR1_STRUCT   DdrCrCompOvr1;

  if (Set == TRUE) {
    *DdrCrCompOvr1Orig = MrcReadCR (MrcData, DDRPHY_COMP_CR_DDRCRCOMPOVR1_REG);
    DdrCrCompOvr1.Data = *DdrCrCompOvr1Orig;
    DdrCrCompOvr1.Bits.FFCodePi = 1;
    DdrCrCompOvr1.Bits.FFCodeIdle = 1;
    DdrCrCompOvr1.Bits.FFCodeWeak = 1;
    DdrCrCompOvr1.Bits.FFCodeWrite = 1;
    DdrCrCompOvr1.Bits.FFCodeRead = 1;
    DdrCrCompOvr1.Bits.FFCodePBD = 1;
    DdrCrCompOvr1.Bits.FFCodeCCCDist = 1;
    DdrCrCompOvr1.Bits.FFCodeLeak = 1;
    DdrCrCompOvr1.Bits.FFCodeDqsDly = 1;
  } else {
    DdrCrCompOvr1.Data = *DdrCrCompOvr1Orig;
  }
  MrcWriteCR (MrcData, DDRPHY_COMP_CR_DDRCRCOMPOVR1_REG, DdrCrCompOvr1.Data);
}
/**
  This function implements the flow to properly switch MC PLL during run time.

  @params[in] MrcData     - Pointer to MRC global data.
  @params[in] NewFreq     - The new frequency to lock MC PLL.
  @params[in] Gear        - Interger based value of the new Gear Ratio for MC PLL.
  @params[in] DebugPrint  - Boolean parameter to enable/disable debug messages for the callee.

  @retval MrcStatus - mrcSuccess if frequency is updated properly, otherwise an error status.
**/
MrcStatus
MrcFrequencySwitch (
  IN  MrcParameters *const  MrcData,
  IN  MrcFrequency          NewFreq,
  IN  UINT8                 Gear,
  IN  BOOLEAN               DebugPrint
  )
{
  MrcOutput *Outputs;
  MrcStatus Status;
  BOOLEAN   Gear2;
  UINT32    Controller;
  UINT32    Channel;
  UINT32    CccIndex;
  UINT32    Offset;
  UINT32    OrigCCCDccFsmCtl[MRC_NUM_CCC_INSTANCES];
  UINT32    DdrCrCompOvr1Orig;
  INT64     GetSetVal;
  BOOLEAN   Set;
  CH0CCC_CR_DCCFSMCONTROL_STRUCT   CCCDccFsmCtl;

  Outputs = &MrcData->Outputs;
  Gear2 = ((Gear == MrcGear2) ? TRUE : FALSE);

  Outputs->Frequency = NewFreq;
  Outputs->Gear2 = Gear2;
  Set = FALSE;
  MrcSetGear2 (MrcData, Gear2);
  Status = McFrequencySet (MrcData, TRUE, DebugPrint);

  GetSetVal = 0;
  MrcGetSetChStrb (MrcData, MAX_CONTROLLER, MAX_CHANNEL, MAX_SDRAM_IN_DIMM, GsmIocDataDccRankEn, WriteToCache, &GetSetVal);
  MrcGetSetChStrb (MrcData, MAX_CONTROLLER, MAX_CHANNEL, MAX_SDRAM_IN_DIMM, GsmIocDataDccLaneEn, WriteToCache, &GetSetVal);
  MrcFlushRegisterCachedData (MrcData);
  for (CccIndex = 0; CccIndex < MRC_NUM_CCC_INSTANCES; CccIndex++) {
    Offset = OFFSET_CALC_CH (CH0CCC_CR_DCCFSMCONTROL_REG, CH1CCC_CR_DCCFSMCONTROL_REG, CccIndex);
    CCCDccFsmCtl.Data = MrcReadCR (MrcData, Offset);
    OrigCCCDccFsmCtl[CccIndex] = CCCDccFsmCtl.Data;
    CCCDccFsmCtl.Bits.RankEn = 0;
    CCCDccFsmCtl.Bits.LaneEn = 0;
    MrcWriteCR (MrcData, Offset, CCCDccFsmCtl.Data);
  }
  Set = TRUE;
  ProgramCompOverrides (MrcData, Set, &DdrCrCompOvr1Orig);
  ForceRcomp (MrcData);
  Set = FALSE;
  ProgramCompOverrides (MrcData, Set, &DdrCrCompOvr1Orig);

  if (Gear2 && MrcData->Inputs.TrainingEnables2.DCC) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
        if (MrcChannelExist (MrcData, Controller, Channel)) {
          GetSetVal = Outputs->Controller[Controller].Channel[Channel].ValidRankBitMask;
          MrcGetSetChStrb (MrcData, Controller, Channel, MAX_SDRAM_IN_DIMM, GsmIocDataDccRankEn, WriteToCache, &GetSetVal);
          if (GetSetVal != 0) {
            GetSetVal = 0x3FF;
            MrcGetSetChStrb (MrcData, Controller, Channel, MAX_SDRAM_IN_DIMM, GsmIocDataDccLaneEn, WriteToCache, &GetSetVal);
          }
        }
      }
    }
    MrcFlushRegisterCachedData (MrcData);
  }
  for (CccIndex = 0; CccIndex < MRC_NUM_CCC_INSTANCES; CccIndex++) {
    Offset = OFFSET_CALC_CH (CH0CCC_CR_DCCFSMCONTROL_REG, CH1CCC_CR_DCCFSMCONTROL_REG, CccIndex);
    MrcWriteCR (MrcData, Offset, OrigCCCDccFsmCtl[CccIndex]);
  }
  return Status;
}

/**
  Convert the given frequency and reference clock to a clock ratio.

  @param[in] MrcData   - Pointer to MRC global data.
  @param[in] Frequency - The memory frequency.
  @param[in] RefClk    - The memory reference clock.
  @param[in] BClk      - The base system reference clock.

  @retval Returns the memory clock ratio.
**/
MrcClockRatio
MrcFrequencyToRatio (
  IN MrcParameters *const  MrcData,
  IN const MrcFrequency    Frequency,
  IN const MrcRefClkSelect RefClk,
  IN const MrcBClkRef      BClk
  )
{
  const MRC_FUNCTION *MrcCall;
  UINT64 Value;
  UINT64 FreqValue;
  UINT32 RefClkValue;
  UINT32 BClkValue;

  MrcCall     = MrcData->Inputs.Call.Func;
  BClkValue   = (BClk == 0) ? (BCLK_DEFAULT / 100000) : (BClk / 100000);
  RefClkValue = (RefClk == MRC_REF_CLOCK_100) ? 100000 : 133333;
  FreqValue   = MrcCall->MrcMultU64x32 (Frequency, 1000000000ULL);
  Value       = MrcCall->MrcDivU64x64 (FreqValue, (RefClkValue * BClkValue), NULL);
  Value       = ((UINT32) Value + 500) / 1000;
  return ((MrcClockRatio) Value);
}

/**
  Convert the given ratio and reference clocks to a memory frequency.

  @param[in] MrcData - Pointer to MRC global data.
  @param[in] Ratio   - The memory ratio.
  @param[in] RefClk  - The memory reference clock.
  @param[in] BClk    - The base system reference clock.

  @retval Returns the memory frequency.
**/
MrcFrequency
MrcRatioToFrequency (
  IN MrcParameters *const  MrcData,
  IN const MrcClockRatio   Ratio,
  IN const MrcRefClkSelect RefClk,
  IN const MrcBClkRef      BClk
  )
{
  const MrcInput     *Inputs;
  const MRC_FUNCTION *MrcCall;
  MrcClockRatio      LocalRatio;
  UINT64 Value;
  UINT32 BClkValue;
  UINT32 RefClkValue;

  Inputs  = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;

  LocalRatio  = Ratio;
  BClkValue   = (BClk == 0) ? BCLK_DEFAULT : BClk;
  RefClkValue = (RefClk == MRC_REF_CLOCK_100) ? 100000000 : 133333333;
  Value = BClkValue;
  Value = MrcCall->MrcMultU64x32 (Value, LocalRatio);
  Value = MrcCall->MrcMultU64x32 (Value, RefClkValue);
  Value += 50000000000000ULL;
  Value = MrcCall->MrcDivU64x64 (Value, 100000000000000ULL, NULL);
  return ((MrcFrequency) Value);
}

/**
  Convert the given ratio and reference clocks to a memory clock.

  @param[in] Ratio  - The memory ratio.
  @param[in] RefClk - The memory reference clock.
  @param[in] BClk   - The base system reference clock.

  @retval Returns the memory clock in femtoseconds.
**/
UINT32
MrcRatioToClock (
  IN MrcParameters *const  MrcData,
  IN const MrcClockRatio   Ratio,
  IN const MrcRefClkSelect RefClk,
  IN const MrcBClkRef      BClk
  )
{
  const MrcInput     *Inputs;
  const MRC_FUNCTION *MrcCall;
  UINT32 BClkValue;
  UINT32 RefClkValue;
  UINT32 Factor;
  UINT64 Value;

  Inputs  = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;

  BClkValue   = (BClk == 0) ? 100000000UL : BClk;
  Factor      = BClkValue / 100000UL;
  RefClkValue = (RefClk == MRC_REF_CLOCK_100) ? 500000000UL : 666666667UL;
  Value       = MrcCall->MrcMultU64x32 (Factor, RefClkValue);
  Value       = MrcCall->MrcMultU64x32 (Value, Ratio);
  return ((Value == 0) ? 0 : (UINT32) MrcCall->MrcDivU64x64 (10000000000000000000ULL, Value, NULL));
}

/**
  This function determines the number of PI ticks required to cover the delay requested.
  This function will ceiling the result such that the PI tick delay may be greater
  than the requested time.

  @param[in]  MrcData - Pointer to MRC global data.
  @param[in]  TimeFs  - The delay in Femtoseconds to convert to PI ticks.

  @retval UINT32 - The number of PI ticks to reach the delay requested.
**/
UINT32
MrcPicoSec2PiTick (
  IN  MrcParameters *const  MrcData,
  IN  const UINT32          TimeFs
  )
{
  UINT32  DataRateFs;
  UINT32  PiTickFs;
  UINT32  PiCount;

  DataRateFs = MrcData->Outputs.MemoryClock / 2;

  // Pi Tick is 1/64th a Data Rate UI.
  PiTickFs  = UDIVIDEROUND (DataRateFs, 64);
  PiCount   = DIVIDECEIL (TimeFs, PiTickFs);

  return PiCount;
}

/**
  This function return the DIMM number according to the rank number.

  @param[in] Rank - The requested rank.

  @retval The DIMM number.
**/
UINT8
MrcGetDimmFromRank (
  IN const UINT8 Rank
  )
{
  UINT8 Dimm;

  if (Rank == rRank0 || Rank == rRank1) {
    Dimm = dDIMM0;
  } else {
    Dimm = dDIMM1;
  }

  return Dimm;
}

/**
  This function sets the memory frequency.

  @param[in] MrcData           - Include all MRC global data.
  @param[in] LpJedecFreqSwitch - Boolean indicator that the current frequency update is for the LPDDR frequency switch flow.
  @param[in] DebugPrint        - Enable/disable debug printing

  @retval mrcSuccess on success, mrcFrequencyError on error.
**/
MrcStatus
McFrequencySet (
  IN MrcParameters *const MrcData,
  IN BOOLEAN              LpJedecFreqSwitch,
  IN BOOLEAN              DebugPrint
  )
{
  const MRC_FUNCTION  *MrcCall;
  MrcDebug            *Debug;
  MrcDebugMsgLevel    DebugLevel;
  const MrcInput      *Inputs;
  MrcOutput           *Outputs;
  MrcClockRatio       Ratio;
  MrcRefClkSelect     RefClk;
  MrcStatus           Status;
  INT64               GetSetVal;
  UINT32              MemoryClock;
  UINT32              Vddq;
  UINT32              FinalVddq;
  UINT32              IccMax;
  UINT16              BaseClock;
  BOOLEAN             Gear2;
  UINT64              Timeout;
  MC_BIOS_REQ_PCU_STRUCT    McBiosReq;
#ifdef MRC_DEBUG_PRINT
  UINT32                    MailBoxData;
  UINT32                    MailboxStatus;
  char                      *Str;
#endif

  Inputs  = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  DebugLevel  = DebugPrint ? MSG_LEVEL_NOTE : MSG_LEVEL_NEVER;
  Status      = mrcSuccess;
  Gear2       = Outputs->Gear2;
  IccMax      = 0x7;

  // Disable DCLK
  GetSetVal = 0;
  MrcGetSetMc (MrcData, MAX_CONTROLLER, GsmMccEnableDclk, WriteNoCache, &GetSetVal);

  if ((Inputs->MemoryProfile == USER_PROFILE) && (Inputs->Ratio > 0) && (Inputs->BootMode == bmCold) && !LpJedecFreqSwitch) {
    Outputs->Ratio = Inputs->Ratio;
  } else {
    Outputs->Ratio = MrcFrequencyToRatio (MrcData, Outputs->Frequency, Outputs->RefClk, Inputs->BClkFrequency);
    // Only even ratios are supported in Gear2
    Outputs->Ratio -= Gear2 ? (Outputs->Ratio % 2) : 0;
  }
  McBiosReq.Data           = 0;
  McBiosReq.Bits.REQ_DATA = Gear2 ? (Outputs->Ratio / 2) : Outputs->Ratio;
  McBiosReq.Bits.REQ_TYPE  = (Outputs->RefClk == MRC_REF_CLOCK_133) ? 0 : 1;
  McBiosReq.Bits.GEAR_TYPE = Gear2; // 0: Gear1, 1: Gear2]
  Vddq = Outputs->VccddqVoltage;
  if ((Vddq >= VDD_0_90) && (Outputs->Frequency >= f6400)) {
    IccMax = 0x9;
  }

  FinalVddq = (Vddq / 5); //to get multiples of 5mV
  FinalVddq = MIN (Outputs->VccddqLimit, FinalVddq);
  McBiosReq.Bits.REQ_VDDQ_TX_VOLTAGE = FinalVddq;
  McBiosReq.Bits.REQ_VDDQ_TX_ICCMAX = IccMax;
  McBiosReq.Bits.RUN_BUSY  = 1;

  MrcWriteCR (MrcData, MC_BIOS_REQ_PCU_REG, McBiosReq.Data);
  MRC_DEBUG_MSG (Debug, DebugLevel, "Attempting value = 0x%x - Pll busy wait ", McBiosReq.Data);

  Timeout = MrcCall->MrcGetCpuTime () + MRC_WAIT_TIMEOUT;  // 10 sec timeout
  while (McBiosReq.Bits.RUN_BUSY && (MrcCall->MrcGetCpuTime () < Timeout)) {
    McBiosReq.Data = MrcReadCR (MrcData, MC_BIOS_REQ_PCU_REG);
  }

  if (McBiosReq.Bits.RUN_BUSY) {
#ifdef MRC_DEBUG_PRINT
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "- TIMEOUT. DDR frequency Update FAILED!\n");
    // Read the error PCode command READ_BIOS_MC_REQ_ERROR for DDR checks where the ratio is not locked.
    MailBoxData   = 0;
    MailboxStatus = 0;
    MrcCall->MrcCpuMailboxRead (
      MAILBOX_TYPE_PCODE,
      MAILBOX_BIOS_CMD_READ_BIOS_MC_REQ_ERROR,
      &MailBoxData,
      &MailboxStatus
    );
    if (MailboxStatus == PCODE_MAILBOX_CC_SUCCESS) {  // Command always returns success
      if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_DDR_CHECKS_PASSED) {
        Str = "DDR Checks Passed\n";
      } else if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_ILLEGAL_BASE_FREQ) {
        Str = "Illegal Base Frequency - Request type in MCHBAR_PCU_REQ_TYPE Is Undefined\n";
      } else if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_FAILED_LT_CONDITIONS) {
        Str = "LT Conditions Not Met\n";
      } else if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_DDR_FREQ_BELOW_MIN) {
        Str = "Frequency Below Minimum\n";
      } else if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_DDR_FREQ_ABOVE_OC_LIMIT) {
        Str = "Frequency Above OC Limit\n";
      } else if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_DDR_FREQ_ABOVE_MAX_DDR_RATE_LIMIT) {
        Str = "Frequency Above Maximum DDR Rate\n";
      } else if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_DDR_FREQ_ABOVE_MAX_GEAR1_LIMIT) {
        Str = "Frequency Above Maximum GEAR1 Limit\n";
      } else if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_VDDQ_TX_VOLTAGE_ABOVE_MAX_VDDQ_TX_LIMIT) {
        Str = "VddQ_TX VID Above Maximum VddQ_TX VID Voltage\n";
      } else if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_DDR_FREQ_100_REF_IS_DISABLED) {
        Str = "100MHz Ref Based Frequencies Is Disabled\n";
      } else if (MailBoxData == MC_REQ_ERROR_DDR_CHECKS_MRC_TRAINING_RFI_POINT_MISMATCH) {
        Str = "MRC Trained Point Is Different From RFI N Point\n";
      } else {
        Str = "Undefined PCode Error Status\n";
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s %s", gErrString, Str);
    }
#endif
    return mrcFrequencyError;
  } else {
    MRC_DEBUG_MSG (Debug, DebugLevel, "- done\n");
  }

  Outputs->Frequency = MrcGetCurrentMemoryFrequency (MrcData, &MemoryClock, &Ratio, &RefClk);
  MRC_DEBUG_MSG (
    Debug,
    DebugLevel,
    "Requested/actual ratio %u/%u, Frequency=%u, Gear2=%u",
    Outputs->Ratio,
    Ratio,
    Outputs->Frequency,
    Gear2
    );

  MRC_DEBUG_MSG (
    Debug,
    DebugLevel,
    ", BClk=%uHz RefClk=%uMHz, tCK=%ufs\n",
    Inputs->BClkFrequency,
    (RefClk == MRC_REF_CLOCK_133) ? 133 : 100,
    MemoryClock
    );

  FinalVddq *= 5;
  if (FinalVddq < (UINT32) Outputs->VccddqVoltage) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "FinalVddq: %d, VccDDQ clamped by CPU Max.  Updating VccddqVoltage\n", FinalVddq);
    Outputs->VccddqVoltage = FinalVddq;
  }
  MRC_DEBUG_MSG (Debug, DebugLevel, "VDDQ - TX_VOLTAGE: %d ICCMAX: %d", Outputs->VccddqVoltage, IccMax);

  if (Ratio != Outputs->Ratio) {
    if (Ratio == 0) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "ERROR: MC PLL did not lock.\n");
    }
    return mrcFrequencyError;
  }

  // Enable Dclk
  GetSetVal = 1;
  MrcGetSetMc (MrcData, MAX_CONTROLLER, GsmMccEnableDclk, WriteNoCache, &GetSetVal);

  // We use the gear of the high frequency here, even if we are locking at 1067 for LP4
  Outputs->tCKps  = (UINT16) (Outputs->MemoryClock / 1000);     // Memory clock period in pS (external bus clock)
  Outputs->Wckps  = Outputs->tCKps / 4;                         // Write Clock period in pS; 4:1 mode.
  // Determine the base clock for UI/QCLK/DCLK
  // | DDR Type | Clock |
  // |==========|=======|
  // |  LPDDR5  | WCK   |
  // |  LPDDR4  | tCK   |
  // |    DDR4  | tCK   |
  // |    DDR5  | tCK   |
  // |==========|=======|
  if (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5) {
    BaseClock = Outputs->Wckps;
  } else {
    BaseClock = Outputs->tCKps;
  }
  Outputs->UIps   = BaseClock / 2;                         // Data Unit Interval period in pS (half of external bus clock)
  Outputs->Qclkps = BaseClock / (Outputs->Gear2 ? 1 : 2);  // QCLK period in pS, this is internal MC/DDRIO clock which is impacted by Gear1/2
  Outputs->Dclkps = BaseClock * (Outputs->Gear2 ? 2 : 1);  // DCLK period in pS, this is internal MC/DDRIO clock which is impacted by Gear1/2
  MRC_DEBUG_MSG (
    Debug,
    DebugLevel,
    "tCKps=%u, wCKps=%u UIps=%u, Dclkps=%u, Qclkps=%u\n",
    Outputs->tCKps, Outputs->Wckps, Outputs->UIps, Outputs->Dclkps, Outputs->Qclkps
    );

  return Status;
}

/**
  Returns the extrapolated margin to a fixed # of errors (logT)
  vrefpass is 10x the first passing margin (with no errors) (10x used for int math)
  Errors at vrefpass/10+1 = log1
  Errors at vrefpass/10+2 = logT

  @param[in]      vrefpass      - 10x the first pass margin (w/no errors) (10x used for int match)
  @param[in]      errLog_1      - Errors at vrefpass/10+1
  @param[in]      errLog_2      - Errors at vrefpass/10+2
  @param[in]      errLog_Target - Error target determines extrapolation vs interpolation
  @param[in, out] *berStats     - Used to track interpolation vs extrapolation or if the slope is non-monotonic.
                                  NOTE: target would be Interpolation only

  @retval Interpolated/Extrapolated vref with the scale increased by 10.
**/
UINT32
interpolateVref (
  IN     UINT32  vrefpass,
  IN     UINT32  errLog_1,
  IN     UINT32  errLog_2,
  IN     UINT32  errLog_Target,
  IN OUT UINT32  *berStats
  )
{
  UINT32 vref;
  UINT32 slope;
  UINT32 ErrLogDiff;

  ErrLogDiff = errLog_2 - errLog_1;
  if (errLog_2 <= errLog_1) {
    berStats[3] += 1;                 // non-monotonic case
    return (vrefpass * 10 + 10);
  } else if (errLog_2 < errLog_Target) {
    berStats[2] += 1;                 // error target above errLog_2 -> extrapolation
  } else if (errLog_1 <= errLog_Target) {
    berStats[1] += 1;                 // error target between errLog_1 and errLog_2 -> interpolation
  } else {
    berStats[0] += 1;                 // error target below errLog_1 -> extrapolation
  }

  //extrapolate above errLog_2, max extrapolation is 1 tick (10)
  if (errLog_2 < errLog_Target) {
    vref =  vrefpass * 10 + 20 + MIN (10, (10 * (errLog_Target - errLog_2)) / (ErrLogDiff));
  } else if ( (errLog_1 <= errLog_Target) && (errLog_Target <= errLog_2) && (ErrLogDiff != 0)) {
    vref =  vrefpass * 10 + 10 + (10 * (errLog_Target - errLog_1)) / (ErrLogDiff);  //interpolate
  } else {
    //extrapolate below errLog_1
    slope = (ErrLogDiff) > errLog_1 ? (ErrLogDiff) : errLog_1;
    if (slope != 0) {
      vref = vrefpass * 10 + (10 * errLog_Target) / slope;
    } else {
      vref = 0;
    }
  }

  return vref;  //returns a (vref * 10) interpolation/extrapolation
};

/**
  This function swaps a subfield, within a 32 bit integer value with the specified value.

  @param[in] CurrentValue - 32 bit input value.
  @param[in] NewValue     - 32 bit New value.
  @param[in] Start        - Subfield start bit.
  @param[in] Length       - Subfield length in bits/

  @retval The updated 32 bit value.
**/
UINT32
MrcBitSwap (
  IN UINT32       CurrentValue,
  IN const UINT32 NewValue,
  IN const UINT8  Start,
  IN const UINT8  Length
  )
{
  UINT32 mask;

  // Do bitwise replacement:
  mask = (MRC_BIT0 << Length) - 1;
  CurrentValue &= ~(mask << Start);
  CurrentValue |= ((NewValue & mask) << Start);

  return CurrentValue;
}

/**
  This function returns the current RxDqsDelay for N and P on DataComp0 and DataComp1.

  @param[in] MrcData    - Pointer to MRC global data.
  @param[out] DqsPDelay - Current delay of RxDqsPDelay across RxDqsDelayP - DqsPOffsetNUI * 64
  @param[out] DqsNDelay - Current delay of RxDqsNDelay across RxDqsDelayN - DqsNOffsetNUI * 64
**/
void
MrcCalcCurrentDelayRx (
  IN OUT MrcParameters *const MrcData,
  OUT INT32            *const DqsPDelay,
  OUT INT32            *const DqsNDelay
  )
{
  INT32  RxDqsP;
  INT32  RxDqsN;
  DDRPHY_COMP_CR_DDRCRDATACOMP1_STRUCT  RcompData1;
  DDRPHY_COMP_CR_DDRCRDATACOMP0_STRUCT  RcompData0;

  RcompData0.Data = MrcReadCR (MrcData, DDRPHY_COMP_CR_DDRCRDATACOMP0_REG);
  RcompData1.Data = MrcReadCR (MrcData, DDRPHY_COMP_CR_DDRCRDATACOMP1_REG);

  RxDqsP = RcompData1.Bits.RxDqsDelayP;
  RxDqsN = RcompData1.Bits.RxDqsDelayN;

  RxDqsP -= (RcompData1.Bits.DqsPOffsetNUI * 64);
  RxDqsN -= (RcompData0.Bits.DqsNOffsetNUI * 64);

  if (DqsPDelay != NULL) {
    *DqsPDelay = RxDqsP;
  }
  if (DqsNDelay != NULL) {
    *DqsNDelay = RxDqsN;
  }
}

/**
  This function returns the maximum Rx margin for a given Channel, Rank(s), and byte.

  @param[in] MrcData    - Pointer to MRC global data.
  @param[in] Param      - Test parameter.
  @param[in] Controller - Memory Controller
  @param[in] Channel    - Channel to calculate max Rx margin.
  @param[in] RankRx     - Rank index.  0xFF causes all ranks to be considered.
  @param[in] Byte       - Byte to check.
  @param[in] Sign       - Sign of the margins (0 - negative/min, 1 - positive/max).
  @param[in] MaxMargin  - Current max margin value.

  @retval The max Rx margin, either MaxMargin or value from stored margins.
**/
UINT8
MrcCalcMaxRxMargin (
  IN MrcParameters  *const MrcData,
  IN UINT8                 Param,
  IN const UINT8           Controller,
  IN const UINT8           Channel,
  IN const UINT8           RankRx,
  IN const UINT8           Byte,
  IN const UINT8           Sign,
  IN UINT8                 MaxMargin
  )
{
  const MRC_FUNCTION *MrcCall;
  const MrcInput     *Inputs;
  MrcOutput     *Outputs;
  INT64         GetSetVal;
  INT64         GetSetMin;
  INT64         GetSetMax;
  INT32         RxDqsP;
  INT32         RxDqsN;
  UINT16        ParamList[2];
  UINT8         ParamLen;
  UINT8         Idx;
  UINT8         Start;
  UINT8         Stop;
  UINT8         Rank;
  UINT16        MinRange;
  UINT16        MaxRange;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  MrcCall = Inputs->Call.Func;
  MrcCall->MrcSetMem ((UINT8 *) ParamList, sizeof (ParamList), 0);

  // Check for saturation on Rx Timing
  if (RankRx == 0xFF) {
    // If desired for all ranks
    Start = 0;              // Start in rank 0
    Stop = 4;               // Up to 4 ranks
  } else {
    Start = GetRankToStoreResults(MrcData, RankRx);
    Stop  = Start + 1;
  }

  ParamLen  = 1;
  MinRange  = 0;
  MaxRange  = 0;
  GetSetMin = 0;
  GetSetMax = 0;
  RxDqsP = RxDqsN = 0;
  if ((Param == RdT) && ((Outputs->RxMode == MrcRxModeUnmatchedRxWRload) || (Outputs->RxMode == MrcRxModeUnmatchedRxWPpath))) {
    MrcCalcCurrentDelayRx (MrcData, &RxDqsP, &RxDqsN);
  }
  for (Rank = Start; Rank < Stop; Rank++) {
    if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
      if (Param == RdT) {
        MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxDqsPDelay, ReadFromCache, &GetSetVal);
        ParamList[0] = (UINT16) (GetSetVal + RxDqsP);
        MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxDqsNDelay, ReadFromCache, &GetSetVal);
        ParamList[1] = (UINT16) (GetSetVal + RxDqsN);
        // Assumption here is that P and N have the same limits.
        MrcGetSetLimits (MrcData, RxDqsNDelay, &GetSetMin, &GetSetMax, NULL);
        ParamLen = 2;
      } else if (Param == RdV) {
        MrcGetSetChStrb (MrcData, Controller, Channel, Byte, RxVref, ReadFromCache, &GetSetVal);
        ParamList[0] = (UINT16) GetSetVal;
        // @todo: Max valid value for RxVref is 381, which is larger than UINT8, but it's typecasted as UINT8 in line below
        MrcGetSetLimits (MrcData, RxVref, &GetSetMin, &GetSetMax, NULL);
      }
      MinRange = (UINT16) GetSetMin;
      MaxRange = (UINT16) GetSetMax;

      for (Idx = 0; Idx < ParamLen; Idx++) {
        if (Sign == 0) {
          if (MaxMargin > (ParamList[Idx] - MinRange)) {
            MaxMargin = (UINT8) (ParamList[Idx] - MinRange);
          }
        } else {
          if (MaxMargin > (MaxRange - ParamList[Idx])) {
            MaxMargin = (UINT8) (MaxRange - ParamList[Idx]);
          }
        }
      }
      if (Param == RdV) {
        break;
      }
    }
  }
  return MaxMargin;
}

/**
  This function returns the maximim (Tx or Cmd) Vref margin for a given Channel.

  @param[in] MrcData    - Pointer to MRC global data.
  @param[in] Controller - Controller to calculate max margin.
  @param[in] Channel    - Channel to calculate max margin.
  @param[in] RankMask   - Rank Mask for DDR4 and Lpddr4.
  @param[in] Byte       - Zero based byte number.
  @param[in] Param      - Parameter of Vref to use
  @param[in] Sign       - Sign of the margins (0 - negative/min, 1 - positive/max).
  @param[in] MaxMargin  - Current max margin value.
  @param[in] Pda        - Use PDA or not.

  @retval The max Vref margin, either MaxMargin or value from stored margins.
**/
UINT8
MrcCalcMaxVrefMargin (
  IN MrcParameters  *const MrcData,
  IN const UINT8           Controller,
  IN const UINT8           Channel,
  IN const UINT8           RankMask,
  IN const UINT8           Byte,
  IN const UINT8           Param,
  IN const UINT8           Sign,
  IN       UINT8           MaxMargin,
  IN       BOOLEAN         Pda
  )
{

  MrcDebug       *Debug;
  const MrcInput *Inputs;
  MrcOutput      *Outputs;
  MrcChannelOut  *ChannelOut;
  MrcRankOut     *RankOut;
  MrcDimmOut     *DimmOut;
  INT32          CurrentVrefOff;
  INT32          MaxRange;
  INT32          MaxVrefOff;
  INT32          MinVrefOff;
  INT32          MaxVref;
  INT32          MinVref;
  INT32          CurrentVref;
  UINT8          Rank;
  UINT8          DimmIdx;
  UINT8          MrIndex;
  BOOLEAN        Ddr4;
  BOOLEAN        Lpddr4;
  BOOLEAN        UlxUlt;
  INT64          GetSetMin;
  INT64          GetSetMax;
  INT64          GetSetVal;
  INT64          VDLC;

  Inputs           = &MrcData->Inputs;
  Outputs          = &MrcData->Outputs;
  Debug            = &Outputs->Debug;
  Ddr4             = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  Lpddr4           = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR4);
  UlxUlt           = Inputs->UlxUlt;
  CurrentVrefOff   = 0;
  MinVrefOff       = 0;
  MaxVrefOff       = 0;

  if ((Outputs->Lpddr) || (Ddr4 && (Param == WrV))) {
    // Get maximal offset by comparing MaxRange with the distance of the current offset from the min/max offset.
    // Algorithm:
    // 1. Get MinVrefOffset, MaxVrefOffset, CurrentVref.
    // 2. Initialize MaxRange = MaxMargin.
    // 3. For all channels, ranks:
    //      a. MaxRange = MIN (MaxRange, (CurrentVrefOff - MinVrefOff)) (for negative sign)
    //      b. MaxRange = MIN (MaxRange, (MaxVrefOff - CurrentVrefOff)) (for negative sign)
    ChannelOut = &MrcData->Outputs.Controller[Controller].Channel[Channel];
    MaxRange = MaxMargin;
    MaxVrefOff = GetVrefOffsetLimits (MrcData, Param);
    MinVrefOff = -1 * MaxVrefOff;
    for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
      if (MrcRankExist (MrcData, Controller, Channel, Rank) & RankMask) {
        DimmIdx = (Outputs->Lpddr) ? dDIMM0 : Rank / MAX_RANK_IN_DIMM;
        DimmOut = &ChannelOut->Dimm[DimmIdx];
        RankOut = &DimmOut->Rank[Rank % MAX_RANK_IN_DIMM];
        if (Ddr4) {
          if (Pda) {
            CurrentVrefOff = MrcVrefDqToOffsetDdr4 (RankOut->Ddr4PdaMr6[Byte] & 0x7F);
          } else {
            CurrentVrefOff = MrcVrefDqToOffsetDdr4 ((UINT8)(RankOut->MR[mrMR6] & 0x7F));
          }
          // MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,  "Ddr4  Channel %u Rank %u RankOut->MR[mrMR6]= 0x%X\n",Channel, Rank, RankOut->MR[mrMR6]);
        } else if (Lpddr4) {
          MrIndex = (Param == CmdV) ? mrIndexMR12 : mrIndexMR14;
          MrcVrefEncToOffsetLpddr4 (
            MrcData,
            RankOut->MR[MrIndex] & 0x3F,
            (RankOut->MR[MrIndex] >> 6) & 1,
            &CurrentVrefOff
            );
          // MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,  "Lpddr4  Channel %u Rank %u RankOut->MR[mrIndexMR%d]= 0x%X\n",Channel, Rank, (Param == CmdV) ? 12 : 14, RankOut->MR[MrIndex]);
        } else { // Lpddr5
          if (Param == CmdV) {
            MrIndex = mrIndexMR12;
          } else {
            MrIndex = mrIndexMR14;
            if (DimmOut->SdramWidth == 16) {
              VDLC = (RankOut->MR[MrIndex] >> 7) & 1;
              if (VDLC && Byte) {
                // Vref (DQ[15:7]) follow MR15 OP[6:0]
                MrIndex = mrIndexMR15;
              }
            }
          }
          MrcVrefEncToOffsetLpddr5 (MrcData, (RankOut->MR[MrIndex] & 0x7F), &CurrentVrefOff);
        }
        if (Sign == 0) {
          MaxRange = MIN (MaxRange, (CurrentVrefOff - MinVrefOff));
        } else {  // Sign == 1
          MaxRange = MIN (MaxRange, (MaxVrefOff - CurrentVrefOff));
        }
      }
    } // for Rank
  } else {
    // In this case we compare MaxRange with the distance of the current Margin Parameter absolute value
    // (not offset) with the min/max margin parameter allowed value.  Algorithm:
    // 1. Read Param MinVref, MaxVref and CurrentVref.
    // 2. Calculate MaxRange:
    //      a. MaxRange = MIN (CurrentVref - MinVref, MaxMargin) (for negative sign)
    //      b. MaxRange = MIN (MaxVref - CurrentVref, MaxMargin) (for positive sign)
    GetSetVal = 0;
    for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
      if (((1 << Rank) & RankMask) != 0) {
        MrcGetSetMcChRnk (MrcData, Controller, Channel, (UlxUlt ? MRC_IGNORE_ARG : Rank), CmdVref, ReadFromCache, &GetSetVal);
        break;
      }
    }
    MrcGetSetLimits (MrcData, CmdVref, &GetSetMin, &GetSetMax, NULL);
    CurrentVref = (INT32) GetSetVal;
    MinVref = (INT32) GetSetMin;
    MaxVref = (INT32) GetSetMax;

    //  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "C%dparam %x, MaxMargin %d, CurrentVref %d, TotalVref %d\n", Channel, param, MaxMargin, CurrentVrefOff, TotalVref);
    if (Sign == 0) {
    // Saturation point of Vref
      MaxRange = MIN (CurrentVref - MinVref, MaxMargin);
      //  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Saturation possible C%d, New MaxMargin %d\n", Channel, MaxRange);
    } else {
      // Sign == 1
      // Saturation point of Vref
      MaxRange = MIN (MaxVref - CurrentVref, MaxMargin);
      //  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Saturation possible C%d, New MaxMargin %d\n", Channel, MaxRange);
    }
  }

  if (MaxRange < 0) {
    MRC_DEBUG_MSG(Debug, MSG_LEVEL_ERROR, "Error Param %d Got MaxRange %d < 0\n", Param, MaxRange);
    MaxRange = 0;
  }

  return (UINT8) MaxRange;
}

/**
  This function determines if a bit lane[0-7] has seen a pass and a fail in each byte for all Mc/channels populated.

  @param[in] MrcData     - Pointer to MRC global data.
  @param[in] McChBitMask - Bit mask of MC Channels to consider
  @param[in] OnePass     - Array of Bit masks marking DQ lanes has had a passing value.
  @param[in] OneFail     - Array of Bit masks marking DQ lanes has had a failing value.

  @retval The AND result of each Channel/byte for OnePass and OneFail.
**/
UINT8
MrcAndBytes (
  IN MrcParameters *const MrcData,
  IN const UINT8          McChBitMask,
  IN UINT8                OnePass[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM],
  IN UINT8                OneFail[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM]
  )
{
  UINT8      Res;
  UINT8      Controller;
  UINT8      Channel;
  UINT8      byte;
  MrcOutput *Outputs;

  Outputs = &MrcData->Outputs;
  Res = 0xFF;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (!((1 << ((Controller * Outputs->MaxChannels) + Channel)) & McChBitMask)) {
        continue;
      }

      for (byte = 0; byte < Outputs->SdramCount; byte++) {
        Res &= OnePass[Controller][Channel][byte];
        Res &= OneFail[Controller][Channel][byte];
      }
    }
  }

  return Res;
}

/**
  This function Finds the margin for all channels/all bits. The margin sweep is a parameterized
  Assume REUT test has already been fully setup to run
  This will unscale the results such that future tests start at the correct point
  Uses ChangeMargin function to handle a variety cases (Timing, Voltage, Fan, etc.)

  @param[in]     MrcData      - Include all MRC global data.
  @param[in]     McChBitMask  - MC Channel BIT mask for MC Channel(s) to work on
  @param[in]     Rank         - Rank to work on
  @param[in,out] marginbit    - used as the return data ( real margin measurement, no 10x)
                                marginbit[ch,byte,bit,sign] = abs(Margin)
                                Note: If param == RdTBit/RdVBit/WrVBit, marginbit is also the starting point
  @param[in,out] marginbyte   - provides the starting point on a per byte basis (still 10x)
  @param[in]     param        - defines the margin type
  @param[in]     mode         - allows for different types of modes for margining
                                {Bit0: PhLock (keep all bytes within in ch in phase),
                                 Bit1: Ch2Ch Data out of phase (LFSR seed)
                                 Bits 15:2: Reserved}
  @param[in]     MaxMargin    - Default Maximum margin
  @param[in]     MsgPrint     - Show debug prints

  @retval mrcSuccess if successful, otherwise it returns an error status.
**/
MrcStatus
MrcGetMarginBit (
  IN     MrcParameters *const MrcData,
  IN     UINT8                McChBitMask,
  IN     UINT8                Rank,
  IN OUT UINT16               marginbit[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_BITS][MAX_EDGES],
  IN OUT UINT16               marginbyte[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN     UINT8                param,
  IN     UINT16               mode,
  IN     UINT8                MaxMargin,
  IN     BOOLEAN              MsgPrint
  )
{
  MrcDebug        *Debug;
  MrcInput        *Inputs;
  MrcOutput       *Outputs;
  MrcStatus       Status;
  MrcDebugMsgLevel DebugLevel;
  const MRC_FUNCTION *MrcCall;
  UINT8           Controller;
  UINT8           Channel;
  UINT8           Byte;
  UINT8           bit;
  UINT8           MaxChannels;
  UINT8           sign;
  INT8            realSign;
  UINT8           pbyte;
  BOOLEAN         PerCh;
  UINT8           PerBit;
  UINT8           Points2D;
  UINT8           DoneMask;
  UINT8           ByteMax;
  UINT8           SkipWait;
  UINT8           chPass;
  UINT8           chFail;
  UINT8           AllFail;
  // Set to 1 after mc/ch/byte/bit has a passing point
  UINT8           OnePass[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  // Set to 1 after mc/ch/byte/bit has a failing point
  UINT8           OneFail[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  UINT8           ErrByte;
  UINT8           ErrStatus[MAX_SDRAM_IN_DIMM];
  UINT8           MinMargin;
  UINT32          value0;
  UINT32          value1;
  UINT32          v0;
  UINT16          CMargin[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_BITS];    // Current Margin Point Testing
  UINT16          ABMargin[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];             // Average Byte Margin
  UINT16          MinTested[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_BITS];  // Min Margin Point Tested
  UINT8           PrintPerByte;
  UINT32          BitTimePerBit;
  UINT8           BitMask;
  UINT8           RankMask;
  INT64           GetSetVal;
  GSM_GT          GroupType;
  UINT8           Ddr4;
#if (defined (MRC_MARGIN_BIT_DEBUG) && (MRC_MARGIN_BIT_DEBUG == SUPPORT))
  MrcDebugMsgLevel AlgoDebug;
#endif

  Status      = mrcSuccess;
  SkipWait    = 0;
  Inputs      = &MrcData->Inputs;
  Outputs     = &MrcData->Outputs;
  MaxChannels = Outputs->MaxChannels;
  Debug       = &Outputs->Debug;
  MrcCall     = Inputs->Call.Func;
  ByteMax     = MaxMargin;
  RankMask    = 1 << Rank;
  GroupType   = GsmGtMax;
  value0      = 0;
  DebugLevel  = MsgPrint ? MSG_LEVEL_NOTE : MSG_LEVEL_NEVER;
  Ddr4        = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
#if (defined (MRC_MARGIN_BIT_DEBUG) && (MRC_MARGIN_BIT_DEBUG == SUPPORT))
  AlgoDebug   = MSG_LEVEL_NEVER;
#endif

  MrcCall->MrcSetMem ((UINT8 *) ABMargin, sizeof (ABMargin), 0);
  // How many points to test
  Points2D = 1 + (param / 16);
  // Define PerByte param for PerBit cases
  if (param == RdTBit) {
    pbyte   = RdT;
    PerBit  = 1;
    GroupType = RxDqsBitDelay;
  } else if (param == WrTBit) {
    pbyte   = WrT;
    PerBit  = 1;
    GroupType = TxDqBitDelay;
  } else if (param == RdVBit) {
    pbyte   = RdV;
    PerBit  = 1;
    GroupType = RxVoc;
  } else if (param == RdVBit1) {
    pbyte = RdV;
    PerBit = 1;
    GroupType = RxVocUnmatched;
  } else {
    pbyte   = 0;
    PerBit  = 0;
  }

  // Print results PerBit or PerByte
  PrintPerByte = (param == RdT || param == WrT || param == RdV);
  // Created for debug purpose
  // Are we using DIMM Vref?  If so, need to use the same Vref across all bytes
  PerCh = ((param == WrFan2) || (param == WrFan3) || (param == WrV) || (mode & 0x1)) && (PerBit == 0);
  // Get Average Byte back to real margin numbers
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannels; Channel++) {
      if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          ABMargin[Controller][Channel][Byte] = (marginbyte[Controller][Channel][Byte][0] + marginbyte[Controller][Channel][Byte][1]) / 20;
        }
      }
    }
  }
  // Find Left and Right Edges
  for (sign = 0; sign < 2; sign++) {
    realSign = (INT8) ((2 * sign) - 1);
    MRC_DEBUG_MSG (Debug, DebugLevel, "\n+--MrcGetMarginBit, rsign = %d\n", realSign);
    MRC_DEBUG_MSG (Debug, DebugLevel, (PrintPerByte) ? "\nMargin\tBits\n" : "");
    // Initialize variables
    DoneMask = 0xFF;
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
          continue; // This channel is not populated
        }
        MinMargin = 0x7F; // Start with a huge unsigned number
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          // Init arrays to 0
          OnePass[Controller][Channel][Byte] = OneFail[Controller][Channel][Byte] = 0;
          // Find MaxMargin for this byte
          ByteMax = MaxMargin;
          if ((param == RdT) || (param == RdV)) {
            ByteMax = MrcCalcMaxRxMargin (MrcData, param, Controller, Channel, RankMask, Byte, sign, MaxMargin);
          } else if (param == WrV) {
            ByteMax = MrcCalcMaxVrefMargin (MrcData, Controller, Channel, RankMask, Byte, param, sign, MaxMargin, FALSE);
          }
          CMargin[Controller][Channel][Byte][0] = ABMargin[Controller][Channel][Byte]; // Start on the passing edge
          MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "Pre DataTrainOffset Shift Mc%u.Ch%u.B%u\nCMargin: %d ABMargin: %d ByteMax: %d MaxMargin: %d\n",
            Controller, Channel, Byte, CMargin[Controller][Channel][Byte][0], ABMargin[Controller][Channel][Byte], ByteMax, MaxMargin);
          if ((param == RdTBit) || (param == WrTBit)) {
            // Special case for PerBit Timing
            v0 = realSign * (CMargin[Controller][Channel][Byte][0]);
            Status = ChangeMargin (MrcData, pbyte, v0, 0, 0, Controller, Channel, RankMask, Byte, 0, 0, 0);
          } else if (param == RdVBit) {
            // Special case for PerBit Voltage
            // Guardband into the failing region
            if (CMargin[Controller][Channel][Byte][0] >= 1) {
              CMargin[Controller][Channel][Byte][0] -= 1;
            } else {
              CMargin[Controller][Channel][Byte][0] = 0;
            }
            v0 = realSign * (CMargin[Controller][Channel][Byte][0]);
            Status = ChangeMargin (MrcData, pbyte, v0, 0, 0, Controller, Channel, RankMask, Byte, 0, 0, 0);
          }
          // Update the variables for PerBit tracking
          if (PerBit) {
            for (bit = 0; bit < MAX_BITS; bit++) {
              CMargin[Controller][Channel][Byte][bit] = marginbit[Controller][Channel][Byte][bit][sign];
              // Double check saturation limits as we cannot move PBD more than we can move the Byte PI.
              if (CMargin[Controller][Channel][Byte][bit] > MaxMargin) {
                CMargin[Controller][Channel][Byte][bit] = MaxMargin;
              }
            }
          } else {
            if (CMargin[Controller][Channel][Byte][0] > ByteMax) {
              CMargin[Controller][Channel][Byte][0] = ByteMax;
            }
          }
          // Find MinMargin to start and set marginbyte for the PerCh case
          if (PerCh) {
            if (CMargin[Controller][Channel][Byte][0] < MinMargin) {
              MinMargin = (UINT8) CMargin[Controller][Channel][Byte][0];
            }
            CMargin[Controller][Channel][Byte][0] = MinMargin;
          }
          MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "Setting Mins\n");
          for (bit = 0; bit < MAX_BITS; bit++) {
            MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "CMargin.Mc%u.Ch%u.B%u.L%u: %d\n", Controller, Channel, Byte, bit, CMargin[Controller][Channel][Byte][bit]);
            MinTested[Controller][Channel][Byte][bit] = CMargin[Controller][Channel][Byte][bit * PerBit];
            marginbit[Controller][Channel][Byte][bit][sign] = CMargin[Controller][Channel][Byte][bit * PerBit];
          }
        } // for Byte
      } // for Channel
    } // for Controller
    // Initialize error status to 0.
    MrcCall->MrcSetMem ((UINT8 *) ErrStatus, sizeof (ErrStatus), 0);
    // Search algorithm:
    // Walk up until everybody fails.  Then Walk down until everybody passes.
    while (MrcAndBytes (MrcData, McChBitMask, OnePass, OneFail) != DoneMask) {
      for (value1 = 0; value1 < Points2D; value1++) {
        // Set Margin level
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
              continue;
            }
            SkipWait = (McChBitMask >> ((Controller * MaxChannels) + Channel + 1)); // Skip if there are more channels
            for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
              if (PerBit) {
                for (bit = 0; bit < MAX_BITS; bit++) {
                  MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "Mc%u.Ch%u.B%u.L%u - MaxMargin = %d, CMargin = %d, marginbit = %d\n",
                    Controller, Channel, Byte, bit, MaxMargin, CMargin[Controller][Channel][Byte][bit], marginbit[Controller][Channel][Byte][bit][sign]);
                    v0 = CMargin[Controller][Channel][Byte][bit];

                  if (v0 > MaxMargin) {
                    v0 = MaxMargin;
                  }
                  GetSetVal = (UINT8) v0;
                  MrcGetSetBit (MrcData, Controller, Channel, Rank, Byte, bit, GroupType, (GroupType == RxDqsBitDelay || GroupType == TxDqBitDelay) ? ReadCrWriteCached : WriteToCache, &GetSetVal);
                } // bit loop
              } else {
                value0 = realSign * CMargin[Controller][Channel][Byte][0];
                // EnMultiCast=0, ch,rank,byte,0, UpdateHost=0, SkipWait
                Status = ChangeMargin (
                  MrcData,
                  param,
                  value0,
                  value1,
                  0,
                  Controller,
                  Channel,
                  RankMask,
                  Byte,
                  0,
                  0,
                  SkipWait
                );
                if ((PerCh) && ((mode & 1) == 0)) {
                  break;
                }
              } // !perBit
            } // Byte
          } // Channel
        } // Controller
        MrcFlushRegisterCachedData (MrcData);

        // Run Test
        RunIOTest (MrcData, McChBitMask, Outputs->DQPat, (value1 == 0), 0);
        // Check if we have already failed and can stop running
        if (value1 < (UINT32) (Points2D - 1)) {
          AllFail = 1;
          for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
            for (Channel = 0; Channel < MaxChannels; Channel++) {
              if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
                continue;
              }
              MrcCall->MrcSetMem ((UINT8 *) ErrStatus, sizeof (ErrStatus), 0);
              MrcGetBitGroupErrStatus (MrcData, Controller, Channel, ErrStatus);
              for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
                AllFail &= (ErrStatus[Byte] == 0xFF);
              }
            } // for Channel
          } // for Controller
          if (AllFail) {
            break;  // break if any error
          }
        }
      } // for Points2D
      // Initialize error status to 0.
      MrcCall->MrcSetMem ((UINT8 *) ErrStatus, sizeof (ErrStatus), 0);
      // Collect results and Update variables for next point to test
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
            continue;
          }
          MrcGetBitGroupErrStatus (MrcData, Controller, Channel, ErrStatus);
          chPass = 0xFF;
          chFail = 0xFF;
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            // Extract Errors
            ErrByte = ErrStatus[Byte];
            ErrByte &= DoneMask;
#ifdef MRC_DEBUG_PRINT
            if (PerBit == 1) {
              MRC_DEBUG_MSG (Debug, DebugLevel, "0x");
              for (bit = 0; bit < MAX_BITS; bit++) {
                MrcGetSetBit (MrcData, Controller, Channel, Rank, Byte, bit, GroupType, ReadFromCache, &GetSetVal);
                MRC_DEBUG_MSG (Debug, DebugLevel, "%02X", (UINT8) GetSetVal);
              }
            } else if (param == WrT || param == RdT || param == RdV || param == WrV) {
              MRC_DEBUG_MSG (Debug, DebugLevel, "% 2d", CMargin[Controller][Channel][Byte][0]);
            }
            MRC_DEBUG_MSG (Debug, DebugLevel, " ");
#endif // MRC_DEBUG_PRINT
            for (bit = 0; bit < MAX_BITS; bit++) {
              BitMask = MRC_BIT0 << bit;
              BitTimePerBit = bit * PerBit;
              // Skip if this Bit Group is done
              if (OnePass[Controller][Channel][Byte] & OneFail[Controller][Channel][Byte] & (BitMask)) {
                MRC_DEBUG_MSG (Debug, DebugLevel, "$");
                continue;
              }
              // Update variables for fail
              if (ErrByte & (BitMask)) {
                OneFail[Controller][Channel][Byte] |= (BitMask);
                MRC_DEBUG_MSG (Debug, DebugLevel, "#");
              } else {
                OnePass[Controller][Channel][Byte] |= (BitMask);
                MRC_DEBUG_MSG (Debug, DebugLevel, ".");
                  marginbit[Controller][Channel][Byte][bit][sign] = CMargin[Controller][Channel][Byte][BitTimePerBit];
                }
              }
            for (bit = 0; bit < MAX_BITS; bit++) {
              MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "Mc%u.Ch%u.B%u.L%u - marginbit = %d\n",
                    Controller, Channel, Byte, bit, marginbit[Controller][Channel][Byte][bit][sign]);
            }
            // FIND MAX Saturation limit
            ByteMax = MaxMargin;
            if ((param == RdT) || (param == RdV)) {
              ByteMax = MrcCalcMaxRxMargin (MrcData, param, Controller, Channel, RankMask, Byte, sign, MaxMargin);
            } else if (param == WrV) {
              ByteMax = MrcCalcMaxVrefMargin (MrcData, Controller, Channel, RankMask, Byte, param, sign, MaxMargin, FALSE);
            }
            // HANDLE Saturation
            if (PerBit) {
              for (bit = 0; bit < MAX_BITS; bit++) {
                BitMask = MRC_BIT0 << bit;
                if ((sign == 1 && CMargin[Controller][Channel][Byte][bit] >= ByteMax) || (sign == 0 && CMargin[Controller][Channel][Byte][bit] == 0)) {
                  OneFail[Controller][Channel][Byte] |= (BitMask);
                }
                if ((sign == 1 && CMargin[Controller][Channel][Byte][bit] == 0) || (sign == 0 && CMargin[Controller][Channel][Byte][bit] >= ByteMax)) {
                  OnePass[Controller][Channel][Byte] |= (BitMask);
                }
              }
            } else {
              if (CMargin[Controller][Channel][Byte][0] >= ByteMax) {
                OneFail[Controller][Channel][Byte] = DoneMask;
              }
              if (CMargin[Controller][Channel][Byte][0] == 0) {
                OnePass[Controller][Channel][Byte] = DoneMask;
              }
            }
            // DECIDE WHAT TO TEST NEXT
            // If PerByte, Do this within the for byte loop
            chPass &= OnePass[Controller][Channel][Byte];
            chFail &= OneFail[Controller][Channel][Byte];
            MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "Update CMargin based on edge and sign\n");
            if (PerCh == FALSE) {
              if (PerBit) {
                for (bit = 0; bit < MAX_BITS; bit++) {
                  BitMask = MRC_BIT0 << bit;
                  // Skip if this Bit Group is done
                  MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "Mc%u.Ch%u.B%u.L%u.sign%u - ", Controller, Channel, Byte, bit, sign);
                  if (OnePass[Controller][Channel][Byte] & OneFail[Controller][Channel][Byte] & (BitMask)) {
                    MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "Done\n");
                    continue;
                  }
                  if ((OneFail[Controller][Channel][Byte] & BitMask) == 0) {
                    if (sign) {
                      CMargin[Controller][Channel][Byte][bit]++;
                    } else {
                      CMargin[Controller][Channel][Byte][bit]--;
                    }
                    MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "Passed ");
                  } else if ((OnePass[Controller][Channel][Byte] & BitMask) == 0) {
                    MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "Failed ");
                    if (sign) {
                      CMargin[Controller][Channel][Byte][bit]--;
                    } else {
                      CMargin[Controller][Channel][Byte][bit]++;
                    }
                  } else {
                    MRC_DEBUG_MSG (Debug, MSG_LEVEL_WARNING, "WARNING! Can't have both: OnePass and OneFail Not Done\n");
                  }
                  MRC_MARGIN_BIT_MSG (Debug, AlgoDebug, "CMargin = %d, MinTested = %d\n", CMargin[Controller][Channel][Byte][bit], MinTested[Controller][Channel][Byte][bit]);
                }
              } else {
                // PerCh
                // Skip if this Byte Group is done
                if ((OnePass[Controller][Channel][Byte] & OneFail[Controller][Channel][Byte]) == DoneMask) {
                  MRC_DEBUG_MSG (Debug, DebugLevel, " ");
                  continue;
                }
                if (OneFail[Controller][Channel][Byte] != DoneMask) {
                  CMargin[Controller][Channel][Byte][0] += 1;
                } else if (OnePass[Controller][Channel][Byte] != DoneMask) {
                  MinTested[Controller][Channel][Byte][0] -= 1;
                  CMargin[Controller][Channel][Byte][0] = MinTested[Controller][Channel][Byte][0];
                }
              }
            }
            MRC_DEBUG_MSG (Debug, DebugLevel, " ");
          }
          // END OF BYTE LOOP
          // DECIDE WHAT TO TEST NEXT
          // If PerCh, Do this within the for ch loop
          if (PerCh == TRUE) {
            if ((chPass & chFail) == DoneMask) {
              continue;
            }
            if (chFail != DoneMask) {
              CMargin[Controller][Channel][0][0] += 1;
            } else {
              MinTested[Controller][Channel][0][0] -= 1;
              CMargin[Controller][Channel][0][0] = MinTested[Controller][Channel][0][0];
            }
            // All bytes must use the same margin point
            for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
              CMargin[Controller][Channel][Byte][0] = CMargin[Controller][Channel][0][0];
            }
          }
        } // for Channel
      } // for Controller
      MRC_DEBUG_MSG (Debug, DebugLevel, "\n");
    } // while
      // Update MarginByte to have the correct result
    if (PerBit == 0) {
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
            for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
              MinMargin = 0x7F; // Start with a huge unsigned number
              for (bit = 0; bit < MAX_BITS; bit++) {
                if (MinMargin > marginbit[Controller][Channel][Byte][bit][sign]) {
                  MinMargin = (UINT8) marginbit[Controller][Channel][Byte][bit][sign];
                }
              }
              marginbyte[Controller][Channel][Byte][sign] = MinMargin * 10;
              // MRC_DEBUG_MSG (Debug, DebugLevel,"+--marginbyte = MinMargin*10 = %d\n", MinMargin*10);
            } // for Byte
          }
        } // for Channel
      } // for Controller
    } else {
      // Cleanup after test
      Status = ChangeMargin (MrcData, pbyte, 0, 0, 1, 0, 0, Rank, 0, 0, 0, 0);
    }
  }
  // END OF SIGN LOOP
  // Clean up after step
  if (!PerBit) {
    Status = ChangeMargin (MrcData, param, 0, 0, 1, 0, 0, ((param == WrV) ? RankMask : Rank), 0, 0, 0, 0);
  }

  if (Ddr4 && (param == WrV)) {
    // Program TxVref DDR4 PDA values per byte
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
          continue;
        }
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          Status = ChangeMargin (MrcData, param, 0, 0, 0, Controller, Channel, RankMask, 1 << Byte, 0, 0, 0);
        }
      }
    }
    // need to reference the margins to their real center per byte
    GetPdaMargins (MrcData, NULL, marginbyte, NULL, param, RankMask & Outputs->ValidRankMask);
    GetPdaMargins (MrcData, NULL, NULL, marginbit, param, RankMask & Outputs->ValidRankMask);
  }
#ifdef MRC_DEBUG_PRINT
  if (PerBit == 1) {
    MRC_DEBUG_MSG (Debug, DebugLevel, "\nEdges");
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            MRC_DEBUG_MSG(Debug, DebugLevel, "\nMc%u.Ch%u.B%d:\t", Controller, Channel, Byte);
            for (bit = 0; bit < MAX_BITS; bit++) {
              MRC_DEBUG_MSG (
                Debug,
                DebugLevel,
                "[%3d %3d]",
                marginbit[Controller][Channel][Byte][bit][0],
                marginbit[Controller][Channel][Byte][bit][1]
              );
            } // for bit
          } // for Byte
        }
      } // for Channel
    } // for Controller
  } else {
    MRC_DEBUG_MSG (Debug, DebugLevel, "\nCt");
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
          MRC_DEBUG_MSG (Debug, DebugLevel, "\nMc%u.Ch%u", Controller, Channel);
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            MRC_DEBUG_MSG (Debug, DebugLevel, "\nByte %d\t", Byte);
            for (bit = 0; bit < MAX_BITS; bit++) {
              MRC_DEBUG_MSG (
                Debug,
                DebugLevel,
                "%8d ",
                (INT8) (marginbit[Controller][Channel][Byte][bit][1] - marginbit[Controller][Channel][Byte][bit][0]) / 2
              );
            }
            MRC_DEBUG_MSG (Debug, DebugLevel, "   ");
          } // for Byte
        }
      } // for Channel
    } // for Controller
  }
  MRC_DEBUG_MSG (Debug, DebugLevel, "\n");
#endif // MRC_DEBUG_PRINT
  return Status;
}

/**
  Assume REUT test has already been fully setup to run
  Finds the margin for all channels/all bytes
  The margin sweep is parameterized
  Uses ChangeMargin function to handle a variety of cases (Timing, Voltage, Fan, etc.)
  mode allows for different types of modes for margining:
    mode is {Bit0: PhLock (keep all bytes within in ch in phase),
             Bit1: Ch2Ch Data out of phase (LFSR seed), Bit 15:2: Reserved}
  marginByte is used as the starting point for the search (10x the actual margin)
  marginch returns the results (10x the actual margin)
  Interior: Search inside marginch limits, enabling multiple calls with different setups
  To reduce repeatibility noise, the returned margins is actually a BER extrapolation

  @param[in]     MrcData      - The global MrcData
  @param[in,out] marginByte   - Data structure with the latest margin results
  @param[in]     McChBitmask  - Bit mask of present MC channels
  @param[in]     RankIn       - Rank to change margins for
  @param[in]     RankRx       - Ranks for Rx margin
  @param[in]     param        - parameter to get margins for
  @param[in]     mode         - allows for different types of modes for margining:
  @param[in]     BMap         - Byte mapping to configure error counter control register
  @param[in]     EnBER        - Enable BER extrapolation calculations
  @param[in]     MaxMargin    - Max Margin allowed for the parameter
  @param[in]     Interior     - Search inside marginch limits, enabling multiple calls with different setups
  @param[in,out] BERStats     - Bit Error Rate Statistics.

  @retval mrcSuccess if successful, otherwise returns an error status.
**/
MrcStatus
MrcGetBERMarginByte (
  IN     MrcParameters * const MrcData,
  IN OUT UINT16          marginByte[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN     UINT8           McChBitMask,
  IN     UINT8           RankIn,
  IN     UINT8           RankRx,
  IN     UINT8           param,
  IN     UINT16          mode,
  IN     UINT8           *BMap,
  IN     UINT8           EnBER,
  IN     UINT8           MaxMargin,
  IN     UINT8           Interior,
  IN OUT UINT32          *BERStats
)
{
  const MrcInput  *Inputs;
  MrcIntOutput    *MrcIntData;
  MrcDebug        *Debug;
  const MRC_FUNCTION *MrcCall;
  MrcOutput        *Outputs;
  UINT16           *MarginByteTemp;
  MrcStatus        Status;
  UINT8            ResultType;
  UINT8            sign;
  INT8             rSign;
  UINT8            Points2D;
  UINT8            Controller;
  UINT8            Channel;
  UINT8            byte;
  UINT8            chByte;
  UINT8            MaxChannels;
  UINT8            SkipWait;
  UINT8            byteMax;
  UINT8            Margin;
  UINT8            chTmpError;
  BOOLEAN          MinEyeFlag;
  UINT8            Byte;
  UINT8            Edge;
  UINT16           DoneMask;
  // Set to 1 after mc/ch has 2 passing points
  UINT16           TwoPass[MAX_CONTROLLER][MAX_CHANNEL];
  // Set to 1 after mc/ch has 2 failing points
  UINT16           TwoFail[MAX_CONTROLLER][MAX_CHANNEL];
  UINT16           res;
  UINT64           ErrStatus;
  UINT16           BitMask;
  INT8             Delta;
  BOOLEAN          Done;
  BOOLEAN          allFail;
  BOOLEAN          PerCh;
  UINT32           value0;
  UINT32           value1;
  UINT32           Offset;
  UINT32           tmp;
  UINT64           ErrCount;
  UINT32           ErrCountForBER;
  UINT8            EvenOddUIErr;
  UINT8            LastPassVref[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM]; // Last passing Vref
  UINT32           InitValue[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];    // Initial value from margin byte
  UINT8            MaxTested[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];    // Highest Vref Point Tested
  UINT8            MinTested[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];    // Lowest Vref Point Tested
                                                                 // Log8(Error count) at different Vref Points. 32 bit number that is broken in 4 bytes
                                                                 // [LastPass+2, LastPass+1, LastPass, LastPass-1]
  UINT32           Errors[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  BOOLEAN          Ddr4;
  UINT8            Rank;
  BOOLEAN          DimmVrefParam;
  BOOLEAN          Overflow;
  MC0_REQ0_CR_CPGC_SEQ_CTL_STRUCT  CpgcSeqCtl;
  MC0_CH0_CR_CPGC2_RASTER_REPO_CONFIG_STRUCT Cpgc2RasterRepoCfg;

  Status        = mrcSuccess;
  Inputs        = &MrcData->Inputs;
  MrcIntData      = (MrcIntOutput *) MrcData->IntOutputs.Internal;
  MrcCall       = Inputs->Call.Func;
  Outputs       = &MrcData->Outputs;
  Debug         = &Outputs->Debug;
  MaxChannels   = Outputs->MaxChannels;
  chByte        = 0;
  Points2D      = (param / RdFan2) + 1;
  ResultType    = GetMarginResultType (param);
  Ddr4          = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  // Are we using DIMM Vref? (and not DDR4)
  DimmVrefParam = (param == WrFan2 || param == WrFan3 || param == WrV);   // WrFan not defined
  PerCh = (param == WrFan2 || param == WrFan3 || (param == WrV) || ((mode & 1) == 1));   // WrFan not defined
  Rank = GetRankToStoreResults (MrcData, RankIn);
  //  if (param == WrV)
  //  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+--->MrcGetBERMarginByte, Points2D: %d, PerCh: %d --\n", Points2D,PerCh);
  DoneMask = (MRC_BIT0 << Outputs->SdramCount) - 1; // 0x1FF or 0xFF
  EvenOddUIErr = MrcIntData->EvenOddUIErr;

  // Run through margin test
  for (sign = 0; sign < 2; sign++) {
    rSign = (INT8) ((2 * sign) - 1);
    //    if (param == WrV)
    //    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+--MrcGetBERMarginByte, rsign = %d\n", rSign);
    MrcCall->MrcSetMem ((UINT8 *) TwoPass, sizeof (TwoPass), 0);
    MrcCall->MrcSetMem ((UINT8 *) TwoFail, sizeof (TwoFail), 0);
    // Initialize variables
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
          TwoPass[Controller][Channel] = DoneMask;
          TwoFail[Controller][Channel] = DoneMask;
          continue;
        }
        MinTested[Controller][Channel][0] = 0x7F;
        for (byte = 0; byte < Outputs->SdramCount; byte++) {
          LastPassVref[Controller][Channel][byte] = 0x7F; // Start with a huge unsigned number 127
          Errors[Controller][Channel][byte] = 0;
          // Find MaxMargin for this byte
          byteMax = MaxMargin;
          if ((param == RdT) || (param == RdV)) {
            byteMax = MrcCalcMaxRxMargin (MrcData, param, Controller, Channel, RankRx, byte, sign, MaxMargin);
          } else if ((param == CmdV) || DimmVrefParam) {
            byteMax = MrcCalcMaxVrefMargin (MrcData, Controller, Channel, RankRx, byte, param, sign, MaxMargin, FALSE);
            //MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,  "\nChannel %u rank %u byte=%u sign=%d byteMax= %d\n",Channel, Rank, byte, sign, byteMax);
          }
          // Scale MarginResult back to real margin numbers.  Set Max/MinTested
          MarginByteTemp = &marginByte[ResultType][Rank][Controller][Channel][byte][sign];
          *MarginByteTemp = *MarginByteTemp / 10;
          if (*MarginByteTemp > byteMax) {
            *MarginByteTemp = byteMax;
          }
          InitValue[Controller][Channel][byte] = *MarginByteTemp;
          // if Per Ch, find MinMargin to start.  Else set margin for that Byte
          if (PerCh == TRUE) {
            if (*MarginByteTemp < MinTested[Controller][Channel][0]) {
              MaxTested[Controller][Channel][0] = (UINT8) *MarginByteTemp;
              MinTested[Controller][Channel][0] = (UINT8) *MarginByteTemp;
            }
          } else {
            MaxTested[Controller][Channel][byte] = (UINT8) *MarginByteTemp;
            MinTested[Controller][Channel][byte] = (UINT8) *MarginByteTemp;
          }
        }
        for (byte = 0; byte < Outputs->SdramCount; byte++) {
          // Setup CPGC Error Counters and Raster Repo to count errors per Byte Group, 1 count per UI with an error
          // across all lanes in the Byte Group, all UI. Raster Repo will give error status per lane for even and odd UIs.
          // The error is an OR across all even UIs for each lane in cpgc2_raster_repo_content_ecc0 register
          // The error is an OR across all odd UIs for each lane in cpgc2_raster_repo_content_ecc1 register
          MrcSetupErrCounterCtl (MrcData, byte, ErrCounterCtlPerByte, 0);
        }

        // Set MarginResult for the PerCh case
        if (PerCh == TRUE) {
          for (byte = 0; byte < Outputs->SdramCount; byte++) {
            marginByte[ResultType][Rank][Controller][Channel][byte][sign] = MinTested[Controller][Channel][0];
          }
        }
      } // for Channel
    } // for Controller
    // Search algorithm:
    // If start with a passing point, walk to hit 2 failing points
    //    Return as needed to hit a second passing point
    // If start with a failing point, walk to hit 2 passing points
    //    Return as needed to hit a second failing point
    // Keep testing until all mc/ch/bytes find 2 passes and 2 fails
    Done = FALSE;
    do {
      // Walk through all 2D points
      CpgcSeqCtl.Data = 0;
      CpgcSeqCtl.Bits.CLEAR_ERRORS = 1;
      Cpgc20ControlRegWrite (MrcData, McChBitMask, CpgcSeqCtl);
      for (value1 = 0; value1 < Points2D; value1++) {
        // Set Vref level
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
              continue;
            }
            Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_CPGC2_RASTER_REPO_CONFIG_REG, MC1_CH0_CR_CPGC2_RASTER_REPO_CONFIG_REG, Controller, MC0_CH1_CR_CPGC2_RASTER_REPO_CONFIG_REG, Channel);
            Cpgc2RasterRepoCfg.Data = MrcReadCR (MrcData, Offset);
            Cpgc2RasterRepoCfg.Bits.RasterRepoClear = 1; // clear raster repo to get new error status before RunIOTest
            MrcWriteCR (MrcData, Offset, Cpgc2RasterRepoCfg.Data);
            SkipWait = (McChBitMask >> ((Controller * MaxChannels) + Channel + 1)); // Skip if there are more channels
            for (byte = 0; byte < Outputs->SdramCount; byte++) {
              value0 = rSign * marginByte[ResultType][Rank][Controller][Channel][byte][sign];
              //            if (param == WrV)
              //            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+----->Value0 is %d, Value1 is %d\n", (INT32)value0, value1);
              Status = ChangeMargin (
                MrcData,
                param,
                value0,
                value1,
                0,
                Controller,
                Channel,
                RankIn,
                byte,
                0,
                0,
                SkipWait
              );
              if ((PerCh) && ((mode & 1) == 0)) {
                // Only Byte 7 on Channel 1 is needed to update Wr DIMM Vref - Taken care of inside ChangeMargin routine
                // for Ddr4 WrV is define per ch so we break after byte 0
                break;
              }
            }
          }
        }
        // Run Test
        chTmpError = RunIOTest (MrcData, McChBitMask, Outputs->DQPat, (value1 == 0), 0);
        if (param == CmdV && chTmpError > 0) {
          MrcResetSequence (MrcData);
        }
        // What is the idea behind this? What if all byte groups failed?
        if (EnBER == 0 && value1 < (UINT32) (Points2D - 1)) {
          allFail = TRUE;
          for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
            for (Channel = 0; Channel < MaxChannels; Channel++) {
              if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
                continue;
              }
              // Read out per byte error results
              res = 0;
              MrcGetMiscErrStatus (MrcData, Controller, Channel, ByteGroupErrStatus, &ErrStatus);
              res = (UINT16) ErrStatus;
              if ((res & DoneMask) != DoneMask) {
                allFail = FALSE;
              }
            } // for Channel
          } // for Controller
          if (allFail == TRUE) {
            break;
          }
        }
      }
      // Collect results and Update variables for next point to test
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
            continue;
          }
          for (byte = 0; byte < Outputs->SdramCount; byte++) {
            BitMask = MRC_BIT0 << byte;
            // Skip if this Byte Group is done
            if ((TwoPass[Controller][Channel] & TwoFail[Controller][Channel] & (BitMask)) != 0) {
              continue;
            }
            // Handle PerCh vs. PerByte variable differences
            chByte = (PerCh == TRUE ? 0 : byte);
            // Read CPGC Error Count
            MrcGetErrCounterStatus (MrcData, Controller, Channel, byte, ((EvenOddUIErr == 0) ? ErrCounterCtlPerByte : RasterRepoStatus), EvenOddUIErr, &ErrCount, &Overflow);
            // For even and odd UI RMT, error status comes from CPGC Raster Repo which is 64 bits lane error status for even or odd UI errors.
            // LP and DDR5 are fine because ErrStatus will be only 32 bits but for DDR4 error status will be 64 bits. BER calculation wont work for
            // DDR4. @todo ddr4 BER needs to be fixed.
            ErrCountForBER = (UINT32) ErrCount;

            Margin = (UINT8) marginByte[ResultType][Rank][Controller][Channel][byte][sign];
            Delta = (Margin - LastPassVref[Controller][Channel][byte]);
            //          if (param == WrV) {
            //          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+----->channel: %d, Error count:%x.\n", Channel, ErrCount);
            //          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+----->Margin:%d, LastPassVref:%d, delta:%d. sign:%d\n", Margin, LastPassVref[Controller][Channel][byte], (INT8) Delta, sign);
            //          }
            // Update Pass/Fail Variables:
            if (ErrCount == 0 && Margin == MaxTested[Controller][Channel][chByte]) {
              // Passing while walking up
              if (Delta < 0) {
                // First passing point
                MRC_DEBUG_ASSERT (
                  MinTested[Controller][Channel][chByte] == MaxTested[Controller][Channel][chByte],
                  Debug,
                  "Error: MaxTested < LastPass after first point"
                );
                LastPassVref[Controller][Channel][byte] = Margin;
              } else if (Delta == 1) {
                // Normal, walk to fail
                Errors[Controller][Channel][byte] = MrcBitShift (Errors[Controller][Channel][byte], -8 * Delta) & BER_ERROR_MASK;
                LastPassVref[Controller][Channel][byte] = Margin;
                TwoPass[Controller][Channel] |= (BitMask);
              } else if (Delta == 2) {
                // Speckling in response, Consider point as error
                Errors[Controller][Channel][byte] = MrcBitSwap (Errors[Controller][Channel][byte], MrcLog8 (ErrCountForBER), 24, 8);
                TwoFail[Controller][Channel] |= (BitMask);
              } else {
                MRC_DEBUG_ASSERT (
                  FALSE,
                  Debug,
                  "Error: Tested point twice or Tested >2 above LastPass (Passing while walking up)"
                );
              }
            } else if (ErrCount == 0 && Margin == MinTested[Controller][Channel][chByte]) {
              // Skip if this byte is already done
              if ((TwoPass[Controller][Channel] & (BitMask)) != 0) {
                continue;
              }
              if (Delta == -1) {
                // Finding 2nd pass
                Errors[Controller][Channel][byte] = MrcBitSwap (Errors[Controller][Channel][byte], 0, 0, 8);
                TwoPass[Controller][Channel] |= (BitMask);
              } else {
                // 1st passing point
                // Don't shift Errors.  Fail points already assumed correct LastPass
                LastPassVref[Controller][Channel][byte] = Margin;
                TwoPass[Controller][Channel] &= ~(BitMask);
              }
            } else if (ErrCount > 0 && Margin == MaxTested[Controller][Channel][chByte]) {
              // Failing while walking up
              MRC_DEBUG_ASSERT (Delta <= 2, Debug, "Error: Tested >2 above LastPass (Failing while walking up)");
              if (Delta < 2) {
                // first failing point
                Errors[Controller][Channel][byte] = MrcBitSwap (Errors[Controller][Channel][byte], MrcLog8 (ErrCountForBER), 16, 8);
                TwoFail[Controller][Channel] &= ~(BitMask);
              } else if (Delta == 2) {
                // 2nd failing point
                Errors[Controller][Channel][byte] = MrcBitSwap (Errors[Controller][Channel][byte], MrcLog8 (ErrCountForBER), 24, 8);
                TwoFail[Controller][Channel] |= (BitMask);
              }
            } else if (ErrCount > 0 && Margin == MinTested[Controller][Channel][chByte]) {
              // Failing while walking down
              if (LastPassVref[Controller][Channel][byte] < 0xFF && Delta <= 0) {
                // Adjust LastPassVref and Error count to be below this failure point.
                Errors[Controller][Channel][byte] = MrcBitSwap (Errors[Controller][Channel][byte], MrcLog8 (ErrCountForBER), 8 * (Delta + 1), 8);
                Errors[Controller][Channel][byte] = MrcBitShift (Errors[Controller][Channel][byte], 8 * (1 - Delta));
                LastPassVref[Controller][Channel][byte] = Margin - 1;
              } else {
                tmp = ((Errors[Controller][Channel][byte] & 0xFF0000) << 8) + MrcLog8 (ErrCountForBER);
                Errors[Controller][Channel][byte] = MrcBitSwap (Errors[Controller][Channel][byte], tmp, 16, 16);
                //              if (param == WrV)
                //              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"Unexpected case for channel: %d, delta: %d.\n", Channel, Delta);
              }
              if (MinTested[Controller][Channel][chByte] < MaxTested[Controller][Channel][chByte]) {
                TwoFail[Controller][Channel] |= (BitMask);
              }
              if (Delta <= 0) {
                TwoPass[Controller][Channel] &= ~(BitMask);
              }
            } else {
              MRC_DEBUG_ASSERT (FALSE, Debug, "Error: Testing points other than Max/MinTested");
            }
            // FIND MAX Saturation limit
            byteMax = MaxMargin;
            if ((param == RdT) || (param == RdV)) {
              byteMax = MrcCalcMaxRxMargin (MrcData, param, Controller, Channel, RankRx, byte, sign, MaxMargin);
            } else if ((param == CmdV) || DimmVrefParam) {
              byteMax = MrcCalcMaxVrefMargin (MrcData, Controller, Channel, RankRx, byte, param, sign, MaxMargin, FALSE);
            }
            if (Interior && InitValue[Controller][Channel][byte] == Margin) {
              byteMax = Margin;
            }
            // HANDLE MAX Saturation
            if (Margin == byteMax) {
              TwoFail[Controller][Channel] |= (BitMask);
            }
            if (ErrCount == 0 && byteMax == LastPassVref[Controller][Channel][byte] && (TwoPass[Controller][Channel] & (BitMask)) != 0) {
              Errors[Controller][Channel][byte] = MrcBitSwap (Errors[Controller][Channel][byte], 0xFFFE, 16, 16);
            }
            // HANDLE MIN Saturation
            if (Margin == 0) {
              TwoPass[Controller][Channel] |= (BitMask);
              if (ErrCount > 0) {
                TwoFail[Controller][Channel] |= (BitMask);
                LastPassVref[Controller][Channel][byte] = 0;
                Errors[Controller][Channel][byte] = MrcBitSwap (
                  Errors[Controller][Channel][byte],
                  (BER_LOG_TARGET << 8) + BER_LOG_TARGET,
                  16,
                  16
                );
              }
            }
            // DECIDE WHAT TO TEST NEXT
            // If In PerByte, Do this within the for byte loop
            if (PerCh == FALSE) {
              // Skip if this Byte Group is done
              if ((TwoPass[Controller][Channel] & TwoFail[Controller][Channel] & (BitMask)) != 0) {
                continue;
              }
              if (ErrCount == 0) {
                if ((TwoFail[Controller][Channel] & (BitMask)) == 0) {
                  // Count up to find 2 fails
                  marginByte[ResultType][Rank][Controller][Channel][byte][sign] = ++MaxTested[Controller][Channel][chByte];
                } else {
                  // Count down to find 2 passes
                  marginByte[ResultType][Rank][Controller][Channel][byte][sign] = --MinTested[Controller][Channel][chByte];
                }
              } else {
                if ((TwoPass[Controller][Channel] & (BitMask)) == 0) {
                  marginByte[ResultType][Rank][Controller][Channel][byte][sign] = --MinTested[Controller][Channel][chByte];
                } else {
                  marginByte[ResultType][Rank][Controller][Channel][byte][sign] = ++MaxTested[Controller][Channel][chByte];
                }
              }
            }
          } // for byte
            // DECIDE WHAT TO TEST NEXT
            // If In PerCh, Do this within the for ch loop
          if (PerCh == TRUE) {
            if ((TwoPass[Controller][Channel] & TwoFail[Controller][Channel]) == DoneMask) {
              continue;
            }
            if (TwoPass[Controller][Channel] != DoneMask) {
              marginByte[ResultType][Rank][Controller][Channel][0][sign] = --MinTested[Controller][Channel][chByte];
            } else {
              marginByte[ResultType][Rank][Controller][Channel][0][sign] = ++MaxTested[Controller][Channel][chByte];
            }
            // All bytes must use the same margin point
            for (byte = 0; byte < Outputs->SdramCount; byte++) {
              marginByte[ResultType][Rank][Controller][Channel][byte][sign] = (marginByte[ResultType][Rank][Controller][Channel][0][sign]);
            }
          }
        }
      }
      // check if we are done
      Done = TRUE;
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if ((TwoPass[Controller][Channel] & DoneMask) != DoneMask || (TwoFail[Controller][Channel] & DoneMask) != DoneMask) {
            Done = FALSE;
            break;
          }
        }
      }
    } while (Done == FALSE);
    // Calculate the effective margin
    // Update MarginResult with extrapolated BER Margin
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
          continue;
        }
        for (byte = 0; byte < Outputs->SdramCount; byte++) {
          //        if (param == WrV)
  //        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+----->marginByte[Ch %d, Byte%d, Sign %d] is: %d\n", Channel, byte, sign,  marginByte[ResultType][Rank][Controller][Channel][byte][sign]);
          if (EnBER) {
            marginByte[ResultType][Rank][Controller][Channel][byte][sign] = (UINT16) interpolateVref (
              LastPassVref[Controller][Channel][byte],
              (Errors[Controller][Channel][byte] >> 16) & 0xFF,
              (Errors[Controller][Channel][byte] >> 24) & 0xFF,
              BER_LOG_TARGET,
              BERStats
            );
            //          if (param == WrV)
  //          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+----->BERmarginByte[Ch %d, Byte%d, Sign %d] is: %d\n", Channel, byte, sign,  marginByte[ResultType][Rank][Controller][Channel][byte][sign]);
          } else {
            marginByte[ResultType][Rank][Controller][Channel][byte][sign] = 10 * LastPassVref[Controller][Channel][byte];
            //          if (param == WrV)
  //          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+----->marginByte(%s)[Ch%d, Rank%d, Byte%d, Sign%d] is: %d\n", gResTypeStr[GetMarginResultType (param)], Channel, Rank, byte, sign,  marginByte[ResultType][Rank][Controller][Channel][byte][sign]);
          }
        }
      }
    }
  }
  // Clean up after step
  Status = ChangeMargin (MrcData, param, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0);
  if (Ddr4 && (param == WrV)) {
    // If eye < 4 dont program PDA and leave it
    // Calc min eye
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
          continue;
        }
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          MinEyeFlag = TRUE;
          for (Edge = 0; Edge < MAX_EDGES; Edge++) {
            // Rank here is result/first rank
            if (marginByte[ResultType][Rank][Controller][Channel][Byte][Edge] < 40) {
              MinEyeFlag = FALSE;
              break;
            }
          }
          if (MinEyeFlag) {
            // Program PDA only in case of healthy eye per Byte.
            Status = ChangeMargin (MrcData, param, 0, 0, 0, Controller, Channel, RankIn, 1 << Byte, 0, 0, 0);
          }
        }
      }
    }
    // need to reference the margins to their real center per byte
    GetPdaMargins (MrcData, Outputs->MarginResult, NULL, NULL, param, RankIn & Outputs->ValidRankMask);
  }

  return Status;
}

/**
  Assume REUT test has already been fully setup to run
  Finds the margin for all channels/all bytes
  The margin sweep is parameterized
  Uses ChangeMargin function to handle a variety of cases (Timing, Voltage, Fan, etc.)
  mode allows for different types of modes for margining:
  mode is {Bit0: PhLock (keep all bytes within in ch in phase),
  Bit1: Ch2Ch Data out of phase (LFSR seed), Bit 15:2: Reserved}
  marginCh is used as the starting point for the search (10x the actual margin)
  marginch returns the results (10x the actual margin)
  Interior: Search inside marginch limits, enabling multiple calls with different setups
  To reduce repeatibility noise, the returned margins is actually a BER extrapolation

  @param[in]     MrcData      - The global MrcData
  @param[in,out] marginCh     - Data structure with the latest margin results
  @param[in]     McChBitMask  - Bit mask of present MC channels
  @param[in]     RankRx       - Ranks for Rx margin and Tx Vref (Ddr4)
  @param[in]     RankIn       - Rank to change margins for
  @param[in]     param        - parameter to get margins for
  @param[in]     mode         - allows for different types of modes for margining:
  @param[in]     EnBER        - Enable BER extrapolation calculations
  @param[in]     MaxMargin    - Max Margin allowed for the parameter
  @param[in]     Interior     - Search inside marginch limits, enabling multiple calls with different setups
  @param[in,out] BERStats     - Bit Error Rate Statistics.

  @retval mrcSuccess if successful, otherwise returns an error status.
**/
MrcStatus
MrcGetBERMarginCh (
  IN     MrcParameters  *MrcData,
  IN     UINT16         marginCh[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN OUT UINT8          McChBitMask,
  IN     UINT8          RankRx,
  IN     UINT8          RankIn,
  IN     UINT8          param,
  IN     UINT16         mode,
  IN     UINT8          EnBER,
  IN     UINT8          MaxMargin,
  IN     UINT8          Interior,
  IN OUT UINT32         *BERStats
)
{
  const MrcInput  *Inputs;
  MrcIntOutput    *MrcIntData;
  MrcDebug        *Debug;
  const MRC_FUNCTION *MrcCall;
  MrcOutput       *Outputs;
  MrcStatus       Status;
  UINT8           EvenOddUIErr;
  UINT8           Controller;
  UINT8           ResultType;
  UINT8           sign;
  INT8            rSign;
  UINT8           Points2D;
  UINT8           Channel;
  UINT8           MaxChannels;
  UINT8           byte;
  UINT8           ByteCount;
  UINT8           SkipWait;
  UINT8           byteMax[MAX_CONTROLLER][MAX_CHANNEL];
  UINT8           Margin;
  // Set to 1 after ch has 2 passing points
  UINT16          TwoPass[MAX_CONTROLLER][MAX_CHANNEL];
  // Set to 1 after ch has 2 failing points
  UINT8           TwoFail[MAX_CONTROLLER][MAX_CHANNEL];
  INT8            Delta;
  BOOLEAN         Done;
  BOOLEAN         DimmVrefParam;
  UINT32          value0;
  UINT32          value1;
  UINT32          tmp;
  UINT32          Offset;
  UINT8           chError;
  UINT8           chTmpError;
  UINT64          ErrCount;
  UINT32          ErrCountForBER;
  UINT8           LastPassVref[MAX_CONTROLLER][MAX_CHANNEL];  // Last passing Vref
  UINT8           MaxTested[MAX_CONTROLLER][MAX_CHANNEL];     // Highest Vref Point Tested
  UINT8           MinTested[MAX_CONTROLLER][MAX_CHANNEL];     // Lowest Vref Point Tested
                                              // Log8(Error count) at different Vref Points. 32 bit number that is broken in 4 bytes
                                              // [LastPass+2, LastPass+1, LastPass, LastPass-1]
  UINT32          Errors[MAX_CONTROLLER][MAX_CHANNEL];
  BOOLEAN         PerMc;
  UINT8           McChannel;
  UINT8           Rank;
  BOOLEAN         Ddr4;
  BOOLEAN         Overflow;
  UINT16          ByteMask;
  MC0_CH0_CR_CPGC2_RASTER_REPO_CONFIG_STRUCT Cpgc2RasterRepoCfg;

  Inputs      = &MrcData->Inputs;
  MrcIntData  = (MrcIntOutput *) MrcData->IntOutputs.Internal;
  MrcCall     = Inputs->Call.Func;
  Outputs     = &MrcData->Outputs;
  Debug       = &Outputs->Debug;
  MaxChannels = Outputs->MaxChannels;
  Status      = mrcSuccess;
  ResultType  = GetMarginResultType (param);
  Points2D    = (param / 16) + 1;        // 2 for Fan2 and 3 for Fan3
  McChannel   = 0;
  Ddr4        = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  Rank        = GetRankToStoreResults (MrcData, RankIn);
  // Make sure we cover all DIMM Vref cases
  DimmVrefParam = ((param == WrFan2) || (param == WrFan3) || (param == WrV));   // WrFan not defined

  EvenOddUIErr = MrcIntData->EvenOddUIErr;

  // Every margin parameter is at least per Channel.  So we set this to 0 until we need to enable,
  // per MC margining for future.
  PerMc         = 0;
  ByteCount     = (param == CmdV) ? 1 : Outputs->SdramCount;
  // Run through margin test
  for (sign = 0; sign < 2; sign++) {
    rSign = (INT8) ((2 * sign) - 1);
    //    if (DimmVrefParam)
    //    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+----->rsign: %d \n", rSign);
    MrcCall->MrcSetMem ((UINT8 *) TwoPass, sizeof (TwoPass), 0);
    MrcCall->MrcSetMem ((UINT8 *) TwoFail, sizeof (TwoFail), 0);
    MrcCall->MrcSetMem ((UINT8 *) LastPassVref, sizeof (LastPassVref), 0x7F);  // Start with a huge unsigned number - 128
    // Initialize variables
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        // Set default of all variables
        byteMax[Controller][Channel]      = MaxMargin;
        Errors[Controller][Channel]       = 0;
        MinTested[Controller][Channel]    = 0;
        MaxTested[Controller][Channel]    = 0;
        if (MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, MaxChannels) == 0) {
          TwoPass[Controller][Channel] = 1;
          TwoFail[Controller][Channel] = 1;
          continue;
        }
        // Find MaxMargin for this channel
        if (param == RdT || (param == RdV)) {
          for (byte = 0; byte < Outputs->SdramCount; byte++) {
            byteMax[Controller][Channel] = MrcCalcMaxRxMargin (MrcData, param, Controller, Channel, RankRx, byte, sign, byteMax[Controller][Channel]);
          }
        } else if ((param == CmdV) || DimmVrefParam) {
          byteMax[Controller][Channel] = MrcCalcMaxVrefMargin (MrcData, Controller, Channel, RankRx, 0, param, sign, byteMax[Controller][Channel], FALSE);
        }
        // Scale back variables to normal margins and check saturation
        marginCh[ResultType][Rank][Controller][Channel][0][sign] = marginCh[ResultType][Rank][Controller][Channel][0][sign] / 10;
        if (marginCh[ResultType][Rank][Controller][Channel][0][sign] > byteMax[Controller][Channel]) {
          marginCh[ResultType][Rank][Controller][Channel][0][sign] = byteMax[Controller][Channel];
        }
        // If PerMC, all channels should start with the lowest margin across all the channel
        if (PerMc) {
          if (marginCh[ResultType][Rank][Controller][McChannel][0][sign] > marginCh[ResultType][Rank][Controller][Channel][0][sign]) {
            marginCh[ResultType][Rank][Controller][McChannel][0][sign] = marginCh[ResultType][Rank][Controller][Channel][0][sign];
          }
        }
        MinTested[Controller][Channel] = (UINT8) marginCh[ResultType][Rank][Controller][Channel][0][sign];
        MaxTested[Controller][Channel] = MinTested[Controller][Channel];
        // Setup REUT Error Counters to count errors per channel, all UI
        MrcSetupErrCounterCtl (MrcData, 0, ErrCounterCtlAllLanes, 0);
      } // for Channel
    } // Controller

    // If PerMC, set all channels to use margin associated with mcChannel = 0
    if (PerMc) {
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, MaxChannels) == 0) {
            continue;
          }
          marginCh[ResultType][Rank][Controller][Channel][0][sign] = marginCh[ResultType][Rank][Controller][McChannel][0][sign];
          MinTested[Controller][Channel] = (UINT8) marginCh[ResultType][Rank][Controller][McChannel][0][sign];
          MaxTested[Controller][Channel] = MinTested[Controller][Channel];
        }
      }
    }
    // Search algorithm:
    // If start with a passing point, walk to hit 2 failing points
    //    Return as needed to hit a second passing point
    // If start with a failing point, walk to hit 2 passing points
    //    Return as needed to hit a second failing point
    // Keep testing until all ch/bytes find 2 passes and 2 fails
    Done = FALSE;
    do {
      // Walk through all 2D points
      /** @todo <ICL>: Implement CPGC 2.0 to clear errors
      ReutGlobalCtl.Data = 0;
      ReutGlobalCtl.Bits.Global_Clear_Errors = 1;
      MrcWriteCR (MrcData, REUT_GLOBAL_CTL_REG, ReutGlobalCtl.Data);  // Clear errors
      **/

      chError = 0;
      for (value1 = 0; value1 < Points2D; value1++) {
        // Set Vref level
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if (MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, MaxChannels) == 0) {
              continue;
            }
            Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_CPGC2_RASTER_REPO_CONFIG_REG, MC1_CH0_CR_CPGC2_RASTER_REPO_CONFIG_REG, Controller, MC0_CH1_CR_CPGC2_RASTER_REPO_CONFIG_REG, Channel);
            Cpgc2RasterRepoCfg.Data = MrcReadCR (MrcData, Offset);
            Cpgc2RasterRepoCfg.Bits.RasterRepoClear = 1;
            MrcWriteCR (MrcData, Offset, Cpgc2RasterRepoCfg.Data);
            SkipWait = (McChBitMask >> MC_CH_IDX (Controller, Channel + 1, MaxChannels)); // Skip if there are more channels
            value0 = rSign * marginCh[ResultType][Rank][Controller][Channel][0][sign];
            //          if (DimmVrefParam) {
            //            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "+----->Value0 is %d, Value1 is %d\n", (INT32) value0, value1);
            //            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "+----->marginCh is %d\n", marginCh[ResultType][Rank][Controller][Channel][0][sign]);
            //          }
            for (byte = 0; byte < ByteCount; byte++) {
              Status = ChangeMargin (
                        MrcData,
                        param,
                        value0,
                        value1,
                        0,
                        Controller,
                        Channel,
                        RankIn,
                        byte,
                        0,
                        0,
                       SkipWait
                       );
            }
            if (PerMc) {
              break; // Just update once
            }
          } // Channel
        } // Controller
        // Run Test
        chTmpError = RunIOTest (MrcData, McChBitMask, Outputs->DQPat, (value1 == 0), 0);
        chError |= chTmpError;
        if (param == CmdV && chTmpError > 0) {
          MrcResetSequence (MrcData);
        }
        // check if we have already failed and can stop running
        if (EnBER == 0 && value1 < (UINT32) (Points2D - 1) && chError == McChBitMask) {
          break;
        }
        // Collect results and Update variables for next point to test
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((TwoPass[Controller][Channel] == 1 && TwoFail[Controller][Channel] == 1) ||
                (MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, MaxChannels) == 0)) {
              continue;
            }
            McChannel = (PerMc) ? 0 : Channel;
            // Read Error Count
            ErrCount = 0;
            // Byte = (MAX_SDRAM_IN_DIMM + 1) is used for a different case in the function.
            // If Byte = 10, it means take the entire 64 bits raster repo status.
            // Lp4,Lp5 - 16 lanes so error status will be only on lower 16 bits.
            // ddr5 - 32 lanes so error status will be on 32 bits.
            // ddr4 - 64 lanes so error status will be on 64 bits.
            MrcGetErrCounterStatus (MrcData, Controller, Channel, ((EvenOddUIErr == 0) ? 0 :(MAX_SDRAM_IN_DIMM + 1)),
                                   ((EvenOddUIErr == 0) ? ErrCounterCtlAllLanes : RasterRepoStatus), EvenOddUIErr, &ErrCount, &Overflow);
            // For even and odd UI RMT, error status comes from CPGC Raster Repo which is 64 bits lane error status for even or odd UI errors.
            // LP and DDR5 are fine because ErrStatus will be only 32 bits but for DDR4 error status will be 64 bits. BER calculation wont work for
            // DDR4. @todo ddr4 BER needs to be fixed.BER feature of RMT isnt used because EnBER is OFF.
            ErrCountForBER = (UINT32) ErrCount;
            // follow through how margin is calculated
            Margin  = (UINT8) marginCh[ResultType][Rank][Controller][Channel][0][sign];
            Delta   = (Margin - LastPassVref[Controller][Channel]);

            // Update Pass/Fail Variables:
            if (ErrCount == 0 && Margin == MaxTested[Controller][McChannel]) {
              // Passing while walking up
              if (Delta < 0) {
                // First passing point
                MRC_DEBUG_ASSERT (
                  MinTested[Controller][McChannel] == MaxTested[Controller][McChannel],
                  Debug,
                  "Error: MaxTested < LastPass after first point"
                  );
                LastPassVref[Controller][Channel] = Margin;
              } else if (Delta == 1) {
                // Normal, walk to fail
                Errors[Controller][Channel]       = MrcBitShift (Errors [Controller][Channel], -8 * Delta) & BER_ERROR_MASK;
                LastPassVref[Controller][Channel] = Margin;
                TwoPass[Controller][Channel]      = 1;
              } else if (Delta == 2) {

                // Speckling in response, Consider point as error
                Errors[Controller][Channel]   = MrcBitSwap (Errors [Controller][Channel], MrcLog8 (ErrCountForBER), 24, 8);
                TwoFail[Controller][Channel]  = 1;
              } else {
                MRC_DEBUG_ASSERT (FALSE, Debug, "Error: Tested point twice or Tested >2 above LastPass");
              }
            } else if (ErrCount == 0 && Margin == MinTested[Controller][McChannel]) {
              if (TwoPass[Controller][Channel] == 1) {
                continue; // Skip if this channel is already done
              }

              // Passing while walking down
              if (Delta == -1) {
                Errors[Controller][Channel]  = MrcBitSwap (Errors[Controller][Channel], 0, 0, 8);
                TwoPass[Controller][Channel] = 1;     // found second pass
              } else {
                // 1st passing point
                // Don't shift errors.  Fail points already assumed correct
                LastPassVref[Controller][Channel] = Margin;
                TwoPass[Controller][Channel]      = 0;
              }

            } else if (ErrCount > 0 && Margin == MaxTested[Controller][McChannel]) {
              // Failing while walking up

              MRC_DEBUG_ASSERT (Delta <= 2, Debug, "Error: Tested >2 above LastPass");
              if (Delta < 2) {
                // first failing point
                Errors[Controller][Channel]  = MrcBitSwap (Errors[Controller][Channel], MrcLog8 (ErrCountForBER), 16, 8);
                TwoFail[Controller][Channel] = 0;
              } else if (Delta == 2) {
                // 2nd failing point
                Errors[Controller][Channel]  = MrcBitSwap (Errors[Controller][Channel], MrcLog8 (ErrCountForBER), 24, 8);
                TwoFail[Controller][Channel] = 1;
              }
            } else if (ErrCount > 0 && Margin == MinTested[Controller][McChannel]) {
              // Failing while walking down
              if (LastPassVref[Controller][Channel] < 0xFF && Delta <= 0) {
                // Adjust LastPassVref and Error count to be below this failure point
                Errors[Controller][Channel]       = MrcBitSwap (Errors[Controller][Channel], MrcLog8 (ErrCountForBER), 8 * (Delta + 1), 8);
                Errors[Controller][Channel]       = MrcBitShift (Errors[Controller][Channel], 8 * (1 - Delta));
                LastPassVref[Controller][Channel] = Margin - 1;
              } else {

                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Unexpected case for Mc%u.C%u, delta: %d.\n", Controller, Channel, Delta);
                tmp = ((Errors[Controller][Channel] & 0xFF0000) >> 8) + MrcLog8 (ErrCountForBER);
                Errors[Controller][Channel] = MrcBitSwap (Errors[Controller][Channel], tmp, 16, 16);
              }

              if (MinTested[Controller][McChannel] < MaxTested[Controller][McChannel]) {
                TwoFail[Controller][Channel] = 1;
              }
              if (Delta <= 0) {
                TwoPass[Controller][Channel] = 0;
              }
            } else {
              MRC_DEBUG_ASSERT (FALSE, Debug, "Error: Testing points other than Max/MinTested");
            }
            // Find Max Saturation limit
            if (Interior && MaxTested[Controller][Channel] == Margin) {
              byteMax[Controller][Channel] = Margin;
            }
            // Handle Max Saturation
            if (Margin == byteMax[Controller][Channel]) {
              TwoFail[Controller][Channel] = 1;
            }
            if (ErrCount == 0 && byteMax[Controller][Channel] == LastPassVref[Controller][Channel] && TwoPass[Controller][Channel] == 1) {
              Errors[Controller][Channel] = MrcBitSwap (Errors[Controller][Channel], 0xFFFE, 16, 16);
            }
            // Handle Min Saturation
            if (Margin == 0) {
              TwoPass[Controller][Channel] = 1;
              if (ErrCount > 0) {
                TwoFail[Controller][Channel]      = 1;
                LastPassVref[Controller][Channel] = 0;
                Errors[Controller][Channel]       = MrcBitSwap (Errors[Controller][Channel], (BER_LOG_TARGET << 8) + BER_LOG_TARGET, 16, 16);
              }
            }
            // Decide what to test next for PerMC == FALSE
            if (!PerMc) {
              if (TwoPass[Controller][Channel] == 1) {
                if (TwoFail[Controller][Channel] == 1) {
                  continue;
                }
                //MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"++---->Mc%u.C%u MaxTested before ++:%d\n", Controller, Channel, MaxTested[Controller][Channel]);
                marginCh[ResultType][Rank][Controller][Channel][0][sign] = ++MaxTested[Controller][Channel];
              } else {
                //MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"++---->Mc%u.C%u MinTested before --:%d\n", Controller, Channel, MinTested[Controller][Channel]);
                marginCh[ResultType][Rank][Controller][Channel][0][sign] = --MinTested[Controller][Channel];
              }
            }
          } // Channel
        } // Controller
        // Decide what to test next for PerMC == TRUE
        if (PerMc) {
          for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
            if ((TwoPass[Controller][0] == 1) && (TwoPass[Controller][1] == 1)) {
              // All Channels have 2 passes
              if ((TwoFail[Controller][0] == 1) && (TwoFail[Controller][1] == 1)) {
                // All Channels have 2 fails
                continue;
              }
              //MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"++---->Mc%u.C%u MaxTested before ++:%d\n", Controller, McChannel, MaxTested[Controller][McChannel]);
              marginCh[ResultType][Rank][Controller][McChannel][0][sign] = ++MaxTested[Controller][McChannel];
            } else {
              //MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"++---->Mc%u.C%u MinTested before --:%d\n", Controller, McChannel, MinTested[Controller][McChannel]);
              marginCh[ResultType][Rank][Controller][McChannel][0][sign] = --MinTested[Controller][McChannel];
            }
            for (Channel = 0; Channel < MaxChannels; Channel++) {
              if (MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, MaxChannels) == 0) {
                continue;
              }
              marginCh[ResultType][Rank][Controller][Channel][0][sign] = marginCh[ResultType][Rank][Controller][McChannel][0][sign];
              MinTested[Controller][Channel] = MinTested[Controller][McChannel];
              MaxTested[Controller][Channel] = MaxTested[Controller][McChannel];
            }
          }
        }
      }
      // check if we are done
      Done = TRUE;
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (TwoPass[Controller][Channel] == 0 || TwoFail[Controller][Channel] == 0) {
            Done = FALSE;
            break;
          }
        }
      }
    } while (Done == FALSE);
    // Calculate the effective margin
    // Update marginch with extroploated BER Margin
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, MaxChannels) == 0) {
          continue;
        }
        //MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE,"+----->Mc%u.C%u.E%u marginCh is: %d\n", Controller, Channel, sign, marginCh[ResultType][Rank][Controller][Channel][0][sign]);
        if (EnBER) {
          marginCh[ResultType][Rank][Controller][Channel][0][sign] = (UINT16) interpolateVref (
                                                                                          LastPassVref[Controller][Channel],
                                                                                          (Errors[Controller][Channel] >> 16) & 0xFF,
                                                                                          (Errors[Controller][Channel] >> 24) & 0xFF,
                                                                                          BER_LOG_TARGET,
                                                                                          BERStats
                                                                                          );
          //MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "+----->Mc%u.C%u.E%u BERmarginCh is: %d, Errors = 0x%x\n", Channel, sign, marginCh[ResultType][Rank][Controller][Channel][0][sign], Errors[Controller][Channel]);
        } else {
          marginCh[ResultType][Rank][Controller][Channel][0][sign] = 10 * LastPassVref[Controller][Channel];
          //MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "+----->Mc%u.C%u.E%u marginCh is: %d\n", Controller, Channel, sign, marginCh[ResultType][Rank][Controller][Channel][0][sign]);
        }
      }
    }
  }
  // Clean up after step
  ByteMask = ((param == WrV) && Ddr4) ? 0x1FF : 0;
  Status = ChangeMargin (MrcData, param, 0, 0, 1, 0, 0, 0, ByteMask, 0, 0, 0);
  return Status;
}

/**
  Check whether there is errors at Point RdT/RdV or WrT/WrV

  @param[in]      MrcData     - Include all MRC global data.
  @param[in]      McChBitmask - Bit mask of present MC channels
  @param[in]      RankMask    - Bit mask of Ranks to change margins for
  @param[in]      MarginPoint - Margin Point to test
  @param[in]      ParamType   - MRC_MarginTypes: WrV, WrT, RdT, RdV.

  @retval MrcStatus - mrcSuccess if point successful pass, otherwise returns an error status.
**/
MrcStatus
MrcDataPointTest (
  IN     MrcParameters     *MrcData,
  IN     UINT8             McBitMask,
  IN     UINT8             RankMask,
  IN     MarginCheckPoint  *MarginPoint,
  IN     MRC_MarginTypes   ParamType
)
{
  MrcOutput           *Outputs;
  MrcDebug            *Debug;
  MrcStatus           Status;
  UINT8               McChError;
  INT32               Value;
  UINT64              ErrStatus;
  UINT8               Controller;
  UINT8               Channel;

  Outputs = &MrcData->Outputs;
  Debug = &Outputs->Debug;

  // Check to make sure type is RdT/RdV or WrT/WrV
  if (!(((MarginPoint->VoltageType == RdV) && (MarginPoint->TimingType == RdT)) ||
    ((MarginPoint->VoltageType == WrV) && (MarginPoint->TimingType == WrT)))) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Function MrcDataPointTest, Invalid combination TimingType: %d VoltageType:%d\n", MarginPoint->TimingType, MarginPoint->VoltageType);
    return mrcWrongInputParameter;
  }

  // Change margin before the test
  if ((ParamType == RdV) || (ParamType == WrV)) {
    Value = MarginPoint->VoltageMargin;
  } else {
    Value = MarginPoint->TimingMargin;
  }

  // EnMulticast = 1, byte (mask) = 0x1FF for DDR4 WrV PDA
  ChangeMargin (MrcData, ParamType, Value, 0, 1, 0, 0, RankMask, 0x1FF, 0, 0, 0);

  // Run Test
  McChError = RunIOTest (MrcData, McBitMask, Outputs->DQPat, 1, 0);

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (!MrcControllerExist(MrcData, Controller)) {
      continue;
    }
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (!MrcChannelExist(MrcData, Controller, Channel)) {
        continue;
      }
      MrcGetMiscErrStatus (MrcData, Controller, Channel, ByteGroupErrStatus, &ErrStatus);
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Param: %s, Mc%uCh%u, Result=%xh\n", gMarginTypesStr[ParamType], Controller, Channel, (UINT16)ErrStatus);
    }
  }

  // Set whether it passed/failed
  Status = (McChError > 0) ? mrcFail : mrcSuccess;

  // Clean up margin
  ChangeMargin (MrcData, ParamType, 0, 0, 1, 0, 0, RankMask, 0x1FF, 0, 0, 0);

  return Status;
}

/**
  Check whether there is errors at Point CmdT/CmdV

  @param[in]      MrcData     - Include all MRC global data.
  @param[in]      McChBitMask - Bit mask of present MC channels.
  @param[in]      RankMask    - Bit mask of Ranks to change margins for
  @param[in]      MarginPoint - CMD Margin Point to test
  @param[in]      ParamType   - MRC_MarginTypes: CmdT, CmdV.

  @retval MrcStatus - mrcSuccess if point successful pass, otherwise returns an error status.
**/
MrcStatus
MrcCmdPointTest (
  IN     MrcParameters    *MrcData,
  IN     UINT8            McChBitMask,
  IN     UINT8            RankMask,
  IN     MarginCheckPoint *MarginPoint,
  IN     MRC_MarginTypes  ParamType
)
{
  MrcOutput             *Outputs;
  MrcDebug              *Debug;
  MrcStatus             Status;
  UINT32                Rank;
  UINT8                 Controller;
  UINT8                 Channel;
  UINT8                 MaxChannels;
  UINT8                 McChError;
  UINT8                 SkipWait;
  MrcIntOutput          *IntOutputs;
  MrcIntControllerOut   *IntControllerOut;
  MrcIntCmdTimingOut    *IntCmdTiming;
  BOOLEAN               Lpddr;
  UINT8                 CmdGroup;
  UINT8                 CmdGroupMax;
  UINT64                ErrStatus;

  IntOutputs = (MrcIntOutput *) (MrcData->IntOutputs.Internal);

  Outputs = &MrcData->Outputs;
  Debug = &Outputs->Debug;
  Lpddr = Outputs->Lpddr;
  MaxChannels = Outputs->MaxChannels;
  CmdGroupMax = (Lpddr) ? 1 : MAX_COMMAND_GROUPS;

  // Check to make sure type is CmdT/CmdV
  if ((MarginPoint->VoltageType != CmdV) || (MarginPoint->TimingType != CmdT)) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Function MrcCmdPointTest, Invalid combination TimingType: %d VoltageType:%d\n", MarginPoint->TimingType, MarginPoint->VoltageType);
    return mrcWrongInputParameter;
  }

  MrcBlockTrainResetToggle (MrcData, FALSE);

  // Change CmdV/CmdT before the test
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    IntControllerOut = &IntOutputs->Controller[Controller];
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, MaxChannels) == 0) {
        continue;
      }
      SkipWait = (McChBitMask >> ((Controller * MaxChannels) + (Channel + 1))); // Skip if there are more channels
      if (ParamType == CmdV) {
        // Change CmdV
        ChangeMargin (MrcData, MarginPoint->VoltageType, MarginPoint->VoltageMargin, 0, 0, Controller, Channel, RankMask, 0, 0, 0, SkipWait);
      } else {
        // Change CmdT
        IntCmdTiming = &IntControllerOut->CmdTiming[Channel];
        for (CmdGroup = 0; CmdGroup < CmdGroupMax; CmdGroup++) {
          ShiftPIforCmdTraining (MrcData, Controller, Channel, MrcIterationCmd, MRC_IGNORE_ARG_8, (1 << CmdGroup), (IntCmdTiming->CmdPiCode[CmdGroup] + MarginPoint->TimingMargin), 0);
        }
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if ((1 << Rank) & RankMask) {
            ShiftPIforCmdTraining (MrcData, Controller, Channel, MrcIterationCtl, (1 << Rank), 0, (IntCmdTiming->CtlPiCode[Rank] + MarginPoint->TimingMargin), 0);
          }
        }
      } // CmdT
    }
  }

  // Run CPGC test on both channels
  McChError = RunIOTest (MrcData, McChBitMask, Outputs->DQPat, 1, 0);

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (!MrcControllerExist(MrcData, Controller)) {
      continue;
    }
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (!MrcChannelExist(MrcData, Controller, Channel)) {
        continue;
      }
      MrcGetMiscErrStatus (MrcData, Controller, Channel, ByteGroupErrStatus, &ErrStatus);
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Param: %s, Mc%uCh%u, Result=%xh\n", gMarginTypesStr[ParamType], Controller, Channel, (UINT16)ErrStatus);
    }
  }


  // Set whether it passed/failed
  Status = (McChError > 0) ? mrcFail : mrcSuccess;

  // Restore centered value for CmdT
  if (ParamType == CmdT) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      IntControllerOut = &IntOutputs->Controller[Controller];
      for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
        if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
          IntCmdTiming = &IntControllerOut->CmdTiming[Channel];
          for (CmdGroup = 0; CmdGroup < CmdGroupMax; CmdGroup++) {
            ShiftPIforCmdTraining (MrcData, Controller, Channel, MrcIterationCmd, 0, (1 << CmdGroup), IntCmdTiming->CmdPiCode[CmdGroup], 0);
          }
          for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
            if ((1 << Rank) & RankMask) {
              ShiftPIforCmdTraining (MrcData, Controller, Channel, MrcIterationCtl, (1 << Rank), 0, IntCmdTiming->CtlPiCode[Rank], 0);
            }
          }
        }
      } // Channel
    } // Controller
  } else {
    // Clean up CmdV
    ChangeMargin (MrcData, MarginPoint->VoltageType, 0, 0, 1, 0, 0, RankMask, 0, 0, 0, 0);
  }

  MrcResetSequence (MrcData);

  MrcBlockTrainResetToggle (MrcData, TRUE);

  return Status;
}

/**
  This function shifts a 32 bit int either positive or negative

  @param[in] Value       - Input value to be shifted
  @param[in] ShiftAmount - Number of bits places to be shifted.

  @retval 0 if ShiftAmount exceeds +/- 31.  Otherwise the updated 32 bit value.
**/
UINT32
MrcBitShift (
  IN const UINT32 Value,
  IN const INT8  ShiftAmount
  )
{
  if ((ShiftAmount > 31) || (ShiftAmount < -31)) {
    return 0;
  }

  if (ShiftAmount > 0) {
    return Value << ShiftAmount;
  } else {
    return Value >> (-1 * ShiftAmount);
  }
}

/**
  This function Sign extends OldMSB to NewMSB Bits (Eg: Bit 6 to Bit 7)

  @param[in] CurrentValue - Input value to be shifted
  @param[in] OldMSB       - The original most significant Bit
  @param[in] NewMSB       - The new most significant bit.

  @retval The updated 8 bit value.
**/
UINT16
MrcSE (
  IN UINT16     CurrentValue,
  IN const UINT16 OldMSB,
  IN const UINT16 NewMSB
  )
{
  UINT16 Scratch;

  Scratch = ((MRC_BIT0 << (NewMSB - OldMSB)) - 1) << OldMSB;
  if (CurrentValue >> (OldMSB - 1)) {
    CurrentValue |= Scratch;
  } else {
    CurrentValue &= (~Scratch);
  }

  return CurrentValue;
}

/**
  This function calculates the Log base 2 of the value to a maximum of Bits

  @param[in] Value - Input value

  @retval Returns the log base 2 of input value + 1.
**/
UINT8
MrcLog2 (
  IN const UINT32 Value
  )
{
  UINT8 Log;
  UINT8 Bit;

  // Return 0 if value is negative
  Log = 0;
  if ((Value + 1) != 0) {
    for (Bit = 0; Bit < 32; Bit++) {
      if (Value & (0x1 << Bit)) {
        Log = (Bit + 1);
      }
    }
  }

  return Log;
}

/**
  This function calculates the power of integer numbers.

  @param[in] Value - Input value.
  @param[in] Power - the power to raise the Value to

  @retval Returns (Value ^ Power) * 100
**/
UINT32
MrcPercentPower (
  IN const UINT32 Value,
  IN UINT32    Power
  )
{
  UINT32  Result;

  Result = 100;
  while (Power--) {
    Result *= Value;
    if (Result != Value) { // normalize to percent
      Result /= 100;
    }
  }

  return Result;
}

/**
  This function search for item in a list and return index + 1 or 0 in not found

  @param[in] Param        - Param to search for
  @param[in] ParamList    - list of Params
  @param[in] ParamLen     - Params length
  @param[in] Offset       - list of the corresponded Offsets to work on
  @param[out] Override    - override indicator
  @param[out] LocalOffset - localoffset

  @retval Returns result
**/
UINT8
MrcSearchList (
  IN           UINT8   Param,
  IN     const UINT8   *ParamList,
  IN     const UINT8   ParamLen,
  IN     const INT8    *Offset,
  OUT          BOOLEAN *Override,
  OUT          INT8    *LocalOffset
  )
{
  UINT8 Result = 0;
  UINT8 Idx;

  if ((NULL == ParamList) ||
      (NULL == Offset) ||
      (NULL == Override) ||
      (NULL == LocalOffset)) {
    return 0;
  }

  for (Idx = 0; Idx < ParamLen; Idx++) {
    if (ParamList[Idx] == Param) {
      Result = Idx + 1;
      break;
    }
  }
  if (Result == 0) {
    *Override = FALSE;
    *LocalOffset = 0;
  } else {
    *Override = TRUE;
    *LocalOffset = Offset[Result - 1];
  }
  return Result;
}

/**
  ***** Has Buffer Overflow for 68-71, 544-575, 4352-4607, ... ****
  This function calculates the Log base 8 of the Input parameter using integers

  @param[in] Value - Input value

  @retval Returns 10x the log base 8 of input Value
**/
UINT32
MrcLog8 (
  IN UINT32 Value
  )
{
  static const UINT8 Loglook[18] = { 0, 0, 1, 2, 3, 4, 5, 6, 7, 7, 8, 8, 9, 9, 9, 10, 10, 10 };
  UINT32    Loga;
  UINT32    Rema;

  Loga  = 0;
  Rema  = 2 * Value;
  while (Value > 8) {
    Rema  = Value >> 2;
    Value = Value >> 3;
    Loga += 10;
  };

  return (Loga + Loglook[Rema]); //returns an integer approximation of "log8(a) * 10"
}

/**
  This function Sorts Arr from largest to smallest

  @param[in,out] Arr     - Array to be sorted
  @param[in]     Channel - Channel to sort.
  @param[in]     lenArr  - Length of the array

  @retval Nothing
**/
void
MrcBsortPerChannel (
  IN OUT UINT32   Arr[MAX_CHANNEL][4],
  IN     const UINT8 Channel,
  IN     const UINT8 lenArr
  )
{
  UINT8 i;
  UINT8 j;
  UINT32 temp;

  for (i = 0; i < lenArr - 1; i++) {
    for (j = 0; j < lenArr - (1 + i); j++) {
      if (Arr[Channel][j] < Arr[Channel][j + 1]) {
        temp                = Arr[Channel][j];
        Arr[Channel][j]     = Arr[Channel][j + 1];
        Arr[Channel][j + 1] = temp;
      }
    }
  }

  return;
}

/**
  This function Sorts Arr from largest to smallest

  @param[in,out] Arr    - Array to be sort
  @param[in]     lenArr - Lenght of the array

  @retval Nothing
**/
void
MrcBsort (
  IN OUT UINT32 *const Arr,
  IN     const UINT8 lenArr
  )
{
  UINT8 i;
  UINT8 j;
  UINT32 temp;

  for (i = 0; i < lenArr - 1; i++) {
    for (j = 0; j < lenArr - (1 + i); j++) {
      if (Arr[j] < Arr[j + 1]) {
        temp        = Arr[j];
        Arr[j]      = Arr[j + 1];
        Arr[j + 1]  = temp;
      }
    }
  }

  return;
}

/**
  This function calculates the Natural Log of the Input parameter using integers

  @param[in] Input - 100 times a number to get the Natural log from.
                      Max Input Number is 40,000 (without 100x)

  @retval 100 times the actual result. Accurate within +/- 2
**/
UINT32
MrcNaturalLog (
  UINT32 Input
  )
{
  UINT32 Output;

  Output = 0;
  while (Input > 271) {
    Input = (Input * 1000) / 2718;
    Output += 100;
  }

  Output += ((-16 * Input * Input + 11578 * Input - 978860) / 10000);

  return Output;
}

/**
  This function calculates the number of bits set to 1 in a 32-bit value.

  @param[in] Input - The value to work on.

  @retval The number of bits set to 1 in Input.
**/
UINT8
MrcCountBitsEqOne (
  IN UINT32 Input
  )
{
  UINT8 NumOnes;

  NumOnes = 0;
  while (Input > 0) {
    NumOnes++;
    Input &= (Input - 1);
  }

  return NumOnes;
}

/**
  This function calculates e to the power of the Input parameter using integers.

  @param[in] Input - 100 times a number to elevate e to.

  @retval 100 times the actual result. Accurate within +/- 2.
**/
UINT32
Mrceexp (
  IN UINT32 Input
  )
{
  UINT32 Extra100;
  UINT32 Output;

  Extra100  = 0;
  Output    = 1;
  while (Input > 100) {
    Input -= 100;
    Output = (Output * 2718) / 10;
    if (Extra100) {
      Output /= 100;
    }

    Extra100 = 1;
  }

  Output = ((Output * (8 * Input * Input + 900 * Input + 101000)) / 1000);

  if (Extra100) {
    Output /= 100;
  }

  return Output;
}

/**
  This function writes a 32 bit register.

  @param[in] MrcData - Include all MRC global data.
  @param[in] Offset  - Offset of register from MchBar Base Address.
  @param[in] Value   - Value to write.

  @retval The register value.
**/
UINT32
MrcWriteCrMulticast (
  IN MrcParameters *const MrcData,
  IN const UINT32         Offset,
  IN const UINT32         Value
  )
{
  const MRC_FUNCTION *MrcCall;
  const MrcInput     *Inputs;
  MrcOutput          *Outputs;
  MrcDebug           *Debug;
  UINT32             ProcessedOffset;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  MrcCall = Inputs->Call.Func;
  MrcData->Outputs.MchBarWriteCount++;

  // Translate the input offset for the current CPU type.
  ProcessedOffset = MrcCrOffsetProjAdj (MrcData, Offset);
  MRC_DEBUG_ASSERT (ProcessedOffset != 0xFFFFFFFF, Debug, "Error: Invalid Register Offset 0x%x\n", Offset);
  MrcCall->MrcMmioWrite32 (Inputs->MchBarBaseAddress + ProcessedOffset, Value);
  MRC_DEBUG_ASSERT ((ProcessedOffset % 4) == 0, Debug, "Invalid Offset alignment: 0x%x\n", ProcessedOffset);
#ifdef MRC_DEBUG_PRINT
  if (Debug->PostCode[MRC_POST_CODE_WRITE] == Debug->PostCode[MRC_POST_CODE]) {
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "<mc>%04X M %08X</mc>\n",
      ProcessedOffset,
      Value
      );
  }
#endif // MRC_DEBUG_PRINT
  return (Value);
}

/**
  This function writes a 64 bit register.

  @param[in] MrcData - Include all MRC global data.
  @param[in] Offset  - Offset of register from MchBar Base Address.
  @param[in] Value   - Value to write.

  @retval The register value.
**/
UINT64
MrcWriteCR64 (
  IN MrcParameters *const MrcData,
  IN const UINT32         Offset,
  IN const UINT64         Value
  )
{
  const MRC_FUNCTION *MrcCall;
  const MrcInput     *Inputs;
  MrcOutput          *Outputs;
  MrcDebug           *Debug;
  UINT32             ProcessedOffset;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  MrcCall = Inputs->Call.Func;
  MrcData->Outputs.MchBarWriteCount++;

  // Translate the input offset for the current CPU type.
  ProcessedOffset = MrcCrOffsetProjAdj (MrcData, Offset);
  MRC_DEBUG_ASSERT (ProcessedOffset != 0xFFFFFFFF, Debug, "Error: Invalid Register Offset 0x%x\n", Offset);
  MrcCall->MrcMmioWrite64 (Inputs->MchBarBaseAddress + ProcessedOffset, Value);
  MRC_DEBUG_ASSERT ((ProcessedOffset % 8) == 0, Debug, "Invalid Offset alignment: 0x%x\n", ProcessedOffset);
#ifdef MRC_DEBUG_PRINT
  if (Debug->PostCode[MRC_POST_CODE_WRITE] == Debug->PostCode[MRC_POST_CODE]) {
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "<mc>%04X W %llX</mc>\n",
      ProcessedOffset,
      Value
      );
  }
#endif // MRC_DEBUG_PRINT
  return (Value);
}

/**
  This function writes a 32 bit register.

  @param[in] MrcData - Include all MRC global data.
  @param[in] Offset  - Offset of register from MchBar Base Address.
  @param[in] Value   - Value to write.

  @retval The register value.
**/
UINT32
MrcWriteCR (
  IN MrcParameters *const MrcData,
  IN const UINT32  Offset,
  IN const UINT32  Value
  )
{
  const MRC_FUNCTION *MrcCall;
  const MrcInput     *Inputs;
  MrcOutput          *Outputs;
  MrcDebug           *Debug;
  UINT32             ProcessedOffset;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  MrcCall = Inputs->Call.Func;
  MrcData->Outputs.MchBarWriteCount++;

  // Translate the input offset for the current CPU type.
  ProcessedOffset = MrcCrOffsetProjAdj (MrcData, Offset);
  MRC_DEBUG_ASSERT (ProcessedOffset != 0xFFFFFFFF, Debug, "Error: Invalid Register Offset 0x%x\n", Offset);
  MrcCall->MrcMmioWrite32 (Inputs->MchBarBaseAddress + ProcessedOffset, Value);
  MRC_DEBUG_ASSERT ((ProcessedOffset % 4) == 0, Debug, "Invalid Offset alignment: 0x%x\n", ProcessedOffset);
#ifdef MRC_DEBUG_PRINT
  if (Debug->PostCode[MRC_POST_CODE_WRITE] == Debug->PostCode[MRC_POST_CODE]) {
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "<mc>%04X W %08X</mc>\n",
      ProcessedOffset,
      Value
      );
  }
#endif // MRC_DEBUG_PRINT
  return (Value);
}

/**
  This function writes a 8 bit register.

  @param[in] MrcData - Include all MRC global data.
  @param[in] Offset  - Offset of register from MchBar Base Address.
  @param[in] Value   - The value to write.

  @retval The register value.
**/
UINT8
MrcWriteCR8 (
  IN MrcParameters *const MrcData,
  IN const UINT32  Offset,
  IN const UINT8   Value
  )
{
  const MRC_FUNCTION *MrcCall;
  const MrcInput     *Inputs;
  MrcOutput          *Outputs;
  MrcDebug           *Debug;
  UINT32             ProcessedOffset;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  MrcCall = Inputs->Call.Func;
  MrcData->Outputs.MchBarWriteCount++;

  // Translate the input offset for the current CPU type.
  ProcessedOffset = MrcCrOffsetProjAdj (MrcData, Offset);
  MRC_DEBUG_ASSERT (ProcessedOffset != 0xFFFFFFFF, Debug, "Error: Invalid Register Offset 0x%x\n", Offset);
  MrcCall->MrcMmioWrite8 (MrcData->Inputs.MchBarBaseAddress + ProcessedOffset, Value);
#ifdef MRC_DEBUG_PRINT
  if (Debug->PostCode[MRC_POST_CODE_WRITE] == Debug->PostCode[MRC_POST_CODE]) {
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "<mc>%04X W %02X</mc>\n",
      ProcessedOffset,
      Value
      );
  }
#endif // MRC_DEBUG_PRINT
  return (Value);
}

/**
  This function reads a 64 bit register.

  @param[in] MrcData - Include all MRC global data.
  @param[in] Offset  - Offset of register from MchBar Base Address.

  @retval Value read from the register.
**/
UINT64
MrcReadCR64 (
  IN MrcParameters *const MrcData,
  IN const UINT32  Offset
  )
{
  const MRC_FUNCTION *MrcCall;
  const MrcInput     *Inputs;
  MrcOutput          *Outputs;
  MrcDebug           *Debug;
  UINT64             Value;
  UINT32             ProcessedOffset;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  MrcCall = Inputs->Call.Func;
  MrcData->Outputs.MchBarReadCount++;

  // Translate the input offset for the current CPU type.
  ProcessedOffset = MrcCrOffsetProjAdj (MrcData, Offset);
  MRC_DEBUG_ASSERT (ProcessedOffset != 0xFFFFFFFF, Debug, "Error: Invalid Register Offset 0x%x\n", Offset);
  Value = (MrcCall->MrcMmioRead64 (Inputs->MchBarBaseAddress + ProcessedOffset));
  MRC_DEBUG_ASSERT ((ProcessedOffset % 8) == 0, Debug, "Invalid Offset alignment: 0x%x\n", ProcessedOffset);
#ifdef MRC_DEBUG_PRINT
  if (Debug->PostCode[MRC_POST_CODE_READ] == Debug->PostCode[MRC_POST_CODE]) {
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "<mc>%04X R %llX</mc>\n",
      ProcessedOffset,
      Value
      );
  }
#endif // MRC_DEBUG_PRINT
  return (Value);
}

/**
  This function reads a 32 bit register.

  @param[in] MrcData - Include all MRC global data.
  @param[in] Offset  - Offset of register from MchBar Base Address.

  @retval Value read from the register
**/
UINT32
MrcReadCR (
  IN MrcParameters *const MrcData,
  IN const UINT32  Offset
  )
{
  const MRC_FUNCTION *MrcCall;
  const MrcInput     *Inputs;
  MrcOutput          *Outputs;
  MrcDebug           *Debug;
  UINT32             Value;
  UINT32             ProcessedOffset;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  MrcCall = Inputs->Call.Func;
  MrcData->Outputs.MchBarReadCount++;

  // Translate the input offset for the current CPU type.
  ProcessedOffset = MrcCrOffsetProjAdj (MrcData, Offset);
  MRC_DEBUG_ASSERT (ProcessedOffset != 0xFFFFFFFF, Debug, "Error: Invalid Register Offset 0x%x\n", Offset);
  Value = MrcCall->MrcMmioRead32 (Inputs->MchBarBaseAddress + ProcessedOffset);
  MRC_DEBUG_ASSERT ((ProcessedOffset % 4) == 0, Debug, "Invalid Offset alignment: 0x%x\n", ProcessedOffset);
#ifdef MRC_DEBUG_PRINT
  if (Debug->PostCode[MRC_POST_CODE_READ] == Debug->PostCode[MRC_POST_CODE]) {
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "<mc>%04X R %08X</mc>\n",
      ProcessedOffset,
      Value
      );
  }
#endif // MRC_DEBUG_PRINT
  return (Value);
}

/**
  Wait for at least the given number of nanoseconds.

  @param[in] MrcData  - Include all MRC global data.
  @param[in] DelayNs  - time to wait in [ns], up to 2^32 [ns] = 4.29 seconds

  @retval Nothing
**/
void
MrcWait (
  IN MrcParameters *const MrcData,
  IN UINT32               DelayNs
  )
{
  const MRC_FUNCTION *MrcCall;

  if (DelayNs == 0) {
    MRC_DEBUG_MSG (&MrcData->Outputs.Debug, MSG_LEVEL_NOTE, "%sMrcWait(%dns)\n", gErrString, DelayNs);
    return;
  }

  MrcCall = MrcData->Inputs.Call.Func;
  MrcCall->MrcDelayNs (MrcData, DelayNs);
}

/**
  This function forces an RCOMP.

  @param[in] MrcData - Include all MRC global data.

  @retval mrcSuccess if successful, otherwise returns an error status.
**/
MrcStatus
ForceRcomp (
  IN MrcParameters *const MrcData
  )
{

  const MRC_FUNCTION        *MrcCall;
  MrcIntOutput              *MrcIntData;
  M_COMP_PCU_STRUCT         PcuCrMComp;
  UINT64                    Timeout;
  BOOLEAN                   Flag;
  MrcInput                  *Inputs;

  MrcCall         = MrcData->Inputs.Call.Func;
  MrcIntData      = (MrcIntOutput *) MrcData->IntOutputs.Internal;
  if (MrcIntData->LastCrValue != 1) {
    if (MrcReadCR (MrcData, DDRSCRAM_CR_DDRLASTCR_REG) == 1) {
      MrcIntData->LastCrValue = 1;
    } else {
      return mrcSuccess;
    }
  }
  PcuCrMComp.Data = MrcReadCR (MrcData, M_COMP_PCU_REG);
  PcuCrMComp.Bits.COMP_FORCE = 1;
  MrcWriteCR (MrcData, M_COMP_PCU_REG, PcuCrMComp.Data);
  Inputs          = &MrcData->Inputs;

  if (Inputs->SimicsFlag == 0) {
    Timeout = MrcCall->MrcGetCpuTime () + (MRC_WAIT_TIMEOUT / 10); // 1 seconds timeout
    do {
      PcuCrMComp.Data = MrcReadCR (MrcData, M_COMP_PCU_REG);
      Flag = (PcuCrMComp.Bits.COMP_FORCE == 1);
    } while (Flag && (MrcCall->MrcGetCpuTime () < Timeout));

    if (Flag) {
      MRC_DEBUG_MSG (&MrcData->Outputs.Debug, MSG_LEVEL_ERROR, "%s Rcomp Cycle %s\n",gErrString, gTimeout);
      return mrcFail;
    }
  }
  return mrcSuccess;
}

/**
  This function control's entering and exiting self refresh.

  @param[in]  MrcData - Pointer to MRC global data.
  @param[in]  SelfRef - Boolean selector to enter (1/TRUE) or exit (0/FALSE) Self Refresh.

  @retval MrcStatus - mrcSuccess if we are able to transition to the requested Self Refresh State
                    - mrcFail if we timeout before MC reports we reached the requested Self Refresh state.
**/
MrcStatus
MrcSelfRefreshState (
  IN  MrcParameters *const  MrcData,
  IN  BOOLEAN               SelfRef
  )
{
  MrcDebug  *Debug;
  MrcOutput *Outputs;
  MrcStatus Status;
  INT64     GetSetVal;
  UINT64    Timeout;
  UINT32    Controller;
  UINT32    Offset;
  BOOLEAN   Flag;
  const MRC_FUNCTION      *MrcCall;
  MC0_STALL_DRAIN_STRUCT  StallDrain;


  MrcCall = MrcData->Inputs.Call.Func;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  Status  = mrcSuccess;

  GetSetVal = SelfRef;
  MrcGetSetMc (MrcData, MAX_CONTROLLER, GsmMccEnableSr, WriteNoCache, &GetSetVal);

  Timeout = MrcCall->MrcGetCpuTime () + MRC_WAIT_TIMEOUT; // 10 seconds timeout
  Flag = 0;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    if (MrcControllerExist (MrcData, Controller)) {
      do {
        Offset = OFFSET_CALC_CH (MC0_STALL_DRAIN_REG, MC1_STALL_DRAIN_REG, Controller);
        StallDrain.Data = MrcReadCR (MrcData, Offset);
        // If 1 we didn't get to the state we want
        Flag = (StallDrain.Bits.sr_state != SelfRef);
      } while (Flag && (MrcCall->MrcGetCpuTime ()  < Timeout));
    }
  }

  if (Flag) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "MC failed to %s Self-Refresh\n", (SelfRef == MRC_SR_ENTER) ? "enter" : "exit");
    Status = mrcFail;
  }

  return Status;
}

/**
  This function defines the Command pattern spread per DRAM technology.

  @param[in]  MrcData - Pointer to MRC global data

  @retval UINT8 - Number of bits in the set of the Victim Aggressor pattern.
**/
UINT8
MrcCommandSpread (
  IN  MrcParameters *const  MrcData
  )
{
  UINT8 Spread;

  switch (MrcData->Outputs.DdrType) {
    case MRC_DDR_TYPE_LPDDR5:
      Spread = 7;
      break;

    case MRC_DDR_TYPE_LPDDR4:
      Spread = 6;
      break;

    case MRC_DDR_TYPE_DDR4:
    default:
      Spread = 7;
      break;
  }

  return Spread;
}

/**
  Fill the test engine with the given fixed pattern.
  In Enhanced Channel Mode only entry [0] of each chunk will be used (low 32 bit).

  @param[in] MrcData  - Include all MRC global data.
  @param[in] Pattern  - Array of chunks (64 bit), broken into two 32-bit entries (second dimension).
                        Length (first dimension) can be up to NUM_DPAT_EXTBUF
  @retval Nothing
**/
void
WriteFixedPattern (
  IN MrcParameters *const  MrcData,
  IN UINT32                Pattern[][2]
  )
{
  UINT32    *ExtBufPtr;
  MrcOutput *Outputs;
  UINT32    Offset;
  UINT32    IpCh;
  UINT32    Channel;
  UINT32    Controller;
  UINT32    Index;
  UINT8     McChMask;
  BOOLEAN   Lpddr;

  Outputs   = &MrcData->Outputs;
  McChMask  = Outputs->McChBitMask;
  Lpddr     = Outputs->Lpddr;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if ((MC_CH_MASK_CHECK (McChMask, Controller, Channel, Outputs->MaxChannels) == 0) ||
          (IS_MC_SUB_CH (Lpddr, Channel))) {
        continue;
      }
      IpCh = LP_IP_CH (Lpddr, Channel);
      // Program ExtBuf
      Offset = OFFSET_CALC_MC_CH (
                MC0_BUF0_CPGC_DPAT_EXTBUF_0_REG,
                MC1_BUF0_CPGC_DPAT_EXTBUF_0_REG, Controller,
                MC0_BUF1_CPGC_DPAT_EXTBUF_0_REG, IpCh);
      for (Index = 0; Index < CPGC_20_NUM_DPAT_EXTBUF; Index++) {
        ExtBufPtr = &Pattern[Index / 2][Index % 2];
        MrcWriteCR (MrcData, Offset, *ExtBufPtr);
        //Adjust Offset for next EXTBUF
        Offset += (MC0_BUF0_CPGC_DPAT_EXTBUF_1_REG - MC0_BUF0_CPGC_DPAT_EXTBUF_0_REG);
      }
    }
  }
  return;
}

/**
  This routine programs the CPGC pattern generator using a VA pattern
  This routine performs the following steps:
  Step 0: Iterate through all CPGC DPAT External Buffers
  Step 1: Use the vmask and amask parameters to determine victim and agressor bytes
  Step 2: Create a compressed vector for a given 32 byte cacheline
          Victim bytes have a value of AA, and Aggressor bytes have a value of CC
  Step 3: Program the values into the Pattern Generator

  @param[in] MrcData     - Include all MRC global data.
  @param[in] McChBitMask - Memory Controller Channel Bit mask for which test should be setup for.
  @param[in] vmask       - 32 bit victim mask.  1 indicates this bit should use LFSR0
  @param[in] amask       - 32 bit aggressor mask. 0/1 indicates this bit should use LFSR1/2

  @retval Nothing
**/
void
WriteVAPattern (
  IN MrcParameters *const MrcData,
  IN UINT8                McChBitMask,
  IN UINT32               vmask,
  IN UINT32               amask
  )
{
  static const UINT32 VaPatVector[4] = { 0xAAAAAAAA, 0xC0C0C0C0, 0xCCCCCCCC, 0x33333333 };
  MrcOutput          *Outputs;
  MrcDdrType         DdrType;
  UINT32             Bit;
  UINT32             Vic;
  UINT32             Agg2;
  UINT32             BitMask;
  UINT32             Index;
  UINT32             Offset;
  UINT32             IpCh;
  UINT32             Channel;
  UINT32             Controller;
  BOOLEAN            Lpddr;

  Outputs = &MrcData->Outputs;
  Lpddr   = Outputs->Lpddr;
  DdrType = Outputs->DdrType;

  // AA = Victim (LFSR0), 0C = Agg1(LFSR1), 0xCC = Agg2 (LFSR2), 0x33 = Agg3 (LFSR3 - Temporarily used for LP5)
  for (Bit = 0; Bit < CPGC_20_NUM_DPAT_EXTBUF; Bit++) {
    BitMask = MRC_BIT0 << Bit;
    Vic = (vmask & BitMask);
    Agg2 = (amask & BitMask);
    // Select the vector for this lane
    if (Vic && Agg2) {
      Index = 1;
    } else if (Vic && !Agg2) {
      Index = 0;
    } else if (!Vic && !Agg2) {
      Index = 3;
    } else {
      // Temporary patch for Lp5
      if (DdrType == MRC_DDR_TYPE_LPDDR5) {
        Index = 3;
      } else {
        Index = 2;
      }
    }
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
        // Program ExtBuf
        if ((MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, Outputs->MaxChannels) == 0) ||
          (IS_MC_SUB_CH (Lpddr, Channel))) {
          continue;
        }
        IpCh = LP_IP_CH (Outputs->Lpddr, Channel);
        Offset = OFFSET_CALC3 (
          MC0_BUF0_CPGC_DPAT_EXTBUF_0_REG,
          MC1_BUF0_CPGC_DPAT_EXTBUF_0_REG, Controller,
          MC0_BUF1_CPGC_DPAT_EXTBUF_0_REG, IpCh,
          MC0_BUF0_CPGC_DPAT_EXTBUF_1_REG, Bit);
        MrcWriteCR (MrcData, Offset, VaPatVector[Index]);
      }
    }
  }
}

/**
  Write VA pattern in CADB buffer.

  Note1: CKE, ODT and CS are not used in functional mode and are ignored.

  @param[in] MrcData      - Include all MRC global data.
  @param[in] McChBitMask  - Memory Controller Channel Bit mask for which test should be setup for.
  @param[in] VictimSpread - Separation of the Victim Bit.
  @param[in] VictimBit    - The Bit to be the Victim.

  @retval mrcSuccess if successful, otherwise returns an error status.
**/
MrcStatus
SetupCadbVaPat (
  IN MrcParameters *const MrcData,
  IN UINT8                McChBitMask,
  IN const UINT8          VictimSpread,
  IN const UINT8          VictimBit
  )
{
  const MRC_FUNCTION  *MrcCall;
  UINT8               Row;
  UINT8               bit;
  UINT8               CadbBits;
  UINT8               lfsr0;
  UINT8               lfsr1;
  UINT8               Lfsr;
  UINT8               Fine;
  UINT8               Cke[2];
  UINT8               Cs[2];
  UINT8               Odt;
  MRC_CA_MAP_TYPE     CadbPat;
  UINT64_STRUCT       CadbPatEncoded[CADB_20_MAX_CHUNKS];
  UINT32              CaPattern[CADB_20_MAX_CHUNKS];
  BOOLEAN             Ddr4;
  BOOLEAN             Lpddr4;
  BOOLEAN             IsVictim;
  Ddr4   = (MrcData->Outputs.DdrType == MRC_DDR_TYPE_DDR4);
  Lpddr4 = (MrcData->Outputs.DdrType == MRC_DDR_TYPE_LPDDR4);
/**
  we need to excercise all bits as victims on each CCC group, only one must be selected at a time per CCC group
 for DDR4 CCC groups are mapped as follows:

  VB  |---------------CCC0/4-------------------|--------------CCC1/5-------------|-------------CCC2/6-------------|------------CCC3/7-----------|
       ma3   ma1   ma4   ma7   ma8   ma6   ma5   ma13   ma16   ma14   ma15   ba1   ma9   ma12   actn   ma11   bg1   bg0   ba0   ma10   ma0   ma2
  0     V     a     a     a     a     a     a     V      a      a      a      a     V     a       a     a      a     a     V     a      a     a
  1     a     V     a     a     a     a     a     a      V      a      a      a     a     V       a     a      a     a     a     V      a     a
  2     a     a     V     a     a     a     a     a      a      V      a      a     a     a       V     a      a     a     a     a      V     a
  3     a     a     a     V     a     a     a     a      a      a      V      a     a     a       a     V      a     a     a     a      a     V
  4     a     a     a     a     V     a     a     a      a      a      a      V     a     a       a     a      V     a     a     a      a     a
  5     a     a     a     a     a     V     a     a      a      a      a      a     a     a       a     a      a     V     a     a      a     a
  6     a     a     a     a     a     a     V     a      a      a      a      a     a     a       a     a      a     a     a     a      a     a
  VB = Victim Bit Offset
  V  = Victim
  a  = agressor

  the CA mapping to CADB buffer bits must look like this for each of the Victim Bits
  VB
      actn   bg1   bg0   ba1   ba0         ma16   ma15   ma14   ma13   ma12   ma11   ma10   ma9   ma8   ma7   ma6   ma5   ma4   ma3   ma2   ma1   ma0
  0    a      a     a     a     V    a      a      a      a      V      a      a      a     V     a     a     a     a     a     V     a     a     a   [0x00042208]
  1    a      a     a     a     a    a      V      a      a      a      V      a      V     a     a     a     a     a     a     a     a     V     a   [0x00011402]
  2    V      a     a     a     a    a      a      a      V      a      a      a      a     a     a     a     a     a     V     a     a     a     V   [0x00404011]
  3    a      a     a     a     a    a      a      V      a      a      a      V      a     a     a     V     a     a     a     a     V     a     a   [0x00008884]
  4    a      V     a     V     a    a      a      a      a      a      a      a      a     a     V     a     a     a     a     a     a     a     a   [0x00280100]
  5    a      a     V     a     a    a      a      a      a      a      a      a      a     a     a     a     V     a     a     a     a     a     a   [0x00100040]
  6    a      a     a     a     a    a      a      a      a      a      a      a      a     a     a     a     a     V     a     a     a     a     a   [0x00000020]
   CA[22]   [21]   [20]  [19]  [18] [17]   [16]  [15]   [14]   [13]   [12]   [11]   [10]   [9]   [8]   [7]   [6]   [5]   [4]   [3]   [2]   [1]   [0]
**/
  UINT8   Ddr4CccVictimBitMapMax;
  UINT32  Ddr4CccVictimBitMap [] =  {0x00042208, // Victim Bit 0
                                     0x00011402, // Victim Bit 1
                                     0x00404011, // Victim Bit 2
                                     0x00008884, // Victim Bit 3
                                     0x00280100, // Victim Bit 4
                                     0x00100040, // Victim Bit 5
                                     0x00000020  // Victim Bit 6
                                    };

  Ddr4CccVictimBitMapMax = sizeof(Ddr4CccVictimBitMap) / sizeof(Ddr4CccVictimBitMap[0]);
  MrcCall     = MrcData->Inputs.Call.Func;
  Odt         = 0;
  MrcCall->MrcSetMem ((UINT8 *) Cke, sizeof (Cke), 0);
  MrcCall->MrcSetMem ((UINT8 *) Cs, sizeof (Cs), 0);
  MrcCall->MrcSetMem ((UINT8 *) CaPattern, sizeof (CaPattern), 0);
  MrcCall->MrcSetMem ((UINT8 *) CadbPatEncoded, sizeof (CadbPatEncoded), 0);

  if (Ddr4) {
    CadbBits = 23;  // CA[22:0]
  } else {
    // LPDDR4  or LPDDR5
    // ca[0:5] -  ca[0:6]
    CadbBits = (Lpddr4) ? 6: 7;
  }

  for (Row = 0; Row < CADB_20_MAX_CHUNKS; Row++) {
    lfsr0 = (Row & 0x1);         // 0, 1, 0, 1, 0, 1, 0, 1 for r = 0,1, ..., 7
    lfsr1 = ((Row >> 1) & 0x1);  // 0, 0, 1, 1, 0, 0, 1, 1 for r = 0,1, ..., 7
    //
    // Assign Victim/Aggressor Bits
    //
    for (bit = 0; bit < CadbBits; bit++) {

      // For DDR4 use victim bit map
      if ((Ddr4) && (VictimBit < Ddr4CccVictimBitMapMax)) {
        IsVictim = 1 & (Ddr4CccVictimBitMap[VictimBit] >> bit);
      } else {
        Fine = bit % VictimSpread;
        IsVictim = (Fine == VictimBit);
      }

      if (IsVictim) {
        Lfsr = lfsr0;
      } else {
        Lfsr = lfsr1;
      }
      CaPattern[Row] |= Lfsr << bit;
    }
  }

  for (Row = 0; Row < CADB_20_MAX_CHUNKS; Row++) {
    CadbPat.Data32 = CaPattern[Row];
    // Translate generic pattern to CADB definition
    CpgcConvertDdrToCadb (MrcData, &CadbPat, Cke, Cs, Odt, &CadbPatEncoded[Row]);
  }

  // Write the CADB Patterns
  MrcSetCadbPgPattern (MrcData, McChBitMask, CadbPatEncoded, CADB_20_MAX_CHUNKS, 0);

  return mrcSuccess;
}

/**
  Programs all the key registers to define a CPGC test as per input mask and Outputs->McChBitMask.
  McChBitMask is initialized in MrcPretraining based on population, and used throughout internal CPGC structure.
  Modify McChBitMask to specify which MC/CH to program

  @param[in] MrcData     - Include all MRC global data.
  @param[in] McChBitMask - Memory Controller Channel Bit mask for which test should be setup for.
  @param[in] CmdPat      - [0: PatWrRd (Standard Write/Read Loopback),
                            1: PatWr (Write Only),
                            2: PatRd (Read Only),
                            3: PatRdWrTA (ReadWrite Turnarounds),
                            4: PatWrRdTA (WriteRead Turnarounds),
                            5: PatODTTA (ODT Turnaround]
  @param[in] NumCL       - Number of Cache lines
  @param[in] LC          - Loop Count exponent
  @param[in] CPGCAddress - Structure that stores address related settings
  @param[in] SOE         - [0: Never Stop, 1: Stop on Any Lane, 2: Stop on All Byte, 3: Stop on All Lane]
  @param[in] PatCtlPtr   - Structure that stores start, Stop, IncRate and Dqpat for pattern.
  @param[in] EnCADB      - Enable test to write random deselect packages on bus to create xtalk/isi
  @param[in] EnCKE       - Enable CKE power down by adding 64
  @param[in] SubSeqWait  - # of Dclks to stall at the end of a sub-sequence

  @retval Nothing
**/
void
SetupIOTest (
  IN MrcParameters *const         MrcData,
  IN const UINT8                  McChBitMask,
  IN const UINT8                  CmdPat,
  IN const UINT32                 NumCL,
  IN const UINT8                  LC,
  IN const Cpgc20Address *const   CPGCAddress,
  IN const MRC_TEST_STOP_TYPE     SOE,
  IN MRC_PATTERN_CTL *const       PatCtlPtr,
  IN const UINT8                  EnCADB,
  IN const UINT8                  EnCKE,
  IN UINT16                       SubSeqWait
  )
{
  static const UINT32 CadbLfsrSeeds[MRC_NUM_MUX_SEEDS]  = {0x096EA1, 0xCABEEF, 0x53DEAD};
  static const UINT32 DataLfsrSeeds[MRC_NUM_MUX_SEEDS]  = {0xA10CA1, 0xEF0D08, 0xAD0A1E};
  static const UINT32 DataStaticSeeds[MRC_NUM_MUX_SEEDS] = {0xAAAAAAAA, 0xCCCCCCCC, 0xF0F0F0F0};
  MrcOutput         *Outputs;
  MrcControllerOut  *ControllerOut;
  MrcChannelOut     *ChannelOut;
  MrcDebug          *Debug;
  MrcIntOutput      *IntOutputs;
  MrcZqType         ZqType;
  UINT32            Offset;
  UINT32            ChunkMask;
  UINT16            Wait;
  UINT8             ShiftLeftBy;
  UINT32            LoopCount;
  UINT32            Burst;
  UINT8             Index;
  UINT8             Controller;
  UINT8             Channel;
  UINT8             CurMcChMask;
  UINT8             LaneRotateRate;
  UINT8             ValidMask;
  BOOLEAN           Lpddr4;
  BOOLEAN           Ddr4;
  BOOLEAN           Ddr5;
  MRC_PG_LFSR_TYPE                                      LFSRPoly;
  MC0_CH0_CR_CADB_CFG_STRUCT                            CadbConfig;
  MC0_CH0_CR_PM_PDWN_CONFIG_STRUCT                      PmPdwnConfig;
  MC0_REQ0_CR_CPGC2_COMMAND_INSTRUCTION_0_STRUCT        Cpgc2CmdInstruction[6]; // 6 instructions defined in this function
  MC0_REQ0_CR_CPGC2_ALGORITHM_INSTRUCTION_0_STRUCT      Cpgc2AlgoInstructionWr;
  MC0_REQ0_CR_CPGC2_ALGORITHM_INSTRUCTION_0_STRUCT      Cpgc2AlgoInstructionRd;
  MC0_REQ0_CR_CPGC2_ALGORITHM_INSTRUCTION_0_STRUCT      Cpgc2AlgoInstructionRdWr;
  MC0_REQ0_CR_CPGC2_ALGORITHM_INSTRUCTION_0_STRUCT      Cpgc2AlgoInstructionWrRd;
  MC0_REQ0_CR_CPGC2_ALGORITHM_INSTRUCTION_0_STRUCT      AlgoInstruct[CPGC20_MAX_ALGORITHM_INSTRUCTION];
  MC0_REQ0_CR_CPGC2_ALGORITHM_INSTRUCTION_CTRL_0_STRUCT AlgoInstructControl;
  MC0_REQ0_CR_CPGC2_ALGORITHM_WAIT_EVENT_CONTROL_STRUCT AlgoWaitEventControl;
  MC0_REQ0_CR_CPGC2_DATA_INSTRUCTION_0_STRUCT           DataInstruct[CPGC20_MAX_DATA_INSTRUCTION];

  Outputs       = &MrcData->Outputs;
  Debug         = &Outputs->Debug;
  IntOutputs    = (MrcIntOutput *) MrcData->IntOutputs.Internal;
  Lpddr4        = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR4);
  Ddr4          = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  Ddr5          = (Outputs->DdrType == MRC_DDR_TYPE_DDR5);
  Burst         = MAX (NumCL, 1);
  ShiftLeftBy   = MIN (LC, 31);
  CurMcChMask   = 0;

  // LC defines the number of Cacheline Transactions for the test: 2^LC.
  LoopCount = (1 << ShiftLeftBy);

  // Check for the cases where this MUST be 1: When we manually walk through SUBSEQ ODT and TAWR
  if ((CmdPat == PatWrRdTA) || (CmdPat == PatODTTA)) {
    //CPGC2.1 change needed? to increase Loopcount for PatWrRdTA
    LoopCount = 1;
  }
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      CurMcChMask |= ((1 << Channel) << (Controller * Outputs->MaxChannels));
      if (EnCKE && ((CurMcChMask & McChBitMask) == 0)) {
        // @todo: Need to check that PDWN is programmed already.
        Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_PM_PDWN_CONFIG_REG, MC1_CH0_CR_PM_PDWN_CONFIG_REG, Controller, MC0_CH1_CR_PM_PDWN_CONFIG_REG, Channel);
        PmPdwnConfig.Data = MrcReadCR (MrcData, Offset);
        Wait = (UINT16) (PmPdwnConfig.Bits.PDWN_idle_counter + 16); // Adding extra DCKs, 16,  to make sure we make it to power down.
        if (Wait > SubSeqWait) {
          SubSeqWait = Wait;
        }
      }
    }
  }
  //###########################################################
  // Program CADB Pattern Controls.  PGs are selected for CADB.
  //###########################################################

  // Pattern is programmed in RunIoTest
  CadbConfig.Data = 0;
  CadbConfig.Bits.CADB_MODE = EnCADB ? Cadb20ModeTriggerDeselect : 0;
  CadbConfig.Bits.LANE_DESELECT_EN = 6;                                 // Drive CADB deselects on CA/Parity, but not on CS
  CadbConfig.Bits.CMD_DESELECT_START = 0xF;                             // Start driving deselects on RD/WR/ACT/PRE; keep CMD_DESELECT_STOP = 0
  CadbConfig.Bits.INITIAL_DSEL_EN = 1;
  CadbConfig.Bits.INITIAL_DSEL_SSEQ_EN = 1;
  CadbConfig.Bits.CADB_TO_CPGC_BIND = EnCADB ? 1 : 0;
  CurMcChMask = 0;
  // Per channel settings
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerOut = &Outputs->Controller[Controller];
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (MrcChannelExist (MrcData, Controller, Channel)) {
        CurMcChMask |= ((1 << Channel) << (Controller * Outputs->MaxChannels));
        if (((CurMcChMask & McChBitMask) == 0)) {
          continue;
        }
        ChannelOut = &ControllerOut->Channel[Channel];
        if (Ddr4) {
          if ((ChannelOut->Timing[MrcData->Inputs.MemoryProfile].NMode == 2) || Outputs->Gear2) {
            CadbConfig.Bits.CADB_DSEL_THROTTLE_MODE = 2;
            CadbConfig.Bits.CADB_SEL_THROTTLE_MODE  = 2;
          }
        }
      } // MrcChannelExist
    } // Channel
  } // Controller
  Cadb20ConfigRegWrite (MrcData, CadbConfig);

  if (EnCADB) {
    // Setup CADB in terms of LFSR selects, LFSR seeds, LMN constants and overall control
    Cadb20UniseqCfg (MrcData, MrcPgMuxLfsr, MrcLfsr8);
    // Write the LFSR seeds
    MrcInitCadbPgMux (MrcData, CadbLfsrSeeds, 0, MRC_NUM_MUX_SEEDS);
    Cpgc20AddressSetupCmdStress (MrcData);
  }

  //###########################################################
  // Program Data Pattern Controls.  PGs are selected for Data
  //###########################################################

  Cpgc20BasicMemTest (MrcData, Burst, LoopCount, 1);
  // @todo: Add enable call for ECC PG source, and ECC PG enable.

  // Write the LFSR seeds
  if (PatCtlPtr->DQPat == StaticPattern) {
    MrcInitCpgcPgMux (MrcData, DataStaticSeeds, 0, MRC_NUM_MUX_SEEDS);
    LaneRotateRate = 0;
  } else if (PatCtlPtr->DQPat == GaloisMprVa) {
    MrcInitCpgcPgMux (MrcData, DataGaloisSeeds, 0, MRC_NUM_MUX_SEEDS);
    LaneRotateRate = 0;
  } else {
    MrcInitCpgcPgMux (MrcData, DataLfsrSeeds, 0, MRC_NUM_MUX_SEEDS);
    LaneRotateRate = 2;
  }

  // Set LFSR Polynomial
  if (PatCtlPtr->DQPat == GaloisMprVa) {
    LFSRPoly = 0; // When in GaloisMprVa mode, LFSR Polynomial won't be used.
  } else {
    LFSRPoly = MrcLfsr16;
  }

  // Setup CPGC in terms of LFSR selects, LFSR seeds, LMN constants and overall control
  MrcInitUnisequencer (MrcData, LFSRPoly, PatCtlPtr, 0, MRC_NUM_MUX_SEEDS);
  //@todo should LSFR Poly match previous code or documentation?
  Cpgc20LfsrCfg (MrcData, CmdPat, LaneRotateRate);

        // Setup LMN phases
        // @todo <ICL> convert to CPGC 2.0
//      ReutPgPatMuxLmn.Data                         = 0;
//      ReutPgPatMuxLmn.Bits.N_counter               = 10;
//      ReutPgPatMuxLmn.Bits.M_counter               = 1;
//      ReutPgPatMuxLmn.Bits.L_counter               = 1;
//      ReutPgPatMuxLmn.Bits.Enable_Sweep_Frequency  = 1;
//      Offset = REUT_PG_PAT_CL_MUX_LMN_REG;
//      MrcWriteCR (MrcData, Offset, ReutPgPatMuxLmn.Data);

        //###########################################################
        // Program Sequence
        //###########################################################


//     @todo <ICL> convert to CPGC 2.0
//      Offset = REUT_CH_SEQ_CTL_0_REG +
//        ((REUT_CH_SEQ_CTL_1_REG - REUT_CH_SEQ_CTL_0_REG) * Channel);
//      MrcWriteCR (MrcData, Offset, REUT_CH_SEQ_CTL_0_Local_Clear_Errors_MSK);

  //###########################################################
  // Program Command Instuctions @todo set this up in GetSet cached and then flushed
  //###########################################################
  // Write CMD [0]
   Cpgc2CmdInstruction[0].Data          = 0;
   Cpgc2CmdInstruction[0].Bits.WriteCmd = 1;
   Cpgc2CmdInstruction[0].Bits.Address_Decode_or_PRBS_En = EnCADB;
   Cpgc2CmdInstruction[0].Bits.Last     = 1;

   // Read CMD [1]
   Cpgc2CmdInstruction[1].Data          = 0;
   Cpgc2CmdInstruction[1].Bits.Address_Decode_or_PRBS_En = EnCADB;
   Cpgc2CmdInstruction[1].Bits.Last     = 1;

   // Read-Write CMD [2-3]
   Cpgc2CmdInstruction[2].Data          = 0;
   Cpgc2CmdInstruction[3].Data          = Cpgc2CmdInstruction[0].Data;

  // Write-Read CMD [4-5]
  Cpgc2CmdInstruction[4].Data          = 0;
  Cpgc2CmdInstruction[4].Bits.WriteCmd = 1;
  Cpgc2CmdInstruction[5].Data          = Cpgc2CmdInstruction[1].Data;

  Cpgc20CmdInstructWrite (MrcData, &Cpgc2CmdInstruction[0], ARRAY_COUNT (Cpgc2CmdInstruction));
  //###########################################################
  // Program Algorithm Instructions (pointing to the Command Instructions above)
  //###########################################################
  // Write Algo
  Cpgc2AlgoInstructionWr.Data = 0;
  Cpgc2AlgoInstructionWr.Bits.Command_Start_Pointer = 0;

  // Read Algo
  Cpgc2AlgoInstructionRd.Data = 0;
  Cpgc2AlgoInstructionRd.Bits.Command_Start_Pointer = 1;

  // Read-Write Algo
  Cpgc2AlgoInstructionRdWr.Data = 0;
  Cpgc2AlgoInstructionRdWr.Bits.Command_Start_Pointer = 2;

  // Write-Read Algo
  Cpgc2AlgoInstructionWrRd.Data = 0;
  Cpgc2AlgoInstructionWrRd.Bits.Command_Start_Pointer = 4;

  //###########################################################
  // Program Sequence of Algorithm Instructions based on CmdPat
  //###########################################################
  switch (CmdPat) {
    case PatWrRdTA:
      AlgoInstruct[0].Data = Cpgc2AlgoInstructionWr.Data;        // Write CMD All data
      for (Index = 1; Index <= 6; Index++) {
        AlgoInstruct[Index].Data = Cpgc2AlgoInstructionRdWr.Data;// Read-Write CMD
      }
      AlgoInstruct[7].Data = Cpgc2AlgoInstructionRd.Data;        // Read CMD
      AlgoInstruct[7].Bits.Last = 1;
      ValidMask = 0xFF;
      break;

    case PatRdWrTA:
      AlgoInstruct[0].Data = Cpgc2AlgoInstructionWrRd.Data;      // Write-Read CMD
      AlgoInstruct[0].Bits.Last = 1;
      ValidMask = 0x01;
      break;

    case PatODTTA:
      AlgoInstruct[0].Data = Cpgc2AlgoInstructionWr.Data;        // Write CMD
      AlgoInstruct[1].Data = Cpgc2AlgoInstructionRdWr.Data;      // Read-Write CMD
      AlgoInstruct[2].Data = Cpgc2AlgoInstructionRd.Data;        // Read CMD
      AlgoInstruct[3].Data = Cpgc2AlgoInstructionWrRd.Data;      // Write-Read CMD
      AlgoInstruct[3].Bits.Last = 1;
      ValidMask = 0x0F;
      break;

    case PatWrRd:
      AlgoInstruct[0].Data = Cpgc2AlgoInstructionWr.Data;        // Write CMD
      AlgoInstruct[1].Data = Cpgc2AlgoInstructionRd.Data;        // Read CMD
      AlgoInstruct[1].Bits.Last = 1;
      ValidMask = 0x03;
      break;

    case PatWr:
    case PatWrScrub:
      AlgoInstruct[0].Data = Cpgc2AlgoInstructionWr.Data;        // Write CMD
      AlgoInstruct[0].Bits.Last = 1;
      ValidMask = 0x01;
      break;

    case PatRd:
      AlgoInstruct[0].Data = Cpgc2AlgoInstructionRd.Data;        // Read CMD
      AlgoInstruct[0].Bits.Last = 1;
      ValidMask = 0x01;
      break;

    case PatRdEndless:
      // Used in endless tests like in HW-based ReadMPR
      for (Index = 0; Index < CPGC20_MAX_ALGORITHM_INSTRUCTION; Index++) {
        AlgoInstruct[Index].Data = Cpgc2AlgoInstructionRd.Data;  // Read CMD, and no Last = endless test, no data rotation
      }
      ValidMask = 0xFF;
      break;

    case PatWrRdEndless:
      for (Index = 0; Index < CPGC20_MAX_ALGORITHM_INSTRUCTION; Index += 2) {
        AlgoInstruct[Index].Data = Cpgc2AlgoInstructionWr.Data;        // Write CMD
        AlgoInstruct[Index + 1].Data = Cpgc2AlgoInstructionRd.Data;    // Read CMD
      }
      ValidMask = 0xFF;
      break;

    case PatWrEndless:
      // Used in endless tests like in VccDll Post Training refinement
      for (Index = 0; Index < CPGC20_MAX_ALGORITHM_INSTRUCTION; Index++) {
        AlgoInstruct[Index].Data = Cpgc2AlgoInstructionWr.Data;  // Wr CMD, and no Last = endless test, no data rotation
      }
      ValidMask = 0xFF;
      break;

    default:
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "SetupIOTest: Unknown value for Pattern\n");
      ValidMask = 0x00;
      break;
  }

  // Program Write Data Buffer Related Entries.
  // Assumes the PG has already been selected above for Data PG's.
  MrcProgramDataPatternRotation (MrcData, PatCtlPtr);

  AlgoInstructControl.Data = 0;
  AlgoInstructControl.Bits.Deselect_On = EnCADB;

  AlgoWaitEventControl.Data = 0;
  if (SubSeqWait != 0) {
    AlgoInstructControl.Bits.Wait_Count_Start = 1;
    AlgoInstructControl.Bits.Wait_Count_Clear = 1;
    AlgoWaitEventControl.Bits.Wait_Clock_Frequency = CPGC20_NATIVE_DUNIT_FREQ;
    AlgoWaitEventControl.Bits.Wait_Time = SubSeqWait;
  }
  Cpgc20AlgoInstructWrite (MrcData, &AlgoInstruct[0], AlgoInstructControl, AlgoWaitEventControl, ValidMask);

  DataInstruct[0].Data = 0;
  DataInstruct[0].Bits.Last = 1;
  DataInstruct[1].Data = DataInstruct[0].Data;
  DataInstruct[2].Data = DataInstruct[0].Data;
  DataInstruct[3].Data = DataInstruct[0].Data;

  Cpgc20DataInstructWrite (MrcData, &DataInstruct[0], 0x1);

  //###########################################################
  // Program Cpgc Address
  //###########################################################
  Cpgc20AddressSetup (
    MrcData,
    CPGCAddress->AddrIncOrder,
    CPGCAddress->AddrDirection,
    CPGCAddress->LastValidAddr,
    CPGCAddress->RowStart,
    CPGCAddress->ColStart,
    CPGCAddress->RowSizeBits,
    CPGCAddress->ColSizeBits,
    CPGCAddress->BankSize,
    EnCADB
    );

  //###########################################################
  // Program Error Checking
  //###########################################################

  // Enable selective_error_enable_chunk and selective_error_enable_cacheline, mask later
  // the bits we don't want to check.
  // If we are LPDDR, then we have a burst length of 16 instead of 8.
  ChunkMask = (Ddr4) ? 0xFF : (Ddr5) ? 0x0000FFFF: 0xFFFFFFFF;
  MrcSetupTestErrCtl (MrcData, SOE, 1);
  MrcSetChunkAndClErrMsk (MrcData, 0xFF, ChunkMask);
  // Store the test mode in the internal cache for other functions.
  IntOutputs->TestStopMode = SOE;
  // Setup Data and ECC Errors
  MrcSetDataAndEccErrMsk (MrcData, 0xFFFFFFFFFFFFFFFFULL, 0xFF);

  // Always do a ZQ Short before the beginning of a test
  if (Lpddr4 || Ddr5) {
    ZqType  = MRC_ZQ_CAL;
  } else if (Ddr4) {
    ZqType  = MRC_ZQ_LONG;
  } else {
    ZqType  = MRC_ZQ_SHORT;
  }

  if (!IntOutputs->SkipZq) {
    MrcIssueZQ (MrcData, ZqType);
  }

  return;
}

/**
  This function sets up a test with CADB for the given channel mask and per Outputs->McChBitMask.
  McChBitMask is initialized in MrcPretraining based on population, and used throughout internal CPGC structure.
  Modify McChBitMask to specify which MC/CH to program

  @param[in,out] MrcData     - Pointer to MRC global data.
  @param[in]     McChBitMask - Memory Controller Channel Bit mask for which test should be setup for.
  @param[in]     LC          - Exponential umber of loops to run the test.
  @param[in]     SOE         - Error handling switch for test.
  @param[in]     EnCADB      - Switch to enable CADB
  @param[in]     EnCKE       - Switch to enable CKE.

  @retval Nothing
**/
void
SetupIOTestCADB (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          McChBitMask,
  IN     const UINT8          LC,
  IN     const UINT8          SOE,
  IN     const UINT8          EnCADB,
  IN     const UINT8          EnCKE
  )
{
  // Note: Row and Col bit size below must match the values set in Cpgc20AddressSetupCmdStress()
  static const Cpgc20Address CPGCAddress_Ddr4 = {
    CPGC20_ROW_COL_2_BANK_2_RANK,
    CPGC20_FAST_Y,
    0,    // Single Address Instruction
    0,
    0,
    14,   // RowSizeBits
    7,    // ColSizeBits
    8
  };
  static const Cpgc20Address CPGCAddress_Lpddr4 = {
    CPGC20_ROW_COL_2_BANK_2_RANK,
    CPGC20_FAST_Y,
    0,    // Single Address Instruction
    0,
    0,
    14,   // RowSizeBits
    5,    // ColSizeBits
    8
  };
  const Cpgc20Address *CpgcAddress;
  MRC_PATTERN_CTL     PatCtl;
  MrcOutput           *Outputs;
  UINT16              NumCL;
  BOOLEAN             Ddr4;
  UINT8               AdjustedLoopCount;

  AdjustedLoopCount = LC;
  Outputs           = &MrcData->Outputs;
  PatCtl.IncRate    = 4;
  PatCtl.Start      = 0;
  PatCtl.Stop       = 9;
  PatCtl.DQPat      = ((MrcData->Inputs.P0) ? BasicVA : CADB);
  PatCtl.PatSource  = MrcPatSrcDynamic;
  PatCtl.EnableXor  = FALSE;
  Ddr4              = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  CpgcAddress       = Ddr4 ? &CPGCAddress_Ddr4 : &CPGCAddress_Lpddr4;

  // Column limit is 2^10
  // BL=8:  column increment is 2^3 per CL --> 10 - 3 = 7, 2^7 = 128
  // BL=32: column increment is 2^5 per CL --> 10 - 5 = 5, 2^5 = 32
  NumCL = Ddr4 ? 128 : 32;

  // LPDDR burst length is 32, DDR5 is 16, DDR4 is 8
  if (Outputs->Lpddr) {
    if (AdjustedLoopCount > 2) {
      AdjustedLoopCount -= 2;
    } else {
      AdjustedLoopCount = 1;
    }
  } else if (Outputs->DdrType == MRC_DDR_TYPE_DDR5) {
    if (AdjustedLoopCount > 1) {
      AdjustedLoopCount -= 1;
    } else {
      AdjustedLoopCount = 1;
    }
  }

  SetupIOTest (MrcData, McChBitMask, PatWrRd, NumCL, AdjustedLoopCount, CpgcAddress, SOE, &PatCtl, EnCADB, EnCKE, 0);

  Outputs->DQPatLC = (AdjustedLoopCount - 2 - 3 + 1);
  if (Outputs->DQPatLC < 1) {
    Outputs->DQPatLC = 1;
  }

  Outputs->DQPat = PatCtl.DQPat;
  return;
}

/**
  This function sets up a basic victim-aggressor test for the given channel mask and per Outputs->McChBitMask.
  McChBitMask is initialized in MrcPretraining based on population, and used throughout internal CPGC structure.
  Modify McChBitMask to specify which MC/CH to program

  @param[in,out] MrcData       - Pointer to MRC global data.
  @param[in]     McChBitMask   - Memory Controller Channel Bit mask for which test should be setup for.
  @param[in]     LC            - Exponential umber of loops to run the test.
  @param[in]     SOE           - Error handling switch for test.
  @param[in]     EnCADB        - Switch to enable CADB
  @param[in]     EnCKE         - Switch to enable CKE.
  @param[in]     Spread        - Stopping point of the pattern.
  @param[in]     CmdPat        - Command Pattern
  @param[in]     Wait          - Wait time between subsequences
  @param[in]     NumCLOverride - Override for NumCL (Non-zero causes override)

  @retval Nothing
**/
void
SetupIOTestBasicVA (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          McChBitMask,
  IN     const UINT8          LC,
  IN     const UINT8          SOE,
  IN     const UINT8          EnCADB,
  IN     const UINT8          EnCKE,
  IN     const UINT8          Spread,
  IN     const UINT8          CmdPat,
  IN     const UINT8          Wait,
  IN     const UINT16         NumCLOverride
  )
{
  static const Cpgc20Address CPGCAddress_ddr4 = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0x0,    // Single Address Instruction
    0,
    0,
    0,
    7,
    2
  };

  static const Cpgc20Address CPGCAddress_lpdd4 = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0x0,    // Single Address Instruction
    0,
    0,
    0,
    5,
    1
  };

  MRC_PATTERN_CTL        PatCtl;
  UINT8                 Controller;
  UINT8                 Channel;
  BOOLEAN               Is2DPC;
  MrcOutput             *Outputs;
  UINT16                NumCL;
  BOOLEAN               Ddr4;
  BOOLEAN               Ddr5;
  BOOLEAN               Ddr;
  const Cpgc20Address   *CPGCAddress;
  UINT8                 AdjustedLoopCount;

  AdjustedLoopCount = LC;
  Is2DPC = FALSE;
  Outputs           = &MrcData->Outputs;
  Ddr4              = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  Ddr5              = (Outputs->DdrType == MRC_DDR_TYPE_DDR5);
  Ddr               = (Ddr4 || Ddr5);
  PatCtl.Start      = 0;
  PatCtl.Stop       = Spread - 1;
  PatCtl.DQPat      = BasicVA;
  PatCtl.PatSource  = MrcPatSrcDynamic;
  PatCtl.EnableXor  = FALSE;

  // Column limit is 2^10
  // BL=8:  column increment is 2^3 per CL --> 10 - 3 = 7, 2^7 = 128
  // BL=16: column increment is 2^4 per CL --> 10 - 4 = 6, 2^6 = 64
  // BL=32: column increment is 2^5 per CL --> 10 - 5 = 5, 2^5 = 32
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (!(MC_CH_MASK_CHECK(Outputs->ValidChBitMask, Controller, Channel, Outputs->MaxChannels))) {
        continue;
      }
      if (Outputs->Controller[Controller].Channel[Channel].DimmCount == 2) {
        Is2DPC = TRUE;
        break;
      }
    }
    if(Is2DPC == TRUE) {
      break;
    }
  }

  NumCL = NumCLOverride ? NumCLOverride : (Ddr4 ? ((Is2DPC) ? 256 : 128) : (Ddr5 ? 64 : 32));
  PatCtl.IncRate = 4;
  CPGCAddress = Ddr ? &CPGCAddress_ddr4 : &CPGCAddress_lpdd4;

  // LPDDR burst length is 32, DDR5 is 16, DDR4 is 8
  if (Outputs->Lpddr) {
    if (AdjustedLoopCount > 2) {
      AdjustedLoopCount -= 2;
    } else {
      AdjustedLoopCount = 1;
    }
  } else if (Outputs->DdrType == MRC_DDR_TYPE_DDR5) {
    if (AdjustedLoopCount > 1) {
      AdjustedLoopCount -= 1;
    } else {
      AdjustedLoopCount = 1;
    }
  }

  SetupIOTest (MrcData, McChBitMask, CmdPat, NumCL, AdjustedLoopCount, CPGCAddress, SOE, &PatCtl, EnCADB, EnCKE, Wait);

  Outputs->DQPatLC = (AdjustedLoopCount - 8 + 1);
  if (Outputs->DQPatLC < 1) {
    Outputs->DQPatLC = 1;
  }

  Outputs->DQPat = BasicVA;
  return;
}
// TGL_POWER_TRAINING - Define a new setup function for read-only and write-only CPGC tests based on the these changes.
/*
void
SetupIOTestBasicVA (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          McChBitMask,
  IN     const UINT8          LC,
  IN     const UINT8          SOE,
  IN     const UINT8          EnCADB,
  IN     const UINT8          EnCKE,
  IN     const UINT8          Spread
  )
{
  static const Cpgc20Address CPGCAddress_ddr4 = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0x0,    // Single Address Instruction
    0,
    0,
    0,
    7,
    2
  };

  static const Cpgc20Address CPGCAddress_lpdd4 = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0x0,    // Single Address Instruction
    0,
    0,
    0,
    6,
    1
  };

  MRC_PATTERN_CTL        PatCtl;
  MrcOutput             *Outputs;
  UINT16                NumCL;
  BOOLEAN               Ddr4;
  const Cpgc20Address   *CPGCAddress;
  UINT8               CmdPat;
  CmdPat            = EnCADB >> 1;
  if (CmdPat == 0x0) {
    // Set command pattern to write/read.
    CmdPat = PatWrRd;
  }
  Outputs           = &MrcData->Outputs;
  Ddr4              = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  PatCtl.Start      = 0;
  PatCtl.Stop       = Spread - 1;
  PatCtl.DQPat      = BasicVA;
  PatCtl.PatSource  = MrcPatSrcDynamic;
  PatCtl.EnableXor  = FALSE;

#ifdef CTE_FLAG
  NumCL = 2;
  PatCtl.IncRate = NumCL;
#else
  // Column limit is 2^10
  // BL=8:  column increment is 2^3 per CL --> 10 - 3 = 7, 2^7 = 128
  // BL=16: column increment is 2^4 per CL --> 10 - 4 = 6, 2^6 = 64
  NumCL = Ddr4 ? 128 : 64;
  PatCtl.IncRate = 4;
#endif // CTE_FLAG
  CPGCAddress = Ddr4 ? &CPGCAddress_ddr4 : &CPGCAddress_lpdd4;

  SetupIOTest (MrcData, McChBitMask, CmdPat, NumCL, LC, CPGCAddress, SOE, &PatCtl, (EnCADB & MRC_BIT0), EnCKE, 0);

  Outputs->DQPatLC = LC - 8 + 1;
  if (Outputs->DQPatLC < 1) {
    Outputs->DQPatLC = 1;
  }

  Outputs->DQPat = BasicVA;
  return;
}
*/

/**
  This function sets up a MPR test for the given channel mask and per Outputs->McChBitMask.
  McChBitMask is initialized in MrcPretraining based on population, and used throughout internal CPGC structure.
  Modify McChBitMask to specify which MC/CH to program

  @param[in,out] MrcData     - Pointer to MRC global data.
  @param[in]     McChBitMask - Memory Controller Channel Bit mask for which test should be setup for.
  @param[in]     LC          - Exponential umber of loops to run the test.
  @param[in]     SOE         - Error handling switch for test.
  @param[in]     EnCADB      - Switch to enable CADB
  @param[in]     EnCKE       - Switch to enable CKE.

  @retval Nothing
**/
void
SetupIOTestMPR (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          McChBitMask,
  IN     const UINT8          LC,
  IN     const UINT8          SOE,
  IN     const UINT8          EnCADB,
  IN     const UINT8          EnCKE
  )
{
  SetupIOTestEndless (MrcData, McChBitMask, LC, SOE, EnCADB, EnCKE, PatRdEndless);
  return;
}

/**
  This function sets up an Endless (Rd, Wr, or WrRd) test for the given channel mask and per Outputs->McChBitMask.
  McChBitMask is initialized in MrcPretraining based on population, and used throughout internal CPGC structure.
  Modify McChBitMask to specify which MC/CH to program

  @param[in,out] MrcData     - Pointer to MRC global data.
  @param[in]     McChBitMask - Memory Controller Channel Bit mask for which test should be setup for.
  @param[in]     LC          - Exponential umber of loops to run the test.
  @param[in]     SOE         - Error handling switch for test.
  @param[in]     EnCADB      - Switch to enable CADB
  @param[in]     EnCKE       - Switch to enable CKE.
  @param[in]     CmdPat      - Command Pattern (Only Endless are supported: PatRdEndless, PatWrEndless, PatWrRdEndless; Defaults to PatRdEndless if incorrect CmdPat passed in).

  @retval Nothing
**/
void
SetupIOTestEndless (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          McChBitMask,
  IN     const UINT8          LC,
  IN     const UINT8          SOE,
  IN     const UINT8          EnCADB,
  IN     const UINT8          EnCKE,
  IN     const UINT8          CmdPat
  )
{
  static const Cpgc20Address CPGCAddressDdr4 = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0xFF,               // LastValidAddr: 0xFF means endless test
    0,
    0,
    0,
    4,
    2
  };
  static const Cpgc20Address CPGCAddressLpddr4 = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0xFF,               // LastValidAddr: 0xFF means endless test
    0,
    0,
    0,
    5,
    1
  };
  const Cpgc20Address   *CpgcAddress;
  MRC_PATTERN_CTL        PatCtl;
  MrcOutput             *Outputs;
  MrcDdrType            DdrType;
  UINT16                NumCL;
  UINT8                 EndlessCmdPat;
  UINT32                vmask;
  UINT32                amask;

  Outputs = &MrcData->Outputs;
  DdrType = Outputs->DdrType;

  PatCtl.IncRate    = 0;
  PatCtl.Start      = 0;
  PatCtl.Stop       = 1;  // Dont't Care as MPR doesn't use WDB  Either IO or PG.
  PatCtl.DQPat      = StaticPattern; // Don't want RunIOTest changing the PG.
  PatCtl.PatSource  = MrcPatSrcDynamic; // PG should be used instead of WDB
  PatCtl.EnableXor  = FALSE; // Disable the Xor of WDB.
  CpgcAddress = (DdrType == MRC_DDR_TYPE_DDR4 || DdrType == MRC_DDR_TYPE_DDR5) ? &CPGCAddressDdr4 : &CPGCAddressLpddr4;

  switch (CmdPat) {
    case PatRdEndless:
    case PatWrEndless:
    case PatWrRdEndless:
      EndlessCmdPat = CmdPat;
      break;

    default:
      EndlessCmdPat = PatRdEndless;
      MRC_DEBUG_ASSERT ((1 == 0), &MrcData->Outputs.Debug, "Unsupported CmdPat selected for SetupIOTestEndless!\n");
  }
  NumCL = 128;

  // Intial values for VA masks
  // victim    = 0000000100000001
  // Aggressor = 1111111011111110
  vmask = (MRC_BIT0 | (MRC_BIT0 << 8));
  amask = ~vmask;

  SetupIOTest (MrcData, McChBitMask, EndlessCmdPat, NumCL, LC, CpgcAddress, SOE, &PatCtl, EnCADB, EnCKE, 0);
  WriteVAPattern (MrcData, McChBitMask, vmask, amask);
  MrcSetupTestErrCtl (MrcData, NSOE, 0);
  Cpgc20BaseRepeats (MrcData, 0x80000000, 1);

  Outputs->DQPatLC = 1;
  Outputs->DQPat   = StaticPattern;
  return;
}

/**
  This function sets up a MPR test for the given channel mask and per Outputs->McChBitMask.
  McChBitMask is initialized in MrcPretraining based on population, and used throughout internal CPGC structure.
  Modify McChBitMask to specify which MC/CH to program

@param[in,out] MrcData     - Pointer to MRC global data.
@param[in]     McChBitMask - Memory Controller Channel Bit mask for which test should be setup for.
@param[in]     LC          - Exponential umber of loops to run the test.
@param[in]     SOE         - Error handling switch for test.
@param[in]     RdDataPtn   - Read Data Pattern in 32bit  (i.e. MPR - LPDDR:0x55     DDR4:0xAA)

@retval Nothing
**/
void
SetupIOTestCpgcRead (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          McChBitMask,
  IN     const UINT8          LC,
  IN     const UINT8          SOE,
  IN     const UINT8          RdDataPtn
  )
{
  const MRC_FUNCTION    *MrcCall;
  MRC_PATTERN_CTL       PatCtl;
  MrcOutput             *Outputs;
  UINT16                NumCL;
  UINT16                IncScale;
  BOOLEAN               Ddr5;

  static const Cpgc20Address CPGCAddress = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0, //Run only on first Address Instruction
    0,
    0,
    0,
    4,
    2
  };
  UINT32 Pattern[8][2];

  MrcCall = MrcData->Inputs.Call.Func;
  Outputs = &MrcData->Outputs;
  MrcCall->MrcSetMem ((UINT8 *) Pattern, sizeof (Pattern), RdDataPtn);
  Ddr5    = (Outputs->DdrType == MRC_DDR_TYPE_DDR5);

  IncScale = 0;         // Linear
  PatCtl.IncRate = 0;
  PatCtl.Start = 0;
  PatCtl.Stop = 1;  // Dont't Care as MPR doesn't use WDB  Either IO or PG.

  if (Ddr5) {
    PatCtl.DQPat = GaloisMprVa;       // Use Galois mode
    PatCtl.PatSource = MrcPatSrcDynamic;
  } else {
    PatCtl.DQPat = StaticPattern;       // Use Pattern Buffer mode
    PatCtl.PatSource = MrcPatSrcStatic;
  }

  NumCL = 32;

  SetupIOTest (MrcData, McChBitMask, PatRd, NumCL, LC, &CPGCAddress, SOE, &PatCtl, 0, 0, 0);
  Cpgc20SetDpatBufCtl (MrcData, IncScale, PatCtl.IncRate, PatCtl.Start, PatCtl.Stop);

  if (!Ddr5) {
    WriteFixedPattern (MrcData, Pattern);
    Outputs->DQPatLC = 1;
    Outputs->DQPat   = StaticPattern;
  } else {
    Outputs->DQPatLC = LC;
    Outputs->DQPat   = GaloisMprVa;
  }
  MrcSetupTestErrCtl (MrcData, NSOE, 0);
  return;
}

/**
  This function sets up a Clock Pattern test for the given Mask and per Outputs->McChBitMask.
  McChBitMask is initialized in MrcPretraining based on population, and used throughout internal CPGC structure.
  Modify McChBitMask to specify which MC/CH to program

  @param[in,out] MrcData     - Pointer to MRC global data.
  @param[in]     McChBitMask - Memory Controller Channel Bit mask for which test should be setup for.
  @param[in]     LC          - Exponential umber of loops to run the test.
  @param[in]     SOE         - Error handling switch for test.
  @param[in]     EnCADB      - Switch to enable CADB
  @param[in]     EnCKE       - Switch to enable CKE.

  @retval Nothing
**/
void
SetupIOTestClock (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          McChBitMask,
  IN     const UINT8          LC,
  IN     const UINT8          SOE,
  IN     const UINT8          EnCADB,
  IN     const UINT8          EnCKE
  )
{
  static const Cpgc20Address CPGCAddress = {
    CPGC20_ROW_COL_2_BANK_2_RANK,
    CPGC20_FAST_Y,
    0xFF,
    0,
    0,
    0,
    4,
    2
  };
  const Cpgc20Address   *CpgcAddress;
  MRC_PATTERN_CTL        PatCtl;
  MrcOutput             *Outputs;
  UINT16                NumCL;

  Outputs = &MrcData->Outputs;

  PatCtl.IncRate    = 1;
  PatCtl.Start      = 0;
  PatCtl.Stop       = 1;  // Don't Care as Clock Test doesn't use WDB:  Either IO or PG.
  PatCtl.DQPat      = StaticPattern; // Don't want RunIOTest changing the PG.
  PatCtl.PatSource  = MrcPatSrcDynamic; // PG should be used instead of WDB
  PatCtl.EnableXor  = FALSE; // Disable the Xor of WDB.

  NumCL = (Outputs->DdrType == MRC_DDR_TYPE_DDR4) ? 128 : 32;

  CpgcAddress = &CPGCAddress;

  SetupIOTest (MrcData, McChBitMask, PatWrRd, NumCL, LC, CpgcAddress, SOE, &PatCtl, EnCADB, EnCKE, 0);

  Outputs->DQPatLC = 1;
  Outputs->DQPat   = StaticPattern;
  return;
}

/**
  This function sets up a basic static WR/RD test for the given channel mask.

  @param[in,out] MrcData     - Pointer to MRC global data.
  @param[in]     McChBitMask - Memory Controller Channel Bit mask for which test should be setup for.
  @param[in]     LC          - Exponential number of loops to run the test.
  @param[in]     SOE         - Error handling switch for test.
  @param[in]     EnCADB      - Switch to enable CADB
  @param[in]     EnCKE       - Switch to enable CKE.
  @param[in]     NumIters    - Desired number of iterations on each cacheline.
  @param[in]     Pattern     - Array of chunks (64 bit), broken into two 32-bit entries (second dimension).
                               Length (first dimension) can be up to NUM_DPAT_EXTBUF

  @retval Nothing
**/
void
SetupIOTestStatic (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          McChBitMask,
  IN     const UINT8          LC,
  IN     const UINT8          SOE,
  IN     const UINT8          EnCADB,
  IN     const UINT8          EnCKE,
  IN     const UINT16         NumIters,
  IN           UINT32         Pattern[][2]
  )
{
  static const Cpgc20Address CPGCAddressDdr4 = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0, //Run only on first Address Instruction
    0,
    0,
    0,
    4,
    2
  };
  static const Cpgc20Address CPGCAddressLpddr4 = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0, //Run only on first Address Instruction
    0,
    0,
    0,
    5,
    2
  };
  const Cpgc20Address   *CpgcAddress;
  MRC_PATTERN_CTL       PatCtl;
  MrcOutput             *Outputs;
  MrcDdrType            DdrType;
  UINT16                IncScale;
  UINT8                 NumCL;

  Outputs           = &MrcData->Outputs;
  DdrType           = Outputs->DdrType;
  NumCL             = 4;
  IncScale          = (NumIters > 64) ? 0 : 1; // 0 <Exponential> : 1 <Linear>
  PatCtl.IncRate    = (IncScale == 0) ? (MrcLog2 (NumIters)) : (NumIters - 1);
  PatCtl.Start      = 0;
  PatCtl.Stop       = 3; //Run on all 4 cachelines
  PatCtl.DQPat      = StaticPattern;
  PatCtl.PatSource  = MrcPatSrcStatic;
  PatCtl.EnableXor  = TRUE;
  CpgcAddress       = (DdrType == MRC_DDR_TYPE_DDR4) ? &CPGCAddressDdr4 : &CPGCAddressLpddr4;

  SetupIOTest (MrcData, McChBitMask, PatWrRd, NumCL, LC, CpgcAddress, NSOE, &PatCtl, 0, 0, 0);
  Cpgc20SetDpatBufCtl (MrcData, IncScale, PatCtl.IncRate, PatCtl.Start, PatCtl.Stop);
  WriteFixedPattern (MrcData, Pattern);
  MrcSetupTestErrCtl (MrcData, NSOE, 0);

  Outputs->DQPatLC = 1;
  Outputs->DQPat   = StaticPattern;
  return;
}

/**
  This function sets up a WR-only test for the given MC channel mask, with all-zero data.
  This is used for ECC scrubbing or memory clear.

  @param[in,out] MrcData     - Pointer to MRC global data.
  @param[in]     McChbitMask - Bit masks of MC channels to enable for the test.

**/
void
SetupIOTestScrub (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          McChBitMask
)
{
  // Row/Col/Bank sizes may be different per DIMM, hence set them later using Cpgc20AddressSetupScrub()
  static const Cpgc20Address CpgcAddress = {
    CPGC20_BANK_2_ROW_COL_2_RANK,
    CPGC20_FAST_Y,
    0, // Run only on first Address Instruction
    0, // RowStart
    0, // ColStart
    0, // RowSizeBits
    0, // ColSizeBits
    0  // BankSize
  };
  MRC_PATTERN_CTL       PatCtl;
  UINT8                 NumCL;
  UINT8                 LC;

  NumCL = 0;
  LC = 0;
  PatCtl.IncRate = 0;
  PatCtl.Start = 0;
  PatCtl.Stop = 0;
  PatCtl.DQPat = StaticPattern;
  PatCtl.PatSource = MrcPatSrcAllZeroes;  // DC zero
  PatCtl.EnableXor = FALSE;

  SetupIOTest (MrcData, McChBitMask, PatWrScrub, NumCL, LC, &CpgcAddress, NSOE, &PatCtl, 0, 0, 0);

  MrcData->Outputs.DQPat = PatCtl.DQPat;
  return;
}

/**
  Runs one or more REUT tests (based on TestType).

  @param[in] MrcData      - Include all MRC global data.
  @param[in] McChBitMask  - Memory Controller Bit mask for which test should be setup for.
  @param[in] DQPat        - The Pattern type for the test.  See MrcDqPat.
  @param[in] ClearErrors  - Decision to clear or not errors.
  @param[in] ResetMode    - Parameter that specifies what training step we are running the reset in.

  @retval Returns ch errors
**/
UINT8
RunIOTest (
  IN MrcParameters *const MrcData,
  IN const UINT8          McChBitMask,
  IN const UINT8          DQPat,
  IN const UINT8          ClearErrors,
  IN const UINT16         ResetMode
  )
{
  const MrcInput      *Inputs;
  const MRC_FUNCTION  *MrcCall;
  MrcOutput           *Outputs;
  MrcChannelOut       *ChannelOut;
  INT64               GetSetVal;
  INT64               CmdTriStateDisSave[MAX_CONTROLLER][MAX_CHANNEL];
  UINT32              Offset;
  UINT32              Controller;
  UINT32              Channel;
  UINT32              IpChannel;
  UINT32              TestIdx;
  UINT8               CurMcChBitMask;
  UINT8               ErrorStatus;
  UINT8               NumTests;
  UINT8               TestDoneStatus;
  UINT8               tRDRD_dr_Min[MAX_CONTROLLER][MAX_CHANNEL];
  UINT8               tRDRD_sg_Min[MAX_CONTROLLER][MAX_CHANNEL];
  UINT8               tRDRD_dg_Min[MAX_CONTROLLER][MAX_CHANNEL];
  UINT8               TurnAroundOffset;
  UINT8               MaxChannel;
  UINT32              ErrorStatusMask;
  BOOLEAN             Lpddr;
  UINT32              vmask;
  UINT32              amask;
  UINT8               Rank;
  UINT8               RankMask;  // RankBitMask for both channels
  INT64               GetSetDis;
  INT64               GetSetEn;

//  REUT_CH_SEQ_BASE_ADDR_INC_CTL_0_STRUCT ReutChSeqBaseAddrIncCtl;
  MC0_REQ0_CR_CPGC_SEQ_CTL_STRUCT            CpgcSeqCtl;
  MC0_REQ0_CR_CPGC_SEQ_STATUS_STRUCT         CpgcSeqStatus;
  MC0_CH0_CR_CPGC_ERR_TEST_ERR_STAT_STRUCT   CpgcErrTestStatus;
  MC0_CH0_CR_CADB_CTL_STRUCT                 CadbControl;
  MC0_STALL_DRAIN_STRUCT                     StallDrain;

  Inputs        = &MrcData->Inputs;
  MrcCall       = Inputs->Call.Func;
  Outputs       = &MrcData->Outputs;
  Lpddr         = Outputs->Lpddr;
  MaxChannel    = Outputs->MaxChannels;
  RankMask      = Outputs->ValidRankMask;
  MrcCall->MrcSetMem ((UINT8 *) tRDRD_dr_Min, sizeof (tRDRD_dr_Min), 0);
  MrcCall->MrcSetMem ((UINT8 *) tRDRD_sg_Min, sizeof (tRDRD_sg_Min), 0);
  MrcCall->MrcSetMem ((UINT8 *) tRDRD_dg_Min, sizeof (tRDRD_dg_Min), 0);

  ErrorStatus            = 0;
  NumTests               = 1;
  CpgcSeqStatus.Data     = 0;
  CpgcErrTestStatus.Data = 0;
  GetSetDis              = 0;
  GetSetEn               = 1;
  //Mask out errors for other channels that may be aggregated
  MrcErrorStatusMask (MrcData, &ErrorStatusMask);

  if (DQPat == CADB) {
    // With Pattern Generators, we don't need to break the test into multiple loops.
    // This is because the CADB PG has a shift feature, which is programmed in SetupIoTest.
    // If this goes away and we manually rotate the CADB pattern, the NumTests should equal
    // to the number of times we want to rotate the bus.  See MrcCommandSpread()
    NumTests = MrcCommandSpread (MrcData);
    // add one extra cycle to run with DESELECTS disabled
    NumTests += 1;

    // Enable command tri-state, in order to get CADB on Deselects
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (Lpddr, Channel)) {
          // For LPDDR4/5, only program register on even channels.
          continue;
        }
        CurMcChBitMask = (1 << ((Controller * MaxChannel) + Channel));
        if ((CurMcChBitMask & McChBitMask) == 0) {
          continue;
        }
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, ReadNoCache,  &CmdTriStateDisSave[Controller][Channel]);
        GetSetVal = 0;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, WriteNoCache, &GetSetVal);
      }
    }

    // Enable CADB on MC
    McCadbEnable (MrcData, TRUE);
  } else if (DQPat == GaloisMprVa) {
    NumTests = 8;
  } else if (DQPat == TurnAroundWR) {
    NumTests = 1;  //AlgoInstructs already setup via SetupIOTest
  } else if (DQPat == TurnAroundODT) {
    NumTests = 4;
  } else if (DQPat == RdRdTA) {
    NumTests = 2;
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (Lpddr, Channel)) {
          continue;
        }
        CurMcChBitMask = (1 << ((Controller * MaxChannel) + Channel));
        if ((CurMcChBitMask & McChBitMask) == 0) {
          continue;
        }
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDsg, ReadFromCache, &GetSetVal);
        tRDRD_sg_Min[Controller][Channel] = (UINT8) GetSetVal; // save the min value allowed
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdg, ReadFromCache, &GetSetVal);
        tRDRD_dg_Min[Controller][Channel] = (UINT8) GetSetVal; // save the min value allowed
      }
    }
  } else if (DQPat == RdRdTA_All) {
    NumTests = 8;
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (Lpddr, Channel)) {
          continue;
        }
        CurMcChBitMask = (1 << ((Controller * MaxChannel) + Channel));
        if ((CurMcChBitMask & McChBitMask) == 0) {
          continue;
        }
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDsg, ReadFromCache, &GetSetVal);
        tRDRD_sg_Min[Controller][Channel] = (UINT8) GetSetVal; // save the min value allowed
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdg, ReadFromCache, &GetSetVal);
        tRDRD_dg_Min[Controller][Channel] = (UINT8) GetSetVal; // save the min value allowed
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdr, ReadFromCache, &GetSetVal);
        tRDRD_dr_Min[Controller][Channel] = (UINT8) GetSetVal; // save the min value allowed
      }
    }
  }

  // Intial values for VA masks
  // victim    = 0000000100000001
  // Aggressor = 1111111011111110
  vmask = (MRC_BIT0 | (MRC_BIT0 << 8));
  amask = ~vmask;

    // Setup the Pattern Generator for the test.
    // If we are CADB, we setup DQ bus to do VA so we get failures if the address of the command is incorrect.
    // CADB setup moved below to rotate Victim Bit based on the NumTests
    // Thus, we separate the cases from if-else.  StaticPattern and CADB cannot be set at the same time.
    if (DQPat == StaticPattern) {
      // Do nothing, static pattern should be prepared by the caller
    } else if (DQPat != GaloisMprVa) {
      WriteVAPattern (MrcData, McChBitMask, vmask, amask);
    }

  for (TestIdx = 0; TestIdx < NumTests; TestIdx++) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        CurMcChBitMask = (1 << ((Controller * MaxChannel) + Channel));
        if (!(CurMcChBitMask & McChBitMask) ||
          (IS_MC_SUB_CH (Lpddr, Channel) && ((DQPat == RdRdTA) || (DQPat == RdRdTA_All)))) {
          continue;
        }

        if (DQPat == GaloisMprVa) {
          //Take MC out of MPR Mode
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccMprTrainDdrOn, WriteNoCache, &GetSetDis);
          for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
            if (!((MRC_BIT0 << Rank) & RankMask)) {
              continue; // Skip if both channels empty
            }
            //Reprogram DRAM
            MrcIssueMrw (MrcData, Controller, Channel, Rank, mrMR26, DataGaloisSeeds[0], TRUE); // LFSR0 Seed
            MrcIssueMrw (MrcData, Controller, Channel, Rank, mrMR27, DataGaloisSeeds[1], TRUE); // LFSR1 Seed

            MrcIssueMrw (MrcData, Controller, Channel, Rank, mrMR30, GaloisMprBitMask[TestIdx], TRUE); // LFSR Assignment(0-LFSR0, 1-LFSR1)
          }
          // Place MC in MPR Mode
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccMprTrainDdrOn, WriteNoCache, &GetSetEn);
        }

        if ((DQPat == TurnAroundWR) || (DQPat == TurnAroundODT)) {
          // Program which subsequence to run
          // @todo <ICL> convert to CPGC 2.0
//        Offset = OFFSET_CALC_CH (REUT_CH_SEQ_CFG_0_REG, REUT_CH_SEQ_CFG_1_REG, Channel);
//        ReutChSeqCfg.Data = MrcReadCR64 (MrcData, Offset);
//        ReutChSeqCfg.Bits.Subsequence_Start_Pointer = TestIdx;
//        ReutChSeqCfg.Bits.Subsequence_End_Pointer   = TestIdx;
//        MrcWriteCR64 (MrcData, Offset, ReutChSeqCfg.Data);

          // Program RankInc Rate
//          IncRate =
//            (
//              ((DQPat == TurnAroundWR) && ((TestIdx == 0) || (TestIdx == 7))) ||
//              ((DQPat == TurnAroundODT) && ((TestIdx == 0) || (TestIdx == 2)))
//            ) ? 0 : 1;
//            IncScale = 1;
          /**
          Offset = OFFSET_CALC_CH (REUT_CH_SEQ_BASE_ADDR_INC_CTL_0_REG, REUT_CH_SEQ_BASE_ADDR_INC_CTL_1_REG, Channel);
          ReutChSeqBaseAddrIncCtl.Data = MrcReadCR64 (MrcData, Offset);
          ReutChSeqBaseAddrIncCtl.Bits.Rank_Base_Address_Update_Scale = IncScale;
          ReutChSeqBaseAddrIncCtl.Bits.Rank_Base_Address_Update_Rate = IncRate;
          ReutChSeqBaseAddrIncCtl.Bits.Column_Base_Address_Update_Scale = 1;
          ReutChSeqBaseAddrIncCtl.Bits.Column_Base_Address_Update_Rate = IncRate;
          MrcWriteCR64 (MrcData, Offset, ReutChSeqBaseAddrIncCtl.Data);
          **/
        } else if (DQPat == RdRdTA) {
          // Program tRDRD parameter
          GetSetVal = tRDRD_sg_Min[Controller][Channel] + TestIdx;
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDsg, WriteCached, &GetSetVal);
          GetSetVal = tRDRD_dg_Min[Controller][Channel] + TestIdx;
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdg, WriteCached, &GetSetVal);
        } else if (DQPat == RdRdTA_All) {
          // Program tRDRD for SR and DR
          //  Run 8 tests, Covering tRDRD_sr = 4,5,6,7 and tRDRD_dr = Min,+1,+2,+3
          TurnAroundOffset = (TestIdx % 4);
          GetSetVal = tRDRD_sg_Min[Controller][Channel] + TurnAroundOffset;
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDsg, WriteCached, &GetSetVal);
          GetSetVal = tRDRD_dg_Min[Controller][Channel] + TurnAroundOffset;
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdg, WriteCached, &GetSetVal);
          GetSetVal = tRDRD_dr_Min[Controller][Channel] + TurnAroundOffset;
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdr, WriteCached, &GetSetVal);
          // Program RankInc Rate
//          IncRate = (TestIdx > 3)? 0 : 31; // this field + 1
          /**
          Offset = OFFSET_CALC_CH (REUT_CH_SEQ_BASE_ADDR_INC_CTL_0_REG, REUT_CH_SEQ_BASE_ADDR_INC_CTL_1_REG, Channel);
          ReutChSeqBaseAddrIncCtl.Data = MrcReadCR64 (MrcData, Offset);
          ReutChSeqBaseAddrIncCtl.Bits.Rank_Base_Address_Update_Scale = 1;
          ReutChSeqBaseAddrIncCtl.Bits.Rank_Base_Address_Update_Rate = IncRate;
          MrcWriteCR64 (MrcData, Offset, ReutChSeqBaseAddrIncCtl.Data);
          **/
        }
        if ((DQPat == RdRdTA) || (DQPat == RdRdTA_All)) {
          // Must update the XARB bubble injector when TAT values change
          SetTcBubbleInjector (MrcData, Controller, Channel);
        }
      } // for Channel
    }  // for Controller

    if (DQPat == GaloisMprVa) {
      //Reprogram CPGC - Reset starting Seed
      MrcInitCpgcPgMux (MrcData, DataGaloisSeeds, 0, MRC_NUM_MUX_SEEDS);

      // Set VA Mask for Test
      WriteVAPattern (MrcData, McChBitMask, vmask, amask);
    }

    // If we are CADB, we setup DQ bus to do VA so we get failures if the address of the command is incorrect.
    if (DQPat == CADB) {
      if (TestIdx < MrcCommandSpread(MrcData)) {
        SetupCadbVaPat(MrcData, McChBitMask, MrcCommandSpread(MrcData), (UINT8)TestIdx);
      } else {
        // Disable CADB on MC
        McCadbEnable(MrcData, FALSE);
      }
    }
    //###########################################################
    // Start Test and Poll on completion
    //###########################################################

    // IO Reset needed before starting test.
    IoReset(MrcData);

    if (DQPat == CADB) {
      // Start CADB, Do not start for the last cycle (Deselects)
      if (TestIdx < MrcCommandSpread(MrcData)) {
        CadbControl.Data = 0;
        CadbControl.Bits.START_TEST = 1;
        Cadb20ControlRegWrite(MrcData, McChBitMask, CadbControl);
      }
    }

    CpgcSeqCtl.Data = 0;
    CpgcSeqCtl.Bits.START_TEST = 1;
    if (ClearErrors && (TestIdx == 0)) {
      CpgcSeqCtl.Bits.CLEAR_ERRORS = 1;
    }
    Cpgc20ControlRegWrite(MrcData, McChBitMask, CpgcSeqCtl);

    // Wait until Channel test done status matches ChBitMask
    do {
      TestDoneStatus = 0;
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          Offset = OFFSET_CALC_CH(MC0_STALL_DRAIN_REG, MC1_STALL_DRAIN_REG, Controller);
          StallDrain.Data = MrcReadCR(MrcData, Offset);
          for (Channel = 0; Channel < MaxChannel; Channel++) {
            CurMcChBitMask = (1 << ((Controller * MaxChannel) + Channel));
            if (((McChBitMask & CurMcChBitMask) != 0) && (!(IS_MC_SUB_CH(Lpddr, Channel)))) {
              IpChannel = LP_IP_CH (Lpddr, Channel);
              ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
              Offset = OFFSET_CALC_MC_CH(MC0_REQ0_CR_CPGC_SEQ_STATUS_REG, MC1_REQ0_CR_CPGC_SEQ_STATUS_REG, Controller, MC0_REQ1_CR_CPGC_SEQ_STATUS_REG, IpChannel);
              CpgcSeqStatus.Data = MrcReadCR(MrcData, Offset);
              if ((CpgcSeqStatus.Bits.TEST_DONE) && (StallDrain.Bits.mc_drained)) {
                TestDoneStatus |= (ChannelOut->CpgcChAssign << (Controller * MaxChannel));
              }
            }
          }
        }
      }
    } while ((TestDoneStatus & McChBitMask) != McChBitMask);
    // Get test results
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        CurMcChBitMask = (1 << ((Controller * MaxChannel) + Channel));
        if ((McChBitMask & CurMcChBitMask) != 0) {
          if (MrcChannelExist(MrcData, Controller, Channel)) {
            Offset = MrcGetTestErrStatOffset (MrcData, Controller, Channel);
            CpgcErrTestStatus.Data = MrcReadCR (MrcData, Offset);
            ErrorStatus |= (((CpgcErrTestStatus.Bits.ERROR_STATUS & ErrorStatusMask) != 0) << (Channel + (Controller * MaxChannel)));  // Combine results from all controllers and channels into flat bitmask
          }
        }
      } // for Channel
    } // for Controller

    if (DQPat == CADB) {
      // Stop CADB, no need on the last test cycle (deselects)
      if (TestIdx < MrcCommandSpread(MrcData)) {
        CadbControl.Data = 0;
        CadbControl.Bits.STOP_TEST = 1;
        Cadb20ControlRegWrite(MrcData, McChBitMask, CadbControl);
      }
    }

    if (DQPat == GaloisMprVa) {
      // Change the VA variables for next test iteration
      vmask = vmask << 1;
      amask = ~vmask;
    }

    // For x64 Channels, we can break out as soon as either SubChannel has an error for the channels populated.
    // Same as Error Status mask.
    // Current assumption is SubChannels are run sequentially.  Traffic is only sent on tested sub channel.  If a failure occurs, report it as an error for that Channel.
    // If a Sch is not populated, its Error status is Don't Care.
    // Not Valid (NV)
    // Sc1,Sc0   | 0,0 | 0,1 | 1,1 | 1,0 |
    // Sc1E,Sc0E |-----------------------|
    //    0,0    | NV  |  0  |  0  |  0  |
    //    0,1    | NV  |  1  |  1  |  0  |
    //    1,1    | NV  |  1  |  1  |  1  |
    //    1,0    | NV  |  0  |  1  |  1  |
    //           |-----------------------|
    //} // NumDqRot
  } // NumTests

  if ((DQPat == RdRdTA) || (DQPat == RdRdTA_All)) {
    // Restore original tRDRD value
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        CurMcChBitMask = (1 << ((Controller * MaxChannel) + Channel));
        if (!(CurMcChBitMask & McChBitMask) || IS_MC_SUB_CH (Lpddr, Channel)) {
          continue;
        }
        GetSetVal = tRDRD_sg_Min[Controller][Channel];
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDsg, WriteCached, &GetSetVal);
        GetSetVal = tRDRD_dg_Min[Controller][Channel];
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdg, WriteCached, &GetSetVal);
        if (DQPat == RdRdTA_All){
          GetSetVal = tRDRD_dr_Min[Controller][Channel];
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdr, WriteCached, &GetSetVal);
        }
        // Must update the XARB bubble injector when TAT values change
        //@todo: Update for Ctrl
        SetTcBubbleInjector (MrcData, Controller, Channel);
      }
    }
  }
  if (DQPat == CADB) {
    // Disable CADB on MC
    McCadbEnable (MrcData, FALSE);
    // Restore original command tri-state value
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (Lpddr, Channel)) {
          // For LPDDR4/5, only program register on even channels.
          continue;
        }
        CurMcChBitMask = (1 << ((Controller * MaxChannel) + Channel));
        if ((CurMcChBitMask & McChBitMask) != 0) {
          MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, WriteNoCache, &CmdTriStateDisSave[Controller][Channel]);
        }
      }
    }
  }

  return (ErrorStatus & McChBitMask);
}

/**
  Programs REUT to run on the selected physical ranks.

  @param[in] MrcData           - Pointer to MRC global data.
  @param[in] Controller        - Controller to enable.
  @param[in] ch                - Channel to enable.
  @param[in] RankBitMask       - Bit mask of ranks to enable.
  @param[in] SkipRankL2P       - Boolean control over skipping Logical 2 Physical programming for Rank.
  @param[in] RankFeatureEnable - RankFeatureEnable is a bit mask that can enable CKE, Refresh or ZQ
                                 RankFeatureEnable[0] enables Refresh on all non-selected ranks
                                 RankFeatureEnable[1] enables Refresh on all ranks
                                 RankFeatureEnable[2] enables ZQ on all non-selected ranks
                                 RankFeatureEnable[3] enables ZQ on all ranks
                                 RankFeatureEnable[4] enables CKE on all non-selected ranks
                                 RankFeatureEnable[5] enables CKE on all ranks
  @retval Bit mask of channel enabled if rank in the channel exists.
**/
UINT8
SelectReutRanks (
  IN MrcParameters *const MrcData,
  IN const UINT8          Controller,
  IN const UINT8          ch,
  IN UINT8                RankBitMask,
  IN BOOLEAN              SkipRankL2P,
  IN const UINT8          RankFeatureEnable
  )
{
  MrcOutput     *Outputs;
  UINT32  Offset;
  UINT8   En;
  UINT8   rank;
  UINT8   RankCount;
  UINT8   RankCountMinusOne;
  INT64   GetSetVal;
  INT64   GetSetVal2;
  UINT8   OrigRankCount;
  UINT8   IpChannel;
  BOOLEAN Lpddr;
  MC0_CH0_CR_REUT_CH_MISC_REFRESH_CTRL_STRUCT    ReutChMiscRefreshCtrl;
  MC0_CH0_CR_REUT_CH_MISC_ZQ_CTRL_STRUCT         ReutChMiscZqCtrl;
  MC0_REQ0_CR_CPGC2_ADDRESS_SIZE_STRUCT          Cpgc2AddrSize;
  MC0_REQ0_CR_CPGC_SEQ_RANK_L2P_MAPPING_A_STRUCT CpgcSeqRankL2PMappingA;

  Outputs = &MrcData->Outputs;
  Lpddr = Outputs->Lpddr;

  // Make sure valid rank bit mask for this channel
  RankBitMask &= Outputs->Controller[Controller].Channel[ch].ValidRankBitMask;

//   MRC_DEBUG_MSG (Outputs->Debug, MSG_LEVEL_ERROR, "SelectReutRanks: ch%d, RankBitMask: %d  MrcIntData->McChBitMask = 0x%08X\n", ch, RankBitMask, MrcIntData->McChBitMask);

  // Check if nothing is selected
  if ((RankBitMask & 0xF) == 0) {
    // Disable CPGC / CADB engine on this channel
    // For LPDDR4/5, only program register on even channels.
    return 0;
  } else {
    // Normal case
    // Setup REUT Test to iteration through appropriate ranks during test
    CpgcSeqRankL2PMappingA.Data = 0;
    RankCount                   = 0;
    IpChannel                   = LP_IP_CH (Lpddr, ch);
    // Prepare Rank Mapping and Max Rank
    if (!SkipRankL2P) {
      for (rank = 0; rank < MAX_RANK_IN_CHANNEL; rank++) {
        if ((MRC_BIT0 << rank) & RankBitMask) {
          CpgcSeqRankL2PMappingA.Data |= (rank << (MC0_REQ0_CR_CPGC_SEQ_RANK_L2P_MAPPING_A_L2P_RANK0_MAPPING_WID * RankCount));
          RankCount += 1;
        }
      }
      // Write New Rank Mapping and Max Rank
      if (!(IS_MC_SUB_CH (Lpddr, ch))) {
        Offset = OFFSET_CALC_MC_CH (
                  MC0_REQ0_CR_CPGC_SEQ_RANK_L2P_MAPPING_A_REG,
                  MC1_REQ0_CR_CPGC_SEQ_RANK_L2P_MAPPING_A_REG, Controller,
                  MC0_REQ1_CR_CPGC_SEQ_RANK_L2P_MAPPING_A_REG, IpChannel);
        MrcWriteCR (MrcData, Offset, CpgcSeqRankL2PMappingA.Data);
      }
    }
  }

  RankCountMinusOne = RankCount - 1;
  if (!(IS_MC_SUB_CH (Lpddr, ch))) {
    Offset = OFFSET_CALC_MC_CH (
              MC0_REQ0_CR_CPGC2_ADDRESS_SIZE_REG,
              MC1_REQ0_CR_CPGC2_ADDRESS_SIZE_REG, Controller,
              MC0_REQ1_CR_CPGC2_ADDRESS_SIZE_REG, IpChannel);
    Cpgc2AddrSize.Data = MrcReadCR64 (MrcData, Offset);
    OrigRankCount = (UINT8)(Cpgc2AddrSize.Bits.Block_Size_Max_Rank + 1);
    Cpgc2AddrSize.Bits.Block_Size_Max_Rank = RankCountMinusOne;
    Cpgc2AddrSize.Bits.Region_Size_Max_Rank = RankCountMinusOne;
    MrcWriteCR64(MrcData, Offset, Cpgc2AddrSize.Data);
    Cpgc20AdjustNumOfRanks(MrcData, Controller, ch, OrigRankCount, RankCount);
  }
  if (RankFeatureEnable != 0) {
    // Enable Refresh and ZQ - 0's to the the desired ranks
    En = RankFeatureEnable & 0x3; // Refresh
    ReutChMiscRefreshCtrl.Data                    = 0;
    ReutChMiscRefreshCtrl.Bits.Refresh_Rank_Mask  = MC0_CH0_CR_REUT_CH_MISC_REFRESH_CTRL_Refresh_Rank_Mask_MAX;
    ReutChMiscRefreshCtrl.Bits.Panic_Refresh_Only = 1;

    if (En == 1) {
      ReutChMiscRefreshCtrl.Bits.Refresh_Rank_Mask = ~RankBitMask; // Enable all non-selected ranks
    } else if (En > 1) {
      ReutChMiscRefreshCtrl.Bits.Refresh_Rank_Mask = 0;           // Enable all ranks
    }
    if (En != 0) {
      Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_REUT_CH_MISC_REFRESH_CTRL_REG, MC1_CH0_CR_REUT_CH_MISC_REFRESH_CTRL_REG, Controller, MC0_CH1_CR_REUT_CH_MISC_REFRESH_CTRL_REG, ch);
      MrcWriteCR (MrcData, Offset, ReutChMiscRefreshCtrl.Data);
    }

    En = (RankFeatureEnable >> 2) & 0x3; // ZQ
    ReutChMiscZqCtrl.Data              = 0;
    ReutChMiscZqCtrl.Bits.ZQ_Rank_Mask = MC0_CH0_CR_REUT_CH_MISC_ZQ_CTRL_ZQ_Rank_Mask_MAX;
    ReutChMiscZqCtrl.Bits.Always_Do_ZQ = 1;
    if (En == 1) {
      ReutChMiscZqCtrl.Bits.ZQ_Rank_Mask = ~RankBitMask;
    } else if (En > 1) {
      ReutChMiscZqCtrl.Bits.ZQ_Rank_Mask = 0; // Enable all ranks
    }
    if (En != 0) {
      Offset = OFFSET_CALC_MC_CH (MC0_CH0_CR_REUT_CH_MISC_ZQ_CTRL_REG, MC1_CH0_CR_REUT_CH_MISC_ZQ_CTRL_REG, Controller, MC0_CH1_CR_REUT_CH_MISC_ZQ_CTRL_REG, ch);
      MrcWriteCR (MrcData, Offset, ReutChMiscZqCtrl.Data);
    }

    // Enable CKE ranks - 1's to enable desired ranks
    En = (RankFeatureEnable >> 4) & 0x3;
    GetSetVal = 0;
    GetSetVal2 = MRC_INT64_MAX;
    if (En == 1) {
      GetSetVal = ~RankBitMask; // Enable all non-selected ranks
      GetSetVal2 = ~RankBitMask;
    } else if (En > 1) {
      GetSetVal = MRC_INT64_MAX; // Enable all ranks.
      GetSetVal2 = MRC_INT64_MAX;
    }
    if (En != 0) {
      MrcGetSetMcCh (MrcData, Controller, ch, GsmMccCkeOverride, WriteNoCache, &GetSetVal);
      MrcGetSetMcCh (MrcData, Controller, ch, GsmMccCkeOn, WriteNoCache, &GetSetVal2);
    }
  }

  return (UINT8) (MRC_BIT0 << ((Controller * Outputs->MaxChannels) + ch));
}

/**
  Programs REUT to run on the selected physical ranks for all channels in the system.

  @param[in] MrcData           - Pointer to MRC global data.
  @param[in] RankBitMask       - Bit mask of ranks to enable.
  @param[in] SkipRankL2P       - Boolean control over skipping Logical 2 Physical programming for Rank.
  @param[in] RankFeatureEnable - RankFeatureEnable is a bit mask that can enable CKE, Refresh or ZQ
                                 RankFeatureEnable[0] enables Refresh on all non-selected ranks
                                 RankFeatureEnable[1] enables Refresh on all ranks
                                 RankFeatureEnable[2] enables ZQ on all non-selected ranks
                                 RankFeatureEnable[3] enables ZQ on all ranks
                                 RankFeatureEnable[4] enables CKE on all non-selected ranks
                                 RankFeatureEnable[5] enables CKE on all ranks

  @retval Bit mask of all channel in the system for the selected rank.
**/
UINT8
SelectReutRanksAll (
  IN MrcParameters *const MrcData,
  IN UINT8                RankBitMask,
  IN BOOLEAN              SkipRankL2P,
  IN const UINT8          RankFeatureEnable
  )
{
  UINT8       Controller;
  UINT8       Channel;
  UINT8       McChBitMask;
  MrcOutput   *Outputs;

  Outputs     = &MrcData->Outputs;
  McChBitMask = 0;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      McChBitMask |= SelectReutRanks (MrcData, Controller, Channel, RankBitMask, SkipRankL2P, RankFeatureEnable);
    }
  }

  return McChBitMask;
}

/**
  Returns the index into the array MarginResult in the MrcOutput structure.

  @param[in] ParamV - Margin parameter

  @retval One of the following values: LastRxV(0), LastRxT (1), LastTxV(2), LastTxT (3), LastRcvEna (4),
                                       LastWrLevel (5), LastCmdT (6), LastCmdV (7)
**/
UINT8
GetMarginResultType (
  IN const UINT8 ParamV
  )
{
  switch (ParamV) {
    case WrV:
    case WrFan2:
    case WrFan3:
      return LastTxV;

    case WrT:
    case WrTLp4:
    case WrTLp5:
      return LastTxT;

    case RdV:
    case RdFan2:
    case RdFan3:
      return LastRxV;

    case RdT:
      return LastRxT;

    case RcvEna:
    case RcvEnaX:
      return LastRcvEna;

    case WrLevel:
      return LastWrLevel;

    case CmdT:
      return LastCmdT;

    case CmdV:
      return LastCmdV;

    default:
      //MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "GetMarginByte: Unknown Margin Parameter\n");
      break;
  }

  return 0; // Return LastRxV to point to the beginning of the array
}

/*
1D Margin Types:
RcvEn:   Shifts just RcvEn.  Only side effect is it may eat into read dq-dqs for first bit of burst
RdT:     Shifts read DQS timing, changing where DQ is sampled
WrT:     Shifts write DQ timing, margining DQ-DQS timing
WrDqsT:  Shifts write DQS timing, margining both DQ-DQS and DQS-CLK timing
RdV:     Shifts read Vref voltage for DQ only
WrV:     Shifts write Vref voltage for DQ only
WrLevel: Shifts write DQ and DQS timing, margining only DQS-CLK timing
WrTBit:  Shifts write DQ per bit timing.
RdTBit:  Shifts read DQ per bit timing.
RdVBit:  Shifts read DQ per bit voltage.

2D Margin Types (Voltage, Time)
RdFan2:  Margins both RdV and RdT at { (off, -2/3*off),  (off, 2/3*off) }
WrFan2:  Margins both WrV and WrT at { (off, -2/3*off),  (off, 2/3*off) }
RdFan3:  Margins both RdV and RdT at { (off, -2/3*off),  (5/4*off, 0),  (off, 2/3*off)  }
WrFan3:  Margins both WrV and WrT at { (off, -2/3*off),  (5/4*off, 0),  (off, 2/3*off)  }
*/
/**
  This function Reads MrcData structure and finds the minimum last recorded margin for param.
  Searches across all bytes and ranks in RankMask.

  @param[in]     MrcData         - Include all MRC global data.
  @param[in,out] MarginResult    - Data structure with the latest margin results.
  @param[in]     Param           - Defines the margin type
  @param[in]     RankMask        - Condenses down the results from multiple ranks
  @param[in]     ResultRank      - This rank will keep the results from multiple ranks

  @retval mrcWrongInputParameter if a bad Param is passed in, otherwise mrcSuccess.
**/
MrcStatus
GetMarginCh (
  IN     MrcParameters *const MrcData,
  IN OUT UINT16               MarginResult[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN     const UINT8          Param,
  IN     const UINT8          RankMask,
  IN     const UINT8          ResultRank
  )
{
  MrcOutput *Outputs;
  UINT16    *Margin1;
  UINT16    *Margin2;
  UINT32    ResultType;
  UINT32    Controller;
  UINT32    Channel;
  UINT32    Rank;
  UINT32    Byte;
  UINT32    Edge;
  UINT8     Scale;

  Outputs = &MrcData->Outputs;
  switch (Param) {
    case CmdV:
    case WrV:
    case WrT:
    case WrTLp4:
    case WrTLp5:
    case WrLevel:
    case RdV:
    case RdT:
    case RcvEna:
    case RcvEnaX:
      Scale = 10;
      break;

    case WrFan2:
    case WrFan3:
    case RdFan2:
    case RdFan3:
      Scale = 21 / 3;
      break;

    default:
      MRC_DEBUG_MSG (&MrcData->Outputs.Debug, MSG_LEVEL_ERROR, "GetMarginCh: Unknown Margin Parameter\n");
      return mrcWrongInputParameter;
  }

  ResultType = GetMarginResultType (Param);
  ResultType = MIN (MAX_RESULT_TYPE - 1, ResultType);
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (MrcChannelExist (MrcData, Controller, Channel)) {
        Margin2 = &MarginResult[ResultType][ResultRank][Controller][Channel][0][0];
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
            if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
              continue;
            }
            if ((1 << Rank) & RankMask) {
              Margin1 = &MarginResult[ResultType][Rank][Controller][Channel][Byte][0];
              for (Edge = 0; Edge < MAX_EDGES; Edge++) {
                if (Margin2[Edge] > Margin1[Edge]) {
                  Margin2[Edge] = Margin1[Edge];
                }
              } // Edge
            }
          } // Rank
        } // Byte
        // Scale results as needed
        for (Edge = 0; Edge < MAX_EDGES; Edge++) {
          Margin2[Edge] = (Margin2[Edge] * Scale) / 10;
        } // Edge
      }
    } // Channel
  } // Controller

  return mrcSuccess;
}


/**
  This function Reads MrcData structure and finds the minimum last recorded margin for param
  Searches across all bytes and ranks in RankMask

  @param[in]     MrcData          - Include all MRC global data.
  @param[in,out] MarginResult0    - Data structure with the latest margin results type 0.
  @param[in,out] MarginResult1    - Data structure with the latest margin results type 1.
  @param[in,out] MarginResult2    - Data structure with the latest margin results type 2.
  @param[in]     Param            - Defines the margin type
  @param[in]     Ranks            - Condenses down the results from multiple ranks

  @retval mrcWrongInputParameter if a bad Param is passed in, otherwise mrcSuccess.
**/
MrcStatus
GetPdaMargins (
  IN     MrcParameters *const MrcData,
  IN OUT UINT16               MarginResult0[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN OUT UINT16               MarginResult1[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN OUT UINT16               MarginResult2[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_BITS][MAX_EDGES],
  IN     const UINT8          Param,
  IN     const UINT8          Ranks
  )
{
  MrcOutput     *Outputs;
  MrcChannelOut *ChannelOut;
  MrcRankOut    *RankOut;
  UINT16        *Margin1;
  UINT8         ResultType;
  UINT8         Controller;
  UINT8         Channel;
  UINT8         Rank;
  UINT8         Byte;
  UINT8         Bit;
  UINT8         Edge;
  UINT8         MarginResultType;
  INT16         CurrentOff;
  INT16         GlobalCenter;
  INT16         MarginOffset;

  Outputs = &MrcData->Outputs;

  if (MarginResult0 != NULL) {
    MarginResultType = 0;
  } else if (MarginResult1 != NULL) {
    MarginResultType = 1;
  } else if (MarginResult2 != NULL) {
    MarginResultType = 2;
  } else {
    MRC_DEBUG_MSG(&Outputs->Debug, MSG_LEVEL_ERROR, "Margin arrays are all NULL! \n");
    return mrcFail;
  }

  ResultType = GetMarginResultType (Param);
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (!MrcChannelExist (MrcData, Controller, Channel)) {
        continue;
      }
      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if ((MrcRankExist (MrcData, Controller, Channel, Rank) & Ranks) == 0) {
          continue;
        }
        RankOut = &ChannelOut->Dimm[Rank / 2].Rank[Rank % 2];
        GlobalCenter = (INT16) MrcVrefDqToOffsetDdr4 ((UINT8) (RankOut->MR[mrMR6] & 0x7F));
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          CurrentOff = (INT16) MrcVrefDqToOffsetDdr4 (RankOut->Ddr4PdaMr6[Byte] & 0x7F);
          MarginOffset = ((MarginResultType == 0) ? 10 : 1 ) * (CurrentOff - GlobalCenter);
          for (Bit = 0; Bit < MAX_BITS; Bit++) {
            switch (MarginResultType) {
              case 2:
                Margin1 = &MarginResult2[Controller][Channel][Byte][Bit][0];
                break;
              case 1:
                Margin1 = &MarginResult1[Controller][Channel][Byte][0];
                break;
              case 0:
              default:
                Margin1 = &MarginResult0[ResultType][Rank][Controller][Channel][Byte][0];
                break;
            }
            for (Edge = 0; Edge < MAX_EDGES; Edge++) {
              if (Edge == 0) {
                Margin1[Edge] += MarginOffset;
              } else {
                Margin1[Edge] -= MarginOffset;
              }
              if ((INT16) Margin1[Edge] < 0) {
                Margin1[Edge] = 0;
              }
            } // for Edge
            if (MarginResultType != 2) {
              break;
            }
          }
        } // for Byte
      } // for Rank
    } // for Channel
  } // for Controller

  return mrcSuccess;
}


/**
  Use this function to retrieve the last margin results from MrcData

  @param[in]     MrcData         - Include all MRC global data.
  @param[in,out] MarginResult    - Data structure with the latest margin results.
  @param[in]     Param           - Defines the margin type
  @param[in]     RankIn          - Which rank of the host structure you want the result returned on
  @param[in]     Ranks           - Condenses down the results from multiple ranks

  @retval MarginResult structure has been updated if MrcStatus returns mrcSuccess.
  @retval Otherwise, mrcWrongInputParameter is returned if an incorrect Param is passed in.
**/
MrcStatus
GetMarginByte (
  IN     MrcParameters *const MrcData,
  IN OUT UINT16               MarginResult[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN     const UINT8          Param,
  IN     const UINT8          RankIn,
  IN     const UINT8          Ranks
  )
{
  MrcOutput *Outputs;
  UINT16    *Margin1;
  UINT16    *Margin2;
  UINT32    Controller;
  UINT32    Channel;
  UINT8     ResultType;
  UINT8     Rank;
  UINT8     Byte;
  UINT8     Edge;
  UINT8     Scale;

  Outputs = &MrcData->Outputs;
  switch (Param) {
    case WrV:
    case WrT:
    case WrTLp4:
    case WrTLp5:
    case WrLevel:
    case RdV:
    case RdT:
    case RcvEna:
    case RcvEnaX:
    case CmdT:
    case CmdV:
      Scale = 10;
      break;

    case WrFan2:
    case WrFan3:
    case RdFan2:
    case RdFan3:
      Scale = 21 / 3;
      break;

    default:
      MRC_DEBUG_MSG (&MrcData->Outputs.Debug, MSG_LEVEL_ERROR, "GetMarginByte: Unknown Margin Parameter\n");
      return mrcWrongInputParameter;
  }

  ResultType = GetMarginResultType (Param);
  ResultType = MIN (ResultType, MAX_RESULT_TYPE - 1);
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (MrcChannelExist (MrcData, Controller, Channel)) {
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
            if (MrcRankExist (MrcData, Controller, Channel, Rank) & Ranks) {
              Margin1 = &MarginResult[ResultType][RankIn][Controller][Channel][Byte][0];
              Margin2 = &MarginResult[ResultType][Rank][Controller][Channel][Byte][0];
              for (Edge = 0; Edge < MAX_EDGES; Edge++) {
                if (Margin1[Edge] > Margin2[Edge]) {
                  Margin1[Edge] = Margin2[Edge];
                }
              }
            }
          }
          // Scale results as needed
          Margin1 = &MarginResult[ResultType][RankIn][Controller][Channel][Byte][0];
          for (Edge = 0; Edge < MAX_EDGES; Edge++) {
            Margin1[Edge] = (Margin1[Edge] * Scale) / 10;
          }
        }
      }
    }
  }

  return mrcSuccess;
}

/**
  This function is use to "unscale" the MrcData last margin point
  GetMarginByte will scale the results for FAN margin
  This will unscale the results such that future tests start at the correct point

  @param[in]     MrcData      - Include all MRC global data.
  @param[in,out] MarginResult - Input array to be unscaled.
  @param[in]     Param        - Defines the margin type for proper scale selection.
  @param[in]     Rank         - Which rank of the host structure to work on

  @retval mrcSuccess
**/
MrcStatus
ScaleMarginByte (
  IN     MrcParameters *const MrcData,
  IN OUT UINT16               MarginResult[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN     const UINT8          Param,
  IN     const UINT8          Rank
  )
{
  MrcOutput *Outputs;
  UINT16    *Margin;
  UINT8     ResultType;
  UINT8     Controller;
  UINT8     Channel;
  UINT8     Byte;
  UINT8     Edge;

  // Calculate scale parameter based on param
  // Leave room for expansion in case other params needed to be scaled
  Outputs = &MrcData->Outputs;
  if ((Param == RdFan2) || (Param == RdFan3) || (Param == WrFan2) || (Param == WrFan3)) {
    ResultType = GetMarginResultType (Param);
    ResultType = MIN (MAX_RESULT_TYPE - 1, ResultType);
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
        if (MrcChannelExist (MrcData, Controller, Channel)) {
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            Margin = &MarginResult[ResultType][Rank][Controller][Channel][Byte][0];
            for (Edge = 0; Edge < MAX_EDGES; Edge++) {
              Margin[Edge] = (Margin[Edge] * 15) / 10;
            }
          }
        }
      }
    }
  }

  return mrcSuccess;
}

/**
  This function will return the rank used to store the results based on the Rank Mask passed in.
  Results will be stored in the first Rank existing in the RankMask.

  @param[in]  MrcData  - Include all MRC global data.
  @param[in]  RankMask - Bit mask of Ranks being margined.

  @retval mrcSuccess
**/
UINT8
GetRankToStoreResults (
  IN      MrcParameters *const MrcData,
  IN      UINT16               RankMask
  )
{
  UINT8              Rank;
  UINT8              RankLoop;
  MrcOutput         *Outputs;

  Outputs = &MrcData->Outputs;

  Rank = 0;
  if (RankMask == 0xFF) {
    return Rank;
  }
  // We return results on first available rank and RankIn is RankMask.
  for (RankLoop = 0; RankLoop < MAX_RANK_IN_CHANNEL; RankLoop++) {
    if ((1 << RankLoop) & RankMask & Outputs->ValidRankMask) {
    Rank = RankLoop;
    break;
    }
  }
  return Rank;
}

/**
  This function checks to see if the margin parameter is a rank based parameter.  These tend to be
  things which are controlled on the DRAM Mode Register side.

  @param[in]  MrcData - Pointer to MRC global data.
  @param[in]  Param   - The parameter to check.  Must be from MRC_MarginTypes.

  @retval BOOLEAN - TRUE if it is a rank based margin parameter.  Otherwise FALSE.
**/
BOOLEAN
IsPerRankMarginParam (
  IN MrcParameters *const MrcData,
  IN UINT8                Param
  )
{
  MrcOutput *Outputs;
  BOOLEAN   Ddr4;
  BOOLEAN   Lpddr;
  BOOLEAN   PerRankMp;

  Outputs = &MrcData->Outputs;
  Ddr4    = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  Lpddr   = Outputs->Lpddr;

  switch (Param) {
    case WrV:
    case WrFan2:
    case WrFan3:
      // WrV technology dependent
      PerRankMp = (Ddr4 || Lpddr);
      break;

    case CmdV:
      // CmdV technology dependent
      PerRankMp = Lpddr;
      break;

    default:
      PerRankMp = FALSE;
      break;
  }

  return PerRankMp;
}

/**
  This function is a helper function for ChangeMargin.
  It is used to resolve inconsistent interface of ChaneMargin which interprets rankIn as a rank number (0, 1, 2, 3,...)
  and in other cases as a rank mask.
  This function will receive rankIn and additional parameters which are required in order to determine if rankIn should
  be interpreted as a rank mask or as a rank number, and return the rank mask or 0 if not a rank mask.

  @param[in,out] MrcData      - Include all MRC global data.
  @param[in]     Param        - Includes parameter(s) to change including two dimensional.
  @param[in]     RankIn       - rankIn from ChangeMargin
  @param[in]     EnMultiCast  - To enable Multicast (broadcast) or single register mode

  @retval RankMask - the RankMask or 0 if not a RankMask
**/
UINT8
CalcRankMask (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          Param,
  IN     const UINT8          RankIn,
  IN     const UINT8          EnMultiCast
  )
{
  BOOLEAN PerRankControl;
  UINT8   RankMask;

  PerRankControl = IsPerRankMarginParam (MrcData, Param);
  if (PerRankControl) {
    if ((EnMultiCast == 1) && (RankIn == 0)) {
      // If EnMultiCast used and RankMask is 0 assume Rank Multicast
      RankMask = 0xF;
    } else {
      // If RankMask is not 0 do not override it
      RankMask = RankIn;
    }
  } else {
    // For non controllable per rank parameter don't use RankMask
    RankMask = 0;
  }

  return RankMask;
}

/**
  This function is a helper function for ChangeMargin.
  This function forms the correct Channel Mask based on the Margin Parameter, Channel, and Multicast settings.

  @param[in,out] MrcData      - Include all MRC global data.
  @param[in]     Param        - Includes parameter(s) to change including two dimensional.
  @param[in]     Controller   - 0-based Controller Index.
  @param[in]     Channel      - 0-based Channel Index.
  @param[in]     EnMultiCast  - To enable Multicast (broadcast) or single register mode

  @retval UINT16 - Channel Bit Mask.
**/
UINT16
CalcMcChannelMask (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          Param,
  IN           UINT8          Controller,
  IN           UINT8          Channel,
  IN     const UINT8          EnMultiCast
  )
{
  MrcOutput         *Outputs;
  UINT16             McChannelMask;
  UINT16             MaxChannels;

  Outputs = &MrcData->Outputs;
  MaxChannels = Outputs->MaxChannels;

  McChannelMask = 0;
  if ((Param == CmdV) || (Param == WrV)) {
    if (EnMultiCast) {
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          McChannelMask |= (1 << ((Controller) * (MaxChannels) + (Channel)));
        }
      }
    } else {
      McChannelMask = (1 << ((Controller) * (MaxChannels) + (Channel)));
    }
  }

  return McChannelMask;
}

/**
  This function is used by most margin search functions to change the underlying margin parameter.
  This function allows single search function to be used for different types of margins with minimal impact.
  It provides multiple different parameters, including 2D parameters like Read or Write FAN.
  It can work in either MultiCast or single register mode.

  @param[in,out] MrcData       - Include all MRC global data.
  @param[in]     param         - Includes parameter(s) to change including two dimensional.
  @param[in]     value0        - Selected value to program margin param to
  @param[in]     value1        - Selected value to program margin param to in 2D mode (FAN mode)
  @param[in]     EnMultiCast   - To enable Multicast (broadcast) or single register mode
  @param[in]     Controller    - Desired Memory Controller
  @param[in]     Channel       - Desired Channel
  @param[in]     rankIn        - Desired Rank - only used for the RxTBit, TxTBit, and RdVBit settings, and to propagate RdVref,
                                 for Ddr4 and Lpddr5 WrV we need to pass rank bit mask
  @param[in]     byte          - Desired byte offset register. For DDR4 PDA byte is interpreted as byte mask
  @param[in]     bitIn         - Desired bit offset
  @param[in]     UpdateMrcData - Used to decide if MRC host must be updated
  @param[in]     SkipWait      - Used to skip wait until all channel are done

  @retval MrcStatus -  if succeeded, return mrcSuccess
**/
MrcStatus
ChangeMargin (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          param,
  IN     const INT32          value0,
  IN     const INT32          value1,
  IN     const UINT8          EnMultiCast,
  IN     const UINT8          Controller,
  IN     const UINT8          Channel,
  IN     const UINT8          rankIn,
  IN     const UINT16         byte,
  IN     const UINT8          bitIn,
  IN     const UINT8          UpdateMrcData,
  IN     const UINT8          SkipWait
  )
{
  // Programs margin param to the selected value0
  // If param is a 2D margin parameter (ex: FAN), then it uses both value0 and value1
  //    For an N point 2D parameter, value1 can be an integer from 0 to (N-1)
  //    For per bit timing parameter, value1 is the sign of the shift
  // param = {0:RcvEna, 1:RdT, 2:WrT, 3: WrDqsT, 4:RdV, 5:WrV, 6:WrLevel,
  //               7:WrTBox, 8:WrTBit, 9:RdTBit, 10:RdVBit, 11:RdVBit1, 15:CmdV,
  //              17:RdFan2, 18:WrFan2, 33:RdFan3, 34:WrFan3}
  // Note: For Write Vref, the trained value and margin register are the same
  // Note: rank is only used for the RxTBit, TxTBit, RdVBit and RdVBit1 settings, and to propagate RdVref
  // Note: PerBit Settings (WrTBit, RdTBit, RdVBit, RdVBit1) provide all 8 offsets in value0

  MrcDebug          *Debug;
  MrcOutput         *Outputs;
  MrcControllerOut  *ControllerOut;
  MrcChannelOut     *CurrentChannelOut;
  MrcStatus         Status;
  GSM_GT            Group[MRC_CHNG_MAR_GRP_NUM];
  INT64             GetSetVal[MRC_CHNG_MAR_GRP_NUM];
  UINT32            GsmMode;
  UINT32            CurrentMc;
  UINT32            McStart;
  UINT32            McEnd;
  UINT32            ChannelStart;
  UINT32            ChannelEnd;
  UINT32            McChannelMask;
  UINT32            RankStart;
  UINT32            RankEnd;
  UINT32            ByteStart;
  UINT32            ByteEnd;
  UINT32            CurrentCh;
  UINT32            CurrentRank;
  UINT32            CurrentByte;
  UINT32            GrpIdx;
  UINT32            PiCenter;
  UINT8             BitValue;
  UINT8             rank;
  UINT8             Rank;
  UINT8             bit;
  UINT16            Max0;
  UINT16            MaxT;
  INT32             sign;
  INT32             v0;
  INT32             v0Input;
  INT32             v1;
  INT32             Min;
  BOOLEAN           UpdateGrp[MRC_CHNG_MAR_GRP_NUM];
  BOOLEAN           PdaMode;
  BOOLEAN           Ddr4;
  BOOLEAN           UnmatchedRx;
  UINT8             RankMask;
  UINT16            DeviceMask;
  GSM_GT            GsmGroup;

  Status            = mrcSuccess;
  Outputs           = &MrcData->Outputs;
  Debug             = &Outputs->Debug;
  Ddr4              = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  RankMask          = CalcRankMask (MrcData, param, rankIn, EnMultiCast);
  // Used for CMDV and WRV
  McChannelMask     = CalcMcChannelMask (MrcData, param, Controller, Channel, EnMultiCast);
  PdaMode           = FALSE;
  DeviceMask        = 1;
  UnmatchedRx       = (Outputs->RxMode == MrcRxModeUnmatchedRxWRload) || (Outputs->RxMode == MrcRxModeUnmatchedRxWPpath);
  GsmMode           = (UpdateMrcData) ? ForceWriteCached : ForceWriteUncached;
  for (v0 = 0; v0 < MRC_CHNG_MAR_GRP_NUM; v0++) {
    UpdateGrp[v0] = FALSE;
    Group[v0]     = GsmGtMax;
    GetSetVal[v0] = 0;
  }
  if (EnMultiCast == 0) {
    McStart = Controller;
    McEnd = Controller + 1;
    ChannelStart = Channel;
    ChannelEnd = Channel + 1;
    ByteStart = (UINT8) byte;
    ByteEnd = (UINT8) byte + 1;
  } else {
    McStart = 0;
    McEnd = MAX_CONTROLLER;
    ChannelStart = 0;
    ChannelEnd = Outputs->MaxChannels;
    ByteStart = 0;
    ByteEnd = Outputs->SdramCount;
  }
  // Pre-Process the margin numbers
  MaxT   = MAX_POSSIBLE_TIME;   // Maximum value for Time
  Max0   = 0;

  if ((param < RdV) || (param == WrLevel) || (param == RcvEnaX)) {
    // RcvEna, RdT, RdTN, RdTP, WrT, WrDqsT, WrLevel
    if (UnmatchedRx && ((param == RdT) || (param == RdTN) || (param == RdTP))) {
      MaxT = MAX_POSSIBLE_UNMATCHED_RX_TIME;
    }
    Max0 = MaxT;
  } else if ((param == WrTBit) || (param == RdTBit) || (param == RdVBit) || (param == RdVBit1) || (param == WrTLp4)) {
    Max0 = 0xFF;
  } else if ((param == RdV) || (param == RdFan2) || (param == RdFan3)) {
    Max0 = GetVrefOffsetLimits (MrcData, param); // Vref for RdV and RdFan modes
  } else if (param == WrTLp5) {
    MrcGetSetLimits (MrcData, TxDqDelay, NULL, &GetSetVal[0], NULL);
    Max0 = (UINT16) GetSetVal[0];
  }
  // Pre-Process the margin numbers.  Calculate 2D points based on FAN slopes
  v0    = value0;
  sign  = (2 * value1 - 1);

  // For Fan3, optimize point orders to minimize Vref changes and # of tests required
  if (param >= RdFan3) {
    //   RdFan3, WrFan3
    sign = ((3 * value1 - 5) * value1) / 2;   // Translates to {0:0, 1:-1, 2:+1}
    if (value1 == 0) {
      v0 = (5 * value0) / 4;
    }
  }

  v1 = (sign * value0) / 3;

  // Value parameter checking is handled within MrcUpdateVref for WrV and CmdV
  if ((param != WrV) && (param != WrFan2) && (param != WrFan3) && (param != CmdV)) {
    Min = (-1) - Max0;
    v0 = RANGE (v0, Min, Max0);
  }

  Min = (-1) - MaxT;
  v1 = RANGE (v1, Min, MaxT);

  // Rank = 0xFF - all rank , only apply to WrV with DDR4
  // rank param only apply for RcvEnX,and WrV in DDR4
  // DDR4 will use RanBitMask only to support per dimm optimization
  rank          = (rankIn >= MAX_RANK_IN_CHANNEL) ? 0 : rankIn;

  switch (param) {
    case RcvEna:
      UpdateGrp[0]  = TRUE;
      GetSetVal[0]  = v0;
      Group[0]      = RecEnOffset;
      break;

    case RdT:
      UpdateGrp[0]  = TRUE;
      GetSetVal[0]  = v0;
      Group[0]      = RxDqsOffset;
      break;

    case WrT:
      UpdateGrp[0]  = TRUE;
      GetSetVal[0]  = v0;
      Group[0]      = TxDqOffset;
      break;

    case WrDqsT:
      UpdateGrp[0]  = TRUE;
      GetSetVal[0]  = v0;
      Group[0]      = TxDqsOffset;
      break;

    case RdV:
      UpdateGrp[0]  = TRUE;
      GetSetVal[0]  = v0;
      Group[0]      = RxVrefOffset;
      break;

    case RcvEnaX:
      v0Input = v0; // save the input offset (after min/max truncate)
      for (CurrentMc = McStart; CurrentMc < McEnd; CurrentMc++) {
        for (CurrentCh = ChannelStart; CurrentCh < ChannelEnd; CurrentCh++) {
          if (MrcChannelExist (MrcData, CurrentMc, CurrentCh)) {
            v0 = v0 * 4;
            for (CurrentByte = ByteStart; CurrentByte < ByteEnd; CurrentByte++) {
              for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
                if (MrcRankExist (MrcData, CurrentMc, CurrentCh, Rank)) {
                  // the assumption is that we are @ 1 Qclk before edge
                  GetSetVal[0] = v0;
                  MrcGetSetStrobe (
                    MrcData,
                    CurrentMc,
                    CurrentCh,
                    Rank,
                    CurrentByte,
                    RecEnDelay,
                    GsmMode | WriteOffsetUncached,
                    &GetSetVal[0]
                    );
                }
              }
            }
          } // if channel exists
          v0 = v0Input; // restore v0 for next channel
        } // for CurrentCh
      } // for CurrentMc
      break;

    case WrTLp5:
    case WrTLp4:
      if (param == WrTLp4) {
        // Determine the number of PI ticks to get 500ps.  TxDqs + 500ps + (32 for Gear1, 96 for Gear2) Pi ticks is the center point: v0 = 0;
        MrcGetTdqs2dqCenter (MrcData, &PiCenter);
        PiCenter = MrcPicoSec2PiTick (MrcData, PiCenter);
      } else {
        //LP5
        PiCenter = 0;
      }
      for (CurrentMc = McStart; CurrentMc < McEnd; CurrentMc++) {
        for (CurrentCh = ChannelStart; CurrentCh < ChannelEnd; CurrentCh++) {
          if (MrcChannelExist (MrcData, CurrentMc, CurrentCh)) {
            for (CurrentByte = ByteStart; CurrentByte < ByteEnd; CurrentByte++) {
              if (param == WrTLp4) {
                // WrTLp4 is offset from TxDqsDelay
                MrcGetSetStrobe (
                  MrcData,
                  CurrentMc,
                  CurrentCh,
                  rankIn,
                  CurrentByte,
                  TxDqsDelay,
                  ReadFromCache,
                  &GetSetVal[0]
                  );
                GetSetVal[0] = GetSetVal[0] + PiCenter + v0 + (Outputs->Gear2 ? 96 : 32);
              } else {
                GetSetVal[0] = PiCenter + v0;
              }
              MrcGetSetStrobe (
                MrcData,
                CurrentMc,
                CurrentCh,
                rankIn,
                CurrentByte,
                TxDqDelay,
                GsmMode,
                &GetSetVal[0]
                );
            } // CurrentByte
          } // MrcChannelExist
        } // CurrentCh
      } // CurrentMc
      break;

    case CmdV:
      MrcUpdateVref (MrcData, McChannelMask, RankMask, byte, param, v0, UpdateMrcData, FALSE, SkipWait, TRUE);
      break;

    case WrV:
    case WrFan2:
    case WrFan3:
      PdaMode     = (Ddr4) && (byte != 0);
      DeviceMask  = PdaMode ? byte  : 1;
      MrcUpdateVref (MrcData, McChannelMask, RankMask, DeviceMask, param, v0, UpdateMrcData, PdaMode, SkipWait, TRUE);
      if ((param == WrFan2) || (param == WrFan3)) {
        // Update TxDqOffset
        GetSetVal[1]  = v1;
        Group[1]      = TxDqOffset;
        UpdateGrp[1]  = TRUE;
      }
      break;

    // Read margin in FAN modes. Update RxDqsOffset and ReadVrefOffset
    case RdFan2:
    case RdFan3:
      GetSetVal[0]  = v0;
      Group[0]      = RxVrefOffset;
      GetSetVal[1]  = v1;
      Group[1]      = RxDqsOffset;
      UpdateGrp[0]  = TRUE;
      UpdateGrp[1]  = TRUE;
      GsmMode       = ForceWriteCached;
      break;

    case WrLevel: // Write DQ and DQS timing, margining only DQS-CLK timing
      GetSetVal[0]  = v0;
      Group[0]      = TxDqOffset;
      GetSetVal[1]  = v0;
      Group[1]      = TxDqsOffset;
      UpdateGrp[0]  = TRUE;
      UpdateGrp[1]  = TRUE;
      GsmMode       = ForceWriteCached;
      break;

    case WrTBit:  // Write DQ per BIT timing
      for (CurrentMc = McStart; CurrentMc < McEnd; CurrentMc++) {
        for (CurrentCh = ChannelStart; CurrentCh < ChannelEnd; CurrentCh++) {
          if (MrcChannelExist (MrcData, CurrentMc, CurrentCh)) {
            ControllerOut = &MrcData->Outputs.Controller[CurrentMc];
            CurrentChannelOut = &ControllerOut->Channel[CurrentCh];
            for (CurrentByte = ByteStart; CurrentByte < ByteEnd; CurrentByte++) {
               for (bit = 0; bit < MAX_BITS; bit++) {
                BitValue     = (((UINT32) value0) >> (4 * bit)) & 0xF;
                GetSetVal[0] = BitValue;
                // For Per Bits, they may exist in the same register.  So we always update the register cache.
                // Otherwise, the value gets corrupted.
                MrcGetSetBit (MrcData, CurrentMc, CurrentCh, rank, CurrentByte, bit, TxDqBitDelay, ReadCrWriteCached, &GetSetVal[0]);
                if (UpdateMrcData) {
                  CurrentChannelOut->TxDqPb[rank][CurrentByte][bit].Center = BitValue;
                }
              } // bit
            } // CurrentByte
          } // MrcChannelExist
        } // CurrentCh
      } // CurrentMc
      //MrcFlushRegisterCachedData (MrcData);
      break;

    case RdTBit:  // Read DQ per BIT timing
      for (CurrentMc = McStart; CurrentMc < McEnd; CurrentMc++) {
        ControllerOut = &MrcData->Outputs.Controller[CurrentMc];
        for (CurrentCh = ChannelStart; CurrentCh < ChannelEnd; CurrentCh++) {
          if (MrcChannelExist (MrcData, CurrentMc, CurrentCh)) {
            CurrentChannelOut = &ControllerOut->Channel[CurrentCh];
            for (CurrentByte = ByteStart; CurrentByte < ByteEnd; CurrentByte++) {
              for (bit = 0; bit < MAX_BITS; bit++) {
                BitValue     = (((UINT32) value0) >> (4 * bit)) & 0x0F;
                GetSetVal[0] = BitValue;
                // For Per Bits, they may exist in the same register.  So we always update the register cache.
                // Otherwise, the value gets corrupted.
                // @todo change getset to use Controller
                MrcGetSetBit (MrcData, CurrentMc, CurrentCh, rank, CurrentByte, bit, RxDqsBitDelay, ReadCrWriteCached, &GetSetVal[0]);
                if (UpdateMrcData) {
                  CurrentChannelOut->RxDqPb[rank][CurrentByte][bit].Center = BitValue;
                }
              } // bit
            } // CurrentByte
          } // MrcChannelExist
        } // CurrentCh
      } // CurrentMc
      //MrcFlushRegisterCachedData (MrcData);
      break;

    case RdVBit:  // Read DQ per BIT Voltage
    case RdVBit1:
      GsmGroup = (param == RdVBit) ? RxVoc : RxVocUnmatched;
      if (rankIn >= MAX_RANK_IN_CHANNEL) {
        RankStart     = 0;
        RankEnd       = MAX_RANK_IN_CHANNEL;
      } else {
        RankStart     = rank;
        RankEnd       = rank + 1;
      }
      for (CurrentMc = McStart; CurrentMc < McEnd; CurrentMc++) {
        ControllerOut = &MrcData->Outputs.Controller[CurrentMc];
        for (CurrentCh = ChannelStart; CurrentCh < ChannelEnd; CurrentCh++){
          if (MrcChannelExist (MrcData, CurrentMc, CurrentCh)) {
            CurrentChannelOut = &ControllerOut->Channel[CurrentCh];
            for (CurrentRank = RankStart; CurrentRank < RankEnd; CurrentRank++) {
              for (CurrentByte = ByteStart; CurrentByte < ByteEnd; CurrentByte++) {
                for (bit = 0; bit < MAX_BITS; bit++) {
                  BitValue     = (((UINT32) value0) >> (4 * bit)) & 0xF;
                  GetSetVal[0] = BitValue;
                  // For Per Bits, they may exist in the same register.  So we always update the register cache.
                  // Otherwise, the value gets corrupted.
                  MrcGetSetBit (MrcData, CurrentMc, CurrentCh, CurrentRank, CurrentByte, bit, GsmGroup, WriteToCache, &GetSetVal[0]);
                  if (UpdateMrcData) {
                    CurrentChannelOut->RxDqVrefPb[CurrentRank][CurrentByte][bit].Center = BitValue;
                  }
                }
              } // bit
            } // CurrentByte
          } // MrcChannelExist
        } // CurrentRank
      } // CurrentCh
      MrcFlushRegisterCachedData (MrcData);
      break;

    default:
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Function ChangeMargin, Invalid parameter %d\n", param);
      return mrcWrongInputParameter;
  } // end switch (param)

  for (GrpIdx = 0; GrpIdx < MRC_CHNG_MAR_GRP_NUM; GrpIdx++) {
    if (UpdateGrp[GrpIdx] == FALSE) {
      continue;
    }
    // Write CR
    for (CurrentMc = McStart; CurrentMc < McEnd; CurrentMc++) {
      for (CurrentCh = ChannelStart; CurrentCh < ChannelEnd; CurrentCh++) {
        if (MrcChannelExist (MrcData, CurrentMc, CurrentCh)) {
          for (CurrentByte = ByteStart; CurrentByte < ByteEnd; CurrentByte++) {
            MrcGetSetChStrb (
              MrcData,
              CurrentMc,
              CurrentCh,
              CurrentByte,
              Group[GrpIdx],
              GsmMode,
              &GetSetVal[GrpIdx]
              );
          } // CurrentByte
        } //MrcChannelExist
      } // CurrentCh
    } // Controller
  } // GrpIdx

  return Status;
}

/**
  This procedure returns the minimal required eye height for a given training step.
  This information is subsequently used differently for making decisions, e.g., MRCFailure, PDA writing, etc.

  @param[in,out] MrcData        - Include all MRC global data.
  @param[in]     EarlyCentering - Is Step an Early Training step.

  return MinWidth UINT8
**/
UINT8
GetMinRequiredEyeWidth (
  IN MrcParameters *const MrcData,
  IN BOOLEAN              EarlyCentering
)
{
  const MrcInput    *Inputs;
  const MrcOutput   *Outputs;
  UINT8             MinWidth;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;

  if ((Outputs->DdrType == MRC_DDR_TYPE_DDR4) && (Outputs->Frequency >= f2400)) {
    MinWidth = 4;
  } else if ((Inputs->MemoryProfile != STD_PROFILE) || (EarlyCentering)) {
    MinWidth = 1;
  } else {
    MinWidth = 8;
  }

  return MinWidth;
}

/**
  Set default CPU Read Vref for all supported DDR technologies

  @param[in, out] MrcData      - Include all MRC global data.
  @param[in]      PhyInit      - TRUE if the function is called from PHY init.
  @param[in]      Print        - Print results.

  @retval none
**/
void
MrcSetDefaultRxVref (
  IN OUT MrcParameters *const MrcData,
  IN     BOOLEAN              PhyInit,
  IN     BOOLEAN              Print
  )
{
  UINT32        Controller;
  UINT32        Channel;
  UINT16        CPUImpedance;
  UINT8         MaxChannels;
  BOOLEAN       Lpddr;
  BOOLEAN       Lpddr5;
  BOOLEAN       Ddr4;
  BOOLEAN       Lp4x;
  UINT32        EffPullUp;
  UINT32        PuDeltaV;
  UINT32        Voh;
  UINT32        DramRon;
  UINT8         Rank;
  UINT8         NumRanks;
  MrcInput      *Inputs;
  MrcOutput     *Outputs;
  MrcDdrType    DdrType;
  MrcProfile    Profile;
  MrcVddSelect  DramVdd;
  MrcChannelOut *ChannelOut;
  MrcControllerOut  *ControllerOut;
  LPDDR4_MODE_REGISTER_3_TYPE  *Mr3;
  MrcStatus     Status;

  Inputs      = &MrcData->Inputs;
  Outputs     = &MrcData->Outputs;
  DdrType     = Outputs->DdrType;
  Profile     = Inputs->MemoryProfile;
  MaxChannels = Outputs->MaxChannels;
  DramVdd     = Outputs->VddVoltage[Profile];

  Ddr4        = (DdrType == MRC_DDR_TYPE_DDR4);
  Lpddr5      = (DdrType == MRC_DDR_TYPE_LPDDR5);
  Lpddr       = Outputs->Lpddr;
  Lp4x        = Outputs->Lp4x;

  if (Ddr4) {
    MrcSetDefaultRxVrefDdr4 (MrcData, Print, PhyInit, PhyInit);
  } else {
    if (Lpddr) {
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        ControllerOut = &Outputs->Controller[Controller];
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (MrcChannelExist (MrcData, Controller, Channel)) {
            ChannelOut  = &ControllerOut->Channel[Channel];
            if (PhyInit) {
              // This is tied to the Pull Up Calibration selected in the LPDDR4 MRs, but we can't read this in PHY init as they have not been set up yet; so use hardcodes.
              Voh = ((Lpddr5) ? DramVdd / 2 : ((Outputs->Lp4x) ? ((Inputs->A0) ? 420 : 300) : 440)); // mV
            } else {
              Mr3 = (LPDDR4_MODE_REGISTER_3_TYPE *) &ChannelOut->Dimm[dDIMM0].Rank[0].MR[mrIndexMR3];
              // Voh =
              //        Lpddr5 = DramVdd / 2
              //        Lppdr4 = (PullUpCal == 1) ? Vddq/3 : Vddq/2.5
              //        Lpddr4x = (PullUpCal == 1) ? Vddq * 0.5 : Vddq * 0.6
              if (Lpddr5) {
                Voh = DramVdd / 2;
              } else if (Lp4x) {
                Voh = (Mr3->Bits.PullUpCal) ? DIVIDEROUND (DramVdd * ((Inputs->A0) ? 7 : 5), 10) : DIVIDEROUND (DramVdd * 6, 10); // mV
              } else {
                Voh = (Mr3->Bits.PullUpCal) ? DIVIDEROUND (DramVdd, 3) : DIVIDEROUND (DramVdd * 2, 5);
              }
            }
            PuDeltaV = DramVdd - Voh;
            if (PhyInit) {
              CPUImpedance = Inputs->RcompTarget[RdOdt];
            } else {
              Status = CalcRxDqOdtAverageByteImpedance(MrcData, (UINT8)Controller, (UINT8)Channel, &CPUImpedance);
              if (mrcSuccess != Status) {
                MRC_DEBUG_MSG (&Outputs->Debug, MSG_LEVEL_ERROR, "MrcSetDefaultRxVref error %d\n", Status);
              }
            }
            if (MRC_POWER_TRAINING_DEBUG) {
              MRC_DEBUG_MSG(&Outputs->Debug, MSG_LEVEL_NOTE, "MrcSetDefaultRxVref CPUImpedance = %d, Inputs->RcompTarget[RdOdt] = %d \n", CPUImpedance, Inputs->RcompTarget[RdOdt]);
            }
            EffPullUp = PuDeltaV * CPUImpedance;
            EffPullUp = DIVIDEROUND (EffPullUp, Voh);

            // We need to account for DRAM Ron
            if (PhyInit) {
              DramRon = 40;
            } else {
              NumRanks = 0;
              DramRon = 0;
              for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
                if (MrcRankExist(MrcData, Controller, Channel, Rank)) {
                  Mr3 = (LPDDR4_MODE_REGISTER_3_TYPE *)&ChannelOut->Dimm[Rank / MAX_RANK_IN_DIMM].Rank[(Rank % MAX_RANK_IN_DIMM)].MR[mrIndexMR3];
                  DramRon += 240 / (Mr3->Bits.PdDriveStrength);
                  NumRanks++;
                }
              }
              if (NumRanks > 0) {
                DramRon /= NumRanks;
              }
            }

            MrcSetIdealRxVref (MrcData, Controller, Channel, EffPullUp, DramRon, CPUImpedance, Print);
          }
        } // Channel
      } // Controller
    } // Lpddr
   // @todo DDR5?
  }
}

/**
  This procedure is meant to handle basic timing centering, places strobe in the middle of the data eye,
  for both read and write DQ/DQS using a very robust, linear search algorthim.

  @param[in,out] MrcData        - Include all MRC global data.
  @param[in]     param          - {0:RcvEn, 1:RdT, 2:WrT, 3: WrDqsT, 4:RdV, 5:WrV, 6:WrLevel,
                                   8:WrTBit, 9:RdTBit, 10:RdVBit,
                                   16:RdFan2, 17:WrFan2, 32:RdFan3, 32:WrFan3, 34:RdTN, 35:RdTP}
                                   ONLY RdT and WrT are allowed in this function
  @param[in]     ResetPerBit    - Option to Reset PerBit Deskew to middle value before byte training
  @param[in]     StepSize       - Step size. 0 defaults to StepSize = 1, 255 triggers per-rank centering on RcvEnaX with StepSize = 1.
  @param[in]     loopcount      - loop count
  @param[in]     MsgPrint       - Show debug prints
  @param[in]     EarlyCentering - Execute as early centering routine

  @retval MrcStatus -  If succeeded, return mrcSuccess
**/
MrcStatus
DQTimeCentering1D (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          param,
  IN     const UINT8          ResetPerBit,
  IN     const UINT8          StepSize,
  IN     const UINT8          loopcount,
  IN     BOOLEAN              MsgPrint,
  IN     BOOLEAN              EarlyCentering
  )
{
  const MrcInput    *Inputs;
  MrcIntOutput      *MrcIntData;
  const MRC_FUNCTION *MrcCall;
  MrcDebug          *Debug;
  MrcDebugMsgLevel   DebugLevel;
  MrcOutput         *Outputs;
  MrcControllerOut  *ControllerOut;
  MrcChannelOut     *ChannelOut;
  MrcStatus         Status;
  MrcStatus         ChMarginStatus;
  UINT64            ErrStatus;
  INT64             GetSetVal;
  INT64             GetSetMax;
  INT64             GetSetValRxDqs;
  INT16             *CurrentPS;
  INT16             *CurrentPE;
  INT16             *LargestPS;
  INT16             *LargestPE;
  INT32             ByteCenter[MAX_SDRAM_IN_DIMM];
  INT16             LargestPSCh[MAX_CONTROLLER][MAX_CHANNEL];
  INT16             LargestPECh[MAX_CONTROLLER][MAX_CHANNEL];
  INT16             CurrentPassingStart[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  INT16             CurrentPassingEnd[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  INT16             LargestPassingStart[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  INT16             LargestPassingEnd[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  INT16             cWidth;
  INT16             lWidth;
  INT16             Center;
  INT32             RankCenter;
  INT16             DqsDelay;
  INT16             DqsStart;
  INT16             DqsStop;
  INT16             RxDqsMin;
  INT16             RxDqsMax;
  INT32             Vref;
  INT32             RxDqsP;
  INT32             RxDqsN;
  UINT16            *Margin;
  UINT16            Start;
  UINT16            End;
  UINT8             CurrentRxVref;
  UINT32            Tdqs2dqCenterFs;
  UINT16            Result;
  UINT8             Controller;
  UINT8             Channel;
  UINT8             Rank;
  UINT8             RankMask;
  UINT8             RankRx;
  UINT8             Byte;
  UINT8             Step;
  UINT8             MinWidth;
  UINT8             McChBitMask;
  UINT8             MaxChannels;
  UINT8             SdramCount;
  UINT8             chTmpError;
  UINT32            Index;
  UINT32            UiMask;
  BOOLEAN           Pass;
  BOOLEAN           Ddr4;
  //BOOLEAN           Ddr5;
  BOOLEAN           Lpddr4;
  BOOLEAN           Lpddr5;
  BOOLEAN           Lpddr;
  BOOLEAN           EyeTooSmall[MAX_CONTROLLER][MAX_CHANNEL][MAX_RANK_IN_CHANNEL];
  BOOLEAN           IsCachedOffset;
  GSM_GT            GroupType;
#ifdef MRC_DEBUG_PRINT
// @todo - Re-enable code after upper limit of 1D for LP5 is found.
//  UINT64            BitLaneFailures[MAX_CONTROLLER][MAX_CHANNEL][MRC_1D_ERROR_LEN];
  UINT8             BitErrStatus[MAX_SDRAM_IN_DIMM];
  UINT64            ErrorCount;
//  UINT8             BitCount;
  const char        *DelayString;
  BOOLEAN           Overflow;
  UINT8             SpaceCount;
  //UINT8             MaxBitCount;
#endif

  Inputs        = &MrcData->Inputs;
  MrcIntData    = (MrcIntOutput *) MrcData->IntOutputs.Internal;
  MrcCall       = Inputs->Call.Func;
  Outputs       = &MrcData->Outputs;
  Debug         = &Outputs->Debug;
  McChBitMask   = Outputs->McChBitMask;
  MaxChannels   = Outputs->MaxChannels;
  SdramCount    = Outputs->SdramCount;
  Status        = mrcSuccess;
  ChMarginStatus = mrcSuccess;
  Center        = 0;
  RankCenter    = 0;
  Step          = 1;
  DqsStop       = 0;
  CurrentRxVref = 0;
  DqsStart      = 0;
  DqsStop       = 0;
  Ddr4          = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  //Ddr5          = (Outputs->DdrType == MRC_DDR_TYPE_DDR5);
  Lpddr4        = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR4);
  Lpddr5        = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5);
  Lpddr         = (Lpddr4 || Lpddr5);
  DebugLevel    = MsgPrint ? MSG_LEVEL_NOTE : MSG_LEVEL_NEVER;
  MinWidth      = GetMinRequiredEyeWidth (MrcData, EarlyCentering);
  MrcCall->MrcSetMem ((UINT8 *) EyeTooSmall, sizeof (EyeTooSmall), FALSE);
  MrcCall->MrcSetMem ((UINT8 *) ByteCenter, sizeof (ByteCenter), 0);
  MrcCall->MrcSetMem ((UINT8 *) LargestPSCh, sizeof (LargestPSCh), 0);
  MrcCall->MrcSetMem ((UINT8 *) LargestPECh, sizeof (LargestPECh), 0);
  IsCachedOffset = FALSE; //In 1D sweep we use absolute value for CmdV and WrV
  Vref = 0;
  if ((param != RdT) && (param != RdTN) && (param != RdTP) && (param != WrT) && (param != RcvEnaX)  && (param != WrV) && (param != RdV) && (param != CmdV) && (param != WrTLp4) && (param != WrTLp5)) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "DataTimeCentering1D: Unknown Margin Parameter\n");
    return mrcWrongInputParameter;
  }

  if ((param == CmdV) && (Inputs->MemoryProfile == STD_PROFILE)) {
    Step = 2;
  }
  GetSetValRxDqs = 32; //for initial RdT DqsDelay
  if ((param == WrV) || (param == CmdV) || (param == RdV)) {
    DqsStop = GetVrefOffsetLimits (MrcData, param);
    DqsStart = -1 * DqsStop;
  } else if (param == WrTLp4) {
    MrcGetTdqs2dqCenter (MrcData, &Tdqs2dqCenterFs);
    DqsStart = -1 * (UINT16) MrcPicoSec2PiTick (MrcData, Tdqs2dqCenterFs);
    DqsStop = (UINT16) MrcPicoSec2PiTick (MrcData, Tdqs2dqCenterFs);
  } else if (param == WrTLp5) {
    // For Lp5 TxDqDelay limit is 2047 and we were sweeping the entire range
    MrcGetSetLimits (MrcData, TxDqDelay, &GetSetVal, &GetSetMax, NULL);
    DqsStart = ((MRC_LP5_TXDQ_CENTER - MRC_LP5_TXDQ_RANGE) > GetSetVal) ? (MRC_LP5_TXDQ_CENTER - MRC_LP5_TXDQ_RANGE) : (INT16) GetSetVal;
    DqsStop = ((MRC_LP5_TXDQ_CENTER + MRC_LP5_TXDQ_RANGE) < GetSetMax) ? (MRC_LP5_TXDQ_CENTER + MRC_LP5_TXDQ_RANGE) : (INT16) GetSetMax;
  } else if (((param == RdT) || (param == RdTP) || (param == RdTN)) && ((Outputs->RxMode == MrcRxModeUnmatchedRxWRload) || (Outputs->RxMode == MrcRxModeUnmatchedRxWPpath))) {
    MrcCalcCurrentDelayRx (MrcData, &RxDqsP, &RxDqsN);
    MrcGetSetLimits(MrcData, RxDqsNDelay, NULL, &GetSetMax, NULL); // Assumption here is that P and N have the same limits.

    if (param == RdT) {
      RxDqsMin = (INT16) MIN(RxDqsP, RxDqsN);
      RxDqsMax = (INT16) MAX(RxDqsP, RxDqsN);
    } else if (param == RdTP) {
      RxDqsMin = (INT16) RxDqsP;
      RxDqsMax = (INT16) RxDqsP;
    } else {
      RxDqsMin = (INT16) RxDqsN;
      RxDqsMax = (INT16) RxDqsN;
    }
    DqsStart = (INT16) GetSetValRxDqs + RxDqsMax;
    DqsStop = (INT16) GetSetMax - ((INT16) GetSetValRxDqs + RxDqsMin);
    DqsStart = -(MIN (MAX_POSSIBLE_UNMATCHED_RX_TIME, DqsStart));
    DqsStop = MIN (MAX_POSSIBLE_UNMATCHED_RX_TIME, DqsStop);
  } else {
    DqsStart  = -MAX_POSSIBLE_TIME;
    DqsStop   = MAX_POSSIBLE_TIME;
  }

  if (StepSize != 0 && StepSize != 255) {
    Step = StepSize;
  }


  if (param == RcvEnaX) {
    SetupIOTestBasicVA (MrcData, McChBitMask, (Outputs->Lpddr) ? (loopcount - 3) : (loopcount - 1), NSOE, 0, 0, 8, PatWrRd, 0, 0);
    Outputs->DQPat = (Outputs->Lpddr) ? RdRdTA_All : RdRdTA;
  } else if (param == CmdV) {
    SetupIOTestCADB (MrcData, McChBitMask, loopcount, NSOE, 1, 0);
  } else if ((param == WrTLp5) && !(Outputs->Lp5WeakWrTimingDone)) { //only for WeakWriteTiming centering on LP5
    SetupIOTestBasicVA (MrcData, McChBitMask, loopcount, NSOE, 0, 0, 8, PatWrRd, 0, 1);
    Outputs->DQPat = StaticPattern;
  } else {
    SetupIOTestBasicVA (MrcData, McChBitMask, loopcount, NSOE, 0, 0, 8, PatWrRd, 0, 0);
  }

  // Program chunk mask for RxDqsP/N.
  // This is set to all chunks in SetupIOTest, so needs to be done after calling SetupIOTest.
  if ((param == RdTP) || (param == RdTN)) {
    // For RxDqsP check only even chunks
    UiMask = 0x5555;
    if (param == RdTN) {
      // For RxDqsN check only odd chunks
      UiMask = UiMask << 1;
    }
    MrcSetChunkAndClErrMsk (MrcData, 0xFF, UiMask);
  }

#ifdef MRC_DEBUG_PRINT
  switch (param) {
    case RcvEnaX :
      DelayString = RcvEnDelayString;
      break;
    case WrV :
      DelayString = WrVDelayString;
      break;
    case RdV :
      DelayString = RdVDelayString;
      break;
    case CmdV:
      DelayString = CmdVDelayString;
      break;
    case WrTLp5:
      DelayString = TxDqDelayString;
      break;
    default :
      DelayString = DqsDelayString;
  }
#endif
  // Reset PerBit Deskew to middle value before byte training
  // Write timing offset for bit[x] of the DQ byte. Linear from 0-MAX, each step size is tQCLK/64
  // Read timing offset for bit[x] of the DQ byte. Linear from 0-MAX, each step size is tQCLK/64
  if (ResetPerBit == 1) {
    GroupType = ((param == RdT) || (param == RdTN) || (param == RdTP)) ? RxDqsBitDelay : TxDqBitDelay;
    MrcGetSetLimits (MrcData, GroupType, NULL, &GetSetVal, NULL);
    GetSetVal = (((UINT8) GetSetVal) + 1) / 2;
    MrcGetSetBit (MrcData, MAX_CONTROLLER, MAX_CHANNEL, MAX_RANK_IN_CHANNEL, MAX_SDRAM_IN_DIMM, MAX_BITS, GroupType, ReadCrWriteCached, &GetSetVal);

    if ((param == WrT) || (param == WrTLp4) || (param == WrTLp5)) {
      MrcGetSetLimits (MrcData, TxDqsBitDelay, NULL, &GetSetVal, NULL);
      GetSetVal = (((UINT8) GetSetVal) + 1) / 2;
      MrcGetSetStrobe (MrcData, MAX_CONTROLLER, MAX_CHANNEL, MAX_RANK_IN_CHANNEL, MAX_SDRAM_IN_DIMM, TxDqsBitDelay, ReadCrWriteCached, &GetSetVal);
    }

    //MrcFlushRegisterCachedData (MrcData);
  }
  // Center all Ranks
  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
#ifdef MRC_DEBUG_PRINT
    if (Outputs->ValidRankMask & (MRC_BIT0 << Rank)) {
      MRC_DEBUG_MSG (Debug, DebugLevel, "Rank = %d\nMc\t\t", Rank);
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          MRC_DEBUG_MSG (Debug, DebugLevel, "%d", Controller);
          SpaceCount = (2 * MaxChannels * SdramCount) - 1;
          for (Index = 0; Index < SpaceCount; Index++) {
            MRC_DEBUG_MSG (Debug, DebugLevel, " ");
          }
        }
      }
      MRC_DEBUG_MSG (Debug, DebugLevel, "\nChannel\t\t");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if (MrcChannelExist (MrcData, Controller, Channel)) {
              MRC_DEBUG_MSG (Debug, DebugLevel, "%d", Channel);
              SpaceCount = (2 * SdramCount) - 1;
              for (Index = 0; Index < SpaceCount; Index++) {
                MRC_DEBUG_MSG (Debug, DebugLevel, " ");
              }
            }
          }
        }
      }
      MRC_DEBUG_MSG (Debug, DebugLevel, "\nByte\t\t");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if (MrcChannelExist (MrcData, Controller, Channel)) {
              for (Byte = 0; Byte < SdramCount; Byte++) {
                if (MrcByteExist (MrcData, Controller, Channel, Byte)) {
                  MRC_DEBUG_MSG (Debug, DebugLevel, "%d ", Byte);
                }
              }
            }
          }
        }
      }
      MRC_DEBUG_MSG (Debug, DebugLevel, " Error Count\n");
    }
#endif  // MRC_DEBUG_PRINT
    McChBitMask = 0;
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        ControllerOut = &Outputs->Controller[Controller];
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          ChannelOut = &ControllerOut->Channel[Channel];
          if (MrcChannelExist (MrcData, Controller, Channel)) {
            if (param == RcvEnaX && StepSize != 255) {
              if ((ChannelOut->ValidRankBitMask & (1 << Rank)) != 0) { // If rank under test exists, then select all ranks
                RankMask = 0xFF; // run on all available ranks for TAT stress
              } else {
                RankMask = 0;
              }
            } else if (param == RdV) {
              RankMask = 0xFF; // run on all available ranks for RdV param - we dont use different vref per rank
            } else {
              RankMask = (1 << Rank);
            }
            McChBitMask |= SelectReutRanks (MrcData, Controller, Channel, RankMask, FALSE, 0);
            if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
              // Clear out anything left over in DataOffsetTrain
              // Update rank timing to middle value
              for (Byte = 0; (Byte < SdramCount) && (param != RcvEnaX) && (param != WrV); Byte++) {
                if (!MrcByteExist (MrcData, Controller, Channel, Byte)) {
                  continue;
                }
                if ((param == RdT) || (param == RdTN) || (param == RdTP)) {
                  // Read Dq/Dqs
                  GetSetVal = 32;
                  if (param != RdTN) {
                    MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxDqsPDelay, WriteCached, &GetSetVal);
                  }
                  if (param != RdTP) {
                    MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxDqsNDelay, WriteCached, &GetSetVal);
                  }
                } else if (param == WrT) {
                  // Write Dq/Dqs
                  // We want to preserve the relation of tDQS2DQ for LPDDR4, so adjust TxDQ here for matched architectured DRAM types.
                  if (!(Outputs->Lpddr)) {
                    MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqsDelay, ReadFromCache, &GetSetVal);
                    GetSetVal += (Outputs->Gear2 ? 96 : 32);
                    MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqDelay, WriteCached, &GetSetVal);
                  }
                }
              } // Byte
              if ((param == WrV) || (param == CmdV)) {
                // Write Vref - program to middle (zero offset) range before sweep
                if (Ddr4 && (param == CmdV)) {
                  Vref = ((Inputs->UlxUlt) ? MID_INT_VREF_UY : MID_INT_VREF_H);
                } else {
                  //  Lpddr CmdV, WrV ; Ddr4 WrV
                  Vref = 0;
                }
                MrcUpdateVref (MrcData, (1 << ((Controller) * (MaxChannels) + (Channel))), 1 << Rank, 0, param, Vref, TRUE, FALSE, FALSE, IsCachedOffset);
              }
            } // ((1 << Channel) & chBitMask)
          }
        } // for Channel
      }
    } // for Controller

    if (param == RdV) {
      // Update Vref
      MrcSetDefaultRxVref (MrcData, FALSE, MsgPrint);
      // RxVref adjustment to keep 1D-sweep values
      // in between Min / Max boundaries
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (!(MrcChannelExist(MrcData, Controller, Channel))) {
            continue; // This channel is not populated
          }
          CurrentRxVref = MrcCalcMaxRxMargin(MrcData, param, Controller, Channel, 0, 0, 0, ((UINT8) (-1 * DqsStart)));
          if (CurrentRxVref < ((UINT8) (-1 * DqsStart))) {
            MRC_DEBUG_MSG (Debug, DebugLevel, "Mc%d.C%d: RxVref offset adjusted from %d to %d\n", Controller, Channel, DqsStart, (-1 * CurrentRxVref));
            DqsStart = (INT16) (-1 * CurrentRxVref);
          }
          CurrentRxVref = MrcCalcMaxRxMargin(MrcData, param, Controller, Channel, 0, 0, 1, ((UINT8) DqsStop));
          if (CurrentRxVref < ((UINT8) DqsStop)) {
            MRC_DEBUG_MSG (Debug, DebugLevel, "Mc%d.C%d: RxVref offset adjusted from %d to %d\n", Controller, Channel, DqsStop, CurrentRxVref);
            DqsStop = (INT16) CurrentRxVref;
          }
        }
      }
    }

    // Setup REUT Error Counters to count errors on all lanes, all UI
    MrcSetupErrCounterCtl (MrcData, 0, ErrCounterCtlAllLanes, 0);

    // Continue if not valid rank on any channel
    if (McChBitMask == 0) {
      continue; // This rank does not exist on any of the channels
    }
    // Sweep through values
    MRC_DEBUG_MSG (Debug, DebugLevel, "\n%s", DelayString);
    if (((param == WrV) && (Ddr4 || Lpddr)) ||
        ((param == CmdV) && Lpddr)) {
      RankMask = 1 << Rank;
    } else {
      RankMask = Rank;
    }
    for (DqsDelay = DqsStart, Index = 0; DqsDelay <= DqsStop; DqsDelay += Step, Index++) {
      // Program DQS Delays
      ChMarginStatus = ChangeMargin (MrcData, ((param == RdTP) || (param == RdTN)) ? RdT : param, DqsDelay, 0, 1, 0, 0, RankMask, 0, 0, 0, 0);

      // Clear Errors and Run Test
      chTmpError = RunIOTest (MrcData, McChBitMask, Outputs->DQPat, 1, 0);
      if (param == CmdV && chTmpError > 0) {
        MrcResetSequence(MrcData);
      }
      IoReset (MrcData);
      MRC_DEBUG_MSG (Debug, DebugLevel, "\n% 5d  \t\t", DqsDelay);
      // Update results for all Channel/bytes
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if (!(McChBitMask & (MRC_BIT0 << ((Controller * MaxChannels) + Channel)))) {
              MRC_DEBUG_MSG (
                Debug,
                DebugLevel,
                (Channel != 0) ? "" : ((SdramCount == MAX_SDRAM_IN_DIMM) ? "                  " : "                ")
                );
              continue;
            }
            Result = 0;
#ifdef MRC_DEBUG_PRINT
//            MRC_DEBUG_ASSERT (Index < MRC_1D_ERROR_LEN, Debug, "Index exceeds debug array %u > %u\n", Index, MRC_1D_ERROR_LEN);
//            BitLaneFailures[Controller][Channel][Index] = 0;
#endif
            // Read out per byte error results and update limit
            MrcGetMiscErrStatus (MrcData, Controller, Channel, ByteGroupErrStatus, &ErrStatus);
            Result = (UINT16) ErrStatus;
#ifdef MRC_DEBUG_PRINT
            if (MsgPrint) {
              MrcGetBitGroupErrStatus (MrcData, Controller, Channel, BitErrStatus);
              for (Byte = 0; Byte < SdramCount; Byte++) {
//                BitLaneFailures[Controller][Channel][Index] |= MrcCall->MrcLeftShift64((UINT64)BitErrStatus[Byte], 8 * Byte);
              }
            }
#endif
            for (Byte = 0; Byte < SdramCount; Byte++) {
              if (!MrcByteExist (MrcData, Controller, Channel, Byte)) {
                MRC_DEBUG_MSG (Debug, DebugLevel, "  ");
                continue;
              }
              // Check for Byte group error status
              Pass = ((Result & (MRC_BIT0 << Byte)) == 0);
              MRC_DEBUG_MSG (Debug, DebugLevel, Pass ? ". " : "# ");
              CurrentPS = &CurrentPassingStart[Controller][Channel][Byte];
              CurrentPE = &CurrentPassingEnd[Controller][Channel][Byte];
              LargestPS = &LargestPassingStart[Controller][Channel][Byte];
              LargestPE = &LargestPassingEnd[Controller][Channel][Byte];
              if (DqsDelay == DqsStart) {
                if (Pass) {
                  // No error on this Byte group
                  *CurrentPS = *CurrentPE = *LargestPS = *LargestPE = DqsDelay;
                } else {
                  // Selected Byte group has accumulated an error during loop back pattern
                  *CurrentPS = *CurrentPE = *LargestPS = *LargestPE = DqsStart - 2;
                }
              } else {
                if (Pass) {
                  // No error on this Byte group
                  if (*CurrentPE != (DqsDelay - Step)) {
                    *CurrentPS = DqsDelay;
                  }
                  *CurrentPE = DqsDelay;
                  // Update Largest variables
                  cWidth = *CurrentPE - *CurrentPS;
                  lWidth = *LargestPE - *LargestPS;
                  if (cWidth > lWidth) {
                    *LargestPS = *CurrentPS;
                    *LargestPE = *CurrentPE;
                  }
                }
              }
              if (Byte == 0) {
                LargestPSCh[Controller][Channel] = *LargestPS;
                LargestPECh[Controller][Channel] = *LargestPE;
              } else {
                LargestPSCh[Controller][Channel] = MAX (LargestPSCh[Controller][Channel], *LargestPS);
                LargestPECh[Controller][Channel] = MIN (LargestPECh[Controller][Channel], *LargestPE);
              }
            } // for Byte
          } // for Channel
        }
      } // for Controller
#ifdef MRC_DEBUG_PRINT
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((McChBitMask & (MRC_BIT0 << ((Controller * MaxChannels) + Channel)))) {
              MrcGetErrCounterStatus (MrcData, Controller, Channel, 0, ErrCounterCtlAllLanes, (UINT8) MrcIntData->EvenOddUIErr, &ErrorCount, &Overflow);
              MRC_DEBUG_MSG (Debug, DebugLevel, " 0x%x_%x\t", ErrorCount);
            }
          } // for Channel
        }
      } // for Controller
#endif  // MRC_DEBUG_PRINT
    } // for DqsDelay
    MRC_DEBUG_MSG (Debug, DebugLevel, "\n");  // End last line of Byte table.
#ifdef MRC_DEBUG_PRINT
    /*
    if (Lpddr) {
      MaxBitCount = 16;
    } else if (Ddr5) {
      MaxBitCount = 32;
    } else {
      MaxBitCount = 64;
    }

    // Print out the bit lane failure information
    if (param != CmdV) {
      MRC_DEBUG_MSG (Debug, DebugLevel, "Bit Lane Information\n");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          MRC_DEBUG_MSG (Debug, DebugLevel, "Mc \t\t%d\n", Controller);
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((McChBitMask & (MRC_BIT0 << ((Controller * MaxChannels) + Channel)))) {
              MRC_DEBUG_MSG (Debug, DebugLevel, "Channel \t%d\nBitLane \t", Channel);
              for (BitCount = 0; BitCount <= (((MaxBitCount - 1) / 10)); BitCount++) {
                MRC_DEBUG_MSG (Debug, DebugLevel, "%u         ", BitCount);
              }
              MRC_DEBUG_MSG (Debug, DebugLevel, "\n\t\t");  // End tens number and align ones number
              for (BitCount = 0; BitCount < MaxBitCount; BitCount++) {
                MRC_DEBUG_MSG (Debug, DebugLevel, "%u", BitCount % 10);
              }
              MRC_DEBUG_MSG (Debug, DebugLevel, "\n%s", DelayString);
              for (DqsDelay = DqsStart, Index = 0; DqsDelay <= DqsStop; DqsDelay += Step, Index++) {
                MRC_DEBUG_MSG (Debug, DebugLevel, "\n% 5d\t\t", DqsDelay); // Begin with a new line and print the DqsDelay value
                for (BitCount = 0; BitCount < MaxBitCount; BitCount++) {
                  if (MrcByteExist (MrcData, Controller, Channel, BitCount / 8)) {
                    MRC_DEBUG_MSG (
                      Debug,
                      DebugLevel,
                      (BitLaneFailures[Controller][Channel][Index] & MrcCall->MrcLeftShift64(1, BitCount)) ? "#" : "."
                      );
                  } else {
                    MRC_DEBUG_MSG (Debug, DebugLevel, " ");
                  }
                } // BitCount
              } // DqsDelay
              MRC_DEBUG_MSG (Debug, DebugLevel, "\n"); // Gap after Channel
            } // (chBitMask & (1 << Channel))
          } // Channel
        }
      } // Controller
    } // (param != CmdV)*/
#endif
    // Clean Up for next Rank
    ChMarginStatus |= ChangeMargin (MrcData, ((param == RdTP) || (param == RdTN)) ? RdT : param, 0, 0, 1, 0, 0, RankMask, 0, 0, 0, 0);
    if (param == CmdV) {
      MrcResetSequence (MrcData);
    }
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        ControllerOut = &Outputs->Controller[Controller];
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          for (Byte = 0; Byte < SdramCount; Byte++) {
            ByteCenter[Byte] = 0;
          }
          if ((McChBitMask & (MRC_BIT0 << ((Controller * MaxChannels) + Channel)))) {
            ChannelOut = &ControllerOut->Channel[Channel];
            MRC_DEBUG_MSG (Debug, DebugLevel, "Mc%d.C%d.R%d:\tLeft\tRight\tWidth\tCenter\n", Controller, Channel, Rank);
            for (Byte = 0; Byte < SdramCount; Byte++) {
              if (!MrcByteExist (MrcData, Controller, Channel, Byte)) {
                continue;
              }
              LargestPS = &LargestPassingStart[Controller][Channel][Byte];
              LargestPE = &LargestPassingEnd[Controller][Channel][Byte];
              if (*LargestPS == *LargestPE) {
                // we like to see 0 margins when the eye closed ;)
                *LargestPS = *LargestPE = 0;
              }
              lWidth = *LargestPE - *LargestPS;
              Center = *LargestPS + (lWidth / 2);
              if (!Outputs->Lp5WeakWrTimingDone && (param == WrTLp5)) {
                MinWidth = 4;
              }
              if (lWidth < MinWidth) {
                EyeTooSmall[Controller][Channel][Rank] = TRUE;
                MRC_DEBUG_MSG (
                  Debug,
                  DebugLevel,
                  "ERROR!! DataTimeCentering1D Eye Too Small Mc%u.Ch%u: Rank: %u, Byte: %u\n",
                  Controller,
                  Channel,
                  Rank,
                  Byte
                  );
                if (Inputs->ExitOnFailure) {
                  Status = mrcDataTimeCentering1DErr;
                }
              }
              MRC_DEBUG_MSG (
                Debug,
                DebugLevel,
                "       B%d:\t%d\t%d\t%d\t%d\n",
                Byte,
                *LargestPS,
                *LargestPE,
                lWidth,
                Center
                );
              // Store the new margins relative to the center into MarginResult
              Start = ABS ((*LargestPS - Center) * 10);
              End   = ABS ((*LargestPE - Center) * 10);
              if ((param == RdT) || (param == RdTN) || (param == RdTP)) {
                // read Dq./Dqs
                Margin    = &Outputs->MarginResult[LastRxT][Rank][Controller][Channel][Byte][0];
                *Margin   = Start;
                Margin[1] = End;
                GetSetVal = Center;
                if ((param == RdT) || (param == RdTP)) {
                  MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxDqsPDelay, WriteOffsetCached, &GetSetVal);
                }
                if ((param == RdT) || (param == RdTN)) {
                  MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxDqsNDelay, WriteOffsetCached, &GetSetVal);
                }
              } else if (param == WrT) {
                // Write Dq/Dqs
                Margin    = &Outputs->MarginResult[LastTxT][Rank][Controller][Channel][Byte][0];
                *Margin   = Start;
                Margin[1] = End;
                GetSetVal = Center;
                MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqDelay, WriteOffsetCached, &GetSetVal);
              } else if (param == RcvEnaX){
                // Receive Enable
                GetSetVal = 4 * Center;

                if (StepSize != 255) {
                  for (RankRx = 0; RankRx < MAX_RANK_IN_CHANNEL; RankRx++) {
                    if (ChannelOut->ValidRankBitMask & (MRC_BIT0 << RankRx)) {
                      Margin    = &Outputs->MarginResult[LastRcvEna][RankRx][Controller][Channel][Byte][0];
                      *Margin   = Start;
                      Margin[1] = End;
                      MrcGetSetStrobe (MrcData, Controller, Channel, RankRx, Byte, RecEnDelay, WriteOffsetCached, &GetSetVal);
                    }
                  }
                } else {
                  Margin    = &Outputs->MarginResult[LastRcvEna][Rank][Controller][Channel][Byte][0];
                  *Margin   = Start;
                  Margin[1] = End;
                  MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RecEnDelay, WriteOffsetCached, &GetSetVal);
                }
              } else if ((param == WrTLp4) || (param == WrTLp5)) {
                // Write Dq/Dqs with tDQS2DQ
                Margin     = &Outputs->MarginResult[LastTxT][Rank][Controller][Channel][Byte][0];
                *Margin    = Start;
                Margin[1]  = End;
                ChMarginStatus |= ChangeMargin (MrcData, param, Center, 0, 0, Controller, Channel, Rank, Byte, 0, 1, 0);
              } else if (param == WrV) {
                // Write Vref
                Margin    = &Outputs->MarginResult[LastTxV][Rank][Controller][Channel][Byte][0];
                *Margin   = Start;
                Margin[1] = End;
                ByteCenter[Byte] = Center;
              } else if (param == RdV) {
                // Read Vref
                GetSetVal = Center;

                for (RankRx = 0; RankRx < MAX_RANK_IN_CHANNEL; RankRx++) {
                  Margin    = &Outputs->MarginResult[LastRxV][RankRx][Controller][Channel][Byte][0];
                  *Margin   = Start;
                  Margin[1] = End;
                }
                MrcGetSetChStrb (MrcData, Controller, Channel, Byte, RxVref, WriteOffsetCached, &GetSetVal);

              } else if (param == CmdV) {
                // Command Vref
                Margin      = &Outputs->MarginResult[LastCmdV][Rank][Controller][Channel][Byte][0];
                Margin[0]   = (ABS ((*LargestPS) * 10));
                Margin[1]   = (ABS ((*LargestPE) * 10));
              }
            } // for Byte
          }

          if ((param == WrV) && Ddr4) {
            /// Calculate Non-PDA TxV Offset - average Per byte offsets
            RankCenter = 0;
            for (Byte = 0; Byte < SdramCount ; Byte++) {
              RankCenter += ByteCenter[Byte];
            }
            RankCenter /= SdramCount;
            // Write using PDA only when we have a passing window.
            if (EyeTooSmall[Controller][Channel][Rank]) {
              // If no passing window - Program only Non-PDA value and Update PDA/Non-PDA cached value
              ChMarginStatus |= ChangeMargin (MrcData, WrV, RankCenter, 0, 0, Controller, Channel, RankMask, 0, 0, 1, 1);
            } else {
              // If passing window:
              // 1. Program Non-PDA value (without updating cached value of PDA/Non-PDA)
              ChMarginStatus |= ChangeMargin (MrcData, WrV, RankCenter, 0, 0, Controller, Channel, RankMask, 0, 0, 0, 1);
              // 2. Program PDA value and PDA cached value
              for (Byte = 0; Byte < SdramCount; Byte++) {
                ChMarginStatus |= ChangeMargin (MrcData, WrV, ByteCenter[Byte], 0, 0, Controller, Channel, RankMask, 1 << Byte, 0, 1, 1);
              }
              // 3. Update Non-PDA cached value
              UpdatePdaCenter (MrcData, Controller, Channel, RankMask);
            }
          }
          if ((param == WrV) && Lpddr) {
            Center = (LargestPSCh[Controller][Channel] + LargestPECh[Controller][Channel]) / 2;
            if (Center < DqsStart) { // If the margining entirely fails, the algorithm will put the center -2 ticks outside the sweep range
              Center = DqsStart;
            }
            if (Lpddr5) {
              Center = SaturateWrV(MrcData, Center, (UINT16) Vref, IsCachedOffset, MsgPrint); //WrV center value should not exceed 225mV for lp5
            }
            MRC_DEBUG_MSG (
              Debug,
              DebugLevel,
              "  Channel %u Summary : \n   %d\t%d\t%d\t%d\n",
              Channel,
              LargestPSCh[Controller][Channel],
              LargestPECh[Controller][Channel],
              LargestPECh[Controller][Channel] - LargestPSCh[Controller][Channel],
              Center
              );
            ChMarginStatus |= ChangeMargin (MrcData, param, Center, 0, 0, Controller, Channel, 1 << Rank, 0, 0, 1, 0);
          }
        } // for Channel
      }
    } // for Controller
    if ((param == RdV) || (param == RcvEnaX && StepSize != 255)) {
      break; // We don't use different Rx vref per rank and RcvEnX already stress on all rank.
    }
  } // for Rank
  if ((param == WrV) && Ddr4) {
    Outputs->Ddr4PdaEnable = TRUE;
  }

  IoReset (MrcData);
  return Status | ChMarginStatus;
}

/**
  This procedure is meant to handle much more complex centering that will use a 2D algorithm to optimize asymetical
  eyes for both timing and voltage margin.

  @param[in,out] MrcData         - Include all MRC global data.
  @param[in,out] MarginResult    - Margin data from centering
  @param[in]     McChBitMaskIn   - MC Channel bit mask.
  @param[in]     param           - {0:RcvEn, 1:RdT, 2:WrT, 3: WrDqsT, 4:RdV, 5:WrV, 6:WrLevel,
                                    8:WrTBit, 9:RdTBit, 10:RdVBit,
                                    17:RdFan2, 18:WrFan2, 33:RdFan3, 34:WrFan3}
                                    ONLY RdT and WrT are allowed in this function
  @param[in]     EnPerBit        - Option to enable per bit margining
  @param[in]     EnRxDutyCycleIn - Phase to center.
  @param[in]     ResetPerBit     - Option to Reset PerBit Deskew to middle value before byte training
  @param[in]     LoopCount       - loop count
  @param[in]     En2D            - Option to only run center at nominal Vref point
  @param[in]     Prints          - Disable/Enable debug prints

  @retval MrcStatus -  If succeeded, return mrcSuccess
**/
MrcStatus
DataTimeCentering2D (
  IN OUT MrcParameters *const MrcData,
  IN OUT UINT16               MarginResult[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN     const UINT8          McChBitMaskIn,
  IN     const UINT8          Param,
  IN     const UINT8          EnPerBit,
  IN     const UINT8          EnRxDutyCycleIn,
  IN     const UINT8          ResetPerBit,
  IN     const UINT8          LoopCount,
  IN     const UINT8          En2D,
  IN     BOOLEAN              Prints
)
{
  static const UINT32      EHWeights[]       = { 6, 2, 1, 0, 2, 1, 0 };
  static const UINT32      EWWeights[]       = { 0, 1, 2, 3, 1, 2, 3 };
  // To speed up the test in CTE
  static const INT32       VrefPointsConst[] = { 0, -25, -50, -75, 25, 50, 75};
  const MrcInput    *Inputs;
  MrcDebug          *Debug;
  const MRC_FUNCTION *MrcCall;
  MrcOutput         *Outputs;
  MrcControllerOut  *ControllerOut;
  MrcChannelOut     *ChannelOut;
  UINT8             *RxDqPbCenter;
  UINT8             *TxDqPbCenter;
  UINT16            centerTiming;
  UINT16            *Margin;
  UINT16            *Eye;
  INT32             *CenterBit;
  INT32             *CSum;
  MrcStatus         Status;
  UINT8             ResultType;
  UINT8             Controller;
  UINT8             Channel;
  UINT8             Rank;
  UINT8             RankMask;
  UINT16            Byte;
  UINT8             Bit;
  UINT8             MaxChannels;
  UINT8             SdramCount;
  UINT8             ParamV;
  UINT8             ParamB;
  UINT8             MaxVScale;
  UINT8             EnPerBitEH;
  UINT8             Strobe;
  UINT8             Strobes;
  UINT8             Vref;
  UINT8             SaveLC;
  UINT8             LCloop;
  UINT8             i;
  UINT8             SkipWait;
  UINT8             McChBitMask;
  UINT8             EnRxDutyCycle;
  UINT8             Edge;
  UINT8             BMap[9];
  UINT8             LoopEnd;
  UINT16            Mode;
  UINT16            MarginBit[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_BITS][MAX_EDGES];
  UINT32            OBit;
  INT32             Center;
  UINT32            Weight;
  INT32             VrefPoints[sizeof (VrefPointsConst) / sizeof (VrefPointsConst[0])];
  UINT32            SumEH;
  UINT32            SumEW;
  UINT32            BERStats[4];
  UINT16            VrefScale[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES];
  UINT16            EH[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  UINT16            EW[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  UINT16            EyeShape[7][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES]; // Store all eye edges for Per Bit
  INT32             CenterSum[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  INT32             PStrobeOffset[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  INT32             DivBy;
  INT8              DivBySign;
  INT32             Value0;
  INT32             CenterSumBit[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_BITS];
  INT16             Calc;
  INT64             GetSetVal;
  INT64             DqBitDelayMax;
  INT64             BitMidDelay;
  BOOLEAN           Ddr4;
  BOOLEAN           PdaMode;
  BOOLEAN           RxPbTwoUi;
  UINT8             DeskewCal;
  UINT16            Qclkps;
  UINT16            Data16;
  UINT32            Data32;
  UINT32            MinimumPerBit;
  UINT32            MaximumPerBit;
  INT64             GetSetStepSize;
  UINT32            PerBitRank;
  GSM_GT            PerBitGt;
  UINT8             UpdateHost;
#ifdef MRC_DEBUG_PRINT
  GSM_GT            GroupType;
  INT64             GetSetVal2;
  UINT8             SpaceCount;
  UINT32            Index;
#endif // MRC_DEBUG_PRINT
#ifdef BDAT_SUPPORT
  UINT32            EyeType;
  UINT32            MarginValue;
#endif // BDAT_SUPPORT

  Inputs      = &MrcData->Inputs;
  Outputs     = &MrcData->Outputs;
  Debug       = &Outputs->Debug;
  MaxChannels = Outputs->MaxChannels;
  SdramCount  = Outputs->SdramCount;
  MrcCall     = Inputs->Call.Func;
  RxPbTwoUi   = Outputs->TwoUi && (Param == RdT);
  Qclkps      = Outputs->Qclkps;
  // 2D Margin Types (Voltage, Time)
  // RdFan2:  Margins both RdV and RdT at { (off, -2/3*off),  (off, 2/3*off) }
  // WrFan2:  Margins both WrV and WrT at { (off, -2/3*off),  (off, 2/3*off) }
  // RdFan3:  Margins both RdV and RdT at { (off, -2/3*off),  (5/4*off, 0),  (off, 2/3*off)  }
  // WrFan3:  Margins both WrV and WrT at { (off, -2/3*off),  (5/4*off, 0),  (off, 2/3*off)  }
  if ((Param != RdT) && (Param != WrT)) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "DataTimeCentering2D: Incorrect Margin Parameter %d\n", Param);
    return mrcWrongInputParameter;
  }

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Parameter = %d (%sT)\n", Param, (Param == RdT) ? "Rd" : "Wr");
  McChBitMask   = McChBitMaskIn;
  EnRxDutyCycle = EnRxDutyCycleIn;
  Status        = mrcSuccess;
  MaxVScale     = 100;
  Strobes       = 2;
  Center        = 0;
  Value0        = 0;
  Ddr4          = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  MrcCall->MrcSetMem ((UINT8 *) BERStats, sizeof (BERStats), 0);
  for (i = 0; i < (sizeof (BMap) / sizeof (BMap[0])); i++) {
    BMap[i] = i;
  }

  ResultType = GetMarginResultType (Param);

  EnPerBitEH = 1; // Repeat EH Measurement after byte training, before bit training

                  // SOE = 10b ( Stop on All Byte Groups Error )
  if (Param == RcvEnaX) {
    SetupIOTestBasicVA(MrcData, McChBitMask, (Outputs->Lpddr) ? (LoopCount - 3) : (LoopCount - 1), NSOE, 0, 0, 8, PatWrRd, 0, 0);
    Outputs->DQPat = (Outputs->Lpddr) ? RdRdTA_All : RdRdTA;
  } else {
    SetupIOTestBasicVA(MrcData, McChBitMask, LoopCount, NSOE, 0, 0, 8, PatWrRd, 0, 0);
    Outputs->DQPat = BasicVA;
  }

  // Duty cycle should be ONLY for Rx
  if (Param != RdT) {
    EnRxDutyCycle = 0;
  }

  Strobes = 1 + EnRxDutyCycle;

  // Option to only run center at nominal Vref point
  if (En2D == 0) {
    MrcCall->MrcSetMem ((UINT8 *) &VrefPoints[0], sizeof (VrefPoints), 0);
  } else {
    MrcCall->MrcCopyMem ((UINT8 *) &VrefPoints[0], (UINT8 *) &VrefPointsConst[0], sizeof (VrefPoints));
  }

  // Calculate SumEH / SumEW for use in weighting equations
  SumEH = SumEW = 0;
  for (Vref = 0; Vref < sizeof (VrefPoints) / sizeof (VrefPoints[0]); Vref++) {
    SumEH += EHWeights[Vref];
    SumEW += EWWeights[Vref];

    // Loop once at nominal Vref point
    if (En2D == 0) {
      break;
    }
  }

  if (Param == RdT) {
    ParamV = RdV;
    ParamB = RdTBit;
    PerBitGt = RxDqsBitDelay;
  } else {
    ParamV = WrV;
    ParamB = WrTBit;
    PerBitGt = TxDqBitDelay;
  }

  // Get Max and current value for TxDqBitDelay and RxDqsBitDelay
  MrcGetSetLimits (MrcData, PerBitGt, NULL, &DqBitDelayMax, NULL);
  BitMidDelay = (((UINT8) DqBitDelayMax) + 1) / 2;
  PdaMode = Ddr4 && (ParamV == WrV);
  UpdateHost = (ParamV == RdV) ? 1 : 0;

  // Optimize timing per rank
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Optimization is per rank\n");
  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    McChBitMask = 0;
    RankMask    = 1 << Rank;

    // Reset PerBit Deskew to middle value before byte training
    // Write timing offset for bit[x] of the DQ byte. Linear from 0-MAX, each step size is tQCLK/64
    // Read timing offset for bit[x] of the DQ byte. Linear from 0-MAX, each step size is tQCLK/64
    if (ResetPerBit == 1) {
      if (Param == WrT) {
        MrcGetSetStrobe (MrcData, MAX_CONTROLLER, MAX_CHANNEL, MAX_RANK_IN_CHANNEL, MAX_SDRAM_IN_DIMM, TxDqsBitDelay, ReadCrWriteCached, &BitMidDelay);
      }
      MrcGetSetBit (MrcData, MAX_CONTROLLER, MAX_CHANNEL, MAX_RANK_IN_CHANNEL, MAX_SDRAM_IN_DIMM, MAX_BITS, PerBitGt, ReadCrWriteCached | GSM_UPDATE_HOST, &BitMidDelay);
      //MrcFlushRegisterCachedData (MrcData);
    }

    // Select rank for REUT test
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMaskIn) {
          McChBitMask |= SelectReutRanks (MrcData, Controller, Channel, (MRC_BIT0 << Rank), FALSE, 0);
        }
      } // for Channel
    } // for Controller
    // Continue if this rank does not exist on any of the channels
    if (McChBitMask == 0) {
      continue;
    }

    //####################################################
    //######   Get EH to scale vref sample point by  #####
    //####################################################
    // Pass the host last edges by reference
    // Get EH/VrefScale for the use in timing centering
    if (En2D > 0) {
      Status = DQTimeCenterEH (
        MrcData,
        McChBitMask,
        Rank,
        ParamV,
        BMap,
        EH,
        VrefScale,
        BERStats
      );
      if (Status != mrcSuccess) {
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_WARNING, "\nDQTimeCenterEH FAILED - Using VrefScale / 2 = %d\n", MaxVScale / 2);
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            MrcCall->MrcSetMemWord (&VrefScale[Controller][Channel][0][0], SdramCount * MAX_EDGES, MaxVScale / 2);
          }
        }
      }
    } else {
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          MrcCall->MrcSetMemWord (&EH[Controller][Channel][0], SdramCount, 1);
          MrcCall->MrcSetMemWord (&VrefScale[Controller][Channel][0][0], SdramCount * MAX_EDGES, 1);
        }
      }
    }

    Status = GetMarginByte (MrcData, MarginResult, Param, Rank, (MRC_BIT0 << Rank));

#ifdef MRC_DEBUG_PRINT
    // Read the margins
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nLstSavd Margins ");
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        if (!((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask)) {
          continue;
        }

        for (Byte = 0; Byte < SdramCount; Byte++) {
          MRC_DEBUG_MSG (
            Debug,
            MSG_LEVEL_NOTE,
            "%4d %4d ",
          MarginResult[ResultType][Rank][Controller][Channel][Byte][0],
          MarginResult[ResultType][Rank][Controller][Channel][Byte][1]
          );
        }
      }
    }
#endif // MRC_DEBUG_PRINT

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Rank: %d", Rank);
    for (Strobe = 0; Strobe < Strobes; Strobe++) {
#ifdef MRC_DEBUG_PRINT
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nStrobe: %d\nMc\t\t", Strobe);
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d", Controller);
          if (MrcControllerExist (MrcData, Controller + 1)) {
            SpaceCount = (MaxChannels * SdramCount) - 1;
            for (Index = 0; Index < SpaceCount; Index++) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\t");
            }
          }
        }
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nChannel\t\t");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if (MrcChannelExist (MrcData, Controller, Channel)) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d", Channel);
              if (Channel < (MaxChannels - 1)) {
                SpaceCount = SdramCount;
                for (Index = 0; Index < SpaceCount; Index++) {
                  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\t");
                }
              }
            }
          }
        }
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nByte\t\t");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if (MrcChannelExist (MrcData, Controller, Channel)) {
              for (Byte = 0; Byte < SdramCount; Byte++) {
                if (MrcByteExist (MrcData, Controller, Channel, Byte)) {
                  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d", Byte);
                  if ((Channel < (MaxChannels - 1)) || (Byte < (SdramCount - 1))) {
                    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\t");
                  }
                }
              }
            }
          }
        }
      }
#endif
      //####################################################
      //######   Measure Eye Width at all Vref Points  #####
      //####################################################
      // Program Selective error checking for RX. if strobe = 0 then Check even else Check odd
      if (EnRxDutyCycle) {
        MrcSetChunkAndClErrMsk (MrcData, 0xFF, (0x55555555 << Strobe));
      }

      // Loop through all the Vref Points to Test
      for (Vref = 0; Vref < sizeof (VrefPoints) / sizeof (VrefPoints[0]); Vref++) {
        // Setup Vref Voltage for this point
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
              SkipWait = (McChBitMask >> ((Controller * MaxChannels) + (Channel + 1))); // Skip if there are more channels

              LoopEnd = (UINT8) (((ParamV == RdV) || PdaMode) ? SdramCount : 1);
              for (Byte = 0; Byte < LoopEnd; Byte++) {
                Value0 = (INT32) (MIN (VrefScale[Controller][Channel][Byte][0], VrefScale[Controller][Channel][Byte][1]));
                Value0 = (VrefPoints[Vref] * Value0) / MaxVScale;
                Status = ChangeMargin (
                  MrcData,
                  ParamV,
                  Value0,
                  0,
                  0,
                  Controller,
                  Channel,
                  RankMask,
                  PdaMode ? (1 << Byte) : Byte,
                  0,
                  UpdateHost,
                  SkipWait
                );
              }
            }
          }
        }

        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nVref = %d:\t", Value0);

        // Run Margin Test
        Mode = 0;
        Status = MrcGetBERMarginByte (
          MrcData,
          MarginResult,
          McChBitMask,
          RankMask,
          RankMask,
          Param,
          Mode,
          BMap,
          0,
          31,
          0,
          BERStats
        );

        // Store Results; Setup Vref Voltage for this point
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {

              for (Byte = 0; Byte < SdramCount; Byte++) {
              Margin = &MarginResult[ResultType][Rank][Controller][Channel][Byte][0];
                MRC_DEBUG_MSG (
                  Debug,
                  MSG_LEVEL_NOTE,
                  "%3d %3d ",
                  Margin[0],
                  Margin[1]
                );

                Center = (INT32) (Margin[1] - *Margin);
                if (Vref == 0) {
                  EW[Controller][Channel][Byte] = (Margin[1] + *Margin) / 10;
                  CenterSum[Controller][Channel][Byte] = 0;
                }

                // Calculate weight for this point
                Weight = EHWeights[Vref] * EH[Controller][Channel][Byte] + EWWeights[Vref] * EW[Controller][Channel][Byte];
                CenterSum[Controller][Channel][Byte] += Weight * Center;

                // Store Edges for Per Bit deskew
                Eye = &EyeShape[Vref][Controller][Channel][Byte][0];
                for (Edge = 0; Edge < MAX_EDGES; Edge++) {
                  Eye[Edge] = Margin[Edge];
                }

                // RunTime Improvement.  Set margin back to Vref = 0 point when the sign  of the VrefPoint changes
                if ((VrefPoints[Vref] < 0) &&
                  (Vref < (sizeof (VrefPoints) / sizeof (VrefPoints[0]) - 1)) &&
                  (VrefPoints[Vref + 1] > 0)
                  ) {
                  Eye = &EyeShape[0][Controller][Channel][Byte][0];
                  for (Edge = 0; Edge < MAX_EDGES; Edge++) {
                    Margin[Edge] = Eye[Edge];
                  }
                }
              }
            }
          } // for Channel
        } // for Controller

          // Loop once at nominal Vref point
        if (En2D == 0) {
          Vref = sizeof (VrefPoints) / sizeof (VrefPoints[0]);
        }
      }

      //####################################################
      //############    Center Results per Byte  ###########
      //####################################################
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\nWeighted Center\t");

      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        ControllerOut = &Outputs->Controller[Controller];
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
            // Calculate and apply CenterPoint.  Round to Nearest Int
            for (Byte = 0; Byte < SdramCount; Byte++) {
              DivBy = (SumEH * EH[Controller][Channel][Byte] + SumEW * EW[Controller][Channel][Byte]);
              if (DivBy == 0) {
                MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "DataTimeCentering2D: Divide by zero\n");
                return mrcFail;
              }

              CSum = &CenterSum[Controller][Channel][Byte];
              DivBySign = (*CSum < 0) ? (-1) : 1;

              *CSum = (*CSum + 10 * (DivBySign * DivBy)) / (20 * DivBy);
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d\t", *CSum);

              // Apply new centerpoint
              GetSetVal = *CSum;
              if (Param == RdT) {
                if (Strobe == 0) {
                  PStrobeOffset[Controller][Channel][Byte] = *CSum;
                }
                // If EnRxDutyCycle is 0, we will store the data in the array above and go into this if-case.
                if ((!EnRxDutyCycle) || (Strobe == 1)) {
                  MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxDqsNDelay, WriteOffsetToCache, &GetSetVal);
                  GetSetVal = PStrobeOffset[Controller][Channel][Byte];
                  MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxDqsPDelay, WriteOffsetToCache, &GetSetVal);
                  MrcFlushRegisterCachedData (MrcData);
                }
              } else {
                MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqDelay, WriteOffsetCached, &GetSetVal);
              }

              // Update the Eye Edges
              for (Vref = 0; Vref < sizeof (VrefPoints) / sizeof (VrefPoints[0]); Vref++) {
                Calc = (INT16) (10 * *CSum);
                Eye = &EyeShape[Vref][Controller][Channel][Byte][0];
                *Eye += Calc;
                Eye[1] -= Calc;

                // Loop once at nominal Vref point
                if (En2D == 0) {
                  Vref = sizeof (VrefPoints) / sizeof (VrefPoints[0]);
                }
              }

              // Update MrcData for future tests (MarginResult points back to MrcData)
              // EyeShape for Vref 0 is assumed to have the best shape for future tests.
              for (Edge = 0; Edge < MAX_EDGES; Edge++) {
              MarginResult[ResultType][Rank][Controller][Channel][Byte][Edge] = (EyeShape[0][Controller][Channel][Byte][Edge]);
              }
            } // for Byte
          }
        } // for Channel
      } // for Controller

      centerTiming = 0;
#ifdef MRC_DEBUG_PRINT
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nFinal Center\t");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        ControllerOut = &Outputs->Controller[Controller];
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
            ChannelOut = &ControllerOut->Channel[Channel];

            // Calculate final center point relative to "zero" as in the 1D case
            for (Byte = 0; Byte < SdramCount; Byte++) {
              if (Param == RdT) {
                if ((!EnRxDutyCycle) || (Strobe == 1)) {
                  GroupType = RxDqsNDelay;
                } else {
                  GroupType = RxDqsPDelay;
                }
                MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, GroupType, ReadFromCache, &GetSetVal);
                centerTiming = (UINT8) (GetSetVal - 32);
              } else {
                MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqDelay, ReadFromCache, &GetSetVal);
                MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqsDelay, ReadFromCache, &GetSetVal2);
                centerTiming = (UINT16) (GetSetVal - (GetSetVal2 + 32));
              }

              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d\t", (INT8) centerTiming);
            }
          }
        } // for Channel
      } // for Controller
#endif // MRC_DEBUG_PRINT
    } // End of Byte Centering

      //######################################################
      //############     Measure Eye Width Per BIT  ##########
      //######################################################

    if (EnPerBit) {
#ifdef MRC_DEBUG_PRINT
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\nEdges we pass on to GetMarginBit are\n");
      for (Vref = 0; Vref < sizeof (VrefPoints) / sizeof (VrefPoints[0]); Vref++) {
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\t\t");

        // Setup Vref Voltage for this point
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
              for (Byte = 0; Byte < SdramCount; Byte++) {
                for (Edge = 0; Edge < MAX_EDGES; Edge++) {
                  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d ", EyeShape[Vref][Controller][Channel][Byte][Edge]);
                }
              }
            }
          } // for Channel
        } // for Controller

        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
        if (En2D == 0) {
          Vref = sizeof (VrefPoints) / sizeof (VrefPoints[0]);
        }
      }
#endif // MRC_DEBUG_PRINT

      // Configure the PBD array with current or reset value
      if (ResetPerBit == 1) {
        MrcCall->MrcSetMemWord (&MarginBit[0][0][0][0][0], MAX_CONTROLLER * MAX_CHANNEL * MAX_SDRAM_IN_DIMM * MAX_BITS * MAX_EDGES, (UINT8) BitMidDelay);
      } else {
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
              continue;
            }
            for (Byte = 0; Byte < SdramCount; Byte++) {
              for (Bit = 0; Bit < MAX_BITS; Bit++) {
                MrcGetSetBit (MrcData, Controller, Channel, Rank, Byte, Bit, PerBitGt, ReadFromCache, &GetSetVal);
                MarginBit[Controller][Channel][Byte][Bit][0] = (UINT16) GetSetVal;
                MarginBit[Controller][Channel][Byte][Bit][1] = (UINT16) GetSetVal;
              }
            }
          }
        }
      }

      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\n### Measure Eye Width Per BIT\n");
      // Recalculate the EH after the Byte Centering
      if (EnPerBitEH && (En2D > 0)) {
        Status = DQTimeCenterEH (
          MrcData,
          McChBitMask,
          Rank,
          ParamV,
          BMap,
          EH,
          VrefScale,
          BERStats
        );
        if (Status != mrcSuccess) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_WARNING, "\nDQTimeCenterEH FAILED - Using VrefScale / 2 = %d\n", MaxVScale / 2);
          for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
            for (Channel = 0; Channel < MaxChannels; Channel++) {
              MrcCall->MrcSetMemWord (&VrefScale[Controller][Channel][0][0], SdramCount * MAX_EDGES, MaxVScale / 2);
            }
          }
        }
      }

      // No stop on error or selective error checking
      // Stop on all lane fail
#ifdef MRC_DEBUG_PRINT
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc\t\t");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        if (MrcControllerExist (MrcData, Controller)) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d", Controller);
          if (MrcControllerExist (MrcData, Controller + 1)) {
            SpaceCount = (MaxChannels * SdramCount  * ((MAX_BITS * 3) + 4)) - 1;
            for (Index = 0; Index < SpaceCount; Index++) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " ");
            }
          }
        }
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nChannel\t\t");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (MrcChannelExist (MrcData, Controller, Channel)) {
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d", Channel);
            // Print space only if not last channel
            if (Channel < (MaxChannels - 1)) {
              SpaceCount = (SdramCount  * ((MAX_BITS * 3) + 4)) - 1;
              for (Index = 0; Index < SpaceCount; Index++) {
                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " ");
              }
            }
          }
        }
      }
#endif // MRC_DEBUG_PRINT
      MrcSetChunkAndClErrMsk(MrcData, 0xFF, 0xFFFFFFFF);
      MrcSetupTestErrCtl (MrcData, ALSOE, 1);

#ifdef MRC_DEBUG_PRINT
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Byte\t\t");
            for (Byte = 0; Byte < SdramCount; Byte++) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d", Byte);
              // Print space only if not last byte
              if (Byte < (SdramCount - 1)) {
                SpaceCount = ((MAX_BITS * 3) + 4) - 1;
                for (Index = 0; Index < SpaceCount; Index++) {
                  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, " ");
                }
              }
            }
          }
        }
      }

      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
#endif // MRC_DEBUG_PRINT

      // Loop through all the Vref Points to Test
      SaveLC = Outputs->DQPatLC;
      for (Vref = 0; Vref < sizeof (VrefPoints) / sizeof (VrefPoints[0]); Vref++) {
        // Setup Vref Voltage for this point
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
              // Skip if there are more channels
              SkipWait = (McChBitMask >> ((Controller * MaxChannels) + Channel + 1));

              LoopEnd = (UINT8) (((ParamV == RdV) || PdaMode) ? SdramCount : 1);
              for (Byte = 0; Byte < LoopEnd; Byte++) {
                Value0 = (INT32) (MIN (VrefScale[Controller][Channel][Byte][0], VrefScale[Controller][Channel][Byte][1]));
                Value0 = (VrefPoints[Vref] * Value0) / MaxVScale;
                Status = ChangeMargin (
                  MrcData,
                  ParamV,
                  Value0,
                  0,
                  0,
                  Controller,
                  Channel,
                  RankMask,
                  PdaMode ? (1 << Byte) : Byte,
                  0,
                  UpdateHost,
                  SkipWait
                );
              }
            }

            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc %d Channel %d Vref = %d\n", Controller, Channel, Value0);
          }
        }

        // Run Margin Test; Loop through 2 times. Once at low loop count and Once at high loopcount. Improves runtime
        // @todo: Need loop count of 2 when not using BASICVA
        for (LCloop = 0; LCloop < 1; LCloop++) {
          Outputs->DQPatLC = (LCloop == 0) ? 1 : SaveLC;

          Mode = 0;
          Status = MrcGetMarginBit (MrcData, McChBitMask, Rank, MarginBit, EyeShape[Vref], ParamB, Mode, (UINT8) DqBitDelayMax, Prints);
        }
        //TGL specific ->
        if ((RxPbTwoUi) && (Outputs->Gear2)) {
          // Limit PerBit sweep range to 10ps - 50ps
          MrcGetSetNoScope (MrcData, GsmIocVccDllRxDeskewCal, ReadFromCache, &GetSetVal);
          DeskewCal = (UINT8) GetSetVal;

          for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
            for (Channel = 0; Channel < MaxChannels; Channel++) {
              if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
                ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
                for (Byte = 0; Byte < SdramCount; Byte++) {
                  MrcGetSetChStrb (MrcData, Controller, Channel, Byte, GsmIocDataDcc2xStep, ReadFromCache, &GetSetVal);
                  MrcGetSetChStrb (MrcData, Controller, Channel, Byte, GsmIocDataDccStepSize, ReadFromCache, &GetSetStepSize);
                  Data16 = MAX ((UINT16) GetSetStepSize, 1);
                  Data16 *= (GetSetVal) ? 2 : 1;
                  Data16 /= (DeskewCal) ? 2 : 1; //DccStepSize

                  Data32 = (Qclkps * 100) / Data16 / 16; //PBDStepSizeps = QClk / DccStepSize / 16
                  MinimumPerBit = 1000 / Data32; //10ps * 100
                  MaximumPerBit = 5000 / Data32; //50ps * 100
                  //Take calculated value of 10ps and 50ps and the current RxDqPb.Center -/+ Margin is outside this range
                  for (Bit = 0; Bit < MAX_BITS; Bit++) {
                    Margin = &MarginBit[Controller][Channel][Byte][Bit][0];
                    OBit = ChannelOut->RxDqPb[Rank][Byte][Bit].Center;
                    if (MinimumPerBit > OBit - *Margin) {
                      // Left edge is past 10ps, decrease Left margin
                      *Margin = (OBit > MinimumPerBit) ? (UINT16) (OBit - MinimumPerBit) : 0;
                      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Adjusted Left Edge Bit Mc%d.C%d.S%d.B%d\n", Controller, Channel, Byte, Bit);
                    }
                    if (MaximumPerBit < OBit + Margin[1]) {
                      // Right edge is past 50ps, decrease Right margin
                      Margin[1] = (MaximumPerBit > OBit) ? (UINT16) (MaximumPerBit - OBit) : 0;
                      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Adjusted Right Edge Bit Mc%d.C%d.S%d.B%d\n", Controller, Channel, Byte, Bit);
                    }
                  }
                }// Byte
              }// McChBitMask
            }// Channel
          }// Controller
        }
        //TGL specific <-
        // Store Results
        // Setup Vref Voltage for this point
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
              ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
              for (Byte = 0; Byte < SdramCount; Byte++) {
                // Calculate weight for this point
                //Weight = EHWeights[Vref] * EH[Controller][Channel][Byte] + EWWeights[Vref] * EW[Controller][Channel][Byte];
                for (Bit = 0; Bit < MAX_BITS; Bit++) {
                  Margin = &MarginBit[Controller][Channel][Byte][Bit][0];
                  CSum = &CenterSumBit[Controller][Channel][Byte][Bit];
                  OBit = (Param == RdT) ? ChannelOut->RxDqPb[Rank][Byte][Bit].Center : ChannelOut->TxDqPb[Rank][Byte][Bit].Center;
                  Center = ((Margin[1] - (UINT8) OBit) - ((UINT8) OBit - *Margin));
                  if (Vref == 0) {
                    *CSum = 0;
                  }
                  *CSum += Center;
                }
              }
            }
          } // for Channel
        } // for Controller
        // Loop once at nominal Vref point
        if (En2D == 0) {
          Vref = sizeof (VrefPoints) / sizeof (VrefPoints[0]);
        }
      }

      //######################################################
      //#############     Center Result Per BIT  #############
      //######################################################
      // Cleanup after test.  Go back to the per byte setup: NSOE and all comparisons on Chunk and Cacheline
      MrcSetChunkAndClErrMsk(MrcData, 0xFF, 0xFFFFFFFF);
      MrcSetupTestErrCtl (MrcData, NSOE, 1);

      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nPer Bit Offset\n");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        ControllerOut = &Outputs->Controller[Controller];
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
            ChannelOut = &ControllerOut->Channel[Channel];

            // Calculate and apply CenterPoint.  Round to Nearest Int
            for (Byte = 0; Byte < SdramCount; Byte++) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.Ch%u.B%d:\t", Controller, Channel, Byte);

              PerBitRank = 0;
              for (Bit = 0; Bit < MAX_BITS; Bit++) {
                CenterBit = &CenterSumBit[Controller][Channel][Byte][Bit];
                RxDqPbCenter = &ChannelOut->RxDqPb[Rank][Byte][Bit].Center;
                TxDqPbCenter = &ChannelOut->TxDqPb[Rank][Byte][Bit].Center;

                DivBySign = (*CenterBit < 0) ? (-1) : 1;
                *CenterBit = (*CenterBit + DivBySign) / 2;
                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%8d ", *CenterBit);

                // Centerpoint needs to be added to starting DqPb value
                *CenterBit += (Param == RdT) ? (INT32) *RxDqPbCenter : (INT32) *TxDqPbCenter;

                // Check for saturation
                if (*CenterBit > DATA0CH0_CR_DDRDATADQRANK0LANE0_RxDQPerBitDeskew_MAX) {
                  *CenterBit = DATA0CH0_CR_DDRDATADQRANK0LANE0_RxDQPerBitDeskew_MAX;
                } else if (*CenterBit < 0) {
                  *CenterBit = 0;
                }

                PerBitRank = *CenterBit;
                // Apply new centerpoint
                // ParamB already has the proper per bit parameter based on Param
                GetSetVal = (UINT32) PerBitRank;
                MrcGetSetBit (MrcData, Controller, Channel, Rank, Byte, Bit, PerBitGt, ReadCrWriteCached | GSM_UPDATE_HOST, &GetSetVal);
              } // bit
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
            } // Byte
          } // Valid Channel
        } // Channel
      } // Controller
      if (!((!(Outputs->Gear2)) && (Outputs->Lpddr))) {
        MrcPerBitDeskewNormalization (MrcData, Param, Rank);
      }
#ifdef MRC_DEBUG_PRINT
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n%s%s\n", gStartTagStr, GsmGtDebugStrings[PerBitGt]);
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
            continue;
          }
          for (Byte = 0; Byte < SdramCount; Byte++) {
            for (Bit = 0; Bit < MAX_BITS; Bit++) {
              MrcGetSetBit (MrcData, Controller, Channel, Rank, Byte, Bit, PerBitGt, ReadFromCache | PrintValue, &GetSetVal);
            }
          }
        }
      }
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%s%s\n", gStopTagStr, GsmGtDebugStrings[PerBitGt]);
#endif
      //MrcFlushRegisterCachedData (MrcData);
      // Stop on all lane fail
      MrcSetChunkAndClErrMsk(MrcData, 0xFF, 0xFFFFFFFF);
      MrcSetupTestErrCtl (MrcData, ALSOE, 1);

#if 0  // This code is for debug purposes ONLY if we want to know the perbyte margins after calling the perbit centering
#ifdef MRC_DEBUG_PRINT
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\nEdges\t");
      for (Vref = 0; Vref < (sizeof (VrefPoints) / sizeof (VrefPoints[0])); Vref++) {
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
              for (Byte = 0; Byte < SdramCount; Byte++) {
                for (Edge = 0; Edge < MAX_EDGES; Edge++) {
                  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d ", EyeShape[Vref][Controller][Channel][Byte][Edge]);
                }
              }
            }
          }
        }

        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
        if (En2D == 0) {
          Vref = sizeof (VrefPoints) / sizeof (VrefPoints[0]);
        }
      }

      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nCalling GetMarginBit with per Byte Timing\nByte\n");
      for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
        for (Channel = 0; Channel < MaxChannels; Channel++) {
          if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
            for (Byte = 0; Byte < SdramCount; Byte++) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d\t\t\t\t\t", Byte);
            }
          }
        }
      }

      for (Vref = 0; Vref < (sizeof (VrefPoints) / sizeof (VrefPoints[0])); Vref++) {
        Mode = 0;
        Status = MrcGetMarginBit (MrcData, McChBitMask, Rank, MarginBit, EyeShape[Vref], Param, Mode, 31, MRC_PRINTS_ON);

        // Loop once at nominal Vref point
        if (En2D == 0) {
          Vref = sizeof (VrefPoints) / sizeof (VrefPoints[0]);
        }
      }

      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nPerByte Margins after Bit Centering\nLeft\tRight\tCenter\n");
      for (Vref = 0; Vref < (sizeof (VrefPoints) / sizeof (VrefPoints[0])); Vref++) {
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Controller %d\n", Controller);
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Channel %d\n", Channel);
              for (Byte = 0; Byte < SdramCount; Byte++) {
                MRC_DEBUG_MSG (
                  Debug,
                  MSG_LEVEL_NOTE,
                  "%d\t%d\t%d\n",
                  EyeShape[Vref][Controller][Channel][Byte][0],
                  EyeShape[Vref][Controller][Channel][Byte][1],
                  ((EyeShape[Vref][Controller][Channel][Byte][1] - EyeShape[Vref][Controller][Channel][Byte][0]) / (2 * 10))
                );
              }
            }
          }
        }

        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
        if (En2D == 0) {
          Vref = sizeof (VrefPoints) / sizeof (VrefPoints[0]);
        }
      }
#endif // MRC_DEBUG_PRINT
#endif

      // Cleanup after test
      MrcSetChunkAndClErrMsk(MrcData, 0xFF, 0xFFFFFFFF);
      MrcSetupTestErrCtl (MrcData, NSOE, 1);
    } // if (EnPerBit)

#ifdef BDAT_SUPPORT
    if (Inputs->BdatEnable && (Inputs->BdatTestType == Margin2DType)) {
      if ((Param == RdT) || (Param == WrT)) {
        Outputs->NumCL = 128;
        EyeType = (Param == RdT) ? 0 : 1;
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          ControllerOut = &Outputs->Controller[Controller];
          for (Channel = 0; Channel < MaxChannels; Channel++) {
            if ((1 << ((Controller * MaxChannels) + Channel)) & McChBitMask) {
              ChannelOut = &ControllerOut->Channel[Channel];
              for (Vref = 0; Vref < ARRAY_COUNT (VrefPoints); Vref++) {
                for (Edge = 0; Edge < MAX_EDGES; Edge++) {
                  MarginValue = MRC_UINT32_MAX;
                  for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
                    MarginValue = MIN (MarginValue, (UINT8) EyeShape[Vref][Controller][Channel][Byte][Edge]);
                  }
                  Outputs->Margin2DResult[EyeType][Rank][Channel][Vref][Edge] = (UINT8) (MarginValue / 10);
                }
              }
            }
          }
        }
      }
    }
#endif // BDAT_SUPPORT

    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
  } //End of Rank

  // Clean Up after test
  Byte = PdaMode ? 0x1FF : 0;
  Status = ChangeMargin (MrcData, ParamV, 0, 0, 1, 0, 0, 0, Byte, 0, UpdateHost, 0);

  // Trigger train reset(DdrMiscControl1.io_train_rst) at the end of the training.
  IoReset (MrcData);

  return Status;
}

/**
  This procedure is to normalize the PerBitDeskew values within each Byte.

  @param[in,out] MrcData         - Include all MRC global data.
  @param[in]     param           - {0:RcvEn, 1:RdT, 2:WrT, 3: WrDqsT, 4:RdV, 5:WrV, 6:WrLevel,
                                    8:WrTBit, 9:RdTBit, 10:RdVBit,
                                    17:RdFan2, 18:WrFan2, 33:RdFan3, 34:WrFan3}
                                    ONLY RdT and WrT are allowed in this function
  @param[in]     Rank            - Rank being Normalized

  @retval MrcStatus -  If succeeded, return mrcSuccess
**/
MrcStatus
MrcPerBitDeskewNormalization (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT8          Param,
  IN     const UINT32         Rank
  )
{
  MrcOutput         *Outputs;
  MrcStatus         Status;
  INT64             RxDqsPBD;
  INT64             MinValue;
  UINT32            Controller;
  UINT32            MaxChannel;
  UINT32            Channel;
  UINT32            MaxSdram;
  UINT32            Byte;
  UINT32            Bit;
  GSM_GT            GetSetEnum;

  Outputs = &MrcData->Outputs;
  Status = mrcSuccess;
  MaxChannel = Outputs->MaxChannels;
  MaxSdram = Outputs->SdramCount;
  GetSetEnum = RxDqsBitDelay;

  if (Param != RdT) {
    MRC_DEBUG_MSG (&Outputs->Debug, MSG_LEVEL_NOTE, "Wrong Parameter selected for MrcPerBitDeskewNormalization\n");
    Status = mrcFail;
  }

  if (Status == mrcSuccess) {
    if (Param == RdT) {
      GetSetEnum = RxDqsBitDelay;
    }
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
          continue;
        }
        for (Byte = 0; Byte < MaxSdram; Byte++) {
          MinValue = MRC_INT64_MAX;
          for (Bit = 0; Bit < MAX_BITS; Bit++) {
            MrcGetSetBit (MrcData, Controller, Channel, Rank, Byte, Bit, GetSetEnum, ReadFromCache, &RxDqsPBD);
            MinValue = MIN (MinValue, RxDqsPBD);
          }
          if (Param == RdT) {
            MrcGetSetBit (MrcData, Controller, Channel, Rank, Byte, 0, RxDqsBitOffset, ReadFromCache, &RxDqsPBD);
            MinValue += RxDqsPBD;
          }
          MinValue = (MinValue < 0) ? 0 : MinValue;
          MinValue = 0 - MinValue;
          MrcGetSetBit (MrcData, Controller, Channel, Rank, Byte, MAX_BITS, GetSetEnum, WriteOffsetToCache, &MinValue);
        }
      }
    }
    MrcFlushRegisterCachedData (MrcData);
  }

  return Status;
}

/**
  This procedure is meant to find the calibrated step size for Per Bit DeSkew
  @param[in,out] MrcData         - Include all MRC global data.
  @param[in,out] MarginResult    - Margin data from centering
  @param[in]     ChBitMaskIn     - Channel bit mask.
  @param[in]     param           - {0:RcvEn, 1:RdT, 2:WrT, 3: WrDqsT, 4:RdV, 5:WrV, 6:WrLevel,
                                    8:WrTBit, 9:RdTBit, 10:RdVBit,
                                    17:RdFan2, 18:WrFan2, 33:RdFan3, 34:WrFan3}
                                    ONLY RdT is allowed in this function
  @param[in]     LoopCount       - loop count

  @retval MrcStatus -  If succeeded, return mrcSuccess
**/
MrcStatus
GetPerBitDeSkewStep (
  IN OUT MrcParameters *const MrcData,
  IN OUT UINT16               MarginResult[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN     const UINT8          ChBitMaskIn,
  IN     const UINT8          Param,
  IN     const UINT8          LoopCount
  )
{
  const MrcInput    *Inputs;
  MrcDebug          *Debug;
  const MRC_FUNCTION *MrcCall;
  MrcOutput         *Outputs;
  MrcStatus         Status;
  UINT8             ResultType;
  UINT8             Channel;
  UINT8             i;
  UINT8             ChBitMask;
  UINT8             Rank;
  UINT8             RankMask;
  UINT8             BMap[9];
  UINT16            Byte;
  UINT8             MarginResMed[MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  UINT8             MarginDiff[MAX_CHANNEL][MAX_SDRAM_IN_DIMM];
  UINT8             RxDeskewCal[MAX_CHANNEL];
  UINT32            AverPiDiff[MAX_CHANNEL];
  UINT8             LeftMargin;
  UINT8             RightMargin;
  UINT32            BERStats[4];
  INT64             CalStep;
  UINT8             ScaleCalculated[MAX_CHANNEL];
  BOOLEAN           CalDone;
  UINT8             MarginLoop;
  UINT32            PiTickPs;
  UINT32            PerPartConstant;
  UINT8             DeskewChBitDone;
  INT64             GetSetVal;
  UINT8             RxDeskewCalMax;
  UINT8             MidValPBD;
  UINT8             MaxValPBD;
  BOOLEAN           ForceAllSteps;

  Inputs = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug = &Outputs->Debug;
  MrcCall = Inputs->Call.Func;
  ResultType = GetMarginResultType(Param);
  ChBitMask = ChBitMaskIn;
  Status = mrcSuccess;
  MrcCall->MrcSetMem((UINT8 *)BERStats, sizeof(BERStats), 0);
  for (i = 0; i < (sizeof(BMap) / sizeof(BMap[0])); i++) {
    BMap[i] = i;
  }
  for (i = 0; i < MAX_CHANNEL; i++) {
    RxDeskewCal[i] = 0xFF;
  }
  ForceAllSteps = FALSE;

  if (Param != RdT) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "GetPerBitDeSkewStep: Incorrect Margin Parameter %d\n", Param);
    return mrcWrongInputParameter;
  }

  // PerPartConstant = Round ((MaxValPBD /(MaxValPBD - MidRangePBD)) *PiTick_PSEC)
  MrcGetSetLimits (MrcData, RxDqsBitDelay, NULL, &GetSetVal, NULL);
  MaxValPBD = (UINT8) GetSetVal;
  MidValPBD = (MaxValPBD + 1) / 2;
  PiTickPs = UDIVIDEROUND (Outputs->UIps, 64);
  PerPartConstant = UDIVIDEROUND ((MaxValPBD * PiTickPs), (MaxValPBD - MidValPBD));
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "PiTickPs = %d\n\n", PiTickPs);
  // @todo Update with McChBitMask
  SetupIOTestBasicVA (MrcData, ChBitMask, LoopCount, NSOE, 0, 0, 8, PatWrRd, 0, 0);

  // Max Step size for Per Bit Deskew calibration.
  MrcGetSetLimits (MrcData, GsmIocVccDllRxDeskewCal, NULL, &GetSetVal, NULL);
  RxDeskewCalMax = (UINT8) GetSetVal;
  DeskewChBitDone = 0;

  //Find rx-deskew-cal value per part for the 1st populated rank
  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    ChBitMask = 0;
    RankMask  = 1 << Rank;
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      // If we have "cal" value for this channel then skip
      if ((ForceAllSteps == FALSE) && (RxDeskewCal[Channel] != 0xFF)) {
        continue;
      }
      if ((MRC_BIT0 << Channel) & ChBitMaskIn) {
        ChBitMask |= SelectReutRanks (MrcData, /**Controller**/ 0, Channel, (MRC_BIT0 << Rank), FALSE, 0);
      }
    }
    // Continue if this rank does not exist on any of the channels
    if (ChBitMask == 0) {
      continue;
    }

    CalStep = 0;
    CalDone = FALSE;
    // Find rxdeskew cal value for this rank
    while ((CalDone == FALSE) && (CalStep <= RxDeskewCalMax)) {
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        if (!((1 << Channel) & ChBitMask)) {
          continue;
        }
        // Set RX/TX Deskew cal for this channel
        // If we have "cal" value for this channel then skip
        if ((ForceAllSteps == FALSE) && (RxDeskewCal[Channel] != 0xFF)) {
          continue;
        }
        MrcGetSetChStrb (MrcData, CONTROLLER_0, Channel, MAX_SDRAM_IN_DIMM, GsmIocVccDllRxDeskewCal, WriteToCache, &CalStep);
        MrcGetSetChStrb (MrcData, CONTROLLER_0, Channel, MAX_SDRAM_IN_DIMM, GsmIocVccDllTxDeskewCal, WriteToCache, &CalStep);
      } // Channel

      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Calibration Point %d\nRank %d\n", CalStep, Rank);
      // Run MrcGetBERMarginByte for MidRangePBD and MaxValPBD
      for (MarginLoop = 0; MarginLoop < 2; MarginLoop++) {
        // MarginLoop == 0 indicates MidValPBD (32) and MarginLoop == 1 indicates MaxValPBD (63) in the following code.
        GetSetVal = (MarginLoop == 0) ? MidValPBD : MaxValPBD;
        MrcGetSetBit (MrcData, CONTROLLER_0, MAX_CHANNEL, Rank, MAX_SDRAM_IN_DIMM, MAX_BITS, RxDqsBitDelay, ReadCrWriteCached, &GetSetVal);
        MrcFlushRegisterCachedData (MrcData);

        // Run Margin Test
        Status = MrcGetBERMarginByte (
          MrcData,
          MarginResult,
          ChBitMask,
          RankMask,
          RankMask,
          Param,
          0,
          BMap,
          0,
          31,
          0,
          BERStats
          );

        // Read the margins and store per byte Left edge results for both ResMid and ResMax
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n%s = 0x%X\n", (MarginLoop == 0) ? "MidRangePBD" : "MaxValPBD ", (UINT32) GetSetVal);
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tByte\t0\t1\t2\t3\t4\t5\t6\t7\t8\n");
        for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
          if (!((1 << Channel) & ChBitMask)) {
            continue;
          }
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Channel %d:\t", Channel);
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            LeftMargin = (UINT8) (MarginResult[ResultType][Rank][/**Controller**/ CONTROLLER_0][Channel][Byte][0] / 10);
            RightMargin = (UINT8) (MarginResult[ResultType][Rank][/**Controller**/ CONTROLLER_0][Channel][Byte][1] / 10);
            if (MarginLoop == 0) {
              // save Left Margins for both MidPBD and MaxPBD
              MarginResMed[Channel][Byte] = LeftMargin;
            } else {
              // Store Margin calculated between left edges from Mid and Max margins
              MarginDiff[Channel][Byte] = ABS ((MarginResMed[Channel][Byte]) - LeftMargin);
            }
            MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "%2d-%2d\t", LeftMargin, RightMargin);
          } // byte loop
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
        } // /Channel
      } // Margin Loop
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");

      // Calculate the target PI diff for the applied PBD range.
      // The goal is to reach at least 100psec full PBD range w / minimal scale factor to retain small enough step size.
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Margin Difference: MarginResMed[Left]-MarginResMax[Left])\n");
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tByte\t 0  1  2  3  4  5  6  7  8\n");
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        AverPiDiff[Channel] = 0;
        if (!((1 << Channel) & ChBitMask)) {
          continue;
        }
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Channel %d:\t", Channel);
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%2d ", MarginDiff[Channel][Byte]);
          AverPiDiff[Channel] += MarginDiff[Channel][Byte];
        }
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n", Channel);
        // Average of Margin difference
        AverPiDiff[Channel] = UDIVIDEROUND (AverPiDiff[Channel], (Outputs->SdramCount));

        // FullRangePsec = AverPiDiff * PerPartConstant. Scale = Floor(100/FullRangeSpec)
        if (AverPiDiff[Channel] != 0) {
          ScaleCalculated[Channel] = (UINT8) DIVIDEFLOOR (100, (PerPartConstant * AverPiDiff[Channel]));
        } else {
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "\nERROR: Channel %d:Average Pi Difference cannot be zero\n", Channel);
          ScaleCalculated[Channel] = 1;
        }

        // Check if we reached the 100psec target
        if ((ScaleCalculated[Channel] == 0) || (CalStep == RxDeskewCalMax)) {
          if (RxDeskewCal[Channel] == 0xFF) {
            RxDeskewCal[Channel] = (UINT8) CalStep;
            DeskewChBitDone |= 1 << Channel;
          }
        }
      } // Channel loop
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
      CalStep++;

#ifdef MRC_DEBUG_PRINT
      for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
        if (!((1 << Channel) & ChBitMask)) {
          continue;
        }
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Channel %d\nAveragePiDiff in ticks = %d\nFullRangeSpecPsec = %d\nScale for 100ps => %d\n\n",
                       Channel,
                       AverPiDiff[Channel],
                       PerPartConstant * AverPiDiff[Channel],
                       ScaleCalculated[Channel]
                       );
      }
#endif // MRC_DEBUG_PRINT

      if (DeskewChBitDone == ChBitMask) {
        if (ForceAllSteps == FALSE) {
          // Got 100psec target.
          CalDone = TRUE;
        }
      }
    } // while
  } //rank loop

  // Program the final RxDeskewCal and TxDeskewCal value
  for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
    GetSetVal = RxDeskewCal[Channel];
    if (GetSetVal <= RxDeskewCalMax) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Channel %d Final RX/TX deskew cal = %d\n", Channel, GetSetVal);
      MrcGetSetBit (MrcData, CONTROLLER_0, Channel, MAX_RANK_IN_CHANNEL, MAX_SDRAM_IN_DIMM, MAX_BITS, GsmIocVccDllRxDeskewCal, WriteToCache, &GetSetVal);
      MrcGetSetBit (MrcData, CONTROLLER_0, Channel, MAX_RANK_IN_CHANNEL, MAX_SDRAM_IN_DIMM, MAX_BITS, GsmIocVccDllTxDeskewCal, WriteToCache, &GetSetVal);
    }
  }

  // Set PBD back to MidRangePBD
  GetSetVal = MidValPBD;
  MrcGetSetBit (MrcData, CONTROLLER_0, MAX_CHANNEL, MAX_RANK_IN_CHANNEL, MAX_SDRAM_IN_DIMM, MAX_BITS, RxDqsBitDelay, ReadCrWriteCached, &GetSetVal);
  MrcFlushRegisterCachedData (MrcData);

  return Status;
}

/**
  Subfunction of 2D Timing Centering
  Measures paramV margin across ch/bytes and updates the EH/VrefScale variables

  @param[in]     MrcData     - Include all MRC global data.
  @param[in]     McChBitMask - MC Channel Bit mak for which test should be setup for.
  @param[in]     rank        - Defines rank to used for MrcData
  @param[in]     ParamV      - Margin parameter
  @param[in]     BMap        - Byte mapping to configure error counter control register
  @param[in,out] EH          - Structure that stores start, stop and increment details for address
  @param[in,out] VrefScale   - Parameter to be updated
  @param[in,out] BERStats    - Bit Error Rate Statistics.

  @retval mrcSuccess if successful, otherwise the function returns an error status.
**/
MrcStatus
DQTimeCenterEH (
  IN     MrcParameters * const MrcData,
  IN     const UINT8           McChBitMask,
  IN     const UINT8           rank,
  IN     const UINT8           ParamV,
  IN     UINT8 * const         BMap,
  IN OUT UINT16                EH[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM],
  IN OUT UINT16                VrefScale[MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN OUT UINT32 * const        BERStats
  )
{
  const MRC_FUNCTION *MrcCall;
  const MrcInput  *Inputs;
  MrcOutput       *Outputs;
  UINT16          *MarginResult;
  UINT16          *VrefS;
  MrcStatus       Status;
  UINT8           ResultType;
  UINT8           Controller;
  UINT8           Channel;
  UINT8           RankMask;
  UINT8           Byte;
  UINT16          MinVrefScale;
  UINT16          Mode;
  UINT8           MaxVref;

  Inputs  = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;
  Outputs = &MrcData->Outputs;
  MaxVref = GetVrefOffsetLimits (MrcData, ParamV);
  RankMask = 1 << rank;

  Mode    = 0;
  Status  = GetMarginByte (MrcData, Outputs->MarginResult, ParamV, rank, (MRC_BIT0 << rank));
  if (mrcSuccess == Status) {
    Status = MrcGetBERMarginByte (
              MrcData,
              Outputs->MarginResult,
              McChBitMask,
              RankMask,
              RankMask,
              ParamV,
              Mode,
              BMap,
              1,
              MaxVref,
              0,
              BERStats
              );
    if (mrcSuccess == Status) {
      Status = ScaleMarginByte (MrcData, Outputs->MarginResult, ParamV, rank);
      if (mrcSuccess == Status) {
        ResultType = GetMarginResultType (ParamV);

        // Update VrefScale with results
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; (Channel < Outputs->MaxChannels) && (mrcSuccess == Status); Channel++) {
            if ((1 << ((Controller * Outputs->MaxChannels) + Channel)) & McChBitMask) {
              // Calculate EH and VrefScale
              MinVrefScale = MRC_UINT16_MAX;
              for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
                MarginResult = &Outputs->MarginResult[ResultType][rank][Controller][Channel][Byte][0];
                VrefS = &VrefScale[Controller][Channel][Byte][0];
                EH[Controller][Channel][Byte] = (*MarginResult + *(MarginResult + 1)) / 10;
                *VrefS = *MarginResult / 10;
                VrefS[1] = *(MarginResult + 1) / 10;

                if (MinVrefScale > *VrefS) {
                  MinVrefScale = *VrefS;
                }
                if (MinVrefScale > VrefS[1]) {
                  MinVrefScale = VrefS[1];
                }

                // Scale host back to correct values
                Status = ScaleMarginByte (MrcData, Outputs->MarginResult, ParamV, rank);
                if (mrcSuccess != Status) {
                  break;
                }
                // For Tx, use the same Vref limit for all bytes. Store result in byte0
                if (ParamV == WrV) {
                  MrcCall->MrcSetMemWord (&VrefScale[Controller][Channel][0][0], Outputs->SdramCount * MAX_EDGES, MinVrefScale);
                }
              }
            }
          }
        }
      }
    }
  }
  // Updates EH and VrefScale
  return Status;
}

/**
  This step prints out the key training parameters that are margined by Rank Margin Tool.
  This will allow tracking of current training settings across multiple steps

  @retval Nothing
**/
void
MrcTrainedStateTrace (
  IN  MrcParameters *const  MrcData
  )
{
  const GSM_GT  ByteBasedParams[] = {RecEnDelay, RxDqsPDelay, RxDqsNDelay, TxDqsDelay, TxDqDelay};
  const GSM_GT  CmdParams[]       = {CmdGrpPi, CtlGrpPi, ClkGrpPi};
  MrcOutput *Outputs;
  INT64     GetSetDummy;
  UINT32    ParamIdx;
  UINT32    Index;
  UINT32    IndexEnd;
  UINT32    Controller;
  UINT32    Channel;
  UINT32    Rank;
  UINT32    Byte;
  UINT8     MaxChannels;

  GetSetDummy = 0;
  Outputs = &MrcData->Outputs;
  MaxChannels = Outputs->MaxChannels;

  for (ParamIdx = 0; ParamIdx < (sizeof (ByteBasedParams) / sizeof (ByteBasedParams[1])); ParamIdx++) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
            continue;
          }
          for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
            MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, ByteBasedParams[ParamIdx], ReadFromCache | PrintValue, &GetSetDummy);
          }
        }
      }
    }
  }

  for (ParamIdx = 0; ParamIdx < (sizeof (CmdParams) / sizeof (CmdParams[1])); ParamIdx++) {
    IndexEnd = ((Outputs->Lpddr) || (CmdParams[ParamIdx] != CmdGrpPi)) ? 1 : (Outputs->DdrType == MRC_DDR_TYPE_DDR5) ? 2 : 4;
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannels; Channel++) {
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
            continue;
          }
          for (Index = 0; Index < IndexEnd; Index++) {
            MrcGetSetCcc (MrcData, Controller, Channel, Rank, Index, CmdParams[ParamIdx], ReadFromCache | PrintValue, &GetSetDummy);
          }
        }
      }
    }
  }
  //@todo: Add Command Vref, DIMM Mode Register Parameters
}

/**
  Update the CA/DQ Vref value

  @param[in,out] MrcData             - Include all MRC global data.
  @param[in]     McChannelMask       - Select the Channels to update Vref for.
  @param[in]     RankMask            - Selecting which Rank to talk to (DDR4: WrV only, LPDDR4: WrV and CmdV)
  @param[in]     DeviceMask          - Selecting which Devices to talk to (only valid for DDR4 and adjusting VrefDQ)
  @param[in]     VrefType            - Determines the Vref to change: WrV or CmdV only.
  @param[in]     Offset              - Vref offset value.
  @param[in]     UpdateMrcData       - Used to decide if Mrc host must be updated.
  @param[in]     PDAmode             - Selecting to use MRH or old method for MRS (only valid for DDR4 and adjusting VrefDQ)
  @param[in]     SkipWait            - Determines if we will wait for vref to settle after writing to register
  @param[in]     IsCachedOffsetParam - Determines if the parameter is an offset (relative to cache) or absolute value.

  @retval Nothing
**/
void
MrcUpdateVref (
  IN OUT MrcParameters *const MrcData,
  IN     UINT32               McChannelMask,
  IN     UINT8                RankMask,
  IN     UINT16               DeviceMask,
  IN     UINT8                VrefType,
  IN     INT32                Offset,
  IN     BOOLEAN              UpdateMrcData,
  IN     BOOLEAN              PDAmode,
  IN     BOOLEAN              SkipWait,
  IN     BOOLEAN              IsCachedOffsetParam
  )
{
  MrcDebug            *Debug;
  MrcInput            *Inputs;
  MrcOutput           *Outputs;
  MrcIntOutput        *IntOutputs;
  const MRC_FUNCTION  *MrcCall;
  INT64               GetSetVal;
  INT64               GetSetValChannels[MAX_CHANNEL];
  INT64               CkeOn;
  UINT32              Rank;
  UINT16              *Vref;
  UINT16              NominalVref;
  UINT8               Count;
  UINT8               Controller;
  UINT8               Channel;
  BOOLEAN             Ddr4;
  BOOLEAN             Lpddr4;
  BOOLEAN             UlxUlt;


  IntOutputs       = (MrcIntOutput *)(MrcData->IntOutputs.Internal);
  Inputs           = &MrcData->Inputs;
  Outputs          = &MrcData->Outputs;
  Debug            = &Outputs->Debug;
  Lpddr4           = Outputs->DdrType == MRC_DDR_TYPE_LPDDR4;
  Ddr4             = Outputs->DdrType == MRC_DDR_TYPE_DDR4;
  UlxUlt           = Inputs->UlxUlt;
  MrcCall          = Inputs->Call.Func;


  if ((VrefType != WrV) && (VrefType != CmdV)) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "Function MrcUpdateVref, Invalid parameter %d\n", VrefType);
    return;
  }
  MrcCall->MrcSetMem ((UINT8 *) GetSetValChannels, sizeof(GetSetValChannels), 0);
  if (Outputs->Lpddr || (Ddr4 && (VrefType == WrV))) {
    if (Lpddr4 && (VrefType == CmdV)) {
      // We will program MR14 for FSP[1] while staying at low speed in FSP[0]
      MrcSetFspVrcg (MrcData, ALL_RANK_MASK, MRC_IGNORE_ARG_8, Lp4FspWePoint1, LpFspOpPoint0);
      // Set Low frequency (1067), unless we're already there
      // This will also update Gear2 mode in MC/DDRIO, in LP4 we switch to Gear1 when going down to 1067.
      if ((Outputs->Frequency != f1067) && MrcData->Inputs.LpFreqSwitch) {
        // Lower CKE - change CLK frequency while DRAM is in Power Down
        CkeOn = 0;
        MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccCkeOn, WriteNoCache, &CkeOn);
        MrcFrequencySwitch (MrcData, f1067, MrcGear1,!Outputs->RestoreMRs);
        // Restore CKE
        MrcCkeOnProgramming(MrcData);
      }
    } // LP4 and CmdV
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
        if ((!MrcChannelExist (MrcData, Controller, Channel)) ||
            ((MC_CH_MASK_CHECK (McChannelMask, Controller, Channel, Outputs->MaxChannels)) == 0)){
          continue;
        }
        MrcSetDramVref (
          MrcData,
          Controller,
          Channel,
          RankMask,
          DeviceMask,
          VrefType,
          Offset,
          UpdateMrcData,
          PDAmode,
          IsCachedOffsetParam
          );
      } // For Channel
    } // For Controller
    if (Lpddr4 && (VrefType == CmdV) && Outputs->LpddrEctDone) {
      // Set FSP-OP = 1, set High frequency
      MrcLpddrSwitchToHigh (MrcData, !Outputs->RestoreMRs);
    }
    return;
  } // end if (Lpddr4 || (Ddr4 && (VrefType == WrV)))

  if (VrefType == CmdV) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      if (MrcControllerExist (MrcData, Controller)) {
        for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
          if ((!MrcChannelExist (MrcData, Controller, Channel)) || ((MC_CH_MASK_CHECK (McChannelMask, Controller, Channel, Outputs->MaxChannels)) == 0)) {
            continue;
          }
          GetSetVal = Offset;
          // CmdV DDR4:
          // 1. Read the Cached offset values.
          if (IsCachedOffsetParam) {
            NominalVref = IntOutputs->Controller[Controller].CaVref[Channel];
            GetSetVal += NominalVref;
          }
          // 2. Write Vref value - updated cached value.
          // CmdVref's fields are from a single register and we must ensure cache is updated,
          // Thus ForceWriteOffsetCached is required. Later we restore the cache according to UpdateMrcData.
          for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
            if (((1 << Rank) & RankMask) != 0 || RankMask == 0) {
              MrcGetSetMcChRnk (MrcData, Controller, Channel, (UlxUlt ? MRC_IGNORE_ARG : Rank), CmdVref, ForceWriteCached, &GetSetVal);
              if (UlxUlt) {
                // Rank parameter is not used
                break;
              }
            }
          }

          // 3. Wait for Vref to settle.  Note VrefCA needs longer to settle.
          if (!SkipWait) {
            Count = 0;
            while (Count < 50) {
              // Don't wait more than 50uS
              for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
                if (((1 << Rank) & RankMask) != 0 || RankMask == 0) {
                  MrcGetSetMcChRnk (MrcData, Controller, Channel, (UlxUlt ? MRC_IGNORE_ARG : Rank), GsmIocCmdVrefConverge, ReadUncached, &GetSetVal);
                  break;  // @todo Check one rank for now, need to check all ranks in RankMask
                }
              }
              if (GetSetVal == 1) {
                break;
              }
              MrcWait (MrcData, 1 * MRC_TIMER_1US);
              Count += 1;
            }
            if (Count >= 50) {
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_WARNING, "CAVref circuit failed to converge: Channel %d\n", Channel);
            }
            MrcWait (MrcData, 5 * MRC_TIMER_1US); // Add 5us to make sure everything is done
          }
        }
        // 4. Update nominal CaVref point
        if (UpdateMrcData) {
          for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
            if ((!MrcChannelExist (MrcData, Controller, Channel)) || ((MC_CH_MASK_CHECK (McChannelMask, Controller, Channel, Outputs->MaxChannels)) == 0)) {
              continue;
            }
            Vref = &IntOutputs->Controller[Controller].CaVref[Channel];
            if (IsCachedOffsetParam) {
              *Vref += (UINT16)(Offset);
            } else {
              *Vref = (UINT16)(Offset);
            }
          } // Channel Loop
        }
      } // If MrcControllerExist
    } //Controller loop
  } // if (VrefType == CmdV)
}

/**
  This function is used to move CMD/CTL/CLK/CKE PIs during training

  @param[in,out] MrcData    - Include all MRC global data.
  @param[in]     Controller - Controller to shift PI.
  @param[in]     Channel    - Channel to shift PI.
  @param[in]     Iteration  - Determines which PI to shift:
                              MrcIterationClock  = 0
                              MrcIterationCmd    = 1
                              MrcIterationCtl    = 2
                              MrcIterationCmdCtl = 3
  @param[in]     RankMask   - Ranks to work on
  @param[in]     GroupMask  - Which groups to work on for CLK/CMD/CTL. Up to 4 CMD for LPDDR4.  Up to 5 CMD for DDR4.
  @param[in]     NewValue   - value to shift in case of CLK Iteration, New value for all other cases
  @param[in]     UpdateHost - Determines if MrcData structure is updated

  @retval mrcSuccess if successful, otherwise the function returns an error if the register setting was out of range for MrcIterationCmdCtl.
**/
MrcStatus
ShiftPIforCmdTraining (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT32         Controller,
  IN     const UINT32         Channel,
  IN     const UINT8          Iteration,
  IN     const UINT8          RankMask,
  IN     const UINT8          GroupMask,
  IN     INT32                NewValue,
  IN     const UINT8          UpdateHost
  )
{
  MrcDebug            *Debug;
  MrcOutput           *Outputs;
  MrcIntOutput        *IntOutputs;
  MrcIntCmdTimingOut  *IntCmdTiming;
  MrcDdrType          DdrType;
  GSM_GT              GsmMode;
  INT64               GetSetVal;
  INT64               GroupLimitMax;
  UINT32              ByteMask;
  UINT8               Rank;
  UINT8               Group;
  UINT8               CmdGroupMax;
  INT16               Shift;
  BOOLEAN             Lpddr;
  BOOLEAN             Lpddr5;
  BOOLEAN             Ddr4;

  Outputs       = &MrcData->Outputs;
  Debug         = &Outputs->Debug;
  IntOutputs    = (MrcIntOutput *) (MrcData->IntOutputs.Internal);
  IntCmdTiming  = &IntOutputs->Controller[Controller].CmdTiming[Channel];
  DdrType       = Outputs->DdrType;
  Lpddr         = Outputs->Lpddr;
  Lpddr5        = (DdrType == MRC_DDR_TYPE_LPDDR5);
  Ddr4          = (DdrType == MRC_DDR_TYPE_DDR4);
  GsmMode       = ForceWriteCached;
  CmdGroupMax   = (Lpddr) ? 1 : MAX_COMMAND_GROUPS;

  MrcGetSetLimits(MrcData, ClkGrpPi, NULL, &GroupLimitMax, NULL);

  if (Iteration == MrcIterationCmd || Iteration == MrcIterationCtl) {
    if ((NewValue < 0) || (NewValue > GroupLimitMax)) {
      MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "Mc%d.C%d ShiftPIforCmdTraining: value (%d) out of limits, ", Controller, Channel, NewValue);
      if (NewValue < 0) {
        NewValue = 0;
      } else if (NewValue > GroupLimitMax) {
        NewValue = (UINT16) GroupLimitMax;
      }
      MRC_DEBUG_MSG(Debug, MSG_LEVEL_NOTE, "New value = %d\n", NewValue);
    }
  }
  //MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nShiftPIforCmdTraining: Iteration: %d, Channel: %d, RankMask: %d, GroupMask: %d, NewValue = 0x%x\n", Iteration, Channel, RankMask, GroupMask, NewValue);

  switch (Iteration) {
    case MrcIterationClock: // SHIFT CLOCK
      GroupLimitMax++; // round up max (256/512)
      ByteMask  = 0x1FF;    // Shift DQ PI on all 9 bytes by default on DDR4

      if (Lpddr) {
        // In LPDDR clocks not per rank
        // LPDDR clocks are per channel
        Shift = (INT16) ((IntCmdTiming->ClkPiCode[0] + NewValue) % (UINT16) GroupLimitMax);
        if (Shift < 0) {
          Shift = (INT16)(GroupLimitMax - ABS (Shift));
        }

        GetSetVal = Shift;
        MrcGetSetCcc (MrcData, Controller, Channel, MRC_IGNORE_ARG, 0, ClkGrpPi, GsmMode, &GetSetVal);
        if (UpdateHost) {
          IntCmdTiming->ClkPiCode[0] = (UINT16) GetSetVal;
        }

        // Each clock spans all ranks, so need to shift DQ PIs on all ranks, for bytes in this channel.
        ByteMask = (1 << Outputs->SdramCount) - 1;
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
            ShiftDQPIs (MrcData, Controller, Channel, Rank, ByteMask, (INT16) NewValue, UpdateHost);
          }
        }
      } else {
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (RankMask & (1 << Rank)) {
            Shift = (INT16) (((IntCmdTiming->ClkPiCode[Rank]) + NewValue) % (UINT16) GroupLimitMax);
            if (Shift < 0) {
              Shift = (INT16)(GroupLimitMax - ABS (Shift));
            }

            GetSetVal = Shift;
            MrcGetSetCcc (MrcData, Controller, Channel, Rank, 0, ClkGrpPi, GsmMode, &GetSetVal);
            if (UpdateHost) {
              IntCmdTiming->ClkPiCode[Rank] = (UINT16) GetSetVal;
            }

            ShiftDQPIs (MrcData, Controller, Channel, Rank, ByteMask, (INT16) NewValue, UpdateHost);
          }
        }
      }
      break;

    case MrcIterationCmdCtl:
    case MrcIterationCmd: // Shift Command
      GetSetVal = NewValue;
      for (Group = 0; Group < CmdGroupMax; Group++) {
        if ((1 << Group) & GroupMask) {
          if (Iteration == MrcIterationCmdCtl) {
            GetSetVal = (INT16)(IntCmdTiming->CmdPiCode[Group] + NewValue);
            if ((GetSetVal < 0) || (GetSetVal > GroupLimitMax)) { // Check for out-of-bounds
              return mrcRegisterSettingOutOfBounds;
            }
          }
          MrcGetSetCcc (MrcData, Controller, Channel, MRC_IGNORE_ARG, Group, CmdGrpPi, GsmMode, &GetSetVal);
          if (UpdateHost) {
            IntCmdTiming->CmdPiCode[Group] = (UINT16) GetSetVal;
          }
        }
      }
      if (Iteration == MrcIterationCmd) {
        break;
      }
      /*FALLTHROUGH*/

    case MrcIterationCtl: // Shift CS/ODT and CKE.Control
      GetSetVal = NewValue;
      // Shift CS/ODT/CKE
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (RankMask & (1 << Rank)) {
          if (Iteration == MrcIterationCmdCtl) {
            GetSetVal = (INT16)(IntCmdTiming->CtlPiCode[Rank] + NewValue);
            if ((GetSetVal < 0) || (GetSetVal > GroupLimitMax)) { // Check for out-of-bounds
              return mrcRegisterSettingOutOfBounds;
            }
          }
          MrcGetSetCcc (MrcData, Controller, Channel, Rank, 0, CtlGrpPi, GsmMode, &GetSetVal);
          if (Ddr4 || (!Lpddr5 && (Rank == 0))) {
            if (Iteration == MrcIterationCmdCtl) {
              GetSetVal = (INT16)(IntCmdTiming->CkePiCode[Rank] + NewValue);
              if ((GetSetVal < 0) || (GetSetVal > GroupLimitMax)) { // Check for out-of-bounds
                return mrcRegisterSettingOutOfBounds;
              }
            }
            MrcGetSetCcc (MrcData, Controller, Channel, Rank, 0, CkeGrpPi, GsmMode, &GetSetVal);
          }
          if (UpdateHost) {
            IntCmdTiming->CtlPiCode[Rank] = (UINT16) GetSetVal;
            if (Ddr4 || (!Lpddr5 && (Rank == 0))) {
              IntCmdTiming->CkePiCode[Rank] = (UINT16) GetSetVal;
            }
          }
        }
      }
      break;

    default:
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_WARNING, "%sUnknown parameter to shift\n", gWarnString);
      break;
  }

  return mrcSuccess;
}

/**
  Shifts RcvEn, WriteLevel and WriteDQS timing for all bytes
  Usually used when moving the clocks on a channel

  @param[in,out] MrcData    - Include all MRC global data.
  @param[in]     Controller - Controller to update
  @param[in]     Channel    - Channel to update
  @param[in]     Rank       - Rank to update
  @param[in]     ByteMask   - Bytes to update
  @param[in]     Offset     - value to shift
  @param[in]     UpdateHost - Determines if MrcData structure is updated
                              = 1 set the local valid flag to FALSE
                              = 0 set valid flag is TRUE. uses locally saved DQ/DQS/RecEn delays.

  @retval Nothing
**/
void
ShiftDQPIs (
  IN OUT MrcParameters *const MrcData,
  IN     const UINT32         Controller,
  IN     const UINT32         Channel,
  IN     const UINT8          Rank,
  IN     const UINT32         ByteMask,
  IN     const INT16          Offset,
  IN     const UINT8          UpdateHost
  )
{
  MrcOutput             *Outputs;
  MrcIntOutput          *IntOutputs;
  MrcIntControllerOut   *IntControllerOut;
  MrcIntClkAlignedParam *ClkAlignParam;
  MrcInput              *Inputs;
  MRC_FUNCTION          *MrcCall;
  UINT8                 Byte;
  UINT8                 GsmMode;
  INT64                 RecEnDelayValue[MAX_SDRAM_IN_DIMM];
  INT64                 TxDqDelayValue[MAX_SDRAM_IN_DIMM];
  INT64                 TxDqsDelayValue[MAX_SDRAM_IN_DIMM];
  INT64                 WckDelayValue;
  BOOLEAN               WckMoved;
  BOOLEAN               Lpddr5;

  Inputs      = &MrcData->Inputs;
  Outputs     = &MrcData->Outputs;
  MrcCall     = Inputs->Call.Func;
  GsmMode     = ForceWriteCached;
  IntOutputs  = (MrcIntOutput *) (MrcData->IntOutputs.Internal);
  IntControllerOut = &IntOutputs->Controller[Controller];
  MrcCall->MrcSetMem ((UINT8 *) RecEnDelayValue, sizeof (RecEnDelayValue), 0);
  MrcCall->MrcSetMem ((UINT8 *) TxDqDelayValue, sizeof (TxDqDelayValue), 0);
  MrcCall->MrcSetMem ((UINT8 *) TxDqsDelayValue, sizeof (TxDqsDelayValue), 0);
  Lpddr5 = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5);
  WckDelayValue = 0;
  WckMoved = FALSE;

  for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
    if (((1 << Byte) & ByteMask) == 0) {
      continue;
    }
    ClkAlignParam = &IntControllerOut->IntClkAlignedMargins[Channel][Rank][Byte];

    // Local DQ PI cache will be reloaded before margining by calling this function with UpdateHost = 0x2 and Offset = 0.
    // In this case, the local DQ PI cache needs to be invalidated BEFORE we load it, NOT afterwards.
    if (UpdateHost == 0x2) {
      // If UpdateHost is set, we need to clear the valid bit from the host structure.
      ClkAlignParam->Valid = FALSE;
    }

    // Initialize local variables which the offset is applied to.
    // If the host structure isn't valid, we start with the register state.
    // Otherwise, we will pull the results from the internal host structure.
    if (!ClkAlignParam->Valid) {
      MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RecEnDelay, ReadFromCache, &RecEnDelayValue[Byte]);
      MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqDelay,  ReadFromCache, &TxDqDelayValue[Byte]);

      if (Lpddr5) {
        if (WckMoved == FALSE) {
          MrcGetSetCcc (MrcData, Controller, Channel, MRC_IGNORE_ARG, 0, WckGrpPi, ReadFromCache, &WckDelayValue);
        }
      } else {
        MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqsDelay, ReadFromCache, &TxDqsDelayValue[Byte]);
      }

      if (!UpdateHost) {
        // If the host structure is not valid and we're not updating the host,
        // we will save the register value to the host structure. Then set the valid bit.
        ClkAlignParam->RcvEn = (UINT16) RecEnDelayValue[Byte];
        ClkAlignParam->TxDq  = (UINT16) TxDqDelayValue[Byte];
        if (Lpddr5) {
          if (WckMoved == FALSE) {
            ClkAlignParam->Wck = (UINT16) WckDelayValue;
          }
        } else {
          ClkAlignParam->TxDqs = (UINT16) TxDqsDelayValue[Byte];
        }
        ClkAlignParam->Valid = TRUE;
      }
    } else {
      RecEnDelayValue[Byte] = ClkAlignParam->RcvEn;
      TxDqDelayValue[Byte] = ClkAlignParam->TxDq;

      if (Lpddr5) {
        if (WckMoved == FALSE) {
          WckDelayValue = ClkAlignParam->Wck;
        }
      } else {
        TxDqsDelayValue[Byte] = ClkAlignParam->TxDqs;
      }
    }

    if (UpdateHost) {
      // If UpdateHost is set, we need to clear the valid bit from the host structure.
      ClkAlignParam->Valid = FALSE;
    }
    if (Lpddr5) {
      WckMoved = TRUE;
    }
  }
  for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
    if (((1 << Byte) & ByteMask) == 0) {
      continue;
    }
    RecEnDelayValue[Byte] = RecEnDelayValue[Byte] + Offset;
    TxDqDelayValue[Byte]  = TxDqDelayValue[Byte]  + Offset;
    MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RecEnDelay, GsmMode, &RecEnDelayValue[Byte]);
    MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqDelay,  GsmMode, &TxDqDelayValue[Byte]);
    if (!Lpddr5) {
      TxDqsDelayValue[Byte] = TxDqsDelayValue[Byte] + Offset;
      MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, TxDqsDelay, GsmMode, &TxDqsDelayValue[Byte]);
    }
  }
  if (Lpddr5) {
    WckDelayValue = WckDelayValue + Offset;
    MrcGetSetCcc (MrcData, Controller, Channel, MRC_IGNORE_ARG, 0, WckGrpPi, GsmMode, &WckDelayValue);
  }

  return;
}

/**
  Retrieve the current memory frequency and clock from the memory controller.

  @param[in]      MrcData      - Include all MRC global data.
  @param[in, out] MemoryClock  - The current memory clock.
  @param[in, out] Ratio        - The current memory ratio setting.
  @param[in, out] RefClk       - The current memory reference clock.

  @retval: The current memory frequency.
**/
MrcFrequency
MrcGetCurrentMemoryFrequency (
  MrcParameters * const   MrcData,
  UINT32 * const          MemoryClock,
  MrcClockRatio * const   Ratio,
  MrcRefClkSelect * const RefClk
  )
{
  const MrcInput                 *Inputs;
  MC_BIOS_REQ_PCU_STRUCT     McBiosReqPcu;
  MC_BIOS_DATA_PCU_STRUCT    McBiosData;

  Inputs  = &MrcData->Inputs;
  McBiosReqPcu.Data = MrcReadCR (MrcData, MC_BIOS_REQ_PCU_REG);
  McBiosData.Data   = MrcReadCR (MrcData, MC_BIOS_DATA_PCU_REG);

  if (McBiosData.Bits.GEAR_TYPE == 1) {
    McBiosData.Bits.MC_FREQ *= 2; // In gear2 the actual ratio is twice the ratio in the register
  }
  if (MemoryClock != NULL) {
    *MemoryClock = MrcRatioToClock (MrcData, (MrcClockRatio) McBiosData.Bits.MC_FREQ, McBiosReqPcu.Bits.REQ_TYPE, Inputs->BClkFrequency);
  }
  if (Ratio != NULL) {
    *Ratio = (MrcClockRatio) McBiosData.Bits.MC_FREQ;
  }
  if (RefClk != NULL) {
    *RefClk = (MrcRefClkSelect) McBiosReqPcu.Bits.REQ_TYPE;
  }
  return MrcRatioToFrequency (
          MrcData,
          (MrcClockRatio) McBiosData.Bits.MC_FREQ,
          McBiosReqPcu.Bits.REQ_TYPE,
          Inputs->BClkFrequency
          );
}

/**
  Returns the Offset for DataOffsetComp register

  @param[in]   MrcData - The MRC global data.
  @param[in]   Channel - Channel in question, 0xFF if Overall Broadcast (Byte is Dont Care if Overall Broadcast)
  @param[in]   Byte    - Byte in question, 0xFF if Channel Broadcast

  @retval Offset - MCHBAR offset
**/
UINT32
MrcGetOffsetDataOffsetComp (
  IN MrcParameters * const MrcData,
  IN const UINT8           Channel,
  IN const UINT8           Byte
  )
{
  UINT32  Offset;

  if (Channel >= MAX_CHANNEL) {
    // Overall Broadcast
    Offset = DATA_CR_DDRCRDATAOFFSETCOMP_REG;
  } else {
    // Specific Channel and Byte
    Offset = DATA0CH0_CR_DDRCRDATAOFFSETCOMP_REG +
      ((DATA0CH1_CR_DDRCRDATAOFFSETCOMP_REG - DATA0CH0_CR_DDRCRDATAOFFSETCOMP_REG) * Channel) +
      ((DATA1CH0_CR_DDRCRDATAOFFSETCOMP_REG - DATA0CH0_CR_DDRCRDATAOFFSETCOMP_REG) * Byte);
  }

  return Offset;

}

/**
  Determines if Per-Bit Deskew is needed.  If not, it will disable Per-Bit Deskew.

  @param[in]   MrcData      - The MRC global data.
  @param[in]   MarginResult - Data structure with the latest margin results.
  @param[in]   Param        - Only RdT(1) and WrT(2) are valid.
**/
void
MrcPerBitDeskew (
  IN MrcParameters * const MrcData,
  IN UINT16                MarginResult[MAX_RESULT_TYPE][MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES],
  IN const UINT8           Param
  )
{
  MrcDebug          *Debug;
  MrcOutput         *Outputs;
  UINT16            MinEyeWidth;
  UINT16            EyeWidth;
  UINT8             ResultType;
  UINT8             Controller;
  UINT8             Channel;
  UINT8             Rank;
  UINT8             Byte;
  //BOOLEAN           Update;
  UINT16            PwrLimit;
  UINT16            UPMLimit;
  INT64             GetSetVal;
  GSM_GT            Group[MRC_CHNG_MAR_GRP_NUM];
  UINT8             GrpIdx;

  Outputs    = &MrcData->Outputs;
  Debug      = &Outputs->Debug;

  GetSetVal  = 0;
  //Update    = FALSE;
  if ((Param != RdT) && (Param != WrT)) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "MrcPerBitDeskew: Incorrect Margin Parameter %d\n", Param);
    return;
  }
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Parameter = %d (%sT)\n", Param, (Param == RdT) ? "Rd" : "Wr");
  ResultType       = GetMarginResultType (Param);

  // To disable deskew set RxDqPerBitDeskew/RxDqPerBitDeskewOffset to 0
  // To disable deskew set TxDqPerBitDeskew/TxDqsPerBitDeskew to 0
  switch (Param) {
  case RdT:
    Group[0] = RxDqsBitDelay;
    Group[1] = RxDqsBitOffset;
    break;

  case WrT:
    Group[0] = TxDqBitDelay;
    Group[1] = TxDqsBitDelay;
    break;
  }

  PwrLimit = MrcGetUpmPwrLimit (MrcData, Param, 10, PowerLimit);
  UPMLimit = MrcGetUpmPwrLimit (MrcData, Param, 10, UpmLimit);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "MrcPerBitDeskew: PwrLimit %u UPMLimit %u ((PwrLimit + UPMLimit) / 2) %u\n", PwrLimit, UPMLimit, (PwrLimit + UPMLimit) / 2);

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if (MrcChannelExist (MrcData, 0, Channel)) {
        for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
          MinEyeWidth = 0xFFFF;
          for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
            if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
              EyeWidth = MarginResult[ResultType][Rank][Controller][Channel][Byte][0] + MarginResult[ResultType][Rank][Controller][Channel][Byte][1];
              MinEyeWidth = MIN (MinEyeWidth, EyeWidth);
              MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "  Mc %u Channel %u Byte %u Rank %u LM %u RM %u Width %u MinWidth %u\n", Controller, Channel, Byte, Rank,
                MarginResult[ResultType][Rank][Controller][Channel][Byte][0], MarginResult[ResultType][Rank][Controller][Channel][Byte][1], EyeWidth, MinEyeWidth);
            } // if Rank Exist
          } // for Rank
          if (MinEyeWidth > ((PwrLimit + UPMLimit) / 2)) {
            //Update = TRUE;
            // To disable Deskew set RxDqPerBitDeskew/RxDqPerBitDeskewOffset to 0
            // To disable deskew set TxDqPerBitDeskew/TxDqsPerBitDeskew to 0
            for (GrpIdx = 0; GrpIdx < MRC_CHNG_MAR_GRP_NUM; GrpIdx++) {
              MrcGetSetBit (MrcData, Controller, Channel, MAX_RANK_IN_CHANNEL, Byte, MAX_BITS, Group[GrpIdx], ReadCrWriteCached | PrintValue, &GetSetVal);
            }
          } // if MinEyeWidth
        } // for Byte
      } // if Channel Exist
    } // for Channel
  } // for Controller

  //if (Update) {
  //  MrcFlushRegisterCachedData (MrcData);
  //}
}

/**
  Enable / Disable CADB and Deselects on MC (on all populated channels)

  @param[in] MrcData  - The MRC global data.
  @param[in] Enable   - TRUE to enable, FALSE to disable.

  @retval Nothing
**/
void
McCadbEnable (
  IN MrcParameters *const  MrcData,
  IN BOOLEAN               Enable
  )
{
  INT64   Control;
  INT64   GetSetEn;
  INT64   GetSetDis;

  Control   = Enable ? 1 : 0;
  GetSetEn  = 1;
  GetSetDis = 0;
  MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccBlockXarb,            WriteNoCache, &GetSetEn);  // Block XARB when changing cadb_enable
  MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccCmdTriStateDisTrain,  WriteNoCache, &Control);
  MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccCadbEnable,           WriteNoCache, &Control);
  MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccDeselectEnable,       WriteNoCache, &Control);
  MrcGetSetMcCh (MrcData, MAX_CONTROLLER, MAX_CHANNEL, GsmMccBlockXarb,            WriteNoCache, &GetSetDis); // Unblock XARB
}

/**
  Run a short CADB sequence on selected channels

  @param[in] MrcData     - The MRC global data.
  @param[in] McChBitMask - Controllers and channels to work on.

  @retval Nothing
**/
void
ShortRunCADB (
  IN MrcParameters *const  MrcData,
  IN UINT8                 McChBitMask
  )
{
  const MRC_FUNCTION  *MrcCall;
  MrcOutput   *Outputs;
  INT64       CmdTriStateDisSave[MAX_CONTROLLER][MAX_CHANNEL];
  INT64       CmdTriStateDis;
  INT64       GetSetVal;
  UINT32      Controller;
  UINT32      Channel;
  UINT32      TestDone;
  UINT64      Timeout;
  UINT8       MaxChannel;
  BOOLEAN     Lpddr;
  MC0_CH0_CR_CADB_CFG_STRUCT        CadbConfig;
  MC0_CH0_CR_CADB_CTL_STRUCT        CadbControl;
  MC0_CH0_CR_CADB_AO_MRSCFG_STRUCT  MrsConfig;

  MrcCall        = MrcData->Inputs.Call.Func;
  Outputs        = &MrcData->Outputs;
  MaxChannel     = Outputs->MaxChannels;
  Lpddr          = Outputs->Lpddr;
  CmdTriStateDis = 1;

  // Enable CADB
  McCadbEnable (MrcData, TRUE);

  // Disable command tri-state in order to get CADB traffic
  GetSetVal = 1;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannel; Channel++) {
      if ((MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, MaxChannel) != 0) && (!IS_MC_SUB_CH (Lpddr, Channel))) {
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, ReadNoCache, &CmdTriStateDisSave[Controller][Channel]);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, WriteNoCache, &CmdTriStateDis);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccIgnoreCke, WriteNoCache, &GetSetVal);
      }
    }
  }

  // Enable CADB Always On mode
  CadbConfig.Data = 0;
  CadbConfig.Bits.CADB_MODE = Cadb20ModeAlwaysOn;
  CadbConfig.Bits.LANE_DESELECT_EN      = 5;        // Drive deselects on CS and CA pins; @todo - not sure this is needed in AlwaysOn mode ?
  CadbConfig.Bits.INITIAL_DSEL_EN       = 1;
  CadbConfig.Bits.INITIAL_DSEL_SSEQ_EN  = 1;
  Cadb20ConfigRegWrite (MrcData, CadbConfig);

  MrsConfig.Data = 0;
  MrsConfig.Bits.MRS_AO_REPEATS = 8;                // Issue a single loop over pattern buffer (8*4=32). Zero means endless test, until STOP_TEST is set.
  // Keep MRS_GAP = 0 - No gap
  // Keep MRS_GAP_SCALE = 0 - Linear
  Cadb20MrsConfigRegWrite (MrcData, MrsConfig);

  // Start CADB
  CadbControl.Data = 0;
  CadbControl.Bits.START_TEST = 1;
  Cadb20ControlRegWrite (MrcData, McChBitMask, CadbControl);

  // Poll till test done on all participating channels / subch
  Timeout = MrcCall->MrcGetCpuTime () + MRC_WAIT_TIMEOUT;   // 10 seconds timeout
  do {
    TestDone = Cadb20TestDoneStatus (MrcData);
  } while ((TestDone == 0) && (MrcCall->MrcGetCpuTime () < Timeout));


  // Disable CADB Always On mode
  CadbConfig.Bits.CADB_MODE = Cadb20ModeOff;
  Cadb20ConfigRegWrite (MrcData, CadbConfig);

  // Restore original command tri-state value
  GetSetVal = 0;
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannel; Channel++) {
      if ((MC_CH_MASK_CHECK (McChBitMask, Controller, Channel, MaxChannel) != 0) && (!IS_MC_SUB_CH (Lpddr, Channel))) {
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccCmdTriStateDis, WriteNoCache, &CmdTriStateDisSave[Controller][Channel]);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMccIgnoreCke, WriteNoCache, &GetSetVal);
      }
    }
  }

  // Disable CADB
  McCadbEnable (MrcData, FALSE);
}

/**
  Get the Rx Bias values

  @param[in, out] MrcData    - Include all MRC global data.
  @param[in, out] RxFselect  - Location to save RxFselect.

  @retval Nothing
**/
void
GetRxFselect (
  IN MrcParameters *const MrcData,
  IN OUT INT8             *RxFselect
  )
{
  MrcOutput                    *Outputs;

  Outputs          = &MrcData->Outputs;
  *RxFselect       = (Outputs->Ratio - ((Outputs->RefClk == MRC_REF_CLOCK_133) ? RXF_SELECT_RC_133 : RXF_SELECT_RC_100));

  // Limit ratios for 1067, 1333, 1600, 1867 & 2133 MHz
  *RxFselect = MIN (*RxFselect, RXF_SELECT_MAX);  // Maximum 2133 MHz
  *RxFselect = MAX (*RxFselect, RXF_SELECT_MIN);  // Minimum 1067 MHz
  return;
}

/**
  Read 32-bit value from the specified bus/device/function/offset.

  @param[in] MrcData  - Include all MRC global data.
  @param[in] Bus      - PCI bus number.
  @param[in] Device   - PCI device number.
  @param[in] Function - PCI function number.
  @param[in] Offset   - PCI address offset.

  @retval 32-bit PCI value.
**/
UINT32
MrcPciRead32 (
  IN const MrcParameters * const MrcData,
  IN const UINT8 Bus,
  IN const UINT8 Device,
  IN const UINT8 Function,
  IN const UINT8 Offset
  )
{
  const MrcInput     *Inputs;
  const MRC_FUNCTION *MrcCall;

  Inputs  = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;
  MrcCall->MrcIoWrite32 (Inputs->PciIndex, MrcCall->MrcGetPciDeviceAddress (Bus, Device, Function, Offset));
  return (MrcCall->MrcIoRead32 (Inputs->PciData));
}

/**
  This function changes the DIMM Voltage to the closest desired voltage without
  going higher. Default wait time is the minimum value of 200us, if more time
  is needed before deassertion of DIMM Reset#, then change the parameter.

  @param[in, out] MrcData            - The MRC "global data" area.
  @param[in]      VddVoltage         - Selects the DDR voltage to use, in mV.
  @param[in, out] VddSettleWaitTime  - Time needed for Vdd to settle after the update

  @retval TRUE if a voltage change occurred, otherwise FALSE.
**/
BOOLEAN
MrcVDDVoltageCheckAndSwitch (
  IN OUT MrcParameters      *MrcData,
  IN     const MrcVddSelect VddVoltage,
  IN OUT UINT32 * const     VddSettleWaitTime
  )
{
  MRC_FUNCTION *MrcCall;
  MrcInput     *Inputs;
  MrcOutput    *Outputs;
  MrcDebug     *Debug;
  MrcVddSelect Current;
  MrcVddSelect DefaultVdd;
  MrcVddSelect NewVdd;
  BOOLEAN      Status;

  Inputs  = &MrcData->Inputs;
  MrcCall = Inputs->Call.Func;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  Status  = FALSE;

  // DDR4 use 1.2v by default; LPDDR4 is 1.1v; LPDDR4x is 0.6v
  if (Outputs->DdrType == MRC_DDR_TYPE_LPDDR4) {
    DefaultVdd = (Outputs->Lp4x) ? VDD_0_60 : VDD_1_10;
  } else {
    DefaultVdd = VDD_1_20;
  }

  Current = (MrcVddSelect) MrcCall->MrcGetMemoryVdd (MrcData, DefaultVdd);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Current VddVoltage is %u mV\n", Current);
  if (VddVoltage != Current) {
    NewVdd = MrcCall->MrcSetMemoryVdd (MrcData, DefaultVdd, VddVoltage);
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "*** VddVoltage updated to %u mV\n", NewVdd);
    if (Inputs->BoardType == btUser3) { // Wait 100ms on miniDVP after a voltage change
      MrcWait (MrcData, 100 * MRC_TIMER_1MS);
    }
    Status = TRUE;
  }

  // Increase the VddSettleWaitTime by the amount requested in the Input structure
  *VddSettleWaitTime += Inputs->VddSettleWaitTime;

  // Either update was already done or change is not necessary every time this is called
  Outputs->VddVoltageDone = TRUE;

  return Status;
}
#ifdef MRC_DEBUG_PRINT
/**
  Debug output of MarginResults for specific ResultType

  @param[in] MrcData - Pointer to MRC global data.
  @param[in] ResultType - Margin Result Type.  MAX_RESULT_TYPE prints all parameters.

  @retval Nothing
**/
void
MrcDisplayMarginResultArray (
  IN MrcParameters *MrcData,
  IN UINT8         ResultType
  )
{
  MrcDebug    *Debug;
  MrcOutput   *Outputs;
  UINT32      ResTypeStart;
  UINT32      ResTypeEnd;
  UINT32      ResTypeIdx;
  UINT32      Controller;
  UINT32      Channel;
  UINT32      Rank;
  UINT32      Byte;
  UINT32      Edge;

  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;

  if (ResultType >= MAX_RESULT_TYPE) {
    ResTypeStart = 0;
    ResTypeEnd = MAX_RESULT_TYPE;
  } else {
    ResTypeStart = ResultType;
    ResTypeEnd = ResultType + 1;
  }

  MRC_DEBUG_MSG (
    Debug,
    MSG_LEVEL_NOTE,
    "***********************Margin Results**********************\n"
    );
  for (ResTypeIdx = ResTypeStart; ResTypeIdx < ResTypeEnd; ResTypeIdx++) {
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "%s\tB0E0\tB0E1\tB1E0\tB1E1\tB2E0\tB2E1\tB3E0\tB3E1\tB4E0\tB4E1\tB5E0\tB5E1\tB6E0\tB6E1\tB7E0\tB7E1\tB8E0\tB8E1\n",
      gResTypeStr[ResTypeIdx]
      );
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Mc%u.C%u.R%u\t", Controller, Channel, Rank);
            for (Byte = 0; Byte < Outputs->SdramCount; Byte++) {
              for (Edge = 0; Edge < MAX_EDGES; Edge++) {
                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%u\t", (UINT16) Outputs->MarginResult[ResTypeIdx][Rank][Controller][Channel][Byte][Edge]);
              } //Edge
            } //Byte
            MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
          }//RankExist
        } //Rank
      } //Channel
    } // Controller
  } // ResTypeIdx

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "***********************************************************\n");
}
#endif //MRC_DEBUG_PRINT

/**
  This function sets up the REUT registers for Alias Check and DDR4 PDA mapping

  Setup for Memory Check like Alias Checking and DDR4 PDA mapping

  @param[in, out] MrcData           - Pointer to MRC global data.
  @param[in, out] ReutAddress       - Pointer to ReutAddress that will be programmed to REUT engine
  @param[in] Rank                   - Rank to setup
  @param[in] NumOfCachelines        - # of Cachelines to write and read to.  0 is a special value that will write the number
                                      of Cachelines that is required to determine Row/Column Aliasing.
  @param[in, out] ReutUninitialized - Pointer of whether ReutAddress Pointer needs initializing or not.

  @retval Nothing
**/
void
MrcMemoryCheckSetup (
  IN OUT MrcParameters *const MrcData,
  IN OUT MRC_REUTAddress      *ReutAddress,
  IN UINT8                    Rank,
  IN UINT8                    NumOfCachelines,
  IN OUT BOOLEAN              *ReutUninitialized
  )
{

//  static const UINT8 WrapCarryEn[MrcReutFieldMax]   = {0, 0, 0, 0};
//  static const UINT8 WrapTriggerEn[MrcReutFieldMax] = {0, 0, 0, 0};  // Trigger Stop on Bank Wrap
//  static const UINT8 AddrInvertEn[MrcReutFieldMax]  = {0, 0, 0, 0};
//  MrcDimmOut         *DimmOut;
//  UINT32             CrOffset;
//  UINT32             WritesPerPage;
//  UINT16             ColumnIncValUnaligned;
//  UINT8              RankToDimm;
//  UINT8              Channel;
//  UINT8              GlobalControl;
// @ todo <ICL> Update with CPGC 2.0 implementation
//  REUT_CH_SEQ_CFG_0_STRUCT              ReutChSeqCfg;
//  MCHBAR_CH0_CR_REUT_CH_PAT_WDB_CL_CTRL_STRUCT    ReutChPatWdbCl;
//  REUT_PG_PAT_CL_MUX_CFG_STRUCT ReutChPatWdbClMuxCfg;
//  REUT_CH0_SUBSEQ_CTL_0_STRUCT          ReutSubSeqCtl;

  //@todo: Use host burst length
//  BurstLength = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR4) ?  16 : 8;

  if (*ReutUninitialized == TRUE) {
/**
    // Test Initialization
    // Start with IncRate = 3 so we have 4 column writes per page.  This will change with Column Size.
    // Must have 4 (reg + 1) writes to move to the next LFSR code for unique values.
    ReutAddress->IncRate[MrcReutFieldRow]  = 3;
    // IncVal[Col] is chosen to be 1/4 of the minimum column supported to get 4 writes per page.
    // Each write is 1 cache line (8 or 16 column addresses worth of data).
    // IncVal is on a cache line basis when programmed.  Account for this here by dividing by the burst length.
    ColumnIncValUnaligned                 = MRC_BIT10 / 4;
    ReutAddress->IncVal[MrcReutFieldCol]  = ColumnIncValUnaligned / BurstLength; // cache line shift

    // Smallest Row address size is 2^12, but Row_Base_Address_Increment is a 12-bit signed field [0-11].
    // Thus we have to increment by 2^10.
    ReutAddress->IncVal[MrcReutFieldRow]  = MRC_BIT10;
    ReutAddress->Stop[MrcReutFieldCol]    = 1024; // 4 ([0-3] << 3) column writes before wrapping
    ReutAddress->Start[MrcReutFieldBank]  = 1;
    ReutAddress->Stop[MrcReutFieldBank]   = 1;

    // Setup Reut all present channels.
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (!MrcChannelExist (MrcData, 0, Channel)) {
        continue;
      }
// @ todo <ICL> Update with CPGC 2.0 implementation; MrcProgramSequenceAddress deprecated
      // Write initial Reut Address Values.
      MrcProgramSequenceAddress (
        MrcData,
        Channel,
        ReutAddress->Start,
        NULL,              // Stop
        ReutAddress->Order,
        ReutAddress->IncRate,
        ReutAddress->IncVal,
        WrapTriggerEn,
        WrapCarryEn,
        AddrInvertEn,
        0,
        FALSE
        );

      // Set Reut to Write
      CrOffset = OFFSET_CALC_CH (REUT_CH_SEQ_CFG_0_REG, REUT_CH_SEQ_CFG_1_REG, Channel);
      ReutChSeqCfg.Data                         = MrcReadCR (MrcData, CrOffset);
      GlobalControl                             = (UINT8) ReutChSeqCfg.Bits.Global_Control;
      ReutChSeqCfg.Data                         = 0;
      ReutChSeqCfg.Bits.Initialization_Mode     = REUT_Testing_Mode;
      ReutChSeqCfg.Bits.Start_Test_Delay        = 2;
      ReutChSeqCfg.Bits.Subsequence_End_Pointer = 1;
      ReutChSeqCfg.Bits.Global_Control          = GlobalControl;

      MrcWriteCR64 (
        MrcData,
        CrOffset,
        ReutChSeqCfg.Data
        );

      MrcSetLoopcount (MrcData, 1);

      // Program Write Data Buffer Control.
      // @todo: Update for new ICL design.
      MrcSelectPatternGen (MrcData, 1 << Channel, 0, 0);
      // Setup CADB in terms of LFSR selects, LFSR seeds, LMN constants and overall control
      CrOffset = REUT_PG_PAT_CL_MUX_CFG_REG;
      ReutPgPatMuxCfg.Data               = 0;
      ReutPgPatMuxCfg.Bits.Mux0_Control  = MrcPgMuxLfsr;
      ReutPgPatMuxCfg.Bits.Mux1_Control  = MrcPgMuxLfsr;
      ReutPgPatMuxCfg.Bits.Mux2_Control  = MrcPgMuxLfsr;
      ReutPgPatMuxCfg.Bits.LFSR_Type_0   = MrcLfsr16;
      ReutPgPatMuxCfg.Bits.LFSR_Type_1   = MrcLfsr16;
      ReutPgPatMuxCfg.Bits.LFSR_Type_2   = MrcLfsr16;
      MrcWriteCR64 (MrcData, CrOffset, ReutPgPatMuxCfg.Data);
      //@todo: Enable ECC to be Checked.
    }// Channel
    *ReutUninitialized = FALSE;
  }// ReutUninitialized

  if ((MRC_BIT0 << Rank) & Outputs->ValidRankMask) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (!MrcChannelExist (MrcData, 0, Channel)) {
        continue;
      }
      // Update Rank stop address based on DIMM SPD if Active.
      RankToDimm  = RANK_TO_DIMM_NUMBER (Rank);
      DimmOut     = &ControllerOut->Channel[Channel].Dimm[RankToDimm];
      // Since we're counting cache lines and won't wrap the row address,
      // program Row Stop to RowSize - 1 to avoid resetting the current address.
      // Column must wrap.  The wrap occurs on the increment which is after writing,
      // to that address.  Thus, we set wrap to be the last accessed column.
      ColumnIncValUnaligned                 = ReutAddress->IncVal[MrcReutFieldCol] * BurstLength; // cache line shift
      WritesPerPage                         = DimmOut->ColumnSize / ColumnIncValUnaligned;
      ReutAddress->Stop[MrcReutFieldRow]    = (UINT16) DimmOut->RowSize - 1;
      ReutAddress->Stop[MrcReutFieldCol]    = DimmOut->ColumnSize - ColumnIncValUnaligned;
      ReutAddress->IncRate[MrcReutFieldRow] = WritesPerPage - 1; // IncRate is +1 the programmed value
// @todo <ICL> Update with CPGC 2.0 implementation; MrcProgramSequenceAddress deprecated
      MrcProgramSequenceAddress (
        MrcData,
        Channel,
        NULL,
        ReutAddress->Stop,
        NULL,
        ReutAddress->IncRate,
        NULL,
        NULL,
        NULL,
        NULL,
        0,
        FALSE
        );
      // Determine if we are doing an alias check, or a specific number of cachelines.
      WritesPerPage = (NumOfCachelines > 0) ? NumOfCachelines : ((DimmOut->RowSize / MRC_BIT10) * WritesPerPage);

      // Set up the Subsequence control.
      CrOffset = OFFSET_CALC_CH (REUT_CH0_SUBSEQ_CTL_0_REG, REUT_CH1_SUBSEQ_CTL_0_REG, Channel);
      ReutSubSeqCtl.Data = 0;
      ReutSubSeqCtl.Bits.Subsequence_Type     = BWr;
      ReutSubSeqCtl.Bits.Number_of_Cachelines = MrcLog2 (WritesPerPage - 1);
      MrcWriteCR (MrcData, CrOffset, ReutSubSeqCtl.Data);

      CrOffset += REUT_CH0_SUBSEQ_CTL_1_REG - REUT_CH0_SUBSEQ_CTL_0_REG;
      ReutSubSeqCtl.Bits.Reset_Current_Base_Address_To_Start = 1;
      ReutSubSeqCtl.Bits.Subsequence_Type = BRd;
      MrcWriteCR (MrcData, CrOffset, ReutSubSeqCtl.Data);
    }
    **/
  }
}

/**
  This function converts from the MR address to the index needed to access this MR
  inside the storage array in MrcData.

  @param[in]      MrcData   - Pointer to global MRC Data.
  @param[in, out] MrAddress - Pointer to MR address to translate.

  @retval UINT8 - The index to use in the MR array in MrcData or 0xFF if unsupported.
**/
UINT8
MrcMrAddrToIndex (
  IN      MrcParameters   *MrcData,
  IN OUT  MrcModeRegister *MrAddress
  )
{
  UINT8 MrIndex;

  switch (*MrAddress) {
    case mrMR0:
    case mrMR1:
    case mrMR2:
    case mrMR3:
    case mrMR4:
    case mrMR5:
    case mrMR6:
      MrIndex = *MrAddress;
      break;

    case mrMR8:
      MrIndex = mrIndexMR8;
      break;

    // MR10-18 start at array index 8 (Right after MR8)
    case mrMR10:
    case mrMR11:
    case mrMR12:
      MrIndex = (UINT8) *MrAddress - (mrMR10 - mrIndexMR10);
      break;

    case mrMR13:
    case mrMR14:
    case mrMR15:
    case mrMR16:
    case mrMR17:
    case mrMR18:
      MrIndex = (UINT8) *MrAddress - (mrMR13 - mrIndexMR13);
      break;

    case mrMR20:
      MrIndex = mrIndexMR20;
      break;

    case mrMR21:
      MrIndex = mrIndexMR21;
      break;

    case mrMR22:
      MrIndex = mrIndexMR22;
      break;

    case mrMR23:
      MrIndex = mrIndexMR23;
      break;

    case mrMR25:
      MrIndex = mrIndexMR25;
      break;

    case mrMR26:
      MrIndex = mrIndexMR26;
      break;

    case mrMR27:
      MrIndex = mrIndexMR27;
      break;

    case mrMR28:
      MrIndex = mrIndexMR28;
      break;

    case mrMR29:
      MrIndex = mrIndexMR29;
      break;

    case mrMR30:
      MrIndex = mrIndexMR30;
      break;

    case mrMR34:
    case mrMR35:
    case mrMR36:
    case mrMR37:
    case mrMR38:
    case mrMR39:
    case mrMR40:
    case mrMR41:
      MrIndex = (UINT8) *MrAddress - (mrMR34 - mrIndexMR34);
      break;

    case mrMR45:
      MrIndex = mrIndexMR45;
      break;

    case mrMR48:
      MrIndex = mrIndexMR48;
      break;

    // MPC command indexes
    case mpcMR13:
    case mpcMR32a0:
    case mpcMR32a1:
    case mpcMR32b0:
    case mpcMR32b1:
    case mpcMR33a0:
    case mpcMR33:
    case mpcMR33b0:
    case mpcMR34:
    case mpcApplyVrefCa:
    case mpcDllReset:
    case mpcZqCal:
    case mpcZqLat:
    case mpcEnterCaTrainMode:
    case mpcSetCmdTiming:
      MrIndex = (UINT8) *MrAddress - (mpcMR13 - mrIndexMpcMr13);
      break;

    // Handle ByteMode for LP5 CA Vref.  Return actual MR number
    case mrMR12b:
      MrIndex = mrIndexMR12Upper;
      *MrAddress = mrMR12;
      break;

    default:
      MrIndex = 0xFF;
      MRC_DEBUG_MSG (&MrcData->Outputs.Debug, MSG_LEVEL_ERROR, "%s Untracked MR %d", gErrString, MrAddress);
      break;
  }

  return MrIndex;
}

/**
  Hook before normal mode is enabled.

  @param[in, out] MrcData  - The MRC "global data" area.

  @retval Nothing.
**/
void
MrcBeforeNormalModeTestMenu (
  IN OUT MrcParameters *const MrcData
  )
{
  return;
}

/**
  This function is used to calculate Vref or VSwing of a generic voltage divider.
  ReceiverOdt must be non-Zero, or exceptions occurs.
  VSS, the voltage level the PullDown is attached to, is assumed to be 0.

  @param[in]  MrcData         - Pointer to global data structure.
  @param[in]  DriverPullUp    - Used to calculate Vhigh.  Value in Ohms.
  @param[in]  DriverPullDown  - Used to calculate Vlow.  Value in Ohms.
  @param[in]  ReceiverOdt     - Value in Ohms.
  @param[in]  Vdd             - Voltage level PullUp is tied to.  Must be the same unit size as Vtermination.
  @param[in]  Vtermination    - Voltage level ReceiverOdt is tied to.  Must be the same unit size as Vdd.
  @param[in]  IsVref          - Boolean to select Vref or Vswing calculation.

  @retval - Vref in units of Vdd/Vterm
**/
UINT32
MrcCalcGenericVrefOrSwing (
  IN  MrcParameters *const  MrcData,
  IN  UINT32                DriverPullUp,
  IN  UINT32                DriverPullDown,
  IN  UINT32                ReceiverOdt,
  IN  UINT32                Vdd,
  IN  UINT32                Vtermination,
  IN  BOOLEAN               IsVref
  )
{
  MrcDebug  *Debug;
  UINT32  Vhigh;
  UINT32  Vlow;
  UINT32  Result;
  UINT32  Numerator;
  UINT32  Denominator;

  Debug = &MrcData->Outputs.Debug;

  Numerator   = ReceiverOdt;
  Denominator = DriverPullUp + ReceiverOdt;
  MRC_DEBUG_ASSERT (Denominator != 0, Debug, "Divide by 0!\n");
  //Vhigh = Vtermination + ((Vdd - Vtermination) * (ReceiverOdt / (DriverPullUp + ReceiverOdt)));
  Vhigh = (Vdd - Vtermination) * Numerator;
  Vhigh = UDIVIDEROUND (Vhigh, Denominator) + Vtermination;
  Numerator   = DriverPullDown;
  Denominator = ReceiverOdt + DriverPullDown;
  MRC_DEBUG_ASSERT (Denominator != 0, Debug, "Divide by 0!\n");
  //Vlow  = Vtermination * (DriverPullDown / (DriverPullDown + ReceoverOdt))
  Vlow = Vtermination * Numerator;
  Vlow = UDIVIDEROUND (Vlow, Denominator);

  if (IsVref) {
    Result = Vhigh + Vlow;
    Result = UDIVIDEROUND (Result, 2);
  } else {
    Result = Vhigh - Vlow;
  }

  return Result;
}

/**
  This function is used to gather current system parameters to pass to the function,
  which calculates the ideal Read/Write/Command Vref.  It will return the result to the caller.

  @param[in]  MrcData         - Pointer to global data structure.
  @param[in]  DriverPullUp    - Used to calculate Vhigh.  Value in Ohms.
  @param[in]  DriverPullDown  - Used to calculate Vlow.  Value in Ohms.
  @param[in]  ReceiverOdt     - Value in Ohms.
  @param[in]  VrefType        - MRC_MarginTypes: WrV, CmdV, RdV.
  @param[in]  Print           - Boolean switch to print the results and parameters.

  @retval - Vref in units of mV
**/
UINT32
MrcCalcIdealVref (
  IN  MrcParameters *const  MrcData,
  IN  UINT32                DriverPullUp,
  IN  UINT32                DriverPullDown,
  IN  UINT32                ReceiverOdt,
  IN  MRC_MarginTypes       VrefType,
  IN  BOOLEAN               Print
  )
{
  MrcInput    *Inputs;
  MrcOutput   *Outputs;
  MrcDebug    *Debug;
  MrcDdrType  DdrType;
  MRC_ODT_MODE_TYPE OdtMode;
  UINT32      Vref;
  UINT32      Vdd;
  UINT32      Vss;
  UINT32      Vterm;
  BOOLEAN     Lpddr;
  BOOLEAN     VddDiv2;

  Inputs  = &MrcData->Inputs;
  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  DdrType = Outputs->DdrType;
  OdtMode = Outputs->OdtMode;
  Lpddr   = Outputs->Lpddr;
  VddDiv2 = ((VrefType == RdV) && (OdtMode == MrcOdtModeVtt));

  if (VrefType != WrV && VrefType != CmdV && VrefType != RdV) {
    MRC_DEBUG_ASSERT (1==0, Debug, "%s MrcCalcIdealVref - Invalid VrefType: %d\n", gErrString, VrefType);
    return 0;
  }

  Vdd   = Outputs->VddVoltage[Inputs->MemoryProfile];
  Vss   = 0;
  Vterm = MRC_UINT32_MAX;
  Vref  = MRC_UINT32_MAX;

  if (VddDiv2) {
    Vref = Vdd / 2;
  } else {
    if (VrefType == WrV) {
      if (Lpddr) {
        Vdd = Outputs->VccddqVoltage;
        if (Inputs->LowSupplyEnData) {
          Vdd = Inputs->VccIomV;
        }
      }
    } else if (VrefType == CmdV) {
      // Command Vref
      if (Lpddr) {
        Vdd = Outputs->VccddqVoltage;
      }
    }

    // Setup PullUp, PullDown, Vterm,
    switch (DdrType) {
      case MRC_DDR_TYPE_DDR4:
      case MRC_DDR_TYPE_DDR5:
        Vterm = Vdd;
        break;

      case MRC_DDR_TYPE_LPDDR4:
      case MRC_DDR_TYPE_LPDDR5:
        Vterm = Vss;
        break;

      default:
        MRC_DEBUG_ASSERT (FALSE, Debug, "Unsupported DRAM Type and Odt Mode: %d, %s\n", DdrType, gIoOdtModeStr[OdtMode]);
        return Vref;
    }

    Vref = MrcCalcGenericVrefOrSwing (MrcData, DriverPullUp, DriverPullDown, ReceiverOdt, Vdd, Vterm, TRUE);
  }

  if (Print) {
    MRC_DEBUG_MSG (
      Debug,
      MSG_LEVEL_NOTE,
      "DriverPullUp = %u, DriverPullDown = %u, ReceiverOdt = %u, Vdd = %u, Vterm = %u\nVrefType = %s, Vref = %u\n",
      DriverPullUp,
      DriverPullDown,
      ReceiverOdt,
      Vdd,
      Vterm,
      gMarginTypesStr[VrefType],
      Vref
      );
  }

  return Vref;
}

/**
  This function will program the ideal Rx Vref to all the bytes in the Channel.
  Channel here denotes a 64-bit bus.  It will not program Bytes that aren't present,
  in the case of Sub-Channels.

  It has two phases:
    Calculate Vref based on parameters passed to the function.
    Encode the Vref calculated into the CPU register format and program the register.

  Two parameters are determined inside the function stack:
    Vdd,
    Vtermination

  @param[in]  MrcData         - Pointer to MRC global data.
  @param[in]  Controller      - Memory Controller Number within the processor (0-based).
  @param[in]  Channel         - Channel to program.
  @param[in]  DriverPullUp    - Used to calculate Vhigh.  Value in Ohms.
  @param[in]  DriverPullDown  - Used to calculate Vlow.  Value in Ohms.
  @param[in]  ReceiverOdt     - Value in Ohms.
  @param[in]  PrintMsg        - Boolean switch to enable debug printing.

  @retval none
**/
VOID
MrcSetIdealRxVref (
  IN  MrcParameters *const  MrcData,
  IN  UINT32                Controller,
  IN  UINT32                Channel,
  IN  UINT32                DriverPullUp,
  IN  UINT32                DriverPullDown,
  IN  UINT32                ReceiverOdt,
  IN BOOLEAN                PrintMsg
  )
{
  INT64   GetSetVref;
  UINT32  Vref;
  UINT32  Mode;

  Mode = WriteCached;
#ifdef MRC_DEBUG_PRINT
  if (PrintMsg) {
    Mode |= PrintValue;
  }
#endif // MRC_DEBUG_PRINT

  Vref = MrcCalcIdealVref (MrcData, DriverPullUp, DriverPullDown, ReceiverOdt, RdV, PrintMsg);

  MrcEncodeRxVref (MrcData, Vref, &GetSetVref);

  MrcGetSetChStrb (MrcData, Controller, Channel, MAX_SDRAM_IN_DIMM, RxVref, Mode, &GetSetVref);
}

/**
  Set ideal CPU Read Vref for DDR4.

  @param[in, out] MrcData     - Include all MRC global data.
  @param[in]      Controller  - Memory Controller Number within the processor (0-based).
  @param[in]      DimmRon     - DIMM Ron value in Ohm
  @param[in]      CpuOdt      - CPU Read ODT value in Ohm
  @param[in]      PrintMsg    - enable debug prints

  @retval none
**/
void
MrcSetIdealRxVrefDdr4 (
  IN OUT MrcParameters *const MrcData,
  IN UINT32                   Controller,
  IN UINT8                    Channel,
  IN UINT32                   DimmRon,
  IN UINT32                   CpuOdt,
  IN BOOLEAN                  PrintMsg
  )
{
  const MrcInput    *Inputs;
  MrcDebug          *Debug;
  MrcOutput         *Outputs;
  MrcVddSelect      Vdd;
  INT64             GetSetVal;
  INT64             RxVrefMinValue;
  INT64             RxVrefMaxValue;
  INT32             RxVrefVal;
  INT64             RxVrefCode;
  UINT32            GsMode;
  MRC_ODT_MODE_TYPE OdtMode;

  Inputs            = &MrcData->Inputs;
  Outputs           = &MrcData->Outputs;
  Debug             = &Outputs->Debug;

  OdtMode = Outputs->OdtMode;
  Vdd     = Outputs->VddVoltage[Inputs->MemoryProfile];
  GsMode  = WriteCached;
  if (PrintMsg) {
    GsMode |= PrintValue;
  }

  if (OdtMode == MrcOdtModeVtt) {
    // in Vtt Odt mode the ideal Vref is Vdd/2.
    RxVrefVal = Vdd / 2;
    MrcGetSetLimits (MrcData, RxVref, &RxVrefMinValue, &RxVrefMaxValue, NULL);
    RxVrefCode = ((INT32) RxVrefMinValue + (INT32) RxVrefMaxValue) / 2;
  } else if (OdtMode == MrcOdtModeVddq) {
    // (Vdd * (2 * DimmRon + DqOdt) / (DimmRon + DqOdt) / 2 - 0.75 * Vdd) * 382 / Vdd
    RxVrefVal = (Vdd * (2 * DimmRon + CpuOdt)) / (DimmRon + CpuOdt) / 2;
    RxVrefCode = DIVIDEROUND (RxVrefVal * 382, Vdd);
  } else {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_ERROR, "%s: unsupported ODT type for DDR4: %u\n", gErrString, OdtMode);
    return;
  }
  GetSetVal  = RxVrefCode;
  if (PrintMsg) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "CPU Odt = %d DimmRon = %d CPU Read Vref = %dmV\n", CpuOdt, DimmRon, RxVrefVal);
  }

  // Set all the bytes with the ideal value.
  MrcGetSetChStrb (MrcData, Controller, Channel, MAX_SDRAM_IN_DIMM, RxVref, GsMode, &GetSetVal);
}

/**
  Set default CPU Read Vref for DDR4 assuming CPU uses Vddq termination.
  Use default CPU ODT and DIMM Ron values.

  @param[in, out] MrcData      - Include all MRC global data.
  @param[in]      GetFromTable - Get the DIMM ODT parameters from the initial table.
  @param[in]      PrintMsg     - Enable debug prints
  @param[in]      PhyInit      - TRUE if the function is called from PHY init.

  @retval none
**/
void
MrcSetDefaultRxVrefDdr4 (
  IN OUT MrcParameters *const MrcData,
  IN BOOLEAN                  GetFromTable,
  IN BOOLEAN                  PrintMsg,
  IN BOOLEAN                  PhyInit
  )
{
  const MrcInput    *Inputs;
  MrcOutput         *Outputs;
  MrcChannelOut     *ChannelOut;
  UINT32            EquOdt;
  UINT16            CPUImpedance;
  UINT16            DramRon;
  UINT16            MrRegVal;
  UINT32            EffODT;
  UINT8             NumRanks;
  UINT32            Controller;
  UINT8             Channel;
  UINT8             Rank;
  UINT8             Dimm;
  UINT8             SerialR;
  BOOLEAN           is2R;
  UINT8             RankInDimm;
  UINT8             MrIndex;
  UINT8             MrNum;
  DDR4_MODE_REGISTER_1_STRUCT *Mr1;
  MrcStatus         Status;

  Inputs            = &MrcData->Inputs;
  Outputs           = &MrcData->Outputs;
  SerialR           = 15; // Ohm
  GetOptDimmParamMrIndex(MrcData, OptDimmRon, &MrIndex, &MrNum);

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (!(MrcChannelExist (MrcData, Controller, Channel))) {
        continue;
      }
      ChannelOut = &Outputs->Controller[Controller].Channel[Channel];
      EffODT = 0;
      NumRanks = 0;
      DramRon = 0;
      is2R = FALSE; // when 2R is detected
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
          Dimm = RANK_TO_DIMM_NUMBER (Rank);
          RankInDimm = ChannelOut->Dimm[Dimm].RankInDimm;
          if ((!is2R) && (Dimm == 1) && (RankInDimm == 2)) {
            // If first DIMM is 1R and second DIMM is 2R, take into account only the 2R DIMM
            EffODT = 0;
            NumRanks = 0;
            DramRon = 0;
          }
          if ((RankInDimm == 1) && is2R) {
            // take into account only the 2R
            break;
          }
          EffODT += MrcGetEffDimmWriteOdt (MrcData, Controller, Channel, Rank, 1, GetFromTable);
          if (PhyInit) {
            MrRegVal = INIT_DIMM_RON_34;
          } else {
            Mr1 = (DDR4_MODE_REGISTER_1_STRUCT *)&ChannelOut->Dimm[Rank / MAX_RANK_IN_DIMM].Rank[(Rank % MAX_RANK_IN_DIMM)].MR[mrIndexMR1];
            MrRegVal = 240 / (5 + 2 * !Mr1->Bits.ODImpedance);
          }
          DramRon += (MrRegVal + SerialR);
          NumRanks++;
          if (RankInDimm == 2) {
            is2R = TRUE;
          }
        }
      }
      if (NumRanks > 0) {
        EffODT /= NumRanks;
        DramRon /= NumRanks;
      }

      if (PhyInit) {
        CPUImpedance = Inputs->RcompTarget[RdOdt];
      } else {
        Status = CalcRxDqOdtAverageByteImpedance (MrcData, (UINT8)Controller, Channel, &CPUImpedance);
        if (mrcSuccess != Status) {
          MRC_DEBUG_MSG (&Outputs->Debug, MSG_LEVEL_ERROR, "CalcRxDqOdtAverageByteImpedance() error %d\n", Status);
        }
      }
      if (MRC_POWER_TRAINING_DEBUG) {
        MRC_DEBUG_MSG(&Outputs->Debug, MSG_LEVEL_NOTE, "MrcSetDefaultRxVref CPUImpedance = %d, Inputs->RcompTarget[RdOdt] = %d \n", CPUImpedance, Inputs->RcompTarget[RdOdt]);
        MRC_DEBUG_MSG(&Outputs->Debug, MSG_LEVEL_NOTE, "MrcSetDefaultRxVref DramRon = %d, INIT_DIMM_RON_34 + SerialR = %d \n", DramRon, INIT_DIMM_RON_34 + SerialR);
      }
      EquOdt = CPUImpedance *  EffODT / (CPUImpedance + EffODT);
      MrcSetIdealRxVrefDdr4 (MrcData, Controller, Channel, DramRon, EquOdt, PrintMsg);
    } // channel loop
  } // Controller loop
}

/**
  Set ideal Dimm Write Vref for DDR4 assuming CPU Ron and Dimm termination.

  @param[in, out] MrcData     - Include all MRC global data.
  @param[in]      Controller  - Memory Controller Number within the processor (0-based).
  @param[in]      Channel     - Channel to setup
  @param[in]      RankBitMask - Rank bit mask to setup
  @param[in]      Byte        - Byte to setup (for PDA mode only)
  @param[in]      CpuRon      - CPU Ron value in Ohm
  @param[in]      OdtWr       - Write DIMM Odt value in Ohm
  @param[in]      DimmOdt     - Equ. DIMM Odt value in Ohm

  @retval none
**/
void
MrcSetIdealTxVrefDdr4 (
  IN OUT MrcParameters *const MrcData,
  IN UINT32                   Controller,
  UINT8                       Channel,
  UINT8                       RankBitMask,
  UINT8                       Byte,
  UINT32                      CpuRon,
  UINT32                      OdtWr,
  UINT32                      DimmOdt
  )
{
  const MrcInput    *Inputs;
  MrcDebug          *Debug;
  MrcOutput         *Outputs;
  UINT8             Rank;
  INT32             TxVrefMid;
  INT32             TxVref;
  INT32             TxVrefCode;
  MrcVddSelect      Vdd;
  UINT8             SerialR;

  Inputs            = &MrcData->Inputs;
  Outputs           = &MrcData->Outputs;
  Debug             = &Outputs->Debug;
  SerialR           = 15; // Ohm

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "CpuRon = %d, OdtWr = %d, DimmOdt = %d\n", CpuRon, OdtWr, DimmOdt);
  Vdd = Outputs->VddVoltage[Inputs->MemoryProfile];
  TxVrefMid = (Vdd * (2 * CpuRon + DimmOdt)) / (CpuRon + DimmOdt) / 2;
  TxVref = (Vdd * SerialR + TxVrefMid * OdtWr) / (SerialR + OdtWr);
  TxVref *= 1000; // convert to uV
  TxVrefCode = DIVIDEROUND (TxVref - 1000 * DDR4_VREF_MIDDLE_RANGE, DDR4_VREF_STEP_SIZE);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Dimm Write Vref = %dmV, TxVref Code = %d\n", TxVref / 1000, TxVrefCode);

  for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
    if (!(MrcRankExist (MrcData, Controller, Channel, Rank) & RankBitMask)) {
      continue;
    }
    MrcSetTxVrefDdr4 (MrcData, Controller, Channel, Rank, 0, TxVrefCode, TRUE, FALSE);
  } // for Rank
}

/**
  Set default Tx Dimm Vref for DDR4.
  Use default CPU Ron and DIMM Write Odt values.

  @param[in, out] MrcData - Include all MRC global data.

  @retval none
**/
void
MrcSetDefaultTxVrefDdr4 (
  IN OUT MrcParameters *const MrcData
  )
{
  UINT32  Controller;
  UINT8   Channel;
  UINT8   Rank;
  UINT32  EffODT;
  UINT32  OdtWr;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      if (!(MrcChannelExist (MrcData, Controller, Channel))) {
        continue;
      }
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (MrcRankExist (MrcData, Controller, Channel, Rank)) {
          EffODT = MrcGetEffDimmWriteOdt (MrcData, Controller, Channel, Rank, 0, FALSE); // GetFromTable = FALSE because we already programmed the MR's
          OdtWr = CalcDimmImpedance (MrcData, Controller,  Channel, Rank, OptDimmOdtWr, FALSE, 0, FALSE);
          OdtWr = (OdtWr == 0) ? 0xFFFF : OdtWr;
          MrcSetIdealTxVrefDdr4 (MrcData, Controller, Channel, 0x1 << Rank, 0, MrcData->Inputs.RcompTarget[WrDS], OdtWr, EffODT);
        }
      }
    } // channel loop
  } // controller loop
}


/**
  Returns the effective Dimm Write ODT.
  Consider the DRAM tech, Rtt configuration (Wr, Nom, Park) and Normal Odt logic.
  Note: We still have the assumption of same Rtt's for all ranks in the same DIMM.

  @param[in, out] MrcData       - Include all MRC global data.
  @param[in]      Controller    - Controller to setup
  @param[in]      Channel       - Channel to setup
  @param[in]      Rank          - Rank to setup
  @param[in]      OdtType       - 0:write 1:read
  @param[in]      GetFromTable  - Get the Values from Odt tables

  @retval value in ohms
**/
UINT16
MrcGetEffDimmWriteOdt (
  IN OUT MrcParameters *const MrcData,
  IN     UINT32               Controller,
  IN     UINT8                Channel,
  IN     UINT8                Rank,
  IN     UINT8                OdtType,
  IN     BOOLEAN              GetFromTable
  )
{
  MrcOutput     *Outputs;
  MrcChannelOut *ChannelOut;
  UINT32        OdtWr;
  UINT32        OdtNom;
  UINT32        OdtNom1;
  UINT32        OdtPark;
  UINT32        OdtPark1;
  BOOLEAN       Ddr4;
  BOOLEAN       Is2DPC;
  UINT32        RttT;
  UINT32        RttNT;
  UINT32        EffOdt;
  UINT8         Dimm;
  UINT8         OtherDimm;
  UINT8         SerialR;

  Outputs           = &MrcData->Outputs;
  ChannelOut        = &Outputs->Controller[Controller].Channel[Channel];
  // @todo: This doesn't exist in Memory Down.
  SerialR           = 15; // Ohm resistor on the dimm card

  Is2DPC = (ChannelOut->DimmCount == 2);
  Ddr4 = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  Dimm = RANK_TO_DIMM_NUMBER (Rank);
  OtherDimm = (Dimm ^ 1) & 1;
  OdtPark = OdtPark1 = 0xFFFF;
  OdtNom  = OdtNom1  = 0xFFFF;

  OdtWr  = CalcDimmImpedance (MrcData, Controller, Channel, Rank, OptDimmOdtWr, FALSE, 0, GetFromTable);
  OdtNom = CalcDimmImpedance (MrcData, Controller, Channel, Rank, OptDimmOdtNom, FALSE, 0, GetFromTable);
  if (Is2DPC) {
    OdtNom1 = CalcDimmImpedance (MrcData, Controller, Channel, 2 * OtherDimm, OptDimmOdtNom, FALSE, 0, GetFromTable);
  }
  if (Ddr4) {
    OdtPark = CalcDimmImpedance (MrcData, Controller, Channel, Rank, OptDimmOdtPark, FALSE, 0, GetFromTable);
    if (Is2DPC) {
      OdtPark1 = CalcDimmImpedance (MrcData, Controller, Channel, 2 * OtherDimm, OptDimmOdtPark, FALSE, 0, GetFromTable);
    }
  }
   // MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Channel = %d OdtWr = %d, OdtNom = %d OdtPark = %d\n", Channel, OdtWr, OdtNom, OdtPark);
  // Add the serial resistor and protect clip at 16k to not overflow when mul
  OdtWr     = (OdtWr == 0) ? 0 : OdtWr + SerialR;
  OdtNom    = MIN((OdtNom + SerialR), 0xFFFF);
  OdtNom1   = MIN((OdtNom1 + SerialR), 0xFFFF);
  OdtPark   = MIN((OdtPark + SerialR), 0xFFFF);
  OdtPark1  = MIN((OdtPark1 + SerialR), 0xFFFF);
  // Check that in DDR4 the mc toggles odt pin for the target rank for write.
  if (Ddr4) {
    RttT = (OdtWr == 0) ? 0xFFFF : OdtWr;
  } else {
    RttT = (OdtWr == 0) ? OdtNom : OdtWr;
  }

  // calc the effective park value
  if (Ddr4) {
    if (ChannelOut->Dimm[Dimm].RankInDimm == 1) {
      OdtPark = 0xFFFF;
    }
    if (Is2DPC) {
      // in 1R we will have only Rtt nom
      if (ChannelOut->Dimm[OtherDimm].RankInDimm == 2) {
        OdtPark = DIVIDEROUND (OdtPark * OdtPark1, OdtPark + OdtPark1);
      }
    }
  }

  // calc the effective NT value
  if (Is2DPC) {
    RttNT =  (Ddr4) ? DIVIDEROUND (OdtPark * OdtNom1, OdtPark + OdtNom1) : OdtNom1;
  } else {
    RttNT = (Ddr4) ? OdtPark : 0xFFFF;
  }

  if (OdtType == 0) { // Write - Target Equivalent Rtt
    EffOdt = DIVIDEROUND (RttT * RttNT, RttT + RttNT);
  } else { // Read - NonTarget Equivalent Rtt
    EffOdt = RttNT;
  }
  return (UINT16) EffOdt;
}

/**
  Generic routine to perform Linear Centering in different 2D points.
  Re-uses DQTimeCentering1D routine as the linear centering routine.
  Optimize Per channel in the 2D param space.
  Run-Time - about 20nsec for 6 vref points and loopcout of 10

  @param[in,out] MrcData        - Include all MRC global data.
  @param[in]     ChBitMask      - Channels to test.
  @param[in]     RankBitMask    - Ranks to test.
  @param[in]     Param          - Param to center with linear search - use DQTimeCentering1D (RdT,WrT,WrV,RdV,RcvX)
  @param[in]     Param2D        - The 2D Param to Offset - Use change margin routine
  @param[in]     Points2DMin    - Minimum value of second dimension points to sweep.
  @param[in]     Points2DMax    - Maxmimum value of second dimension points to sweep.
  @param[in]     ParamStepSize  - Step size of second dimension points to sweep.
  @param[in]     LoopCount      - Loop count
  @param[in]     TestType       - 0: normal reads, 1: Read MPR
  @param[in]     Prints         - Debug prints enable/disable

  @retval MrcStatus - mrcSuccess if passed, otherwise an error status.
**/
MrcStatus
EarlyLinearCentering2D (
  IN OUT MrcParameters *const MrcData,
  IN     UINT8                McChBitMask,
  IN     UINT8                RankBitMask,
  IN     UINT8                Param,
  IN     UINT8                Param2D,
  IN     INT16                Points2DMin,
  IN     INT16                Points2DMax,
  IN     UINT8                ParamStepSize,
  IN     UINT8                LoopCount,
  IN     UINT8                TestType,
  IN     BOOLEAN              Prints
  )
{
  const MrcInput      *Inputs;
  MrcDebug            *Debug;
  const MRC_FUNCTION  *MrcCall;
  MrcOutput           *Outputs;
  MrcControllerOut    *ControllerOut;
  MrcChannelOut       *ChannelOut;
  MrcStatus           Status;
  UINT16              (*MarginByte)[MAX_RANK_IN_CHANNEL][MAX_CONTROLLER][MAX_CHANNEL][MAX_SDRAM_IN_DIMM][MAX_EDGES];
  INT64               GetSetVal;
  INT16               Idx;
  UINT16              Idx2;
  UINT16              Idx3;
  INT16               Best2DPoint[MAX_CONTROLLER][MAX_CHANNEL];
  UINT16              Best1DEye[MAX_CONTROLLER][MAX_CHANNEL];
  UINT16              MinEye[MAX_OPT_POINTS][MAX_CONTROLLER][MAX_CHANNEL];
  UINT16              EyeSize;
  UINT8               ResultType;
  UINT8               Controller;
  UINT8               Channel;
  UINT8               Rank;
  UINT8               Byte;
  UINT8               MaxChannel;
  UINT8               SdramCount;
  UINT8               ChRankMask;
  UINT8               MinByte[MAX_OPT_POINTS][MAX_CONTROLLER][MAX_CHANNEL];
  UINT8               MinRank[MAX_OPT_POINTS][MAX_CONTROLLER][MAX_CHANNEL];
  BOOLEAN             Ddr4;
  BOOLEAN             All_Zeros[MAX_CONTROLLER][MAX_CHANNEL];

  Inputs              = &MrcData->Inputs;
  MrcCall             = Inputs->Call.Func;
  Outputs             = &MrcData->Outputs;
  Debug               = Prints ? &Outputs->Debug : NULL;
  Status              = mrcSuccess;
  Ddr4                = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  MaxChannel          = Outputs->MaxChannels;
  SdramCount          = Outputs->SdramCount;
  MarginByte          = Outputs->MarginResult;
  MrcCall->MrcSetMemWord ((UINT16 *) Best1DEye, ARRAY_COUNT2D (Best1DEye), 0);
  MrcCall->MrcSetMemWord ((UINT16 *) Best2DPoint, ARRAY_COUNT2D (Best2DPoint), Points2DMin);
  MrcCall->MrcSetMem ((UINT8 *) All_Zeros, sizeof (All_Zeros), 0x1);

  MRC_DEBUG_ASSERT (((((Points2DMax - Points2DMin) / ParamStepSize) + 1) <= MAX_OPT_POINTS), Debug, "%s: Too many 2D points, must be <= (%d)\n", gErrString, MAX_OPT_POINTS);
  MRC_DEBUG_ASSERT (((((Points2DMax - Points2DMin) / ParamStepSize) + 1) >= 3), Debug, "%s: Too few 2D points for 3-point average, must be >= (%d)\n", gErrString, 3);
  MRC_DEBUG_ASSERT (Points2DMin < Points2DMax, Debug, "%s: Invalid Parameters, Points2DMin(%d) and Points2DMax(%d)\n", gErrString, Points2DMin, Points2DMax);
  MRC_DEBUG_ASSERT (((TestType == ERTC2D_NORMAL) || (TestType == ERTC2D_MPR)), Debug,"%s invalid TestType requested: %d\n", gErrString, TestType);

  // ####################################################
  // ################  Initialize EW/EH variables  ######
  // ####################################################

#ifdef MRC_DEBUG_PRINT
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n### Measure Eye Width, per BYTE, at ALL (2D) Timing Points - RankBitMask = 0x%X\n", RankBitMask);
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Vref Sweep Range [%d:%d] and Step Size of %d\n", Points2DMin, Points2DMax, ParamStepSize);

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tMc %d", Controller);
    for (Channel = 0; Channel < MaxChannel; Channel++) {
      MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\tChannel %d", Channel);
      for (Byte = 0; Byte < SdramCount - 2; Byte++) {
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\t");
      }
    }
  }

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nByte\t");
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MaxChannel; Channel++) {
      for (Byte = 0; Byte < SdramCount; Byte++) {
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "%d\t", Byte);
      }
    }
  }
#endif // MRC_DEBUG_PRINT

  Status      = GetMarginByte (MrcData, Outputs->MarginResult, Param, 0, RankBitMask);
  ResultType  = GetMarginResultType (Param);

  // ####################################################
  // ######   Measure Eye Width at all Vref Points  #####
  // ####################################################
  MrcCall->MrcSetMem ((UINT8 *) MinEye, sizeof (MinEye), 0xFF);
  MrcCall->MrcSetMem ((UINT8 *) MinByte, sizeof (MinByte), 0xFF);
  MrcCall->MrcSetMem ((UINT8 *) MinRank, sizeof (MinRank), 0xFF);
  // Loop through all the 2D Points to Test
  for (Idx = Points2DMin, Idx2 = 0; Idx <= Points2DMax; Idx += ParamStepSize, Idx2++) {
    MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n\nVref: %d\t", Idx);

    // Setup 2D Offset for this point
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      ControllerOut = &Outputs->Controller[Controller];
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        if (!((1 << ((Controller * MaxChannel) + Channel)) & McChBitMask)) {
          continue;
        }
        ChannelOut = &ControllerOut->Channel[Channel];
        ChRankMask = RankBitMask & ChannelOut->ValidRankBitMask;
        if (ChRankMask == 0) {
          continue;
        }
        if (Param2D == RdV) {
          for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
            if (!((1 << Rank) & ChRankMask)) {
              continue;
            }
            GetSetVal = Idx;
            for (Byte = 0; Byte < SdramCount; Byte++) {
              MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxVref, WriteCached, &GetSetVal);
            }
          }
        } else {
          Status = ChangeMargin (MrcData, Param2D, Idx, 0, 0,  Controller, Channel, (Ddr4 && (Param2D == WrV)) ? ChRankMask : 0xFF, 0, 0, 0, 0);
        }
      }
    }

    // Run Param Margin Test
    if (TestType == ERTC2D_NORMAL) {
      Status = DQTimeCentering1D (MrcData, Param, 0, 2, LoopCount, FALSE, TRUE);
    } else if (TestType == ERTC2D_MPR) {
      // Call HW-based ReadMPR
      // Cannot use CPGC-based because this is done before ReadLeveling
      Status = ReadMprTraining (MrcData, TRUE);
    }

#ifdef MRC_DEBUG_PRINT
    for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
      if ((0x1 << Rank) & Outputs->ValidRankMask & RankBitMask) {
        MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\nR%d L-R\t",Rank);
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          for (Channel = 0; Channel < MaxChannel; Channel++) {
            if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
              for (Byte = 0; Byte < SdramCount; Byte++) {
                MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\t", Byte);
              }
            } else {
              for (Byte = 0; Byte < SdramCount; Byte++) {
                MRC_DEBUG_MSG (
                  Debug,
                  MSG_LEVEL_NOTE,
                  (MrcByteExist (MrcData, Controller, Channel, Byte)) ? "%d-%d\t" : "\t",
                  MarginByte[ResultType][Rank][Controller][Channel][Byte][0] / 10,
                  MarginByte[ResultType][Rank][Controller][Channel][Byte][1] / 10
                );
              }
            }
          }
        }
      }
    }
#endif // MRC_DEBUG_PRINT

    // Store Results
    for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
      if ((1 << Rank) & Outputs->ValidRankMask & RankBitMask) {
        for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
          ControllerOut = &Outputs->Controller[Controller];
          for (Channel = 0; Channel < MaxChannel; Channel++) {
            if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
              continue;
            }
            ChannelOut = &ControllerOut->Channel[Channel];

            for (Byte = 0; Byte < SdramCount; Byte++) {
              EyeSize = (UINT16) (MarginByte[ResultType][Rank][Controller][Channel][Byte][1] + MarginByte[ResultType][Rank][Controller][Channel][Byte][0]);
              // Track minimum eye width per ch/rank
              if (MinEye[Idx2][Controller][Channel] > EyeSize) {
                MinEye[Idx2][Controller][Channel] = EyeSize;
                MinByte[Idx2][Controller][Channel] = Byte;
                MinRank[Idx2][Controller][Channel] = Rank;
              }
            } // for Byte
          } // for Channel
        } // for Controller
      } // if Rank exists
    } // for Rank
  } // 2D Points

  for (Idx = Points2DMin, Idx3 = 0; Idx <= Points2DMax; Idx += ParamStepSize, Idx3++) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        if (!MrcChannelExist (MrcData, Controller, Channel)) {
          continue;
        }

        // Track best eye in the 2D space
        EyeSize = (
          MinEye[Idx3][Controller][Channel] +
          ((Idx3 == (Idx2 - 1)) ? MinEye[Idx3 - 2][Controller][Channel] : MinEye[Idx3 + 1][Controller][Channel]) +
          (Idx3 == 0 ? MinEye[Idx3 + 2][Controller][Channel] : MinEye[Idx3 - 1][Controller][Channel])
          ) / 3;
        if (Best1DEye[Controller][Channel] < EyeSize) {
          Best2DPoint[Controller][Channel] = Idx;
          Best1DEye[Controller][Channel] = EyeSize;
        }
        if (EyeSize > 0) {
          All_Zeros[Controller][Channel] = FALSE;
        }
      } // for Channel
    } // for Controller
  } // 2D Points
  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");

  // ####################################################
  // ###########   Center Results per Byte   ############
  // ####################################################
  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerOut = &Outputs->Controller[Controller];
    for (Channel = 0; Channel < MaxChannel; Channel++) {
      if (!((1 << ((Controller * MaxChannel) + Channel)) & McChBitMask)) {
        continue;
      }
      ChannelOut = &ControllerOut->Channel[Channel];
      ChRankMask = RankBitMask & ChannelOut->ValidRankBitMask;
      if (ChRankMask == 0) {
        continue;
      }
        MRC_DEBUG_MSG (
          Debug,
          MSG_LEVEL_NOTE,
          "\nMc %d Channel %d: Selected Vref <%d>  Smallest 3-point average eye width across ranks/bytes tested was <%d>",
          Controller,
          Channel,
          (((All_Zeros[Controller][Channel] == TRUE) && (Param2D == WrV)) ? 0 : Best2DPoint[Controller][Channel]),
          Best1DEye[Controller][Channel]
        );

      // Note: the Change margin will work only on non TrainOffset params like WrV, RcvEnX (if other needed use GetSet)
      if (Param2D == RdV) {

        for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
          if (!((1 << Rank) & ChRankMask)) {
            continue;
          }
          GetSetVal = Best2DPoint[Controller][Channel];
          for (Byte = 0; Byte < SdramCount; Byte++) {
            MrcGetSetStrobe (MrcData, Controller, Channel, Rank, Byte, RxVref, WriteToCache, &GetSetVal);
          }
        }
      } else {
        ChangeMargin (MrcData, Param2D, ((All_Zeros[Controller][Channel] == TRUE) ? 0 : Best2DPoint[Controller][Channel]), 0, 0, Controller, Channel, (Ddr4 && (Param2D == WrV)) ? ChRankMask : 0xFF, 0, 0, 1, 1);
      }
    } // for Channel
  } // for Controller
  MrcFlushRegisterCachedData (MrcData);  // Flush updated results to the registers.

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "\n");
  // final centering at best offset
  if (TestType == ERTC2D_NORMAL) {
    Status = DQTimeCentering1D (MrcData, Param, 0, 2, LoopCount + (((Param == RdT) && (Outputs->Lpddr) && (Outputs->Frequency == f4267)) ? 6 : 0), FALSE, TRUE);
  } else if (TestType == ERTC2D_MPR) {
    Status = ReadMprTraining (MrcData, FALSE);
  }

  if ((Status == mrcSuccess) && (Outputs->EarlyRx2DDone == FALSE)) {
    for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
      for (Channel = 0; Channel < MaxChannel; Channel++) {
        if (!MrcChannelExist (MrcData, Controller, Channel)) {
          continue;
        }

        if (Best1DEye[Controller][Channel] < 80) {
          Status = mrcFail;
          MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Passed training, but failed due to insufficient margins! \n");
          break;
        }
      } // for Channel
      if (Status == mrcFail) {
        break;
      }
    } // for Controller
  }

  MRC_DEBUG_MSG (Debug, MSG_LEVEL_NOTE, "Final centering at best vref %s\n", (Status == mrcSuccess) ? "Passed" : "Failed");

  return Status;
}

/**
  Get the Other Dimm in Channel.

  @param[in, out] MrcData  - Include all MRC global data.
  @param[in]      Channel  - Channel to search in.
  @param[in]      RankMask - Rank mask for the current DIMM.

  @retval The other Dimm outside the RankMask.  If no such DIMM, then return current DIMM.
**/
UINT8
MrcGetOtherDimm (
  IN MrcParameters *const MrcData,
  IN UINT8                Channel,
  IN UINT8                RankMask
  )
{
  UINT8 Dimm;
  UINT8 CurrentDimm;
  UINT8 OtherDimm;
  UINT8 ChannelRankMask;

  ChannelRankMask = MrcData->Outputs.Controller[0].Channel[Channel].ValidRankBitMask;
  CurrentDimm    = (RankMask & 0x3) ? 0 : 1;

  OtherDimm = CurrentDimm;
  for (Dimm = 0; Dimm < MAX_DIMMS_IN_CHANNEL; Dimm++) {
    if (Dimm == CurrentDimm) {
      continue;
    } else {
      if (DIMM_TO_RANK_MASK (Dimm) & ChannelRankMask) {
        OtherDimm = Dimm;
        break;
      }
    }
  }

  return OtherDimm;
}

/**
  Get the maximal possible offset for a given Param (e.g., WrV, RdV) and DDR technology.

  @param[in]      MrcData  - Include all MRC global data.
  @param[in]      Param    - Parameter to get the max possible offset for.

  @retval UINT32 variable the maximal possible offset.
**/
UINT8
GetVrefOffsetLimits (
  IN  MrcParameters *const MrcData,
  IN  UINT8                param
  )
{
  MrcOutput        *Outputs;
  MrcDebug         *Debug;
  BOOLEAN          Ddr4;
  BOOLEAN          Lpddr4;
  BOOLEAN          Lpddr5;
  UINT8            MaxMargin;

  Outputs = &MrcData->Outputs;
  Debug   = &Outputs->Debug;
  Ddr4    = (Outputs->DdrType == MRC_DDR_TYPE_DDR4);
  Lpddr4  = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR4);
  Lpddr5  = (Outputs->DdrType == MRC_DDR_TYPE_LPDDR5);

  switch (param) {
    case RdV:
    case RdFan2:
    case RdFan3:
      // RdV supplied by CPU, identical for all technologies
      MaxMargin = MAX_VREF_OFFSET;
      break;

    case WrV:
    case WrFan2:
    case WrFan3:
      // WrV technology dependent
      if (Ddr4) {
        MaxMargin = MAX_POSSIBLE_DDR4_WRITE_VREF;
      } else if (Lpddr4) {
        MaxMargin = MRC_LP4_VREF_OFFSET_MAX;
      } else { // LPDDR5
        MaxMargin = LP5_VREF_OFFSET_MAX;
      }
      break;

    case CmdV:
      // CmdV technology dependent
      if (Lpddr4) {
        MaxMargin = MRC_LP4_VREF_OFFSET_MAX;
      } else if (Lpddr5) {
        MaxMargin = LP5_VREF_OFFSET_MAX;
      } else { // DDR4
        MaxMargin = MAX_VREF_OFFSET;
      }
      break;

    default:
      // Unknown input param
      MaxMargin = 0;
      MRC_DEBUG_MSG(Debug, MSG_LEVEL_WARNING, "Warning unexpected param %d in GetVrefOffsetLimits\n", MaxMargin);
      break;
  }

  return MaxMargin;
}

/**
  Relax RDRD same rank turnarounds on all channels.
  Used during early write training steps to avoid stressing reads.

  @param[in] MrcData - Include all MRC global data.
  @param[in] Relax   - TRUE: relax the TAT values, FALSE: restore original values.
  @param[in] RdRdsg  - This parameter gets assigned inside the function before we relax the rd-rd timing.
  @param[in] RdRddg  - This parameter gets assigned inside the function before we relax the rd-rd timing.
**/
void
MrcRelaxReadToReadSameRank (
  IN  MrcParameters *const MrcData,
  IN BOOLEAN               Relax,
  IN OUT INT64          *const RdRdsg,
  IN OUT INT64          *const RdRddg
  )
{
  UINT32  Controller;
  UINT32  Channel;
  INT64   GetSetVal;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MrcData->Outputs.MaxChannels; Channel++) {
      if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (MrcData->Outputs.Lpddr, Channel)) {
        continue;
      }
      if (Relax) {
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDsg, ReadCached | PrintValue, RdRdsg);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdg, ReadFromCache | PrintValue, RdRddg);
        GetSetVal = 32;
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDsg, WriteToCache | PrintValue, &GetSetVal);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdg, WriteToCache | PrintValue, &GetSetVal);
      } else {
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDsg, WriteToCache | PrintValue, RdRdsg);
        MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctRDRDdg, WriteToCache | PrintValue, RdRddg);
      }
      MrcFlushRegisterCachedData (MrcData);
      // Must update the XARB bubble injector when TAT values change
      SetTcBubbleInjector (MrcData, Controller, Channel);
    }
  }
}

/**
  Relax WRWR same rank turnarounds on all channels.
  Used during Jedec Write Leveling to leave enough space between writes during training

  @param[in] MrcData - Include all MRC global data.
**/
void
MrcRelaxWriteToWriteSameRank (
  IN  MrcParameters *const MrcData
  )
{
  UINT32          Controller;
  UINT32          Channel;
  UINT32          tCK;
  UINT32          TwloMax;
  UINT8           WrWrsg;
  UINT8           WrWrdg;
  INT64           GetSetVal;
  INT64           tWCL;
  const MrcInput  *Inputs;
  MrcOutput       *Outputs;
  MrcChannelOut   *ChannelOut;
  MrcTiming       *Timing;

  Outputs = &MrcData->Outputs;
  Inputs  = &MrcData->Inputs;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < Outputs->MaxChannels; Channel++) {
      if ((!MrcChannelExist (MrcData, Controller, Channel)) || IS_MC_SUB_CH (Outputs->Lpddr, Channel)) {
        continue;
      }

      ChannelOut  = &Outputs->Controller[Controller].Channel[Channel];
      Timing      = &ChannelOut->Timing[Inputs->MemoryProfile];
      tCK         = Timing->tCK;
      TwloMax     = DIVIDECEIL (tWLO_MAX_FS, tCK);

      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctWRWRsg, ReadFromCache, &GetSetVal);
      WrWrsg = (UINT8) GetSetVal;
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctWRWRdg, ReadFromCache, &GetSetVal);
      WrWrdg = (UINT8) GetSetVal;
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctCWL,    ReadFromCache, &tWCL);
      // Relax WR to WR timings to be higher than tCWL
      GetSetVal = MAX (tWCL + TwloMax, WrWrsg);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctWRWRsg, WriteToCache, &GetSetVal);
      GetSetVal = MAX (tWCL + TwloMax, WrWrdg);
      MrcGetSetMcCh (MrcData, Controller, Channel, GsmMctWRWRdg, WriteToCache, &GetSetVal);
      MrcFlushRegisterCachedData (MrcData);
      // Must update the XARB bubble injector when TAT values change
      SetTcBubbleInjector (MrcData, Controller, Channel);
    } // Channel
  } // Controller
}


/**
  Convert # of femto seconds to # of tCK

  @param[in] MrcData        - Include all MRC global data.
  @param[in] TimeInFemto    - Time to convert to tCK.

  @retval The # of tCK.
**/
UINT32
MrcFemtoTimeToTCK (
  IN  MrcParameters *const MrcData,
  IN  UINT32               TimeInFemto
  )
{
  MrcOutput        *Outputs;
  MrcFrequency     Frequency;
  UINT32           Value;
  UINT32           FrequencyInFemto;

  Outputs = &MrcData->Outputs;

  Frequency = Outputs->Frequency;

  Frequency /= 2;

  FrequencyInFemto = 1000000000 / Frequency;

  Value = DIVIDECEIL (TimeInFemto, FrequencyInFemto);

  return Value;
}

/**
  This function completes setting up the Generic MRS FSM configuration to enable SAGV during normal operation.

  @param[in] MrcData  - Pointer to global MRC data.
  @param[in] Print    - Boolean control for debug print messages.

  @retval MrcStatus - mrcSuccess, otherwise an error status.
**/
MrcStatus
MrcFinalizeMrSeq (
  IN  MrcParameters *const MrcData,
  IN  BOOLEAN              Print
  )
{
  const MRC_FUNCTION  *MrcCall;
  MrcStatus Status;
  MrcDebug  *Debug;
  MrcOutput *Outputs;
  MrcModeRegister *MrPerRank;
  MrcModeRegister SagvMrSeq[MAX_MR_GEN_FSM];
  MrcModeRegister CurMrAddr;
  MrcModeRegisterIndex MrIndex;
  MrcDebugMsgLevel DebugLevel;
  UINT16 MrDelay[MAX_MR_GEN_FSM];
  UINT32 Controller;
  UINT32 Channel;
  UINT32 Rank;
  UINT32 Index;
  UINT32 MrSeqLen;
  UINT8 Data;
  LPDDR5_MODE_REGISTER_16_TYPE *Mr16Lp5;
  MRC_GEN_MRS_FSM_MR_TYPE *GenMrsFsmMr;
  MRC_GEN_MRS_FSM_MR_TYPE MrData[MAX_CONTROLLER][MAX_CHANNEL][MAX_RANK_IN_CHANNEL][MAX_MR_GEN_FSM];

  Status = mrcSuccess;
  Outputs = &MrcData->Outputs;
  Debug = &Outputs->Debug;
  MrSeqLen = ARRAY_COUNT (SagvMrSeq);
  MrcCall = MrcData->Inputs.Call.Func;
  DebugLevel = ((Print) ? MSG_LEVEL_ERROR : MSG_LEVEL_NEVER);

  // Clear out our array
  MrcCall->MrcSetMem ((UINT8 *) MrData, sizeof (MrData), 0);

  MrPerRank = NULL;
  Status = MrcGetSagvMrSeq (MrcData, SagvMrSeq, MrDelay, &MrSeqLen, &MrPerRank);
  Mr16Lp5 = (LPDDR5_MODE_REGISTER_16_TYPE *) &Data;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    for (Channel = 0; Channel < MAX_CHANNEL; Channel++) {
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if (!MrcRankExist (MrcData, Controller, Channel, Rank)) {
          continue;
        }
        for (Index = 0; Index < MrSeqLen; Index++) {
          // Get MR value from host structure and store it in the GEN_FSM array.
          CurMrAddr = SagvMrSeq[Index];
          // Translate from MrcModeRegister to Host structure index
          MrIndex = MrcMrAddrToIndex (MrcData, &CurMrAddr);
          if (MrIndex < MAX_MR_IN_DIMM) {
            GenMrsFsmMr = &MrData[Controller][Channel][Rank][Index];
            Data = (UINT8) Outputs->Controller[Controller].Channel[Channel].Dimm[dDIMM0].Rank[Rank % MAX_RANK_IN_DIMM].MR[MrIndex];
            if ((Outputs->DdrType == MRC_DDR_TYPE_LPDDR5) && (CurMrAddr == mrMR16)) {
              if ((Index == (UINT32) (MrSeqLen - 1)) || (Index == 0)) {
                Mr16Lp5->Bits.Vrcg = 0;
              } else {
                Mr16Lp5->Bits.Vrcg = 1;
              }
              if (Index == 0) {
                GenMrsFsmMr->FspWrToggle = TRUE;
              } else {
                GenMrsFsmMr->FspOpToggle = TRUE;
                if (Index != (UINT32) (MrSeqLen - 1)) {
                  GenMrsFsmMr->FreqSwitchPoint = TRUE;
                }
              }
            }
            GenMrsFsmMr->MrData = Data;
            GenMrsFsmMr->MrAddr = CurMrAddr;
            GenMrsFsmMr->Valid = TRUE;
            GenMrsFsmMr->Delay = MrDelay[Index];
            MRC_DEBUG_MSG (Debug, DebugLevel, "MC%d.C%d.R%d MR%d: 0x%X Delay: %u Valid: %u FspWrToggle:%u FspOpToggle:%u\n",
              Controller, Channel, Rank, CurMrAddr, Data, MrDelay[Index], GenMrsFsmMr->Valid, GenMrsFsmMr->FspWrToggle, GenMrsFsmMr->FspOpToggle);
          } else {
            MRC_DEBUG_MSG (Debug, DebugLevel, "MR index(%d) exceeded MR array length(%d)\n", MrIndex, MAX_MR_IN_DIMM);
            return mrcWrongInputParameter;
          }
        } // MR Index
      } // Rank
    } // Channel
  } // Controller

  if (Status == mrcSuccess) {
    // Program Generic MRS FSM Per Controller/Channel
    Status = MrcGenMrsFsmConfig (MrcData, MrData, MrPerRank);
  }

  return Status;
}

/**
  Convert the input timing value from picoseconds to nCK (number of clocks).
  Returns 0 if tCKmin is 0 to avoid divide by 0 error.

  Utilizes the DDR5 SPD INT math Rounding Algorithm which adds 99.8% of a
  clock and truncates down to the next lower integer value.

    @param[in] TimingInPs - Timing value in units of picoseconds.
    @param[in] tCKmin     - The memory clock period in units of femtoseconds.

    @return The input timing value in units of nCK
**/
UINT32
PicoSecondsToClocks (
  IN UINT32 TimingInPs,
  IN UINT32 tCKmin
  )
{
  UINT32 Clocks;
  UINT32 MathTemp;
  UINT32 tCKps;

  // Convert tCK from Femtoseconds to Picoseconds
  tCKps = DIVIDEROUND (tCKmin, 1000);

  if (tCKps == 0) {
    Clocks = 0;
  } else {
    // DDR5 SPD spec INT math Rounding Algorithm
    MathTemp = (TimingInPs * 1000) / tCKps;
    MathTemp = MathTemp + 998;
    Clocks = MathTemp / 1000;
  }

  return Clocks;
}

/**
  Determines which is the first populated Rank of each channel

   @param[in]  MrcData   - Pointer to the MRC global data.
   @param[in]  FirstRank - Structure to hold which rank is first populated of each channel
**/
void
GetFirstRank (
  IN  MrcParameters *const MrcData,
  OUT UINT8         FirstRank[MAX_CONTROLLER][MAX_CHANNEL]
  )
{
  MrcOutput           *Outputs;
  MrcControllerOut    *ControllerOut;
  UINT32 Controller;
  UINT32 Channel;
  UINT8  Rank;
  UINT8  MaxChannels;

  Outputs = &MrcData->Outputs;
  MaxChannels = Outputs->MaxChannels;

  for (Controller = 0; Controller < MAX_CONTROLLER; Controller++) {
    ControllerOut = &Outputs->Controller[Controller];
    for (Channel = 0; Channel < MaxChannels; Channel++) {
       // Initalize FirstRank to 0
       FirstRank[Controller][Channel] = 0;
      for (Rank = 0; Rank < MAX_RANK_IN_CHANNEL; Rank++) {
        if ((1 << Rank) & ControllerOut->Channel[Channel].ValidRankBitMask) {  // Pick one rank to get the results from
          FirstRank[Controller][Channel] = Rank;
          break;
        }
      } // Rank
    } // Channel
  } // Controller
}

