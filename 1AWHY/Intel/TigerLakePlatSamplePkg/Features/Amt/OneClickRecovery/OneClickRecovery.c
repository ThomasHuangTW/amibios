/** @file
  Intel One Click Recovery Setup Implementation.

@copyright
  INTEL CONFIDENTIAL
  Copyright 2020 - 2021 Intel Corporation.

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

#include <Library/IoLib.h>
#include <Library/DebugLib.h>
#include <OneClickRecoverySupport.h>
#include <Library/DevicePathLib.h>
#include <Library/PrintLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <SetupVariable.h>
#include <Library/DxeServicesTableLib.h>
#include <Library/DxeAsfHeciLib.h>
#include <Library/DxeAsfLib.h>
#include <Protocol/AsfProtocol.h>
#include <Library/DxeAmtHeciLib.h>
#include <MeBiosPayloadHob.h>
#include <Library/HobLib.h>
#include <Library/CpuPlatformLib.h>

#include <Guid/GlobalVariable.h>
#include <Guid/AuthenticatedVariableFormat.h>

#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/UefiBootManagerLib.h>

//
// One click Recovery Boot Settings GUID
//
GLOBAL_REMOVE_IF_UNREFERENCED EFI_GUID                    mOcrBootSettingsGuid = OCR_BOOT_SETTINGS_GUID;

//
// One Click Recovery Protocol
//
GLOBAL_REMOVE_IF_UNREFERENCED ONE_CLICK_RECOVERY_PROTOCOL mOneClickRecoveryProtocol = {
  ONE_CLICK_RECOVERY_PROTOCOL_REVISION,
  OneClickRecoveryMain,
  OneClickRecoveryCapabilities,
  OneClickRecoverySaveUefiBootOption
};

//
// One Click Recovery String
//
STATIC CHAR16       *mOcrString = L"One Click Recovery";

//
// One Click Recovery Boot Option
//
OCR_BOOT_OPTION     *mOcrBootOption = NULL;

//
// AMT UEFI Boot Option Parameter
//
UEFI_BOOT_OPTION_PARAMETER      mAmtUefiBootOption;

//
// OCR Capabilities
//
ONE_CLICK_RECOVERY_CAP       mOcrCap;

/**
  Is Intel One Click Recovery supported

  @retval TRUE   Intel One Click Recovery is supported
  @retval FALSE  Intel One Click Recovery is not supported
**/
BOOLEAN
IsOcrSupported (
  VOID
  )
{
  ME_BIOS_PAYLOAD_HOB *MbpHob;

  if (GetCpuFamily () == EnumCpuTglUltUlx) {
    return FALSE;
  }

  MbpHob = GetFirstGuidHob (&gMeBiosPayloadHobGuid);
  if (MbpHob == NULL) {
    return FALSE;
  }

  // Check that ME is corporate and supports AMT
  if (MbpHob->MeBiosPayload.FwPlatType.RuleData.Fields.IntelMeFwImageType != IntelMeCorporateFw ||
      MbpHob->MeBiosPayload.FwFeaturesState.FwFeatures.Fields.Amt != 1 ||
      MbpHob->MeBiosPayload.FwCapsSku.FwCapabilities.Fields.Amt != 1 ) {
    return FALSE;
  }

  // Check that BIOS supports one of boot options: HTTPS, PBA, Win Re
  if (mOcrCap.Bits.OcrBootHttps == ONE_CLICK_RECOVERY_HTTPS_BOOT_CAPABLE ||
      mOcrCap.Bits.OcrBootPba == ONE_CLICK_RECOVERY_PBA_BOOT_CAPABLE ||
      mOcrCap.Bits.OcrBootWinRe == ONE_CLICK_RECOVERY_WIN_RE_BOOT_CAPABLE) {
   return TRUE;
 } else {
   return FALSE;
 }
}

/**
  Get OCR Boot Setting EFI Variable

  @retval OCR_BOOT_SETTINGS  OCR boot Setting
**/
OCR_BOOT_SETTINGS
GetOcrBootSettings (
  VOID
  )
{
  EFI_STATUS           Status;
  UINTN                VarSize;
  OCR_BOOT_SETTINGS    OcrBootSettings;

  VarSize = sizeof (OCR_BOOT_SETTINGS);

  Status = gRT->GetVariable(
                  OCR_BOOT_SETTINGS_NAME,
                  &mOcrBootSettingsGuid,
                  NULL,
                  &VarSize,
                  &OcrBootSettings
                  );

  if (EFI_ERROR (Status)) {
    OcrBootSettings.BootOptionExists = BOOT_OPTION_EXISTS_NONE;
    OcrBootSettings.RestoreSecureBootSetting = RESTORE_SECURE_BOOT_NONE;
  }

  return OcrBootSettings;
}

