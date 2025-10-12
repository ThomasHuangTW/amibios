/** @file
  This file implements a Setup callback funtion to update the
  Expected CPU frequency with respect to BusRatio and BusSpeed.

@copyright
  INTEL CONFIDENTIAL
  Copyright 2010 - 2021 Intel Corporation.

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

#include <OverClockSetup.h>
#include <Protocol/SmbusHc.h>
#include <Protocol/CpuInfo.h>
#include <Library/HiiLib.h>
#include <Library/BaseLib.h>
#include <Library/CpuPlatformLib.h>
// AMI_OVERRIDE_START >>> For AMI setup style
#include "AmiSetupPrivate.h"
static CPU_SETUP                mCpuSetup;
static SETUP_VOLATILE_DATA      mSetupVolatileData;
// AMI_OVERRIDE_END <<< For AMI setup style

#define MAX_EFFICIENCY_RATIO_MASK           0xff
#define MAX_EFFICIENCY_RATIO_OFFSET         40
#define MAX_NON_TURBO_RATIO_OFFSET          8
#define MAX_NON_TURBO_RATIO_MASK            0xff


GLOBAL_REMOVE_IF_UNREFERENCED CHAR16 Timing5cString[] = L"  % 5d   % 5d   % 5d   % 5d";
GLOBAL_REMOVE_IF_UNREFERENCED CHAR16 Timing7cString[] = L"% 7d % 7d % 7d % 7d";

                                                                   // Ratio | Ratio
GLOBAL_REMOVE_IF_UNREFERENCED const TRangeTable FreqTable[] = {    // 133   | 100
  { 0xFFFFFFFF,            fInvalid, MRC_FREQ_INVALID           }, //----------------
  { MRC_DDR_800_TCK_MIN,  f800,     MRC_FREQ_133 | MRC_FREQ_100 }, //   6   |   8
  { MRC_DDR_1000_TCK_MIN, f1000,                   MRC_FREQ_100 }, //       |  10
  { MRC_DDR_1067_TCK_MIN, f1067,    MRC_FREQ_133                }, //   8   |
  { MRC_DDR_1100_TCK_MIN, f1100,                   MRC_FREQ_100 }, //       |  11
  { MRC_DDR_1200_TCK_MIN, f1200,    MRC_FREQ_133 | MRC_FREQ_100 }, //   9   |  12
  { MRC_DDR_1300_TCK_MIN, f1300,                   MRC_FREQ_100 }, //       |  13
  { MRC_DDR_1333_TCK_MIN, f1333,    MRC_FREQ_133                }, //  10   |
  { MRC_DDR_1400_TCK_MIN, f1400,                   MRC_FREQ_100 }, //       |  14
  { MRC_DDR_1467_TCK_MIN, f1467,    MRC_FREQ_133                }, //  11   |
  { MRC_DDR_1500_TCK_MIN, f1500,                   MRC_FREQ_100 }, //       |  15
  { MRC_DDR_1600_TCK_MIN, f1600,    MRC_FREQ_133 | MRC_FREQ_100 }, //  12   |  16
  { MRC_DDR_1700_TCK_MIN, f1700,                   MRC_FREQ_100 }, //       |  17
  { MRC_DDR_1733_TCK_MIN, f1733,    MRC_FREQ_133                }, //  13   |
  { MRC_DDR_1800_TCK_MIN, f1800,                   MRC_FREQ_100 }, //       |  18
  { MRC_DDR_1867_TCK_MIN, f1867,    MRC_FREQ_133                }, //  14   |
  { MRC_DDR_1900_TCK_MIN, f1900,                   MRC_FREQ_100 }, //       |  19
  { MRC_DDR_2000_TCK_MIN, f2000,    MRC_FREQ_133 | MRC_FREQ_100 }, //  15   |  20
  { MRC_DDR_2100_TCK_MIN, f2100,                   MRC_FREQ_100 }, //       |  21
  { MRC_DDR_2133_TCK_MIN, f2133,    MRC_FREQ_133                }, //  16   |
  { MRC_DDR_2200_TCK_MIN, f2200,                   MRC_FREQ_100 }, //       |  22
  { MRC_DDR_2267_TCK_MIN, f2267,    MRC_FREQ_133                }, //  17   |
  { MRC_DDR_2300_TCK_MIN, f2300,                   MRC_FREQ_100 }, //       |  23
  { MRC_DDR_2400_TCK_MIN, f2400,    MRC_FREQ_133 | MRC_FREQ_100 }, //  18   |  24
  { MRC_DDR_2500_TCK_MIN, f2500,                   MRC_FREQ_100 }, //       |  25
  { MRC_DDR_2533_TCK_MIN, f2533,    MRC_FREQ_133                }, //  19   |
  { MRC_DDR_2600_TCK_MIN, f2600,                   MRC_FREQ_100 }, //       |  26
  { MRC_DDR_2667_TCK_MIN, f2667,    MRC_FREQ_133                }, //  20   |
  { MRC_DDR_2700_TCK_MIN, f2700,                   MRC_FREQ_100 }, //       |  27
  { MRC_DDR_2800_TCK_MIN, f2800,    MRC_FREQ_133 | MRC_FREQ_100 }, //  21   |  28
  { MRC_DDR_2900_TCK_MIN, f2900,                   MRC_FREQ_100 }, //       |  29
  { MRC_DDR_2933_TCK_MIN, f2933,    MRC_FREQ_133                }, //  22   |
  { MRC_DDR_3000_TCK_MIN, f3000,                   MRC_FREQ_100 }, //       |  30
  { MRC_DDR_3067_TCK_MIN, f3067,    MRC_FREQ_133                }, //  23   |
  { MRC_DDR_3100_TCK_MIN, f3100,                   MRC_FREQ_100 }, //       |  31
  { MRC_DDR_3200_TCK_MIN, f3200,    MRC_FREQ_133 | MRC_FREQ_100 }, //  24   |  32
  { MRC_DDR_3300_TCK_MIN, f3300,                   MRC_FREQ_100 }, //       |  33
  { MRC_DDR_3333_TCK_MIN, f3333,    MRC_FREQ_133                }, //  25   |
  { MRC_DDR_3400_TCK_MIN, f3400,                   MRC_FREQ_100 }, //       |  34
  { MRC_DDR_3467_TCK_MIN, f3467,    MRC_FREQ_133                }, //  26   |
  { MRC_DDR_3500_TCK_MIN, f3500,                   MRC_FREQ_100 }, //       |  35
  { MRC_DDR_3600_TCK_MIN, f3600,    MRC_FREQ_133 | MRC_FREQ_100 }, //  27   |  36
  { MRC_DDR_3700_TCK_MIN, f3700,                   MRC_FREQ_100 }, //       |  37
  { MRC_DDR_3733_TCK_MIN, f3733,    MRC_FREQ_133                }, //  28   |
  { MRC_DDR_3800_TCK_MIN, f3800,                   MRC_FREQ_100 }, //       |  38
  { MRC_DDR_3867_TCK_MIN, f3867,    MRC_FREQ_133                }, //  29   |
  { MRC_DDR_3900_TCK_MIN, f3900,                   MRC_FREQ_100 }, //       |  39
  { MRC_DDR_4000_TCK_MIN, f4000,    MRC_FREQ_133 | MRC_FREQ_100 }, //  30   |  40
  { MRC_DDR_4100_TCK_MIN, f4100,                   MRC_FREQ_100 }, //       |  41
  { MRC_DDR_4133_TCK_MIN, f4133,    MRC_FREQ_133                }, //  31   |
  { MRC_DDR_4200_TCK_MIN, f4200,                   MRC_FREQ_100 }, //       |  42
  { MRC_DDR_4267_TCK_MIN, f4267,    MRC_FREQ_133                }, //  32   |
  { MRC_DDR_4300_TCK_MIN, f4300,                   MRC_FREQ_100 }, //       |  43
  { MRC_DDR_4400_TCK_MIN, f4400,    MRC_FREQ_133 | MRC_FREQ_100 }, //  33   |  44
  { MRC_DDR_4500_TCK_MIN, f4500,                   MRC_FREQ_100 }, //       |  45
  { MRC_DDR_4533_TCK_MIN, f4533,    MRC_FREQ_133                }, //  34   |
  { MRC_DDR_4600_TCK_MIN, f4600,                   MRC_FREQ_100 }, //       |  46
  { MRC_DDR_4667_TCK_MIN, f4667,    MRC_FREQ_133                }, //  35   |
  { MRC_DDR_4700_TCK_MIN, f4700,                   MRC_FREQ_100 }, //       |  47
  { MRC_DDR_4800_TCK_MIN, f4800,    MRC_FREQ_133 | MRC_FREQ_100 }, //  36   |  48
  { MRC_DDR_4900_TCK_MIN, f4900,                   MRC_FREQ_100 }, //       |  49
  { MRC_DDR_4933_TCK_MIN, f4933,    MRC_FREQ_133                }, //  37   |
  { MRC_DDR_5000_TCK_MIN, f5000,                   MRC_FREQ_100 }, //       |  50
  { MRC_DDR_5067_TCK_MIN, f5067,    MRC_FREQ_133                }, //  38   |
  { MRC_DDR_5100_TCK_MIN, f5100,                   MRC_FREQ_100 }, //       |  51
  { MRC_DDR_5200_TCK_MIN, f5200,    MRC_FREQ_133 | MRC_FREQ_100 }, //  39   |  52
  { MRC_DDR_5300_TCK_MIN, f5300,                   MRC_FREQ_100 }, //       |  53
  { MRC_DDR_5333_TCK_MIN, f5333,    MRC_FREQ_133                }, //  40   |
  { MRC_DDR_5400_TCK_MIN, f5400,                   MRC_FREQ_100 }, //       |  54
  { MRC_DDR_5467_TCK_MIN, f5467,    MRC_FREQ_133                }, //  41   |
  { MRC_DDR_5500_TCK_MIN, f5500,                   MRC_FREQ_100 }, //       |  55
  { MRC_DDR_5600_TCK_MIN, f5600,    MRC_FREQ_133 | MRC_FREQ_100 }, //  42   |  56
  { MRC_DDR_5700_TCK_MIN, f5700,                   MRC_FREQ_100 }, //       |  57
  { MRC_DDR_5733_TCK_MIN, f5733,    MRC_FREQ_133                }, //  43   |
  { MRC_DDR_5800_TCK_MIN, f5800,                   MRC_FREQ_100 }, //       |  58
  { MRC_DDR_5867_TCK_MIN, f5867,    MRC_FREQ_133                }, //  44   |
  { MRC_DDR_5900_TCK_MIN, f5900,                   MRC_FREQ_100 }, //       |  59
  { MRC_DDR_6000_TCK_MIN, f6000,    MRC_FREQ_133 | MRC_FREQ_100 }, //  45   |  60
  { MRC_DDR_6100_TCK_MIN, f6100,                   MRC_FREQ_100 }, //       |  61
  { MRC_DDR_6133_TCK_MIN, f6133,    MRC_FREQ_133                }, //  46   |
  { MRC_DDR_6200_TCK_MIN, f6200,                   MRC_FREQ_100 }, //       |  62
  { MRC_DDR_6267_TCK_MIN, f6267,    MRC_FREQ_133                }, //  47   |
  { MRC_DDR_6300_TCK_MIN, f6300,                   MRC_FREQ_100 }, //       |  63
  { MRC_DDR_6400_TCK_MIN, f6400,    MRC_FREQ_133 | MRC_FREQ_100 }, //  48   |  64
  { MRC_DDR_6500_TCK_MIN, f6500,                   MRC_FREQ_100 }, //       |  65
  { MRC_DDR_6533_TCK_MIN, f6533,    MRC_FREQ_133                }, //  49   |
  { MRC_DDR_6600_TCK_MIN, f6600,                   MRC_FREQ_100 }, //       |  66
  { MRC_DDR_6667_TCK_MIN, f6667,    MRC_FREQ_133                }, //  50   |
  { MRC_DDR_6700_TCK_MIN, f6700,                   MRC_FREQ_100 }, //       |  67
  { MRC_DDR_6800_TCK_MIN, f6800,    MRC_FREQ_133 | MRC_FREQ_100 }, //  51   |  68
  { MRC_DDR_6900_TCK_MIN, f6900,                   MRC_FREQ_100 }, //       |  69
  { MRC_DDR_6933_TCK_MIN, f6933,    MRC_FREQ_133                }, //  52   |
  { MRC_DDR_7000_TCK_MIN, f7000,                   MRC_FREQ_100 }, //       |  70
  { MRC_DDR_7067_TCK_MIN, f7067,    MRC_FREQ_133                }, //  53   |
  { MRC_DDR_7100_TCK_MIN, f7100,                   MRC_FREQ_100 }, //       |  71
  { MRC_DDR_7200_TCK_MIN, f7200,    MRC_FREQ_133 | MRC_FREQ_100 }, //  54   |  72
  { MRC_DDR_7300_TCK_MIN, f7300,                   MRC_FREQ_100 }, //       |  73
  { MRC_DDR_7333_TCK_MIN, f7333,    MRC_FREQ_133                }, //  55   |
  { MRC_DDR_7400_TCK_MIN, f7400,                   MRC_FREQ_100 }, //       |  74
  { MRC_DDR_7467_TCK_MIN, f7467,    MRC_FREQ_133                }, //  56   |
  { MRC_DDR_7500_TCK_MIN, f7500,                   MRC_FREQ_100 }, //       |  75
  { MRC_DDR_7600_TCK_MIN, f7600,    MRC_FREQ_133 | MRC_FREQ_100 }, //  57   |  76
  { MRC_DDR_7700_TCK_MIN, f7700,                   MRC_FREQ_100 }, //       |  77
  { MRC_DDR_7733_TCK_MIN, f7733,    MRC_FREQ_133                }, //  58   |
  { MRC_DDR_7800_TCK_MIN, f7800,                   MRC_FREQ_100 }, //       |  78
  { MRC_DDR_7867_TCK_MIN, f7867,    MRC_FREQ_133                }, //  59   |
  { MRC_DDR_7900_TCK_MIN, f7900,                   MRC_FREQ_100 }, //       |  79
  { MRC_DDR_8000_TCK_MIN, f8000,    MRC_FREQ_133 | MRC_FREQ_100 }, //  60   |  80
  { MRC_DDR_8100_TCK_MIN, f8100,                   MRC_FREQ_100 }, //       |  81
  { MRC_DDR_8133_TCK_MIN, f8133,    MRC_FREQ_133                }, //  61   |
  { MRC_DDR_8200_TCK_MIN, f8200,                   MRC_FREQ_100 }, //       |  82
  { MRC_DDR_8267_TCK_MIN, f8267,    MRC_FREQ_133                }, //  62   |
  { 0,                    fNoInit,  MRC_FREQ_INVALID            }
};

// AMI_OVERRIDE_START >>> always init strings
//#if FixedPcdGetBool(PcdOverclockEnable) == 1
STATIC CONST EFI_STRING_ID VfPointOcRatioValue[] = {
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE1),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE2),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE3),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE4),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE5),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE6),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE7),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE8),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE9),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE10),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE11),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE12),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE13),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE14),
  STRING_TOKEN (STR_VF_POINT_OC_RATIO_VALUE15)
};

// AMI_OVERRIDE_START - For TSE Callback function design.
EFI_STATUS
EFIAPI
OcFormMemoryTimingCallBackFunction (
  AMI_HII_CALLBACK_PARAMETERS             *CallbackValues
);

EFI_STATUS
EFIAPI
OcFormCallBackFunction (
  AMI_HII_CALLBACK_PARAMETERS             *CallbackValues
);
// AMI_OVERRIDE_END - For TSE Callback function design.

/**
  This funciton converts the tCK value in femtoseconds to MHz.

  @param[in]      tCKvalue       - The tCK value to be converted to MHz.

  @retval tCkvalue in MHz
**/
UINT32
ConvertFs2Mhz (
  UINT32        tCKvalue
  )
{
  UINT32    tCKMhz;

  tCKMhz = (tCKvalue == 0) ? 0 : (2000000000 + (tCKvalue >> 1)) / tCKvalue;

  return tCKMhz;
}
//#endif
// AMI_OVERRIDE_END <<< always init strings

