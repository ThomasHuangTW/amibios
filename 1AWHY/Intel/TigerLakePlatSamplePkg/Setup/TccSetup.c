/** @file
  Time Coordinated Computing (TCC) Setup Routines

@copyright
  INTEL CONFIDENTIAL
  Copyright 2019 - 2020 Intel Corporation.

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

#include "SetupPrivate.h"
#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Protocol/HiiString.h>
#include <Library/DebugLib.h>
#include <Library/PchInfoLib.h>
#include <Library/CpuPcieInfoFruLib.h>
#include <Library/DebugLib.h>
// AMI_OVERRIDE_START >>> For AMI setup style
#include "AmiSetupPrivate.h"
// AMI_OVERRIDE_END <<< For AMI setup style

extern UINT8 AdvancedBin[];

/**
  This function looks for default value of question

  @param[in]  QuestionStringId        Question String ID
  @param[out] DefaultValue            Default Value of Question

  @retval EFI_SUCCESS                 Successful found the default value
**/
EFI_STATUS
GetDefaultOneOfQuestionValue (
  IN EFI_STRING_ID       QuestionStringId,
  OUT UINT8              *DefaultValue
  )
{
#if FixedPcdGet8(PcdEmbeddedEnable) == 0x1
  EFI_HII_PACKAGE_HEADER *PackageHdr;
  CHAR8                  *BytePtr;
  EFI_IFR_OP_HEADER      *ParentIfr;
  EFI_IFR_DEFAULT        *DefaultPtr;
  EFI_IFR_ONE_OF_OPTION  *OptionPtr;
  UINTN                  PackageSize;
  EFI_IFR_ONE_OF         *OneOfPtr;

  //
  // add Array Length (UINT32) to point to package header.
  //
  PackageHdr = (EFI_HII_PACKAGE_HEADER *)(AdvancedBin + sizeof(UINT32));
  PackageSize = PackageHdr->Length;
  PackageSize = PackageSize & 0x00ffffff;
  BytePtr = (CHAR8 *) (PackageHdr + 1);

  //
  // loop to find one of op code with Question string id
  //
  while (TRUE) {
    if (BytePtr >= (CHAR8 *)PackageHdr + PackageSize) {
      DEBUG ((DEBUG_ERROR, "Couldn't find the target node to patch.\n"));
      return EFI_NOT_FOUND;
    }

    ParentIfr = (EFI_IFR_OP_HEADER *)BytePtr;
    if (ParentIfr->OpCode == EFI_IFR_ONE_OF_OP) {
      OneOfPtr = (EFI_IFR_ONE_OF *)ParentIfr;
      if(OneOfPtr->Question.Header.Prompt == QuestionStringId) {
        break;
      }
    }
    BytePtr += ParentIfr->Length;
  }

  //
  // advance to default OP code or default option.
  //
  while (TRUE) {
    if (BytePtr >= (CHAR8 *)PackageHdr + PackageSize) {
      DEBUG ((DEBUG_ERROR, "Couldn't find the target node to patch.\n"));
      return EFI_NOT_FOUND;
    }

    ParentIfr = (EFI_IFR_OP_HEADER *)BytePtr;
    if (ParentIfr->OpCode == EFI_IFR_DEFAULT_OP) {
      DefaultPtr = (EFI_IFR_DEFAULT *)ParentIfr;
      *DefaultValue = DefaultPtr->Value.u8;
      break;
    }

    if (ParentIfr->OpCode == EFI_IFR_ONE_OF_OPTION_OP) {
      OptionPtr = (EFI_IFR_ONE_OF_OPTION *) ParentIfr;
      if ((OptionPtr->Flags & EFI_IFR_OPTION_DEFAULT)  == EFI_IFR_OPTION_DEFAULT) {
        *DefaultValue = OptionPtr->Value.u8;
        break;
      }
    }

    BytePtr += ParentIfr->Length;
  }

  return EFI_SUCCESS;
#else
  return EFI_UNSUPPORTED;
#endif


}