/**
  Creates OCR Description Title

  @param[in]  Description            Title to Append to boot option
  @param[out] OcrDescription         OCR Description
  @param[in]  MaxOcrDescriptionSize  Max OCR Description Size

  @retval  EFI_SUCCESS               Created OCR Description
  @retval  EFI_INVALID_PARAMETER     Pointers are null
  @retval  EFI_BUFFER_TOO_SMALL      Description will be larger than max size
**/
EFI_STATUS
CreateOcrBootOptionDescription (
  IN CHAR16*       Description,
  OUT CHAR16*      OcrDescription,
  IN UINT32        MaxOcrDescriptionSize
  )
{
  EFI_STATUS Status;
  UINTN      BootOptionSize;

  if (Description == NULL || OcrDescription == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  BootOptionSize = StrSize (Description) + StrSize (mOcrString) - 1;

  if (BootOptionSize > MaxOcrDescriptionSize) {
    return EFI_BUFFER_TOO_SMALL;
  }

  Status = StrCpyS (OcrDescription, BootOptionSize, mOcrString);
  if (!EFI_ERROR (Status)) {
    Status = StrCatS (OcrDescription, BootOptionSize, Description);
  }

  return Status;
}

/**
  Frees OCR Boot Option

  @param[in] OCR_BOOT_OPTION*  Pointer to OCR Boot Option
**/
VOID
FreeOcrBootOption (
  IN OCR_BOOT_OPTION *OcrBootOption
  )
{
  if (OcrBootOption != NULL) {
    if (OcrBootOption->OptionalData != NULL) {
      FreePool (OcrBootOption->OptionalData);
    }

    FreePool (OcrBootOption);
  }
}

/**
  Cancels OCR Boot Option by freeing memory and perform warm reset if secure boot is disabled
**/
VOID
CancelOcrBootOption (
  VOID
  )
{
  OCR_BOOT_SETTINGS OcrBootSettings;

  FreeOcrBootOption (mOcrBootOption);

  OcrBootSettings   = GetOcrBootSettings ();
  // Reset System if secure boot was disabled for OCR HTTPS Boot but current boot is not OCR.
  if (OcrBootSettings.RestoreSecureBootSetting == RESTORE_SECURE_BOOT_ENABLED) {
    DEBUG ((DEBUG_INFO, "Secure Boot disabled for OCR HTTPS Boot but not booting to OCR HTTPS - Warm Reset!\n"));
    gRT->ResetSystem (EfiResetWarm, EFI_SUCCESS, 0, NULL);
  }
}

/**
  Set UEFI Boot Options State

  @param[in] MeSetup   ME Setup Configuration

  @retval EFI_SUCCESS  Set AMT UEFI boot options states
**/
EFI_STATUS
SetUefiBootOptionsState (
  IN ME_SETUP        MeSetup
  )
{
  EFI_STATUS                   Status;
  AMT_BOOT_CONTROL             UserAmtBootControl;
  AMT_BOOT_CONTROL             CurrentAmtBootControl;

  UserAmtBootControl.Uint32 = 0;

  if (mOcrCap.Bits.OcrBootHttps == ONE_CLICK_RECOVERY_HTTPS_BOOT_CAPABLE) {
    UserAmtBootControl.Bits.AmtTrigBootToHttps = MeSetup.OcrBootHttps;
  }

  if (mOcrCap.Bits.OcrBootPba == ONE_CLICK_RECOVERY_PBA_BOOT_CAPABLE) {
    UserAmtBootControl.Bits.AmtTrigBootToPba = MeSetup.OcrBootPba;
  }

  if (mOcrCap.Bits.OcrBootWinRe == ONE_CLICK_RECOVERY_WIN_RE_BOOT_CAPABLE) {
    UserAmtBootControl.Bits.AmtTrigBootToWinRe = MeSetup.OcrBootWinRe;
  }

  if (mOcrCap.Bits.OcrAmtDisSecBoot == ONE_CLICK_RECOVERY_DIS_SEC_BOOT_CAPABLE) {
    UserAmtBootControl.Bits.AmtAllowedToDisSecureBoot = MeSetup.OcrAmtDisSecBoot;
  }

  Status = AsfGetUefiBootOptionsState (&CurrentAmtBootControl);

  if (EFI_ERROR (Status) || (CurrentAmtBootControl.Uint32 != UserAmtBootControl.Uint32)) {
    Status = AsfSetUefiBootOptionsState (UserAmtBootControl);
  }

  DEBUG ((DEBUG_INFO, "OcrBootHttps: %d\n", UserAmtBootControl.Bits.AmtTrigBootToHttps));
  DEBUG ((DEBUG_INFO, "OcrBootPba: %d\n", UserAmtBootControl.Bits.AmtTrigBootToPba));
  DEBUG ((DEBUG_INFO, "OcrBootWinRe: %d\n", UserAmtBootControl.Bits.AmtTrigBootToWinRe));
  DEBUG ((DEBUG_INFO, "OcrAmtDisSecBoot: %d\n", UserAmtBootControl.Bits.AmtAllowedToDisSecureBoot));

  return Status;
}

// List of GUIDs for registering Certificates
STATIC EFI_GUID mOcrTlsAuthConfigGuid[MAX_NUM_ROOT_CA_CERTIFICATE] = {
  { 0xf575f8b1, 0xc4a8, 0x4571, { 0xba, 0xb0, 0x13, 0x5d, 0xbb, 0x09, 0xdb, 0xff }},
  { 0x352791b0, 0x2931, 0x4e4e, { 0x91, 0xf8, 0x0b, 0xb4, 0xda, 0x6e, 0xc7, 0x6a }},
  { 0xf021cb20, 0xfe1b, 0x4fec, { 0x8a, 0x2e, 0x73, 0x77, 0x4d, 0x18, 0x0c, 0x38 }},
  { 0xb801e82a, 0xb794, 0x4f56, { 0xbc, 0x15, 0xb0, 0x78, 0x12, 0xbc, 0x57, 0x32 }}
  };

/**
  Get All Root CA Certificates

  @retval     EFI_SUCCESS  successful sync CA Certicates
**/
EFI_STATUS
GetRootCaCertificates (
  VOID
  )
{
  EFI_STATUS                      Status;
  UINT32                          Index;
  ROOT_CA_CERTIFICATE             Cert;

  // Get all Certificates and enroll them
  for (Index = 0; Index < MAX_NUM_ROOT_CA_CERTIFICATE; Index++) {
    Status = AsfGetRootCaCertificate (Index, &Cert);

    if (!EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Root CA Certificate\n Index: %d\n CertSize: %d\n", Index, Cert.CertSize));
      Status = EnrollOcrX509Certificate (Cert.Cert, Cert.CertSize, &mOcrTlsAuthConfigGuid[Index]);
    }

    if (EFI_ERROR (Status) || Cert.LastCert) {
      break;
    }
  }

  return Status;
}

/**
  Adds OCR Boot Option to EFI Boot Manager

  @param[in] BootOption        Boot Option

  @retval EFI_SUCCESS          Added OCR Boot Option
  @retval EFI_INVALID          OCR Boot Option is NULL
  @retval EFI_NOT_FOUND        OCR Boot Device Path not found
  @retval EFI_UNSUPPORTED      OCR Boot Option is not supported
 **/
EFI_STATUS
AddOcrBootOption (
  IN OCR_BOOT_OPTION                 *BootOption
  )
{
  EFI_STATUS                       Status;
  EFI_BOOT_MANAGER_LOAD_OPTION     SetupOption;
  EFI_DEVICE_PATH_PROTOCOL         *DevicePath;

  if (BootOption == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  DevicePath = ConvertTextToDevicePath (BootOption->DevicePath);

  if (DevicePath == NULL) {
    return EFI_NOT_FOUND;
  }

  Status = EfiBootManagerInitializeLoadOption (
             &SetupOption,
             LoadOptionNumberUnassigned,
             LoadOptionTypeBoot,
             LOAD_OPTION_ACTIVE,
             BootOption->Description,
             DevicePath,
             BootOption->OptionalData,
             BootOption->OptionalDataSize
             );

  if (!EFI_ERROR (Status)) {
    // Place as default boot option to load
    Status = EfiBootManagerAddLoadOptionVariable (&SetupOption, 0);
    DEBUG ((DEBUG_INFO, "OCR EfiBootManagerAddLoadOptionVariable: %x\n", Status));
  }

  return Status;
}

/**
  Delete One Click Recovery Boot Options if they exist
**/
VOID
DeleteOcrBootOption (
  VOID
  )
{
  EFI_BOOT_MANAGER_LOAD_OPTION *BootOptions;
  UINTN                        BootOptionCount;
  UINTN                        Index;
  EFI_STATUS                   Status;
  OCR_BOOT_SETTINGS            OcrBootSettings;

  OcrBootSettings = GetOcrBootSettings ();

  if (OcrBootSettings.BootOptionExists != BOOT_OPTION_EXISTS_NONE) {
    BootOptions = EfiBootManagerGetLoadOptions (&BootOptionCount, LoadOptionTypeBoot);

    if (BootOptions != NULL) {
      // Remove OCR boot options from load options
      for (Index = 0; Index < BootOptionCount; Index++) {
        if ((StrnCmp(BootOptions[Index].Description, mOcrString, StrLen(mOcrString))) == 0) {
          EfiBootManagerDeleteLoadOptionVariable (BootOptions[Index].OptionNumber, LoadOptionTypeBoot);
        }
      }

      DEBUG((DEBUG_INFO, "Remove OCR Boot options\n"));
      EfiBootManagerFreeLoadOptions (BootOptions, BootOptionCount);
    }

    // remove all previous certificates
    for (Index = 0; Index < MAX_NUM_ROOT_CA_CERTIFICATE; Index++) {
      DeleteOcrX509Certificate (&mOcrTlsAuthConfigGuid[Index]);
    }

    //
    // Update OcrBootSettings variable with Boot Option Exists to None
    //
    OcrBootSettings.BootOptionExists = BOOT_OPTION_EXISTS_NONE;

    Status = gRT->SetVariable (
                    OCR_BOOT_SETTINGS_NAME,
                    &mOcrBootSettingsGuid,
                    EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                    sizeof (OCR_BOOT_SETTINGS),
                    &OcrBootSettings
                    );
    ASSERT_EFI_ERROR (Status);
  }
}

/**
  Is the current Boot Option the One Click Recovery Boot Option

  @retval TRUE   Current Boot Option is One Click Recovery Boot Option
  @retval False  Current Boot Option is not One Click Recovery Boot Option
**/
BOOLEAN
IsCurrentBootOcrBootOption (
  VOID
  )
{
  EFI_STATUS                   Status;
  BOOLEAN                      IsOcrBootOption;
  UINTN                        VarSize;
  UINT16                       BootCurrent;
  CHAR16                       BootXXXX[16];
  EFI_BOOT_MANAGER_LOAD_OPTION CurrentBootOption;
  CHAR16                       *CurrentDevicePath;

  IsOcrBootOption = FALSE;

  VarSize = sizeof (UINT16);
  Status = gRT->GetVariable (
                  L"BootCurrent",
                  &gEfiGlobalVariableGuid,
                  NULL,
                  &VarSize,
                  &BootCurrent
                  );

  if (!EFI_ERROR (Status)) {
    UnicodeSPrint (BootXXXX, sizeof(BootXXXX), L"Boot%04X", BootCurrent);

    Status = EfiBootManagerVariableToLoadOption (BootXXXX, &CurrentBootOption);
    if (!EFI_ERROR (Status)) {

      CurrentDevicePath = ConvertDevicePathToText (CurrentBootOption.FilePath, TRUE, TRUE);
      if (CurrentDevicePath != NULL) {
        DEBUG ((DEBUG_INFO, "Current Boot description: %s\nCurrent Boot DevicePath: %s\n",CurrentBootOption.Description, CurrentBootOption.FilePath));

        // Compare Current Boot option and OCR Boot option
        if ((StrnCmp (mOcrBootOption->Description, CurrentBootOption.Description, MAX_UEFI_BOOT_OPTION_DESC_LENGTH) == 0) &&
            (StrnCmp (mOcrBootOption->DevicePath, CurrentDevicePath, MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH) == 0) &&
            (CompareMem(mOcrBootOption->OptionalData, CurrentBootOption.OptionalData, mOcrBootOption->OptionalDataSize) == 0) &&
            (mOcrBootOption->OptionalDataSize == CurrentBootOption.OptionalDataSize)) {
          IsOcrBootOption = TRUE;
        }
      }
      EfiBootManagerFreeLoadOption (&CurrentBootOption);
    }
  }

  return IsOcrBootOption;
}

/**
  During Ready To Boot Event, Removes One Click Recovery from load options
  and sends status to AMT

  @param[in] Event     Event whose notification function is being invoked
  @param[in] Context   Pointer to the notification function's context
**/
VOID
EFIAPI
OneClickRecoveryReadyToBootService (
  IN EFI_EVENT    Event,
  IN VOID         *Context
  )
{
  EFI_STATUS                   Status;
  EFI_STATUS                   BiosStatus;
  BOOLEAN                      IsOcrBootOption;
  OCR_BOOT_SETTINGS            OcrBootSettings;

  IsOcrBootOption = IsCurrentBootOcrBootOption ();

  if (IsOcrBootOption) {
    DEBUG ((DEBUG_INFO, "Booting OCR Boot Option\n"));
    BiosStatus = EFI_SUCCESS;
  } else {
    BiosStatus = EFI_ABORTED;
  }
  // report Bios Status to AMT base on if we going to boot OCR boot option requested
  Status = ReportBiosStatus (BiosStatus);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_INFO, "OCR failed to report BIOS Status\n"));
  }
  // report PET if were booting OCR Boot Optiona and PET are enabled
  if (AsfIsFwProgressEnabled () && IsOcrBootOption) {
    Status = SendOcrPetAlert (ASF_OCR_EVENT_DATA2_ATTEMPT_TO_BOOT, 0);
  }

  if (!IsOcrBootOption) {
    OcrBootSettings   = GetOcrBootSettings ();
    // Reset System if secure boot was disable for OCR HTTPS Boot but current boot is not OCR.
    if (OcrBootSettings.RestoreSecureBootSetting == RESTORE_SECURE_BOOT_ENABLED) {
      DEBUG ((DEBUG_INFO, "Secure Boot disabled for OCR HTTPS Boot but not booting to OCR HTTPS - Warm Reset!\n"));
      gRT->ResetSystem (EfiResetWarm, EFI_SUCCESS, 0, NULL);
    }
  }

  return;
}