/**
  Installs OverClock Callback function.

  @param[in]  HiiHandle      Handle to HII database
  @param[in]  Class          Indicates the setup class
**/
VOID
InitOverClockStrings (
  EFI_HII_HANDLE        HiiHandle,
  UINT16                Class
  )
{
// AMI_OVERRIDE_START >>> always init strings
//#if FixedPcdGetBool(PcdOverclockEnable) == 1
  EFI_STATUS            Status;
  UINT32                MailboxStatus;
  SA_SETUP              SaSetup;
  SETUP_DATA            SetupData;
  CPU_INFO_PROTOCOL     *CpuInfo;
  MEM_INFO_PROTOCOL     *MemInfoHobProtocol;
  UINTN                 VariableSize;
  MEMORY_INFO_DATA      *MemInfoData;
  MEMORY_TIMING         *MemoryTiming;
  UINT32                VariableAttr;
  UINT32                PcodeBclkFrequency;
  CPU_SKU               CpuSku;
  UINT32                tCKvalues[MEMORY_PROFILE_MAX];
  UINT8                 Index;
  UINT32                MailboxData;
  UINT32                CurrentVccInMaxLimit;

  if (Class != ADVANCED_FORM_SET_CLASS) {
    return;
  }

  DEBUG ((DEBUG_INFO, "<InitOverClockStrings>"));

  //
  // Get the pcode derived BCLK frequency in kHz. Message is only valid on DT/Halo skus.
  //
  CpuSku = GetCpuSku ();
  if ((CpuSku == EnumCpuHalo) || (CpuSku == EnumCpuTrad)) {

    //
    // Get PCODE BCLK Freqency
    //
    MailboxRead (MAILBOX_TYPE_OC, (MAILBOX_BCLK_FREQUENCY_CMD | INTERNAL_BCLK_FREQUENCY_MASK), &PcodeBclkFrequency, &MailboxStatus);
    DEBUG ((DEBUG_INFO, "(OCMB 0x5) Pcode BCLK frequency = %d\n", PcodeBclkFrequency));

    //
    // Initialize BCLK Frequency String in MHz
    //
    InitString (
      HiiHandle,
      STRING_TOKEN (STR_PCODE_BCLK_FREQUENCY_VALUE),
      L"%d.%02d MHz",
      PcodeBclkFrequency / 1000,
      PcodeBclkFrequency % 1000
      );

    //
    // Get VCCIN Maximum Voltage Limit
    //
    MailboxData = 0;
    MailboxRead (MAILBOX_TYPE_VR_MSR, MAILBOX_READ_OC_VCCIN_MAX_LIMIT, &MailboxData, &MailboxStatus);
    DEBUG ((DEBUG_INFO, "(OC) Current VCCIN Max Voltage Limit (U3.13V)= %X\n", MailboxData));

    //
    // Convert U3.13V format to millivolts.
    //
    CurrentVccInMaxLimit = (UINT32)((((MailboxData & OC_VCCIN_MAX_VOLTAGE_LIMIT_MASK) * 1000) - 500) / 8192);
    DEBUG ((DEBUG_INFO, "(OC) Current VCCIN Max Voltage Limit (mV)= %d\n", CurrentVccInMaxLimit));

    InitString (
      HiiHandle,
      STRING_TOKEN (STR_VCCIN_MAX_LIMIT_VALUE),
      L"%d.%03d V",
      CurrentVccInMaxLimit / 1000,
      CurrentVccInMaxLimit % 1000
      );
  }

  //
  // Locate CPU Info Protocol.
  //
  Status = gBS->LocateProtocol (&gCpuInfoProtocolGuid, NULL, (VOID **) &CpuInfo);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "Located CpuInfo Protocol Status = %r\n", Status));
    return;
  }

  for (Index = 0; Index < CPU_OC_MAX_VF_POINTS; Index++) {
    InitString (
      HiiHandle,
      VfPointOcRatioValue[Index],
      L"%d",
      CpuInfo->CpuInfo->CoreVfPointRatio[Index]
      );
  }

  //
  // Get the Memory Info HOB Protocol if it exists.
  //
  Status = gBS->LocateProtocol (&gMemInfoProtocolGuid, NULL, (VOID **) &MemInfoHobProtocol);
  ASSERT_EFI_ERROR (Status);
  if (EFI_ERROR (Status)) {
    return;
  }

  MemInfoData  = &MemInfoHobProtocol->MemInfoData;
  MemoryTiming = MemInfoData->Timing;

  for (Index = 0; Index < MEMORY_PROFILE_MAX; Index++) {
    tCKvalues[Index] = ConvertFs2Mhz (MemoryTiming[Index].tCK);
  }

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TCK_VALUE),
    Timing7cString,
    tCKvalues[DEFAULT_SPD_PROFILE],
    tCKvalues[CUSTOM_PROFILE],
    tCKvalues[XMP_PROFILE_1],
    tCKvalues[XMP_PROFILE_2]
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TCL_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tCL,
    MemoryTiming[CUSTOM_PROFILE].tCL,
    MemoryTiming[XMP_PROFILE_1].tCL,
    MemoryTiming[XMP_PROFILE_2].tCL
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TRCD_TRP_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tRCDtRP,
    MemoryTiming[CUSTOM_PROFILE].tRCDtRP,
    MemoryTiming[XMP_PROFILE_1].tRCDtRP,
    MemoryTiming[XMP_PROFILE_2].tRCDtRP
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TRAS_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tRAS,
    MemoryTiming[CUSTOM_PROFILE].tRAS,
    MemoryTiming[XMP_PROFILE_1].tRAS,
    MemoryTiming[XMP_PROFILE_2].tRAS
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TCWL_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tCWL,
    MemoryTiming[CUSTOM_PROFILE].tCWL,
    MemoryTiming[XMP_PROFILE_1].tCWL,
    MemoryTiming[XMP_PROFILE_2].tCWL
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TFAW_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tFAW,
    MemoryTiming[CUSTOM_PROFILE].tFAW,
    MemoryTiming[XMP_PROFILE_1].tFAW,
    MemoryTiming[XMP_PROFILE_2].tFAW
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TREFI_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tREFI,
    MemoryTiming[CUSTOM_PROFILE].tREFI,
    MemoryTiming[XMP_PROFILE_1].tREFI,
    MemoryTiming[XMP_PROFILE_2].tREFI
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TRFC_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tRFC,
    MemoryTiming[CUSTOM_PROFILE].tRFC,
    MemoryTiming[XMP_PROFILE_1].tRFC,
    MemoryTiming[XMP_PROFILE_2].tRFC
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TRRD_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tRRD,
    MemoryTiming[CUSTOM_PROFILE].tRRD,
    MemoryTiming[XMP_PROFILE_1].tRRD,
    MemoryTiming[XMP_PROFILE_2].tRRD
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TRTP_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tRTP,
    MemoryTiming[CUSTOM_PROFILE].tRTP,
    MemoryTiming[XMP_PROFILE_1].tRTP,
    MemoryTiming[XMP_PROFILE_2].tRTP
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TWR_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tWR,
    MemoryTiming[CUSTOM_PROFILE].tWR,
    MemoryTiming[XMP_PROFILE_1].tWR,
    MemoryTiming[XMP_PROFILE_2].tWR
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_TWTR_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].tWTR,
    MemoryTiming[CUSTOM_PROFILE].tWTR,
    MemoryTiming[XMP_PROFILE_1].tWTR,
    MemoryTiming[XMP_PROFILE_2].tWTR
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_TIMING_NMODE_VALUE),
    Timing5cString,
    MemoryTiming[DEFAULT_SPD_PROFILE].NMode,
    MemoryTiming[CUSTOM_PROFILE].NMode,
    MemoryTiming[XMP_PROFILE_1].NMode,
    MemoryTiming[XMP_PROFILE_2].NMode
    );

  InitString (
    HiiHandle,
    STRING_TOKEN (STR_MEMORY_VOLTAGE_VDD_VALUE),
    Timing5cString,
    MemInfoData->VddVoltage[DEFAULT_SPD_PROFILE],
    MemInfoData->VddVoltage[CUSTOM_PROFILE],
    MemInfoData->VddVoltage[XMP_PROFILE_1],
    MemInfoData->VddVoltage[XMP_PROFILE_2]
    );

  VariableSize = sizeof (SETUP_DATA);
  Status = gRT->GetVariable (
                  L"Setup",
                  &gSetupVariableGuid,
                  &VariableAttr,
                  &VariableSize,
                  &SetupData
                  );
  ASSERT_EFI_ERROR (Status);

  VariableSize = sizeof (SA_SETUP);
  Status = gRT->GetVariable (
                  L"SaSetup",
                  &gSaSetupVariableGuid,
                  &VariableAttr,
                  &VariableSize,
                  &SaSetup
                  );
  ASSERT_EFI_ERROR (Status);
  //
  // Store the Factory configured values if IsOcDefaultsInitalized == 0.
  // IsOcDefaultsInitalized will be 0 :
  //    1. During first boot
  //    2. If User goes into BIOS setup and selects: Restore Defaults
  //
  if (SetupData.IsOcDefaultsInitalized == 0) {
    //
    // Loading the default values from the MemInfoHobProtocol, using the currently running profile
    //
    MemoryTiming         = &MemInfoData->Timing[MemInfoData->Profile];
    if (!EFI_ERROR (Status)) {
      SaSetup.tCL          = (UINT8) MemoryTiming->tCL;
      SaSetup.tCWL         = (UINT8) MemoryTiming->tCWL;
      SaSetup.tFAW         = MemoryTiming->tFAW;
      SaSetup.tRAS         = MemoryTiming->tRAS;
      SaSetup.tRCDtRP      = (UINT8) MemoryTiming->tRCDtRP;
      SaSetup.tREFI        = MemoryTiming->tREFI;
      SaSetup.tRFC         = MemoryTiming->tRFC;
      SaSetup.tRRD         = (UINT8) MemoryTiming->tRRD;
      SaSetup.tRTP         = (UINT8) MemoryTiming->tRTP;
      SaSetup.tWR          = (UINT8) MemoryTiming->tWR;
      SaSetup.tWTR         = (UINT8) MemoryTiming->tWTR;
      SaSetup.NModeSupport = (UINT8) MemoryTiming->NMode;
      SaSetup.DdrRatio     = MemInfoData->Ratio;
      SaSetup.DdrRefClk    = MemInfoData->RefClk;

      SaSetup.MemoryVoltage = MemInfoData->VddVoltage[MemInfoData->Profile];

      SaSetup.tCLDefault      = SaSetup.tCL;
      SaSetup.tCWLDefault     = SaSetup.tCWL;
      SaSetup.tFAWDefault     = SaSetup.tFAW;
      SaSetup.tRASDefault     = SaSetup.tRAS;
      SaSetup.tRCDtRPDefault  = SaSetup.tRCDtRP;
      SaSetup.tREFIDefault    = SaSetup.tREFI;
      SaSetup.tRFCDefault     = SaSetup.tRFC;
      SaSetup.tRRDDefault     = SaSetup.tRRD;
      SaSetup.tRTPDefault     = SaSetup.tRTP;
      SaSetup.tWRDefault      = SaSetup.tWR;
      SaSetup.tWTRDefault     = SaSetup.tWTR;
      SaSetup.NModeDefault    = SaSetup.NModeSupport;

      Status = gRT->SetVariable (
                      L"SaSetup",
                      &gSaSetupVariableGuid,
                      VariableAttr,
                      sizeof (SA_SETUP),
                      &SaSetup
                      );
      ASSERT_EFI_ERROR (Status);
    }
  }
