/** @file
  This module include MRC_RefreshConfiguration external data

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
#ifndef _MrcRefreshConfiguration_h_
#define _MrcRefreshConfiguration_h_

#include "MrcTypes.h"
#include "MrcApi.h"
#include "McAddress.h"
#include "MrcCommon.h"
#include "MrcDdr3.h"
#include "MrcGlobal.h"

///
/// tDLLK values in units of tCK
///
#define tDLLK_DDR4_1867     597
#define tDLLK_DDR4_2400     768
#define tDLLK_DDR4_MAX      1024

#define tDLLK_DDR5_2000_3600 1024
#define tDLLK_DDR5_3600_4400 1280
#define tDLLK_DDR5_4400_5200 1536
#define tDLLK_DDR5_5200_6000 1792
#define tDLLK_DDR5_MAX       2048

/// tMOD for LPDDR4/5 max(14ns, 10nCK) (tMRD)
#define tMOD_LPDDR_FS         (14 * 1000 * 1000)
/// tMOD values. max(24nCK,15ns) DDR4 (24nCK @ DDR4-3200 just matches 15ns)
#define tMOD_DDR4             24
/// tMOD values for DDR5 (AKA tMRD). max(14ns, 16nCK)
#define tMOD_DDR5_FS          (14 * 1000 * 1000)
/// tMRR values for DDR5. max(14ns, 16nCK)
#define tMRR_DDR5_FS          (14 * 1000 * 1000)

// ZQCS period values, in (tREFI * 128) units
#define ZQCS_PERIOD_DDR4  128   // tREFI * 128 = 7.8 us * 128 = 1ms
#define ZQCS_PERIOD_LPDDR 256   // tREFI * 128 = 3.9 us * 128 = 0.5ms

/// LPDDR4 ZQ Calibration Timings
// tZQCAL is 1us for all frequencies.
#define tZQCAL_FS             (1 * 1000 * 1000 * 1000)
// tZQLAT timing is max(30ns,8nCK)
#define tZQLAT_FS             (30 * 1000 * 1000)
#define tZQLAT_LPDDR4_CK_MIN  8
#define tZQLAT_DDR5_CK_MIN    8

/// LPDDR5 ZQ Timings
// tZQCAL is binned based on the number of die's on the ZQ resistor.
// < 4 loads - 1.5us, 4-8 loads - 3us, 8-16 loads - 6us
#define tZQCAL_LPDDR5_LOAD_4_FS   (15 * 100 * 1000 * 1000)
#define tZQCAL_LPDDR5_LOAD_8_FS   (3 * 1000 * 1000 * 1000)
#define tZQCAL_LPDDR5_LOAD_16_FS  (6000000000ULL)

// tZQLAT MAX(30ns, 4nCK)
#define tZQLAT_LPDDR5_CK_MIN 4

/// tZQOPER values. DDR4 = 512nCK
#define tZQOPER_DDR4        512

/// tZQCS values. DDR4 = 128nCK
#define tZQCS_DDR4          128

/**
  This function returns the value of tXSR in tCK based on DdrType.

  @param[in] MrcData    - Include all MRC global data.
  @param[in] Timing     - Pointer to timing values.

  @retval UINT32 - tXSR in tCK or WCK (LP5).
**/
UINT32
tXSRGet (
  IN MrcParameters *const MrcData,
  IN MrcTiming *const     Timing
  );

/**
  This function returns the tZQOPER value.
  tZQOPER = Defines the period required for ZQCL after SR exit.

  @param[in] MrcData         - Include all MRC global data.
  @param[in] Frequency       - The memory frequency.

  @retval The tZQOPER value.
**/
extern
UINT32
tZQOPERGet (
  IN MrcParameters *const MrcData,
  IN const MrcFrequency Frequency
  );

/**
  This function returns the tMOD value.
  tMOD = max(24nCK, 15ns) nCK, dependent on tCK for DDR4
       = max(14ns, 16nCK) nCK, dependent on tCK for DDR5

  @param[in] MrcData    - Include all MRC global data.
  @param[in] tCK        - DCLK period in femtoseconds.

  @retval UINT32 - Timing in tCK or WCK (LP5).
**/
UINT32
tMODGet (
  IN MrcParameters *const MrcData,
  IN const UINT32         tCK
  );

/**
  This function returns the LPDDR4 tZQCAL value in DCLKs.

  @param[in] MrcData  - Include all MRC global data.
  @param[in] tCK      - DCLK period in femtoseconds.

  @retval UINT32 - Timing in tCK or WCK (LP5).
**/
UINT32
tZQCALGet (
  IN MrcParameters *const MrcData,
  IN UINT32               tCK
  );

/**
  This function returns the tZQCS value.

  @param[in] MrcData         - Include all MRC global data.
  @param[in] tCK             - DCLK period in femtoseconds.

  @retval The tZQCS value.
**/
extern
UINT32
tZQCSGet (
  IN MrcParameters *const MrcData,
  IN UINT32               tCK
  );

/**
  This function configures the TC_MR4_SHADDOW register and its fields.

  @param[in] MrcData    - Include all MRC global data.
  @param[in] Controller - Controller to configure.
  @param[in] Channel    - Channel to work on.
  @param[in] Mr4Value   - The value of MR4 to setup.

  @retval Nothing.
**/
void
SetTcMr4ShadowReg (
  IN MrcParameters *const MrcData,
  IN const UINT32         Controller,
  IN const UINT32         Channel,
  IN UINT32               Mr4Value
  );

/**
  This function configures the DDR4 Mr shadow registers.

  @param[in] MrcData         - Include all MRC global data.

  @retval Nothing.
**/
void
MrcSetMrShadows (
  IN MrcParameters *const MrcData
  );

/**
  This function configures refresh parameters:
    tREFI, tRFC, tREFIx9, OREF_RI, tRFCpb

  @param[in] MrcData    - Include all MRC global data.
  @param[in] Controller - Controller to configure.
  @param[in] Channel    - Channel to configure.

  @retval Nothing.
**/
void
SetTcRfpRftpReg (
  IN MrcParameters *const MrcData,
  IN const UINT32         Controller,
  IN const UINT32         Channel
  );

/**
  This function executes the refresh configuration process.

  @param[in] MrcData         - Include all MRC global data.

  @retval Nothing.
**/
extern
void
MrcRefreshConfiguration (
  IN MrcParameters *const MrcData
  );

#endif