/**
  During Exit Boot Event, sends AMT PET on whether OCR Boot Option Booted

  @param Event     Event whose notification function is being invoked
  @param Context   Pointer to the notification function's context
**/
VOID
EFIAPI
OneClickRecoveryExitBootService (
  IN EFI_EVENT    Event,
  IN VOID         *Context
  )
{
  // report PET if were booting OCR Boot Optiona and PET are enabled
  if (AsfIsFwProgressEnabled () && IsCurrentBootOcrBootOption ()) {
    DEBUG ((DEBUG_INFO, "OCR Boot Option Booted\n"));
    SendOcrPetAlert (ASF_OCR_EVENT_DATA2_EXIT_BOOT_SERVICES, 0);
  }

  DeleteOcrBootOption ();

  gBS->CloseEvent (Event);

  return;
}

/**
  Registers a callback on Exit Boot Service event that will remove One Click Recovery from load options

  @retval EFI_SUCCESS    Callback was successfully registered
  @retval Others         Callback was not registered
**/
EFI_STATUS
EFIAPI
RegisterOneClickRecoveryCallback (
  VOID
  )
{
  EFI_STATUS  Status;
  EFI_EVENT   ReadyToBootServiceEvent;
  EFI_EVENT   ExitBootServiceEvent;

  //
  // Register Ready to Boot Event for One Click Recovery
  //
  Status = EfiCreateEventReadyToBootEx (
             TPL_CALLBACK,
             OneClickRecoveryReadyToBootService,
             NULL,
             &ReadyToBootServiceEvent
             );
  ASSERT_EFI_ERROR (Status);

  //
  // Register Exit Boot Services Event for One Click Recovery
  //
  Status = gBS->CreateEventEx (
                  EVT_NOTIFY_SIGNAL,
                  TPL_NOTIFY,
                  OneClickRecoveryExitBootService,
                  NULL,
                  &gEfiEventExitBootServicesGuid,
                  &ExitBootServiceEvent
                  );
  ASSERT_EFI_ERROR (Status);
  return Status;
}