//#endif
// AMI_OVERRIDE_END <<< always init strings

// AMI_OVERRIDE_START - For TSE Callback function design.
  AmiSetupRegisterCallbackHandler (KEY_RING_MAX_OC_RATIO_LIMIT, OcFormCallBackFunction);
  AmiSetupRegisterCallbackHandler (KEY_TjMaxOffset, OcFormCallBackFunction);
  AmiSetupRegisterCallbackHandler (KEY_RING_MIN_RATIO_LIMIT, OcFormCallBackFunction);
  AmiSetupRegisterCallbackHandler (KEY_RING_MAX_RATIO_LIMIT, OcFormCallBackFunction);
  AmiSetupRegisterCallbackHandler (KEY_MEMINFO_PROFILE, OcFormMemoryTimingCallBackFunction);
// AMI_OVERRIDE_END - For TSE Callback function design.
}

/**
  This funciton uses the tCK value to choose a reference clock to a clock ratio.

  @param[in]      tCKvalue       - The tCK value to be converted to frequency ratio.
  @param[in]      BclkFrequency  - The current Bclk Frequency.
  @param[in,out]  RefClk         - Used as return value for chosen Reference Clock.
  @param[in,out]  Ratio          - Used as return value for chosen Ratio.
  @param[in,out]  OddRatioMode   - Used as return value for Odd Ratio Mode if applicable

  @retval Nothing
**/
VOID
ConvertClock2FreqRatio (
  IN     UINT32               tCKvalue,
  IN     UINT32               BclkFrequency,
  IN OUT MrcFreqFlag          *RefClk,
  IN OUT MrcClockRatio        *Ratio,
  IN OUT UINT8                *OddRatioMode
  )
{
  MrcFrequency  Frequency;
  UINT32        Index;
  UINT8         FreqFlag;
  UINT64        RatioValue;
  UINT64        FreqValue;
  UINT32        RefClkValue;
  UINT32        BClkValue;

  // Set RefClk and Ratio to 0 (Auto) and OddRatioMode to 0 (Disabled)
  *RefClk       = 0;
  *Ratio        = 0;
  *OddRatioMode = 0;

  // Convert tCK value to the nearest frequency value.
  // Then find slowest valid frequency for the given reference clock.
  Frequency = fNoInit;
  for (Index = 0; Index < ARRAY_COUNT (FreqTable) - 1; Index++) {
    if ((tCKvalue <= FreqTable[Index].tCK) && (tCKvalue > FreqTable[Index + 1].tCK)) {
      Frequency = FreqTable[Index].Frequency;
      break;
    }
  }
  FreqFlag = FreqTable[Index].FreqFlag;

  // If the Frequency is not found in the table, return without changing RefClk, Ratio and OddRatioMode values.
  if (FreqFlag == MRC_FREQ_INVALID) {
    return;
  }

  for (Index = 0; Index < MRC_REF_CLOCK_MAXIMUM; Index++) {
    if ((FreqFlag & (MRC_BIT0 << Index)) != 0) {
      *RefClk = (Index == MRC_REF_CLOCK_133) ? MRC_FREQ_133 : MRC_FREQ_100;
      *OddRatioMode = 0;
      break; // We can have this frequency at the given refclk
    }
    if ((FreqFlag & (MRC_BIT2 << Index)) != 0) {
      *RefClk = (Index == MRC_REF_CLOCK_133) ? MRC_FREQ_133 : MRC_FREQ_100;
      *OddRatioMode = 1;
      break; // We can have this frequency at the given refclk using Odd Ratio mode
    }
  }

  if (BclkFrequency < BCLK_DEFAULT) {
    BclkFrequency = BCLK_DEFAULT;
  }
  BClkValue = BclkFrequency / 100000;
  RefClkValue = (*RefClk == MRC_FREQ_100) ? 100000 : 133333;
  FreqValue   = MultU64x32 (Frequency, 1000000000ULL);
  RatioValue  = DivU64x64Remainder (FreqValue, (RefClkValue * BClkValue), NULL);
  RatioValue  = ((UINT32) RatioValue + 500) / 1000;

  if ((MEMORY_RATIO_MIN <= RatioValue) && (MEMORY_RATIO_MAX >= RatioValue)) {
    *Ratio = (MrcClockRatio) RatioValue;
  }
  return;
}