/**
  This function sets CPU, PCH, and SA configuration
  base off TCC mode.

  @param[in,out] CpuSetup               Cpu Setup Configuration
  @param[in,out] PchSetup               Pch Setup Configuration
  @param[in,out] SaSetup                SA Setup Configuration
  @param[in,out] SetupData              Setup Data Configuration
  @param[in] CpuSetupVolData            Cpu Setup Volite Data
  @param[in] SetupCpuFeatures           Setup Cpu Features
**/
VOID
GetTccModeConfig (
  IN OUT CPU_SETUP             *CpuSetup,
  IN OUT PCH_SETUP             *PchSetup,
  IN OUT SA_SETUP              *SaSetup,
  IN OUT SETUP_DATA            *SetupData,
  IN CPU_SETUP_VOLATILE_DATA   *CpuSetupVolData,
  IN SETUP_CPU_FEATURES        *SetupCpuFeatures
  )
{
#if FixedPcdGet8(PcdEmbeddedEnable) == 0x1
  UINT8                 Index;
  UINT8                 MaxPchPciePorts;
  UINT8                 MaxCpuPciePorts;
  UINT8                 DefaultMultiVc;

  MaxCpuPciePorts = (UINT8) GetMaxCpuPciePortNum ();

  MaxPchPciePorts = GetPchMaxPciePortNum ();

  if (SetupData->TccMode == 1) {
    // Get TCC Mode Setting
    CpuSetup->EnableGv = 0;
    CpuSetup->EnableHwp = 0;
    CpuSetup->EnableCx = 0;
    CpuSetup->HyperThreading = 0;

    if ((CpuSetupVolData->TccSupported == 1) &&
           (SetupCpuFeatures->CtdpDownSupported == 1) &&
           (SetupCpuFeatures->CtdpUpSupported == 1)) {
      CpuSetup->ConfigTdpLevel = 2;
    }

    PchSetup->PsfTccEnable = 1;
    PchSetup->PchDmiAspm = 0;
    PchSetup->PchLegacyIoLowLatency = 1;
    PchSetup->TsnMultiVcEnable = 1;
    PchSetup->OpioRecenter = 0;

    for (Index = 0; Index < MaxPchPciePorts; Index++) {
      PchSetup->PcieRootPortAspm[Index] = 0;
      PchSetup->PcieRootPortL1SubStates[Index] = 0;
      PchSetup->PcieRootPortPTM[Index] = 1;
    }

    SaSetup->SaGv = 0;
    SaSetup->DisPgCloseIdleTimeout = 1;
    SaSetup->WrcFeatureEnable = 1;
    SaSetup->GtClosEnable = 1;
    SaSetup->PowerDownMode = 0;
    SaSetup->EnableRenderStandby = 0;
    SaSetup->PcieRootPortClockGating = 0;

    for (Index = 0; Index < MaxCpuPciePorts; Index++) {
      SaSetup->PcieRootPortAspm[Index] = 0;
      SaSetup->PcieRootPortL1SubStates[Index] = 0;
      SaSetup->PcieRootPortPTM[Index] = 1;
      SaSetup->PcieRootPortVC[Index] = 1;
      if (SaSetup->PcieRootPortMultiVcSupported[Index] == 1) {
        SaSetup->PcieRootPortMultiVc[Index] = 1;
      }
    }

    SetupData->Rtd3Support = 0;
    SetupData->LowPowerS0Idle = 0;
  } else {
    // Get Deafult values for TCC Mode Setting
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_CPU_IST_PROMPT), &CpuSetup->EnableGv);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_CPU_ISST_PROMPT), &CpuSetup->EnableHwp);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_CX_PROMPT), &CpuSetup->EnableCx);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_HYPERTHREADING_PROMPT), &CpuSetup->HyperThreading);

    if ((CpuSetupVolData->TccSupported == 1) &&
          (SetupCpuFeatures->CtdpDownSupported == 1) &&
          (SetupCpuFeatures->CtdpUpSupported == 1)) {
      GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_CONFIG_TDP_LEVEL), &CpuSetup->ConfigTdpLevel);
    }

    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_PSF_TCC_PROMPT), &PchSetup->PsfTccEnable);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_PCH_DMI_ASPM_PROMPT), &PchSetup->PchDmiAspm);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_PCH_LEGACY_IO_LOW_LATENCY), &PchSetup->PchLegacyIoLowLatency);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_PCH_TSN_MULTI_VC), &PchSetup->TsnMultiVcEnable);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_OPIO_RECENTER_PROMPT), &PchSetup->OpioRecenter);

    // Same Default value is used for all PCH PCIe RP
    if (MaxPchPciePorts > 0) {
      GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_PCH_PCIE_ASPM_PROMPT0), PchSetup->PcieRootPortAspm);
      GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_PCIE_L1SUB_PROMPT0), PchSetup->PcieRootPortL1SubStates);
      GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_PCIE_PTM_PROMPT0), PchSetup->PcieRootPortPTM);
    }
    for (Index = 1; Index < MaxPchPciePorts; Index++) {
      PchSetup->PcieRootPortAspm[Index] = PchSetup->PcieRootPortAspm[0];
      PchSetup->PcieRootPortL1SubStates[Index] = PchSetup->PcieRootPortL1SubStates[0];
      PchSetup->PcieRootPortPTM[Index] = PchSetup->PcieRootPortPTM[0];
    }

    GetDefaultOneOfQuestionValue (STRING_TOKEN (STR_SA_GV_PROMPT), &SaSetup->SaGv);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_SA_WRC_FEATURE_PROMPT), &SaSetup->WrcFeatureEnable);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_PAGE_IDLE_TIMEOUT_PROMPT), &SaSetup->DisPgCloseIdleTimeout);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_GT_CLOS_ENABLE), &SaSetup->GtClosEnable);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_POWER_DOWN_MODE_PROMPT), &SaSetup->PowerDownMode);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_VIDEO_RS2_PROMPT), &SaSetup->EnableRenderStandby);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_PCIE_CKG_PROMPT), &SaSetup->PcieRootPortClockGating);

    // Same Default value is used for all CPU PCIe RP
    if (MaxCpuPciePorts > 0) {
      GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_CPU_PCIE_ASPM_PROMPT0), SaSetup->PcieRootPortAspm);
      GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_CPU_PCIE_L1SUB_PROMPT0), SaSetup->PcieRootPortL1SubStates);
      GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_CPU_PCIE_PTM_PROMPT0), SaSetup->PcieRootPortPTM);
      GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_CPU_PCIE_VC_PROMPT0), SaSetup->PcieRootPortVC);
      GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_CPU_PCIE_MULTIVC_PROMPT0), &DefaultMultiVc);
      if (SaSetup->PcieRootPortMultiVcSupported[0] == 1) {
        SaSetup->PcieRootPortMultiVc[0] = DefaultMultiVc;
      }
    }
    for (Index = 1; Index < MaxCpuPciePorts; Index++) {
      SaSetup->PcieRootPortAspm[Index] = SaSetup->PcieRootPortAspm[0];
      SaSetup->PcieRootPortL1SubStates[Index] = SaSetup->PcieRootPortL1SubStates[0];
      SaSetup->PcieRootPortPTM[Index] = SaSetup->PcieRootPortPTM[0];
      SaSetup->PcieRootPortVC[Index] = SaSetup->PcieRootPortVC[0];
      if (SaSetup->PcieRootPortMultiVcSupported[Index] == 1) {
        SaSetup->PcieRootPortMultiVc[Index] = DefaultMultiVc;
      }
    }

    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_RTD3), &SetupData->Rtd3Support);
    GetDefaultOneOfQuestionValue (STRING_TOKEN(STR_LOW_POWER_S0_IDLE), &SetupData->LowPowerS0Idle);
  }