// List of WinRe Boot option supported Parameter types
STATIC UINT32 mWinReBootOptionParamSupport[] = {
  EfiBootOptionalDataParamType
};

// List of PBA Boot option supported Parameter types
STATIC UINT32 mPbaBootOptionParamSupport[] = {
  EfiFileDeviceParamType,
  BootImageHashSha256ParamType,
  BootImageHashSha384ParamType,
  BootImageHashSha512ParamType,
  EfiBootOptionalDataParamType
};

// List of Https Boot option supported Parameter types
STATIC UINT32 mHttpsBootOptionParamSupport[] = {
  EfiNetworkDevicePathParamType,
  HttpsCertSyncRootCaParamType,
  HttpsCertServerNameParamType,
  HttpsServerNameVerifyMethodParamType,
  HttpsServerCertHashSha256ParamType,
  HttpsServerCertHashSha384ParamType,
  HttpsServerCertHashSha512ParamType,
  HttpsRequestTimeOutParamType,
  HttpsDigestUserNameParamType,
  HttpsDigestPasswordParamType
};

/**
  Check if Parameter is supported by OCR Boot Option Type

  @param[in] BootType   OCR Boot Option Type
  @param[in] ParamType  OCR Parameter Type

  @retval TRUE          Parameter is supported
  @retval FALSE         Parameter isn't supported
**/
BOOLEAN
IsParamSupported (
  IN UINT32    BootType,
  IN UINT32    ParamType
  )
{
  UINT32    *SupportedBootParam;
  UINT32    SupportedBootParamCount;
  UINT32    Index;

  switch (BootType) {
    case WinRe:
      SupportedBootParam = mWinReBootOptionParamSupport;
      SupportedBootParamCount = sizeof (mWinReBootOptionParamSupport) / sizeof (UINT32);
      break;
    case Pba:
      SupportedBootParam = mPbaBootOptionParamSupport;
      SupportedBootParamCount = sizeof (mPbaBootOptionParamSupport) / sizeof (UINT32);
    case Https:
      SupportedBootParam = mHttpsBootOptionParamSupport;
      SupportedBootParamCount = sizeof (mHttpsBootOptionParamSupport) / sizeof (UINT32);
      break;
    default:
      return FALSE;
  }

  for (Index = 0;  Index < SupportedBootParamCount; Index++) {
    if (SupportedBootParam[Index] == ParamType) {
      return TRUE;
    }
  }

  return FALSE;
}