/**
  This function displays the range checked value for OC TjMax Offset.

  @param This            Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param Action          Specifies the type of action taken by the browser.
  @param QuestionId      A unique value which is sent to the original exporting driver
                         so that it can identify the type of data to expect.
  @param Type            The type of value for the question.
  @param Value           A pointer to the data being sent to the original exporting driver.
  @param ActionRequest   On return, points to the action requested by the callback function.

  @retval EFI_SUCCESS       The function completed successfully.
**/
EFI_STATUS
EFIAPI
OcFormCallBackFunction (
// AMI_OVERRIDE_START >>> For AMI setup style
#if 0
  IN CONST EFI_HII_CONFIG_ACCESS_PROTOCOL *This,
  IN EFI_BROWSER_ACTION                   Action,
  IN EFI_QUESTION_ID                      KeyValue,
  IN UINT8                                Type,
  IN EFI_IFR_TYPE_VALUE                   *Value,
  OUT EFI_BROWSER_ACTION_REQUEST          *ActionRequest
#else
  AMI_HII_CALLBACK_PARAMETERS           *CallbackValues
#endif
// AMI_OVERRIDE_END <<< For AMI setup style
  )
{
  CPU_SETUP               *CpuSetup;
  UINT8                   LfmRatio;
  UINT8                   HfmRatio;
  UINTN                   VarSize;
  UINTN                   VariableSize;
  EFI_STATUS              Status;
  EFI_STRING              RequestString;
// AMI_OVERRIDE_START >>> For AMI setup style
  EFI_BROWSER_ACTION      Action;
  EFI_QUESTION_ID         KeyValue;
  EFI_IFR_TYPE_VALUE      *Value;
// AMI_OVERRIDE_END <<< For AMI setup style

// AMI_OVERRIDE_START >>> For AMI setup style
  Action = CallbackValues->Action;
  KeyValue = CallbackValues->QuestionId;
  Value = CallbackValues->Value;
// AMI_OVERRIDE_END <<< For AMI setup style

  if (Action != EFI_BROWSER_ACTION_CHANGING && Action != EFI_BROWSER_ACTION_CHANGED) {
    return EFI_UNSUPPORTED;
  }

  Status = EFI_SUCCESS;
  RequestString = NULL;
  VarSize = sizeof (CPU_SETUP);
  CpuSetup = AllocatePool (VarSize);
  ASSERT (CpuSetup != NULL);
  if (CpuSetup == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  // GetBrowserData by VarStore Name (Setup)
  if (!HiiGetBrowserData (&gCpuSetupVariableGuid, L"CpuSetup", VarSize, (UINT8 *) CpuSetup)) {
    Status = EFI_NOT_FOUND;
  }
  ASSERT_EFI_ERROR (Status);

  GetBusRatio (&HfmRatio, &LfmRatio);
  VariableSize = sizeof (CPU_SETUP);
  Status = gRT->GetVariable (
                  L"CpuSetup",
                  &gCpuSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &mCpuSetup
                  );
  ASSERT_EFI_ERROR (Status);

  switch (KeyValue) {
    case  KEY_TjMaxOffset:
      if ((CpuSetup->TjMaxOffset < 10) || (CpuSetup->TjMaxOffset > 63)) {
        CpuSetup->TjMaxOffset = 0;
      }
      RequestString = HiiConstructRequestString(RequestString, OFFSET_OF(CPU_SETUP, TjMaxOffset), sizeof (CpuSetup->TjMaxOffset));
      break;

    case KEY_CORE_MAX_OC_RATIO_LIMIT:
      //
      // Ensure that max oc ratio limit does not go below the LFM ratio
      //
      if ((CpuSetup->CoreMaxOcRatio < LfmRatio) && (CpuSetup->CoreMaxOcRatio != 0)) {
        CpuSetup->CoreMaxOcRatio = LfmRatio;
      }
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (CPU_SETUP, CoreMaxOcRatio), sizeof (CpuSetup->CoreMaxOcRatio));
      break;

    case KEY_RING_MIN_RATIO_LIMIT:
      //
      // Ensure that min ring ratio limit does not go below the LFM ratio
      //
      if ((CpuSetup->MinRingRatioLimit < LfmRatio) && (CpuSetup->MinRingRatioLimit != 0)) {
        CpuSetup->MinRingRatioLimit = LfmRatio;
      }
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (CPU_SETUP, MinRingRatioLimit), sizeof (CpuSetup->MinRingRatioLimit));
      break;

    case KEY_RING_MAX_RATIO_LIMIT:
      //
      // Ensure that max ring ratio limit does not go below the LFM ratio
      //
      if ((CpuSetup->MaxRingRatioLimit < LfmRatio) && (CpuSetup->MaxRingRatioLimit != 0)) {
        CpuSetup->MaxRingRatioLimit = LfmRatio;
      }
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (CPU_SETUP, MaxRingRatioLimit), sizeof (CpuSetup->MaxRingRatioLimit));
      break;

    case KEY_RING_MAX_OC_RATIO_LIMIT:
      //
      // Ensure that max ring OC ratio limit does not go below the HFM ratio. Max ring OC ratio only applies to the OC range.
      //
      if ((CpuSetup->RingMaxOcRatio < HfmRatio) && (CpuSetup->RingMaxOcRatio != 0)) {
        CpuSetup->RingMaxOcRatio = HfmRatio;
      }
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (CPU_SETUP, RingMaxOcRatio), sizeof (CpuSetup->RingMaxOcRatio));
      break;

    default:
      ASSERT(FALSE);
  }

  if (RequestString != NULL) {
    VarSize = sizeof (CPU_SETUP);
    if (!HiiSetBrowserData (&gCpuSetupVariableGuid, L"CpuSetup", VarSize, (UINT8 *)CpuSetup, RequestString)) {
      Status = EFI_NOT_FOUND;
    }
    ASSERT_EFI_ERROR (Status);
    FreePool (RequestString);
  }

  FreePool(CpuSetup);

  return EFI_SUCCESS;
}