#endif
}

/**
  This function toggles TCC mode on the platform by
  modifying CPU, SA, and PCH settings related with TCC.

  @param[in] This            Points to the EFI_HII_CONFIG_ACCESS_PROTOCOL.
  @param[in] Action          Specifies the type of action taken by the browser.
  @param[in] QuestionId      A unique value which is sent to the original exporting driver
                             so that it can identify the type of data to expect.
  @param[in] Type            The type of value for the question.
  @param[in] Value           A pointer to the data being sent to the original exporting driver.
  @param[out] ActionRequest  On return, points to the action requested by the callback function.

  @retval EFI_SUCCESS        Call Back Function executed successfully
**/
EFI_STATUS
EFIAPI
TccModeCallBackFunction (
//AMI_OVERRIDE_START >>> Modify for AMI setup style
#if 0
  IN CONST EFI_HII_CONFIG_ACCESS_PROTOCOL *This,
  IN EFI_BROWSER_ACTION                   Action,
  IN EFI_QUESTION_ID                      KeyValue,
  IN UINT8                                Type,
  IN EFI_IFR_TYPE_VALUE                   *Value,
  OUT EFI_BROWSER_ACTION_REQUEST          *ActionRequest
#else
  AMI_HII_CALLBACK_PARAMETERS             *CallbackValues
#endif
//AMI_OVERRIDE_END <<< Modify for AMI setup style
  )
{
#if FixedPcdGet8(PcdEmbeddedEnable) == 0x1
  CPU_SETUP               *CpuSetup;
  PCH_SETUP               *PchSetup;
  SA_SETUP                *SaSetup;
  SETUP_DATA              *SetupData;
  CPU_SETUP_VOLATILE_DATA CpuSetupVolData;
  SETUP_CPU_FEATURES      SetupCpuFeatures;
  UINTN                   VariableSize;
  UINTN                   CpuSetupSize;
  UINTN                   PchSetupSize;
  UINTN                   SaSetupSize;
  UINTN                   SetupDataSize;
  EFI_STATUS              Status;
  EFI_STRING              RequestString;
  UINT8                   MaxPchPciePorts;
  UINT8                   MaxCpuPciePorts;
  UINT8                   Index;
//AMI_OVERRIDE_START >>> Modify for AMI setup style
  EFI_BROWSER_ACTION          Action;
  EFI_QUESTION_ID             KeyValue;
  EFI_IFR_TYPE_VALUE          *Value;
  EFI_BROWSER_ACTION_REQUEST  *ActionRequest;
//AMI_OVERRIDE_END <<< Modify for AMI setup style

//AMI_OVERRIDE_START >>> Modify for AMI setup style
  Action                  = CallbackValues->Action;
  KeyValue                = CallbackValues->QuestionId;
  Value                   = CallbackValues->Value;
  ActionRequest           = CallbackValues->ActionRequest;
//AMI_OVERRIDE_END <<< Modify for AMI setup style

  RequestString = NULL;
  CpuSetup = NULL;
  PchSetup = NULL;
  SaSetup = NULL;
  SetupData = NULL;

  MaxCpuPciePorts = GetMaxCpuPciePortNum ();

  MaxPchPciePorts = GetPchMaxPciePortNum ();

  ///
  /// No action to perform on Action Changing
  ///
  if (Action == EFI_BROWSER_ACTION_CHANGING) {
    return EFI_SUCCESS;
  }

  if (Action != EFI_BROWSER_ACTION_CHANGED) {
    return EFI_UNSUPPORTED;
  }

  switch (KeyValue) {
    case KEY_TCC_MODE:
      CpuSetupSize  = sizeof (CPU_SETUP);
      PchSetupSize  = sizeof (PCH_SETUP);
      SaSetupSize   = sizeof (SA_SETUP);
      SetupDataSize = sizeof (SETUP_DATA);
      CpuSetup = AllocatePool (CpuSetupSize);
      if (CpuSetup == NULL) {
        Status = EFI_OUT_OF_RESOURCES;
        break;
      }
      PchSetup = AllocatePool (PchSetupSize);
      if (PchSetup == NULL) {
        Status = EFI_OUT_OF_RESOURCES;
        break;
      }
      SaSetup  = AllocatePool (SaSetupSize);
      if (SaSetup == NULL) {
        Status = EFI_OUT_OF_RESOURCES;
        break;
      }
      SetupData = AllocatePool (SetupDataSize);
      if (SetupData == NULL) {
        Status = EFI_OUT_OF_RESOURCES;
        break;
      }

      VariableSize = sizeof (CPU_SETUP_VOLATILE_DATA);
      Status = gRT->GetVariable (
                L"CpuSetupVolatileData",
                &gCpuSetupVariableGuid,
                NULL,
                &VariableSize,
                &CpuSetupVolData
                );

      VariableSize = sizeof (SETUP_CPU_FEATURES);
      Status = gRT->GetVariable (
                      L"SetupCpuFeatures",
                      &gSetupVariableGuid,
                      NULL,
                      &VariableSize,
                      &SetupCpuFeatures
                      );

      ///
      /// GetBrowserData by VarStore Name (Setup)
      ///
      Status =  HiiGetBrowserData (&gCpuSetupVariableGuid, L"CpuSetup",     CpuSetupSize,     (UINT8 *) CpuSetup);
      Status &= HiiGetBrowserData (&gPchSetupVariableGuid, L"PchSetup",     PchSetupSize,     (UINT8 *) PchSetup);
      Status &= HiiGetBrowserData (&gSaSetupVariableGuid,  L"SaSetup",      SaSetupSize,      (UINT8 *) SaSetup);
      Status &= HiiGetBrowserData (&gSetupVariableGuid,    L"Setup",        SetupDataSize,    (UINT8 *) SetupData);
      if (Status != TRUE) {
        Status = EFI_NOT_FOUND;
        break;
      }

      // Get TCC Mode Setting Configuration
      GetTccModeConfig (CpuSetup, PchSetup, SaSetup, SetupData, &CpuSetupVolData, &SetupCpuFeatures);

      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (CPU_SETUP, EnableGv), sizeof (CpuSetup->EnableGv));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (CPU_SETUP, EnableHwp), sizeof (CpuSetup->EnableHwp));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (CPU_SETUP, EnableCx), sizeof (CpuSetup->EnableCx));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (CPU_SETUP, HyperThreading), sizeof (CpuSetup->HyperThreading));

      if ((CpuSetupVolData.TccSupported == 1) &&
             (SetupCpuFeatures.CtdpDownSupported == 1) &&
             (SetupCpuFeatures.CtdpUpSupported == 1)) {
        RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (CPU_SETUP, ConfigTdpLevel), sizeof (CpuSetup->ConfigTdpLevel));
      }

      Status = HiiSetBrowserData (&gCpuSetupVariableGuid, L"CpuSetup", CpuSetupSize, (UINT8 *) CpuSetup, RequestString);
      FreePool (RequestString);
      RequestString = NULL;

      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (PCH_SETUP, PchDmiAspm), sizeof (PchSetup->PchDmiAspm));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (PCH_SETUP, PsfTccEnable), sizeof (PchSetup->PsfTccEnable));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (PCH_SETUP, PchLegacyIoLowLatency), sizeof (PchSetup->PchLegacyIoLowLatency));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (PCH_SETUP, TsnMultiVcEnable), sizeof (PchSetup->TsnMultiVcEnable));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (PCH_SETUP, OpioRecenter), sizeof (PchSetup->OpioRecenter));

      for (Index = 0; Index < MaxPchPciePorts; Index++) {
        RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (PCH_SETUP, PcieRootPortAspm[Index]), sizeof (PchSetup->PcieRootPortAspm[Index]));
        RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (PCH_SETUP, PcieRootPortL1SubStates[Index]), sizeof (PchSetup->PcieRootPortL1SubStates[Index]));
        RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (PCH_SETUP, PcieRootPortPTM[Index]), sizeof (PchSetup->PcieRootPortPTM[Index]));
      }
      Status = HiiSetBrowserData (&gPchSetupVariableGuid, L"PchSetup", PchSetupSize, (UINT8 *) PchSetup, RequestString);
      FreePool (RequestString);
      RequestString = NULL;

      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, SaGv), sizeof (SaSetup->SaGv));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, WrcFeatureEnable), sizeof (SaSetup->WrcFeatureEnable));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, DisPgCloseIdleTimeout), sizeof (SaSetup->DisPgCloseIdleTimeout));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, GtClosEnable), sizeof (SaSetup->GtClosEnable));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, PowerDownMode), sizeof (SaSetup->PowerDownMode));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, EnableRenderStandby), sizeof (SaSetup->EnableRenderStandby));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, PowerDownMode), sizeof (SaSetup->PowerDownMode));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, EnableRenderStandby), sizeof (SaSetup->EnableRenderStandby));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, PcieRootPortClockGating), sizeof (SaSetup->PcieRootPortClockGating));

      for (Index = 0; Index < MaxCpuPciePorts; Index++) {
        RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, PcieRootPortAspm[Index]), sizeof (SaSetup->PcieRootPortAspm[Index]));
        RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, PcieRootPortL1SubStates[Index]), sizeof (SaSetup->PcieRootPortL1SubStates[Index]));
        RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, PcieRootPortPTM[Index]), sizeof (SaSetup->PcieRootPortPTM[Index]));
        RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, PcieRootPortVC[Index]), sizeof (SaSetup->PcieRootPortVC[Index]));
        if (SaSetup->PcieRootPortMultiVcSupported[Index] == 1) {
          RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, PcieRootPortMultiVc[Index]), sizeof (SaSetup->PcieRootPortMultiVc[Index]));
        }
      }

      Status = HiiSetBrowserData (&gSaSetupVariableGuid, L"SaSetup", SaSetupSize, (UINT8 *) SaSetup, RequestString);
      FreePool (RequestString);
      RequestString = NULL;

      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, Rtd3Support), sizeof (SetupData->Rtd3Support));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, LowPowerS0Idle), sizeof (SetupData->LowPowerS0Idle));
      Status = HiiSetBrowserData (&gSetupVariableGuid, L"Setup", SetupDataSize, (UINT8 *) SetupData, RequestString);
      FreePool (RequestString);
      RequestString = NULL;

      Status = EFI_SUCCESS;
      break;
    default:
      Status = EFI_UNSUPPORTED;
  }

  if (CpuSetup != NULL) {
    FreePool (CpuSetup);
  }
  if (PchSetup != NULL) {
    FreePool (PchSetup);
  }
  if (SaSetup != NULL) {
    FreePool (SaSetup);
  }
  if (SetupData != NULL) {
    FreePool (SetupData);
  }

  return Status;
#else
  return EFI_SUCCESS;
#endif
}

// AMI_OVERRIDE_START >>> Modify for AMI setup style
VOID
InitTccSetupCallback (
  VOID
  )
{
  AmiSetupRegisterCallbackHandler (KEY_TCC_MODE, TccModeCallBackFunction);
}
// AMI_OVERRIDE_END <<< Modify for AMI setup style