/**
  Setups up Http Device Path

  @param[in]     OcrParamTlv     OCR Parameter TLV
  @param[in,out] BootOption      OCR Boot Option

  @retval EFI_SUCCESS            Successful consume OCR Param
  @retval EFI_INVALID_PARAMETER  Pointer is NULL or Length is too long
  @retval EFI_UNSUPPORTED        Url is not https
**/
EFI_STATUS
NetworkDevicePathParam (
  IN OCR_PARAMETER_TLV        *OcrParamTlv,
  IN OUT OCR_BOOT_OPTION      *BootOption
  )
{
  EFI_STATUS                      Status;
  CHAR16                          *DevicePath;
  EFI_DEVICE_PATH_PROTOCOL        *HttpDevice;
  UINTN                           Length;
  CHAR16                          UriPath[MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH];
  UINTN                           UriLength;

  if ((OcrParamTlv == NULL) || (BootOption == NULL) || (OcrParamTlv->Header.Length > MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH)) {
    return EFI_INVALID_PARAMETER;
  }

  HttpDevice = NULL;
  Status = SearchHttpDevicePath (&HttpDevice);

  if ((!EFI_ERROR (Status)) && (HttpDevice != NULL)) {
    DevicePath = ConvertDevicePathToText (HttpDevice, TRUE, TRUE);

    if (DevicePath == NULL) {
      return EFI_NOT_FOUND;
    }

    if (!IsHttpsUrl ((CHAR8*)OcrParamTlv->Value, OcrParamTlv->Header.Length)) {
      return EFI_UNSUPPORTED;
    }

    Length = StrnLenS (DevicePath, MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH)
              + StrnLenS (L"/Uri()", MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH)
              + OcrParamTlv->Header.Length;

    if (Length > MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH) {
      return EFI_INVALID_PARAMETER;
    }

    AsciiStrnToUnicodeStrS (
      (CHAR8*)OcrParamTlv->Value,
      OcrParamTlv->Header.Length,
      UriPath,
      MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH,
      &UriLength
      );

    UnicodeSPrint (
      BootOption->DevicePath,
      MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH*sizeof(CHAR16),
      L"%s/Uri(%s)",
      DevicePath,
      UriPath
      );
  }

  return Status;
}

/**
  Setups up File Device Path

  @param[in]      OcrParamTlv     OCR Parameter TLV
  @param[in,out]  BootOption      OCR Boot Option

  @retval EFI_SUCCESS                    Successful consume OCR Param
  @retval EFI_INVALID_PARAMETER          Pointer are NULL or Length is too long
**/
EFI_STATUS
FileDeviceParam (
  IN OCR_PARAMETER_TLV        *OcrParamTlv,
  IN OUT OCR_BOOT_OPTION      *BootOption
  )
{
  UINTN                           Length;

  if ((OcrParamTlv == NULL) || (BootOption == NULL) || (OcrParamTlv->Header.Length > MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH)) {
    return EFI_INVALID_PARAMETER;
  }

  AsciiStrnToUnicodeStrS (
    (CHAR8*)OcrParamTlv->Value,
    OcrParamTlv->Header.Length,
    BootOption->DevicePath,
    MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH,
    &Length
    );

  return EFI_SUCCESS;
}