/**
  This function displays the Memory Timing values in the OC Setup Menu when Memory Profile is changed.

  @param This            Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param Action          Specifies the type of action taken by the browser.
  @param QuestionId      A unique value which is sent to the original exporting driver
                         so that it can identify the type of data to expect.
  @param Type            The type of value for the question.
  @param Value           A pointer to the data being sent to the original exporting driver.
  @param ActionRequest   On return, points to the action requested by the callback function.

  @retval EFI_SUCCESS - The function completed successfully
  @retval EFI_UNSUPPORTED - The Setup Menu was not updated
  @retval EFI_NOT_FOUND - There is an error in Locating protocols or retrieving browser data
**/
EFI_STATUS
EFIAPI
OcFormMemoryTimingCallBackFunction (
// AMI_OVERRIDE_START >>> For AMI setup style
#if 0
  IN CONST EFI_HII_CONFIG_ACCESS_PROTOCOL *This,
  IN EFI_BROWSER_ACTION                   Action,
  IN EFI_QUESTION_ID                      KeyValue,
  IN UINT8                                Type,
  IN EFI_IFR_TYPE_VALUE                   *Value,
  OUT EFI_BROWSER_ACTION_REQUEST          *ActionRequest
#else
  AMI_HII_CALLBACK_PARAMETERS           *CallbackValues
#endif
// AMI_OVERRIDE_END <<< For AMI setup style
  )
{
  EFI_STATUS                      Status;
  SA_SETUP                        SaSetup;
  UINTN                           VariableSize;
  EFI_STRING                      RequestString;
  MEMORY_TIMING                   *MemoryTiming;
  UINT8                           MemoryProfile;
  MEM_INFO_PROTOCOL               *MemInfoHobProtocol;
  MEMORY_INFO_DATA                *MemInfoData;
  MrcRefClkSelect                 RefClk;
  UINT8                           OddRatioMode;
  MrcClockRatio                   Ratio;
// AMI_OVERRIDE_START >>> For AMI setup style
  EFI_BROWSER_ACTION      Action;
  EFI_QUESTION_ID         KeyValue;
  EFI_IFR_TYPE_VALUE      *Value;
// AMI_OVERRIDE_END <<< For AMI setup style

// AMI_OVERRIDE_START >>> For AMI setup style
  Action = CallbackValues->Action;
  KeyValue = CallbackValues->QuestionId;
  Value = CallbackValues->Value;
// AMI_OVERRIDE_END <<< For AMI setup style
  RequestString = NULL;

  if (Action != EFI_BROWSER_ACTION_CHANGING && Action != EFI_BROWSER_ACTION_CHANGED) {
    return EFI_UNSUPPORTED;
  }

  // Get the Memory Info HOB Protocol if it exists.
  Status = gBS->LocateProtocol (&gMemInfoProtocolGuid, NULL, (VOID **) &MemInfoHobProtocol);
  ASSERT_EFI_ERROR (Status);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  VariableSize = sizeof (SA_SETUP);
  if (!HiiGetBrowserData (&gSaSetupVariableGuid, L"SaSetup", VariableSize, (UINT8 *) &SaSetup)) {
    return EFI_NOT_FOUND;
  }

  MemoryProfile = SaSetup.SpdProfileSelected;

  // If the MemoryProfile is changed to Custom, do display updated timing values
  if (MemoryProfile == CUSTOM_PROFILE) {
    return EFI_UNSUPPORTED;
  }

  MemInfoData  = &MemInfoHobProtocol->MemInfoData;
  MemoryTiming = &MemInfoData->Timing[MemoryProfile];

  SaSetup.tCL           = (UINT8) MemoryTiming->tCL;
  SaSetup.tCWL          = (UINT8) MemoryTiming->tCWL;
  SaSetup.tFAW          = MemoryTiming->tFAW;
  SaSetup.tRAS          = MemoryTiming->tRAS;
  SaSetup.tRCDtRP       = (UINT8) MemoryTiming->tRCDtRP;
  SaSetup.tREFI         = MemoryTiming->tREFI;
  SaSetup.tRFC          = MemoryTiming->tRFC;
  SaSetup.tRRD          = (UINT8) MemoryTiming->tRRD;
  SaSetup.tRTP          = (UINT8) MemoryTiming->tRTP;
  SaSetup.tWR           = (UINT8) MemoryTiming->tWR;
  SaSetup.tWTR          = (UINT8) MemoryTiming->tWTR;
  SaSetup.NModeSupport  = (UINT8) MemoryTiming->NMode;
  SaSetup.MemoryVoltage = MemInfoData->VddVoltage[MemoryProfile];
  ConvertClock2FreqRatio (MemoryTiming->tCK, SaSetup.BclkFrequency, (MrcFreqFlag *) &RefClk, &Ratio, &OddRatioMode);
  SaSetup.DdrRefClk     = (RefClk == MRC_FREQ_133) ? MRC_REF_CLOCK_133 : MRC_REF_CLOCK_100;
  SaSetup.DdrRatio      = Ratio;
  SaSetup.DdrOddRatioMode = OddRatioMode;

  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tCL), sizeof (SaSetup.tCL));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tCWL), sizeof (SaSetup.tCWL));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tFAW), sizeof (SaSetup.tFAW));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tRAS), sizeof (SaSetup.tRAS));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tRCDtRP), sizeof (SaSetup.tRCDtRP));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tREFI), sizeof (SaSetup.tREFI));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tRFC), sizeof (SaSetup.tRFC));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tRRD), sizeof (SaSetup.tRRD));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tRTP), sizeof (SaSetup.tRTP));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tWR), sizeof (SaSetup.tWR));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, tWTR), sizeof (SaSetup.tWTR));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, NModeSupport), sizeof (SaSetup.NModeSupport));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, MemoryVoltage), sizeof (SaSetup.MemoryVoltage));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, DdrRefClk), sizeof (SaSetup.DdrRefClk));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, DdrRatio), sizeof (SaSetup.DdrRatio));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, DdrOddRatioMode), sizeof (SaSetup.DdrOddRatioMode));

  if (RequestString != NULL) {
    if (!HiiSetBrowserData (&gSaSetupVariableGuid, L"SaSetup", VariableSize, (UINT8 *) &SaSetup, RequestString)) {
      return EFI_NOT_FOUND;
    }
    FreePool (RequestString);
  }

  return EFI_SUCCESS;
}