/**
  Setups up Optional Data Parameter for Boot Option

  @param[in]      OcrParamTlv     OCR Parameter TLV
  @param[in,out]  BootOption      OCR Boot Option

  @retval EFI_SUCCESS             Successful consume OCR Param
  @retval EFI_INVALID_PARAMETER   Pointer are NULL or Length is too long
  @retval EFI_OUT_OF_RESOURCES    Out of resources
**/
EFI_STATUS
OptionalDataParam (
  IN OCR_PARAMETER_TLV        *OcrParamTlv,
  IN OUT OCR_BOOT_OPTION      *BootOption
  )
{
  UINT32           BufferSize;
  UINT8            *Buffer;

  if ((OcrParamTlv == NULL) || (BootOption == NULL) || (OcrParamTlv->Header.Length > MAX_UEFI_OPTIONAL_DATA) ||
       (BootOption->OptionalData != NULL && BootOption->OptionalDataSize == 0) ||
       (BootOption->OptionalData == NULL && BootOption->OptionalDataSize != 0)) {
    return EFI_INVALID_PARAMETER;
  }

  if (BootOption->OptionalData == NULL) {
    BufferSize = OcrParamTlv->Header.Length;
    Buffer = AllocatePool (BufferSize);
  } else {
    BufferSize = BootOption->OptionalDataSize + OcrParamTlv->Header.Length;
    Buffer = ReallocatePool (BootOption->OptionalDataSize, BufferSize, BootOption->OptionalData);
  }

  if (Buffer == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  BootOption->OptionalData = Buffer;
  CopyMem ((BootOption->OptionalData + BootOption->OptionalDataSize), OcrParamTlv->Value, OcrParamTlv->Header.Length);
  BootOption->OptionalDataSize = BufferSize;

  return EFI_SUCCESS;
}

/**
  Check if Boot Option was requested and add it.

  @param[in,out] BootOption          OCR Boot Option

  @retval EFI_SUCCESS                Successfully consumed OCR Parameters
  @retval EFI_INVALID_PARAMETER      parameter pointer is null
**/
EFI_STATUS
SetupOcrBootOptionParams (
  IN OUT OCR_BOOT_OPTION        *BootOption
  )
{
  EFI_STATUS           Status;
  OCR_PARAMETER_TLV    *OcrParamTlv;
  UINT32               Index;

  if (BootOption == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  OcrParamTlv = (OCR_PARAMETER_TLV*)mAmtUefiBootOption.ParametersArray;

  for (Index = 0; Index < mAmtUefiBootOption.NumberOfParams; Index++) {
    DEBUG ((DEBUG_INFO, "Index:%d ParamTypeId: %d\n length:%d\n", Index, OcrParamTlv->Header.ParamType.ParamTypeId, OcrParamTlv->Header.Length));

    if (IsParamSupported (mAmtUefiBootOption.UefiBootOptionType, OcrParamTlv->Header.ParamType.ParamTypeId)) {
      switch (OcrParamTlv->Header.ParamType.ParamTypeId) {
        case EfiNetworkDevicePathParamType:
          Status = NetworkDevicePathParam (OcrParamTlv, BootOption);
          if (EFI_ERROR (Status)) {
            return Status;
          }
          break;
        case EfiFileDeviceParamType:
          FileDeviceParam (OcrParamTlv, BootOption);
          break;
        case EfiBootOptionalDataParamType:
          Status = OptionalDataParam (OcrParamTlv, BootOption);
          break;
        case HttpsCertSyncRootCaParamType:
          if (*OcrParamTlv->Value) {
            Status = GetRootCaCertificates ();
          }
          break;
        case EfiDevicePathLenParamType:
        case BootImageHashSha256ParamType:
        case BootImageHashSha384ParamType:
        case BootImageHashSha512ParamType:
        case HttpsCertServerNameParamType:
        case HttpsServerNameVerifyMethodParamType:
        case HttpsServerCertHashSha256ParamType:
        case HttpsServerCertHashSha384ParamType:
        case HttpsServerCertHashSha512ParamType:
        case HttpsRequestTimeOutParamType:
        case HttpsDigestUserNameParamType:
        case HttpsDigestPasswordParamType:
        default:
          break;
      }
    }

    // Increment to next OcrParamTlv
    OcrParamTlv = (OCR_PARAMETER_TLV*)(((UINT8 *)OcrParamTlv) + sizeof (OCR_PARAMETER_TLV_HEADER) + OcrParamTlv->Header.Length);
  }

  return EFI_SUCCESS;
}

/**
  Setup OCR Boot Option if requested from AMT

  @param[in] ME_SETUP             ME Setup Configuration

  @retval EFI_SUCCESS             OCR Boot Option is setup.
  @retval EFI_OUT_OF_RESOURCES    Ran out of resources
  @retval EFI_ABORTED             Boot Option requested is not valid
  @retval EFI_SECURITY_VIOLATION  Secure Boot needs to be enable for OCR WinRe and PBA
**/
EFI_STATUS
OcrBootOptionRequest (
  IN ME_SETUP                   MeSetup
  )
{
  EFI_STATUS                      Status;
  CHAR16*                         Description;
  CHAR16*                         WinReOptionalData;
  UINT8                           SecureBootState;
  UINTN                           VarSize;
  UINT32                          VarAttributes;
  OCR_BOOT_SETTINGS               OcrBootSettings;
  AMT_BOOT_CONTROL                LoadOptionType;
  UINT16                          SpecialCommand;

  WinReOptionalData = L"/RecoveryBCD";
  LoadOptionType.Uint32 = 0;

  mOcrBootOption = AllocateZeroPool (sizeof (OCR_BOOT_OPTION));
  if (mOcrBootOption == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  SpecialCommand = AsfGetSpecialCommand ();

  // Check that system supports requested OCR boot option
  if (SpecialCommand == ASF_INTEL_OEM_FORCE_HTTPS_BOOT_CMD &&
      mAmtUefiBootOption.UefiBootOptionType == Https &&
      MeSetup.OcrBootHttps == 1 &&
      mOcrCap.Bits.OcrBootHttps == ONE_CLICK_RECOVERY_HTTPS_BOOT_CAPABLE) {
    // OCR HTTPS Boot was requested
    Description = L" HTTPS";
    LoadOptionType.Bits.AmtTrigBootToHttps = 1;
  } else if (SpecialCommand == ASF_INTEL_OEM_FORCE_PBA_BOOT_CMD &&
             mAmtUefiBootOption.UefiBootOptionType == Pba &&
             MeSetup.OcrBootPba == 1 &&
             mOcrCap.Bits.OcrBootPba == ONE_CLICK_RECOVERY_PBA_BOOT_CAPABLE) {
    // OCR PBA Boot was requested
    Description = L" PBA";
    LoadOptionType.Bits.AmtTrigBootToPba = 1;
  } else if (SpecialCommand == ASF_INTEL_OEM_FORCE_PBA_BOOT_CMD &&
             mAmtUefiBootOption.UefiBootOptionType == WinRe &&
             MeSetup.OcrBootWinRe == 1 &&
             mOcrCap.Bits.OcrBootWinRe == ONE_CLICK_RECOVERY_WIN_RE_BOOT_CAPABLE) {
    // OCR Win Re Boot was requested
    Description = L" WinRe";
    LoadOptionType.Bits.AmtTrigBootToWinRe = 1;

    // add Optional Data to launch WinRe
    mOcrBootOption->OptionalDataSize = (UINT32) StrSize (WinReOptionalData);
    mOcrBootOption->OptionalData = AllocatePool (mOcrBootOption->OptionalDataSize);
    if (mOcrBootOption->OptionalData == NULL) {
      CancelOcrBootOption ();
      return EFI_OUT_OF_RESOURCES;
    }
    CopyMem (mOcrBootOption->OptionalData, WinReOptionalData, mOcrBootOption->OptionalDataSize);
  } else {
    DEBUG ((DEBUG_INFO, "Boot Option Request is not supported.\n"));
    return EFI_ABORTED;
  }

  // Check to make sure Secure Boot is enabled for PBA or WinRe
  if (mAmtUefiBootOption.UefiBootOptionType == WinRe || mAmtUefiBootOption.UefiBootOptionType  == Pba) {
    VarSize = sizeof (UINT8);
    Status = gRT->GetVariable (
                    EFI_SECURE_BOOT_ENABLE_NAME,
                    &gEfiSecureBootEnableDisableGuid,
                    &VarAttributes,
                    &VarSize,
                    &SecureBootState
                    );
    if (EFI_ERROR (Status)) {
      return Status;
    }

    if (SecureBootState == SECURE_BOOT_DISABLE) {
      DEBUG ((DEBUG_INFO, "OCR PBA or WinRe cannot be setup without Secure Boot Enabled\n"));
      return EFI_SECURITY_VIOLATION;
    }
  }

  // Set Boot Option Description
  Status = CreateOcrBootOptionDescription (Description, mOcrBootOption->Description, MAX_UEFI_BOOT_OPTION_DESC_LENGTH);
  if (EFI_ERROR (Status)) {
    CancelOcrBootOption ();
    return Status;
  }

  if (mAmtUefiBootOption.EfiDevicePathLen != 0) {
    // Convert Device Path back to Unicode
    Status = AsciiStrToUnicodeStrS (
                mAmtUefiBootOption.EfiDevicePath,
                mOcrBootOption->DevicePath,
                MAX_UEFI_BOOT_OPTION_DEV_PATH_LENGTH
                );
    if (EFI_ERROR (Status)) {
      CancelOcrBootOption ();
      return Status;
    }
  }

  Status = SetupOcrBootOptionParams (mOcrBootOption);
  if (EFI_ERROR (Status)) {
    CancelOcrBootOption ();
    return Status;
  }

  DEBUG ((DEBUG_INFO, "OCR Boot request\n  devicepath: %s\n  devicepath len:0x%x\n  UEFItype: 0x%x", mOcrBootOption->DevicePath, mAmtUefiBootOption.EfiDevicePathLen, mAmtUefiBootOption.UefiBootOptionType));
  DEBUG ((DEBUG_INFO, "  numofparam: 0x%x\n length:0x%x\n", mAmtUefiBootOption.NumberOfParams, mAmtUefiBootOption.LengthOfParamsArray));

  Status = AddOcrBootOption (mOcrBootOption);
  if (EFI_ERROR (Status)) {
    CancelOcrBootOption ();
    return Status;
  }

  if (AsfIsFwProgressEnabled ()) {
    Status = SendOcrPetAlert (ASF_OCR_EVENT_DATA2_CSME_BOOT_OPTION_ADDED, (UINT8) LoadOptionType.Uint32);
  }

  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_INFO, "OCR failed to report PET event for adding OCR Boot option\n"));
  }

  //
  // Set variable to delete OCR boot option if system is power off before
  //
  OcrBootSettings = GetOcrBootSettings ();
  OcrBootSettings.BootOptionExists = 1;
  Status = gRT->SetVariable (
                  OCR_BOOT_SETTINGS_NAME,
                  &mOcrBootSettingsGuid,
                  EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  sizeof (OCR_BOOT_SETTINGS),
                  &OcrBootSettings
                  );
  ASSERT_EFI_ERROR (Status);

  Status = RegisterOneClickRecoveryCallback ();
  if (EFI_ERROR (Status)) {
    CancelOcrBootOption ();
    return Status;
  }


  return Status;
}

/**
  This routine disables Secure Boot if requested for One Click Recovery.

  @param[in] MeSetup      ME Setup Configuration

  @retval EFI_SUCCESS     Successful
  @retval EFI_ABORTED     Unable to get Secure Boot EFI Variable
**/
EFI_STATUS
OcrDisableSecureBootState (
  IN ASF_BOOT_OPTIONS  AsfBootOptions
  )
{
  EFI_STATUS           Status;
  UINTN                VarSize;
  UINT32               VarAttributes;
  ME_SETUP             MeSetup;
  UINT8                SecureBootState;
  OCR_BOOT_SETTINGS    OcrBootSettings;
  BOOLEAN              EnforceSecureBoot;
  BOOLEAN              OcrHttpsBoot;

  OcrBootSettings   = GetOcrBootSettings ();
  EnforceSecureBoot = (AsfBootOptions.SpecialCommandParamLowByte & ENFORCE_SECURE_BOOT) == ENFORCE_SECURE_BOOT;;
  OcrHttpsBoot      = AsfBootOptions.SpecialCommand == ASF_INTEL_OEM_FORCE_HTTPS_BOOT_CMD;

  VarSize = sizeof (ME_SETUP);
  Status = gRT->GetVariable (
                L"MeSetup",
                &gMeSetupVariableGuid,
                NULL,
                &VarSize,
                &MeSetup
                );

  if (EFI_ERROR (Status)) {
    return Status;
  }

  VarSize = sizeof (UINT8);
  Status = gRT->GetVariable (
                  EFI_SECURE_BOOT_ENABLE_NAME,
                  &gEfiSecureBootEnableDisableGuid,
                  &VarAttributes,
                  &VarSize,
                  &SecureBootState
                  );
  if (EFI_ERROR (Status)) {
    return EFI_ABORTED;
  }

  if (mOcrCap.Bits.OcrAmtDisSecBoot == ONE_CLICK_RECOVERY_DIS_SEC_BOOT_CAPABLE &&
      MeSetup.OcrAmtDisSecBoot == 1 &&
      SecureBootState == SECURE_BOOT_ENABLE &&
      OcrHttpsBoot &&
      !EnforceSecureBoot) {
    // Secure Boot needs to be disabled if were doing One Click Recovery HTTPS Boot and Enforce Secure Boot is not set
    SecureBootState = SECURE_BOOT_DISABLE;

    Status = gRT->SetVariable (
                    L"SecureBootEnable",
                    &gEfiSecureBootEnableDisableGuid,
                    VarAttributes,
                    sizeof (UINT8),
                    &SecureBootState
                    );
    ASSERT_EFI_ERROR (Status);

    // Set variable to restore previous secure boot state
    OcrBootSettings.RestoreSecureBootSetting = RESTORE_SECURE_BOOT_ENABLED;
    Status = gRT->SetVariable (
                  OCR_BOOT_SETTINGS_NAME,
                  &mOcrBootSettingsGuid,
                  EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  sizeof (OCR_BOOT_SETTINGS),
                  &OcrBootSettings
                  );
    ASSERT_EFI_ERROR (Status);
    DEBUG ((DEBUG_INFO, "Secure Boot disabled for OCR HTTPS Boot - Cold Reset!\n"));
    gRT->ResetSystem (EfiResetCold, EFI_SUCCESS, 0, NULL);
  }

  return EFI_SUCCESS;
}