// AMI_OVERRIDE_START >>> Overclocking callback for memory timing.
EFI_STATUS
EFIAPI
OverClockSetupCallback(
  IN EFI_HII_HANDLE HiiHandle,
  IN UINT16         Class,
  IN UINT16         SubClass,
  IN UINT16         Key
)
{
    CALLBACK_PARAMETERS   *pCallbackData;
    SA_SETUP              SaSetup;
    UINTN                 VariableSize;
    UINT32                VariableAttr;
    EFI_STATUS            Status;

    pCallbackData = GetCallbackParameters();

    if (pCallbackData == NULL)
        return EFI_UNSUPPORTED;

    if (pCallbackData->Action == EFI_BROWSER_ACTION_CHANGING || pCallbackData->Action == EFI_BROWSER_ACTION_CHANGED)
        return EFI_UNSUPPORTED;

    if (pCallbackData->Action == EFI_BROWSER_ACTION_DEFAULT_STANDARD){
      VariableSize = sizeof (SA_SETUP);
      Status = gRT->GetVariable (
                L"SaSetup",
                &gSaSetupVariableGuid,
                &VariableAttr,
                &VariableSize,
                &SaSetup
                );
      ASSERT_EFI_ERROR (Status);

      switch (pCallbackData->KeyValue) {
          case KEY_MEMINFO:
              pCallbackData->Value->u16 = SaSetup.tCLDefault;
              break;
          case KEY_MEMINFO1:
              pCallbackData->Value->u16 = SaSetup.tRCDtRPDefault;
              break;
          case KEY_MEMINFO3:
              pCallbackData->Value->u16 = SaSetup.tRASDefault;
              break;
          case KEY_MEMINFO11:
              pCallbackData->Value->u16 = SaSetup.tCWLDefault;
              break;
          case KEY_MEMINFO10:
              pCallbackData->Value->u16 = SaSetup.tFAWDefault;
              break;
          case KEY_MEMINFO13:
              pCallbackData->Value->u16 = SaSetup.tREFIDefault;
              break;
          case KEY_MEMINFO5:
              pCallbackData->Value->u16 = SaSetup.tRFCDefault;
              break;
          case KEY_MEMINFO6:
              pCallbackData->Value->u16 = SaSetup.tRRDDefault;
              break;
          case KEY_MEMINFO8:
              pCallbackData->Value->u16 = SaSetup.tRTPDefault;
              break;
          case KEY_MEMINFO7:
              pCallbackData->Value->u16 = SaSetup.tWTRDefault;
              break;
          case KEY_MEMINFO4:
              pCallbackData->Value->u16 = SaSetup.NModeDefault;
              break;
      }
    }

    return EFI_SUCCESS;
}
// AMI_OVERRIDE_END <<< Overclocking callback for memory timing.