/**
  This routine restores Secure Boot for One Click Recovery.

  @retval EFI_SUCCESS     Successful
  @retval EFI_ABORTED     Unable to get Secure Boot EFI Variable
**/
EFI_STATUS
OcrRestoreSecureBootState (
  VOID
  )
{
  EFI_STATUS           Status;
  UINTN                VarSize;
  UINT32               VarAttributes;
  UINT8                SecureBootState;
  OCR_BOOT_SETTINGS    OcrBootSettings;
  BOOLEAN              EnforceSecureBoot;
  BOOLEAN              OcrHttpsBoot;

  VarSize           = sizeof (UINT8);
  OcrBootSettings   = GetOcrBootSettings ();
  EnforceSecureBoot = (AsfGetSpecialCmdParamLowByte () & ENFORCE_SECURE_BOOT) == ENFORCE_SECURE_BOOT;
  OcrHttpsBoot      = (AsfGetSpecialCommand () == ASF_INTEL_OEM_FORCE_HTTPS_BOOT_CMD);

  Status = gRT->GetVariable (
                  EFI_SECURE_BOOT_ENABLE_NAME,
                  &gEfiSecureBootEnableDisableGuid,
                  &VarAttributes,
                  &VarSize,
                  &SecureBootState
                  );
  if (EFI_ERROR (Status)) {
    return EFI_ABORTED;
  }

  if (OcrBootSettings.RestoreSecureBootSetting == RESTORE_SECURE_BOOT_ENABLED &&
      SecureBootState == SECURE_BOOT_DISABLE &&
      !(OcrHttpsBoot && !EnforceSecureBoot)) {
    // Secure boot need to be re-enable from previous One Click Recovery HTTPS Boot
    SecureBootState = SECURE_BOOT_ENABLE;
    OcrBootSettings.RestoreSecureBootSetting = RESTORE_SECURE_BOOT_NONE;
    Status = gRT->SetVariable (
                    L"SecureBootEnable",
                    &gEfiSecureBootEnableDisableGuid,
                    VarAttributes,
                    VarSize,
                    &SecureBootState
                    );
    ASSERT_EFI_ERROR (Status);

    Status = gRT->SetVariable (
                  OCR_BOOT_SETTINGS_NAME,
                  &mOcrBootSettingsGuid,
                  EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  sizeof (OCR_BOOT_SETTINGS),
                  &OcrBootSettings
                  );
    ASSERT_EFI_ERROR (Status);
    DEBUG ((DEBUG_INFO, "Secure Boot settings restored after OCR HTTPS Boot - Cold Reset!\n"));
    gRT->ResetSystem (EfiResetCold, EFI_SUCCESS, 0, NULL);
  }

  return EFI_SUCCESS;
}

/**
  The Intel One Click Recovery Setup main function.

  The function does the necessary work to Setup the One Click Recovery feature.

  @retval     EFI_SUCCESS       One Click Recovery tasks have been ran
  @retval     EFI_UNSUPPORTED   One Click Recovery is not supported
**/
EFI_STATUS
EFIAPI
OneClickRecoveryMain (
  VOID
  )
{
  EFI_STATUS                      Status;
  UEFI_BOOT_OPTION                *UefiBootOptions;
  UINT16                          NumOfUefiBootOptions;
  ME_SETUP                        MeSetup;
  UINTN                           VariableSize;

  DEBUG ((DEBUG_INFO, "OneClickRecovery setup\n"));

  VariableSize = sizeof (ME_SETUP);
  Status = gRT->GetVariable (
                L"MeSetup",
                &gMeSetupVariableGuid,
                NULL,
                &VariableSize,
                &MeSetup
                );

  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Restore Secure Boot State from pre-existing OCR HTTPS
  OcrRestoreSecureBootState ();

  // Delete pre-existing OCR Boot Options
  DeleteOcrBootOption ();

  // Check for a pending OCR request and set it up
  Status = OcrBootOptionRequest (MeSetup);

  // If OCR boot is setup, skip syncing available boot options and boot states
  if (EFI_ERROR (Status)) {
    SetUefiBootOptionsState (MeSetup);

    // Allocate Boot Options list
    NumOfUefiBootOptions = 0;
    UefiBootOptions = AllocateZeroPool (MAX_UEFI_BOOT_OPTIONS * sizeof (UEFI_BOOT_OPTION));

    if (UefiBootOptions == NULL) {
      return EFI_OUT_OF_RESOURCES;
    }

    // Add PBA Boot Options
    if (MeSetup.OcrBootPba == 1 && mOcrCap.Bits.OcrBootPba == ONE_CLICK_RECOVERY_PBA_BOOT_CAPABLE) {
      AddOemPbaBootOptions (UefiBootOptions, &NumOfUefiBootOptions);
    }

    // Add WinRe Boot Options
    if (MeSetup.OcrBootWinRe == 1 && mOcrCap.Bits.OcrBootWinRe == ONE_CLICK_RECOVERY_WIN_RE_BOOT_CAPABLE) {
      AddWinReBootOptions (UefiBootOptions, &NumOfUefiBootOptions);
    }

    Status = AsfUpdateUefiBootOptions (UefiBootOptions, NumOfUefiBootOptions);

    if (UefiBootOptions != NULL) {
      FreePool(UefiBootOptions);
    }
  }

  return EFI_SUCCESS;
}

/**
  Saves OCR Uefi Boot Option from AMT.

  Needs to Be called before Clear Boot Options.

  @retval     EFI_SUCCESS       Saved Boot Option
**/
EFI_STATUS
EFIAPI
OneClickRecoverySaveUefiBootOption (
  IN ASF_BOOT_OPTIONS           AsfBootOptions
  )
{
  EFI_STATUS                      Status;

  // Disable Secure Boot if requested
  OcrDisableSecureBootState (AsfBootOptions);

  // Get Asf UEFI Boot Option
  Status = AsfGetUefiBootParameters (&mAmtUefiBootOption);

  if (AsfBootOptions.BootOptionsMaskByte2 & FORCE_PROGRESS_EVENTS) {
    SendOcrPetAlert (ASF_OCR_EVENT_DATA2_BOOT_PARAMETER_RECEIVED, 0);
  }

  return Status;
}

/**
  Entry point of the Intel One Click Recovery Setup DXE Driver

  Installs the One Click Recovery Setup Protocol for other functions to locate and use

  @param[in] ImageHandle          Handle for this drivers loaded image protocol.
  @param[in] SystemTable          EFI system table.

  @retval     EFI_SUCCESS       The protocol has installed successfully
  @retval     EFI_UNSUPPORTED   The protocol is not supported
  @retval     Others            The protocol did not install successfully
**/
EFI_STATUS
EFIAPI
OneClickRecoveryEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_STATUS    Status;

  mOcrCap = OneClickRecoveryCapabilities ();

  if (!IsOcrSupported ()) {
    return EFI_UNSUPPORTED;
  }

  ZeroMem ((VOID *) &mAmtUefiBootOption, sizeof (UEFI_BOOT_OPTION_PARAMETER));

  Status = gBS->InstallMultipleProtocolInterfaces (
                  &ImageHandle,
                  &gOneClickRecoveryProtocolGuid,
                  &mOneClickRecoveryProtocol,
                  NULL
                  );

  ASSERT_EFI_ERROR (Status);
  DEBUG ((DEBUG_INFO, "OneClickRecovery Protocol Install Status: %r\n", Status));

  return Status;
}
