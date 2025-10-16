/** @file
  Platform Setup Routines

@copyright
  INTEL CONFIDENTIAL
  Copyright 2010 - 2020 Intel Corporation.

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
#include <Library/PciSegmentLib.h>
#include <Guid/GlobalVariable.h>
#include <Protocol/Wdt.h>
#include <Library/BaseMemoryLib.h>
#include <Protocol/HiiString.h>

#include <Txt.h>
#include <TxtInfoHob.h>
#include <IndustryStandard/SmBios.h>
#include <Protocol/Smbios.h>
#include <PlatformBoardId.h>
#include <Protocol/I2cIo.h>
#include <Library/GpioLib.h>
#include <SystemConfigVariable.h>

#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DebugLib.h>
#include <BootState.h>
#include <Protocol/MePlatformGetResetType.h>
#include <Protocol/UsbIo.h>
#include <IndustryStandard/Usb.h>
#include <Library/GbeLib.h>
#include <Library/PeiDxeBoardIdsLib.h>
#include <CpuPcieHob.h>
// AMI_OVERRIDE_START >>> For AMI setup style
#include <Library/EcMiscLib.h>
#include "AmiSetupPrivate.h"
// AMI_OVERRIDE_END <<< For AMI setup style

//
// ME/AMT Protocol
//
#include <Protocol/HeciProtocol.h>
#include "MeSetup.h"
#include <CoreBiosMsg.h>
#include <IccSetupData.h>
#include <Library/DxeMeLib.h>
#include <Register/PchRegs.h>
#include <Uefi/UefiSpec.h>
#include <Protocol/PlatformSpecificResetFilter.h>
#include <Library/UefiRuntimeLib.h>
#include <PchResetPlatformSpecific.h>
#include <Library/EcLib.h>
// AMI_OVERRIDE_START >>> Fix building error
#include <Library/HobLib.h>
// AMI_OVERRIDE_END <<< Fix building error

#include <Protocol\AmiSmbios.h>  //Add the Customer SMBIOS feacture
EFI_GUID gAmiSmbiosProtocolGuid = { 0x5e90a50d, 0x6955, 0x4a49, { 0x90, 0x32, 0xda, 0x38, 0x12, 0xf8, 0xe8, 0xe5 } }; //Add the Customer SMBIOS feacture
UINT8      *ReadSMBIOSString (UINT8* TypeStrucPtr, UINT8 StrIndex);

extern BOOLEAN   mMeReset;
extern BOOLEAN   gIccReset;

//
// BCD to Decimal Conversion
//
#define BCD_TO_DECIMAL(A)           (((((A) >> 4) & 0xF) * 10) + ((A) & 0xF))

GLOBAL_REMOVE_IF_UNREFERENCED EFI_HII_HANDLE            gPsHiiHandle = INVALID_HII_HANDLE;

//
// LAN PHY Revision definitions
//
#define LAN_PHY_REV_TC 0xA0
#define LAN_PHY_REV_A0 0xA1
#define LAN_PHY_REV_A1 0xA2
#define LAN_PHY_REV_A2 0xA3
#define LAN_PHY_REV_A3 0xA4
#define LAN_PHY_REV_B1 0xA5
#define LAN_PHY_REV_B2 0xA6

typedef struct _LAN_PHY_INFO {
  UINT16 LanPhyRev;
  char *LanPhyString;
} LAN_PHY_INFO;

#pragma pack(push, 1)
typedef struct {
  UINT8       ReportId;
  struct
  {
    UINT16  Width;
    UINT16  Height;
  } Dimensions;
  UINT8       BitDepth;
  UINT8       Orientation : 2;
  UINT8       SupportsCS : 1;
  UINT8       : 5; // padding
  UINT8       NumberOfBuffers;
  UINT8       NumberOfButtons;
  UINT8       NumberOfFingers;
  UINT8       NumberOfFrontLights;
  UINT32      FirmwareVersion;
  UINT32      PipSizeInBytes;
} HID_FEATURE_REPORT_DISPLAY_ATTRIBUTES;
#pragma pack(pop)

LAN_PHY_INFO LanPhyInfoTable[] = {
  {LAN_PHY_REV_TC, "(TC Stepping)"},
  {LAN_PHY_REV_A0, "(A0 Stepping)"},
  {LAN_PHY_REV_A1, "(A1 Stepping)"},
  {LAN_PHY_REV_A2, "(A2 Stepping)"},
  {LAN_PHY_REV_A3, "(A3 Stepping)"},
  {LAN_PHY_REV_B1, "(B1 Stepping)"},
  {LAN_PHY_REV_B2, "(B2 Stepping)"}
};

/**
  Determine if TXT supported on a platform based on CPU and PCH TXT capability

  @retval True          if TXT  supported on the platform

**/

BOOLEAN
IsTxtSupportedOnPlatform(
  VOID
  )
{
  TXT_INFO_HOB                  *HobList;
  TXT_INFO_DATA                 *TxtInfoData;

  HobList = NULL;
  TxtInfoData = NULL;
  ///
  /// Find TXT HOB
  ///
  HobList = (TXT_INFO_HOB *) GetFirstGuidHob (&gTxtInfoHobGuid);
  if (HobList == NULL) {
    return FALSE;
  }
  TxtInfoData = &HobList->Data;
  if (TxtInfoData == NULL) {
    return FALSE;
  }
  if (TxtInfoData->ProcessorIsTxtCapable && TxtInfoData->ChipsetIsTxtCapable)
    return TRUE;
  else
    return FALSE;
}

VOID
EFIAPI
CallbackGetLanPhyRevision (
  IN  EFI_EVENT   Event,
  IN  VOID        *Context
  );

// AMI_OVERRIDE_START >>> For AMI setup style
VOID
InstallPlatfromReset (
  VOID
  );

VOID
InitPlatformSetupCallback (
  VOID
  );

VOID
RcProcessEnterSetup (
  VOID
  )
{
  EFI_STATUS           Status;
  UINTN                VariableSize;
  SA_SETUP             SaSetup;
  ME_SETUP             MeSetup;
  CPU_SETUP            CpuSetup;
  PCH_SETUP            PchSetup;
  SI_SETUP             SiSetup;
  SETUP_DATA           SetupData;
  AMI_WRAPPER_SETUP    AmiWrapperSetup;


  VariableSize = sizeof (SETUP_DATA);
  Status = gRT->GetVariable (
                  L"Setup",
                  &gSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SetupData
                  );
  ASSERT_EFI_ERROR (Status);

  Status = gRT->SetVariable (
                  L"ColdReset",
                  &gSetupVariableGuid,
                  EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  VariableSize,
                  &SetupData
                  );
  ASSERT_EFI_ERROR (Status);

  VariableSize = sizeof (SA_SETUP);
  Status = gRT->GetVariable (
                  L"SaSetup",
                  &gSaSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SaSetup
                  );
  ASSERT_EFI_ERROR (Status);

  Status = gRT->SetVariable (
                  L"SaColdReset",
                  &gSaSetupVariableGuid,
                  EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  VariableSize,
                  &SaSetup
                  );
  ASSERT_EFI_ERROR (Status);

  VariableSize = sizeof (ME_SETUP);
  Status = gRT->GetVariable (
                  L"MeSetup",
                  &gMeSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &MeSetup
                  );
  ASSERT_EFI_ERROR (Status);

  Status = gRT->SetVariable (
                  L"MeColdReset",
                  &gMeSetupVariableGuid,
                  EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  VariableSize,
                  &MeSetup
                  );
  ASSERT_EFI_ERROR (Status);

  VariableSize = sizeof (CPU_SETUP);
  Status = gRT->GetVariable (
                  L"CpuSetup",
                  &gCpuSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &CpuSetup
                  );
  ASSERT_EFI_ERROR (Status);

  Status = gRT->SetVariable (
                  L"CpuColdReset",
                  &gCpuSetupVariableGuid,
                  EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  VariableSize,
                  &CpuSetup
                  );
  ASSERT_EFI_ERROR (Status);

  VariableSize = sizeof (PCH_SETUP);
  Status = gRT->GetVariable (
                  L"PchSetup",
                  &gPchSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &PchSetup
                  );
  ASSERT_EFI_ERROR (Status);

  Status = gRT->SetVariable (
                  L"PchColdReset",
                  &gPchSetupVariableGuid,
                  EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  VariableSize,
                  &PchSetup
                  );
  ASSERT_EFI_ERROR (Status);

  VariableSize = sizeof (SI_SETUP);
  Status = gRT->GetVariable(
                  L"SiSetup",
                  &gSiSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SiSetup
                  );
  ASSERT_EFI_ERROR(Status);

  Status = gRT->SetVariable(
                  L"SiColdReset",
                  &gSiSetupVariableGuid,
                  EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  VariableSize,
                  &SiSetup
                  );
  ASSERT_EFI_ERROR(Status);

  VariableSize = sizeof (AMI_WRAPPER_SETUP);
  Status = gRT->GetVariable(
                  L"AmiWrapperSetup",
                  &gAmiWrapperSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &AmiWrapperSetup
                  );
  ASSERT_EFI_ERROR(Status);

  Status = gRT->SetVariable(
                  L"AmiWrapperColdReset",
                  &gAmiWrapperSetupVariableGuid,
                  EFI_VARIABLE_BOOTSERVICE_ACCESS,
                  VariableSize,
                  &AmiWrapperSetup
                  );
  ASSERT_EFI_ERROR(Status);
}

VOID
MeResetHook (
  VOID
  )
{
  EFI_STATUS        Status;
  UINTN             VariableSize;
  AMI_WRAPPER_SETUP AmiWrapperSetup;
  AMI_WRAPPER_SETUP AmiWrapperCurrentData;

  VariableSize = sizeof (AMI_WRAPPER_SETUP);
  Status = gRT->GetVariable (
                  L"AmiWrapperColdReset",
                  &gAmiWrapperSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &AmiWrapperSetup
                  );

  VariableSize = sizeof (AMI_WRAPPER_SETUP);
  Status = gRT->GetVariable(
                  L"AmiWrapperSetup",
                  &gAmiWrapperSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &AmiWrapperCurrentData
                  );
  if (EFI_ERROR(Status)) return;

  if (AmiWrapperCurrentData.TpmDeviceSelection != AmiWrapperSetup.TpmDeviceSelection) {
    mMeReset = TRUE;

    if (AmiWrapperCurrentData.TpmDeviceSelection == 1) {
      PttHeciSetState(TRUE);
    }
    else {
      PttHeciSetState(FALSE);
    }
  }
  return;
}
// AMI_OVERRIDE_END <<< For AMI setup style

/**
  Display ICC Profile Data

  @retval   EFI_SUCCESS       - Function successfully finishes.
**/
EFI_STATUS
EFIAPI
DisplayIccProfileData (
  VOID
  )
{
  ICC_SETUP_DATA IccSetup;
  EFI_STRING     RequestString;

  //
  // Icc Setup variable will be created only if we enter into Bios Setup.
  // Expose All the Icc Setup Data to BIOS CONFIG TOOL irrespective of the variable presence
  //
  HiiGetBrowserData (&gIccGuid, ICC_SETUP_DATA_C_NAME, sizeof (ICC_SETUP_DATA), (UINT8 *)&IccSetup);
  IccSetup.AllowAdvancedOptions  = DISPLAY;
  IccSetup.ShowFrequency = DISPLAY;
  IccSetup.ShowSpread    = DISPLAY;

  gRT->SetVariable (
         ICC_SETUP_DATA_C_NAME,
         &gIccGuid,
         EFI_VARIABLE_BOOTSERVICE_ACCESS,
         sizeof (IccSetup),
         &IccSetup
         );

  RequestString = NULL;
  HiiSetBrowserData (&gIccGuid, ICC_SETUP_DATA_C_NAME, sizeof (ICC_SETUP_DATA), (UINT8 *)&IccSetup, RequestString);

  return EFI_SUCCESS;
}

/**
  Acquire the string associated with the Index from smbios structure and return it.
  The caller is responsible for free the string buffer.

  @param    OptionalStrStart  The start position to search the string
  @param    Index             The index of the string to extract
  @param    String            The string that is extracted

  @retval   EFI_SUCCESS       The function returns EFI_SUCCESS always.
**/
EFI_STATUS
GetSmBiosStringByIndex (
  IN   CHAR8                   *OptionalStrStart,
  IN   UINT8                   Index,
  OUT  CHAR8                   **String
  )
{
  UINTN          StrSize;

  if (Index == 0) {
    *String = AllocateZeroPool (sizeof (CHAR8));
    return EFI_SUCCESS;
  }

  StrSize = 0;
  do {
    Index--;
    OptionalStrStart += StrSize;
    StrSize           = AsciiStrSize (OptionalStrStart);
  } while (OptionalStrStart[StrSize] != 0 && Index != 0);

  *String = AllocatePool (StrSize);
  ASSERT (*String != NULL);
  if (*String != NULL) {
    CopyMem (*String, OptionalStrStart, StrSize);
  }
  return EFI_SUCCESS;
}

//U0T02#4 2021.9.29-S
//----------------------------------------------------------------------------
//
// Procedure:   ReadSMBIOSString
//
// Description: Get the SMBIOS String data by type
//
// Input:
//		TypeStrucPtr - Which the SMBIOS string data you need.
//
//		StrIndex - Check which Offset string you need.
//
//		Example :
//		System Product name
//		Type : 0x01
//		Offset : The Product name string is the second string so the vale is 1. ( counter start from 0)
//
// Output:
//
//----------------------------------------------------------------------------
UINT8 *ReadSMBIOSString (UINT8* TypeStrucPtr, UINT8 StrIndex)
{
  UINT8  *temp;

  if (StrIndex == 0) {
    //TRACE((-1, "Invalided StrIndex = %d\n", StrIndex));
    return NULL;
  }

  StrIndex --;  //  1 based. so minus 1.

  temp = TypeStrucPtr + *(TypeStrucPtr + 0x01);  //Length offset is alway 0x01

  while(StrIndex != 0){
  //
  // Not First String.
  //
    if(*temp==0){
      //
      //Next String.
      //
      StrIndex = StrIndex-1;
    }
    temp++;
  }

  return temp;
}
//U0T02#4 2021.9.29-E
//U0T02#4+ >>
EFI_STATUS
EcIbFree ()
{
  UINT8   Status;
  do {
      Status = IoRead8(0x66);
      IoWrite8(0x80, 0xEB);
  } while (Status & 2);
  return EFI_SUCCESS;
}
 
EFI_STATUS
EcObFull ()
{
  UINT8    Status;
  do {
      Status = IoRead8(0x66);
      IoWrite8(0x80, 0xEC);
  } while (!(Status & 1));
 
  return EFI_SUCCESS;
}
//U0T02#4+ <<
/**
  Platform Setup Callback

  @param[in] Event         - Event based on EFI_SETUP_ENTER_GUID.
  @param[in] Context       - Pointer to the notification function's context.

**/
VOID
EFIAPI
PlatformSetupCallback (
  IN EFI_EVENT Event,
  IN VOID *Context
  )
{
  EFI_STATUS                      Status;
  UINT8                           StrIndex;
  CHAR8                           *NewString;
  UINT8                           RevisionHigh;
  UINT8                           RevisionLow;
  BOOLEAN                         BoardInfo;
  BOOLEAN                         BiosInfo;
  EFI_SMBIOS_HANDLE               SmbiosHandle;
  EFI_SMBIOS_PROTOCOL             *Smbios;
  SMBIOS_TABLE_TYPE2              *Type2Record;
  SMBIOS_TABLE_TYPE0              *Type0Record;
  EFI_SMBIOS_TABLE_HEADER         *Record;
  UINTN                           Index;
  EFI_STRING                      BoardNameString;
  //U0T02#4 2021.9.29-S
  UINT8                           *SmbiosString;
  UINT8			                      *TypeStrucPtr;
  UINT16		                      TypeDataSize;
  static AMI_SMBIOS_PROTOCOL *SmbiosProtocol = NULL;
  //U0T02#4 2021.9.29-E
  UINT8                           *UuidNum;       //[U0T02#4]++ Add System UUID Number item to Main page.
  SMBIOS_TABLE_TYPE1              *Type1Record;    //[U0T02#4]++ Add System UUID Number item to Main page.
  
  gBS->CloseEvent (Event);
  BoardInfo = FALSE;
  BiosInfo = FALSE;

  Status = gBS->LocateProtocol (
                  &gEfiSmbiosProtocolGuid,
                  NULL,
                  (VOID **) &Smbios
                  );
  if (EFI_ERROR (Status)) {
    return ;
  }

  SmbiosHandle = SMBIOS_HANDLE_PI_RESERVED;
  do {
    Status = Smbios->GetNext (Smbios, &SmbiosHandle, NULL, &Record, NULL);
    if (EFI_ERROR (Status)) {
      break;
    }

  //[U0T02#4]++ Start: Add System UUID Number item to Main page.
    if (Record->Type == EFI_SMBIOS_TYPE_SYSTEM_INFORMATION) {
      Type1Record = (SMBIOS_TABLE_TYPE1 *) Record;
      //Update UUID
      UuidNum = (UINT8 *)&Type1Record->Uuid;
      InitString (gPsHiiHandle,STRING_TOKEN (STR_SYSTEM_UUID_VALUE),L"%02X%02X%02X%02X-%02X%02X-%02X%02X-%02X%02X-%02X%02X%02X%02X%02X%02X",
            UuidNum[3],UuidNum[2],UuidNum[1],UuidNum[0],UuidNum[5],UuidNum[4],UuidNum[7],UuidNum[6],
            UuidNum[8],UuidNum[9],UuidNum[10],UuidNum[11],UuidNum[12],UuidNum[13],UuidNum[14],UuidNum[15]);
    }
  //[U0T02#4]++ End // Add System UUID Number item to Main page.

    if (Record->Type == EFI_SMBIOS_TYPE_BASEBOARD_INFORMATION) {
      Type2Record = (SMBIOS_TABLE_TYPE2 *) Record;
      //Update Board Name
      StrIndex = Type2Record->ProductName;
      GetSmBiosStringByIndex ((CHAR8*)((UINT8*)Type2Record + Type2Record->Hdr.Length), StrIndex, &NewString);
      InitString (gPsHiiHandle,STRING_TOKEN (STR_BOARD_NAME_VALUE),L"%a%",NewString);
      FreePool (NewString);

      BoardNameString = HiiGetString (gPsHiiHandle, STRING_TOKEN (STR_BOARD_NAME_VALUE), NULL);

      //Update Board ID
      if (BoardNameString != NULL) {
        for (Index = 0; Index < mSizeOfmBoardIndex; Index++) {
          if (StrCmp((CHAR16*)BoardNameString, mBoardIdIndex[Index]) == 0) {
            InitString (gPsHiiHandle,STRING_TOKEN (STR_BOARD_ID_VALUE),L"0x%X",Index);
            break;
          }
        }
      }

      //Update Fab ID
      StrIndex = Type2Record->Version;
      GetSmBiosStringByIndex ((CHAR8*)((UINT8*)Type2Record + Type2Record->Hdr.Length), StrIndex, &NewString);
      InitString (gPsHiiHandle,STRING_TOKEN (STR_FAB_ID_VALUE),L"%a%",NewString);
      FreePool (NewString);
      BoardInfo = TRUE;
    }
    if (Record->Type == EFI_SMBIOS_TYPE_BIOS_INFORMATION) {
      Type0Record = (SMBIOS_TABLE_TYPE0 *) Record;
      //Update EC FirmwareMajorRelease
      RevisionHigh = Type0Record->EmbeddedControllerFirmwareMajorRelease;
      //Update EC FirmwareMinorRelease
      RevisionLow = Type0Record->EmbeddedControllerFirmwareMinorRelease;
      InitString (gPsHiiHandle,STRING_TOKEN (STR_CHIP_EC_REV_VALUE),L"%02d%a%02d",RevisionHigh,".",RevisionLow);
      switch (PcdGet8 (PcdEcEspiFlashSharingMode)) {
        case 1:
          InitString (gPsHiiHandle,STRING_TOKEN (STR_ESPI_SHARING_MODE_VALUE),L"%s",L"SAF");
          break;
        case 2:
          InitString (gPsHiiHandle,STRING_TOKEN (STR_ESPI_SHARING_MODE_VALUE),L"%s",L"MAF");
          break;
        case 0:
        default:
          InitString (gPsHiiHandle,STRING_TOKEN (STR_ESPI_SHARING_MODE_VALUE),L"%s",L"G3");
      }
      BiosInfo = TRUE;
    }
  } while (!(BoardInfo && BiosInfo));

// AMI_OVERRIDE_START >>> show RC revision
//U0T02#4 >>
  //RevisionHigh = PcdGet8 (PcdEcMajorRevision);
  //RevisionLow = PcdGet8 (PcdEcMinorRevision);
  IoWrite8 (0x66, 0x80);
  EcIbFree();
  IoWrite8 (0x62, 0x08);
  EcObFull();
  RevisionHigh = IoRead8(0x62);
    
  EcIbFree();
  IoWrite8 (0x66, 0x80);
  EcIbFree();
  IoWrite8 (0x62, 0x09);
  EcObFull();
  RevisionLow = IoRead8(0x62);
//U0T02#4 <<
  DEBUG ((DEBUG_INFO, "PlatformSetupCallback:: RevisionHigh = %d RevisionLow = %d \n",RevisionHigh,RevisionLow));
  InitString (gPsHiiHandle,STRING_TOKEN (STR_CHIP_EC_REV_VALUE),L"%02d%a%02d",RevisionHigh,".",RevisionLow);
// AMI_OVERRIDE_END <<< show RC revision

//U0T02#4 2021.9.29-S
   if (SmbiosProtocol == NULL){
      Status = gBS->LocateProtocol( &gAmiSmbiosProtocolGuid, NULL, (VOID **)&SmbiosProtocol );
      if (EFI_ERROR(Status)){
          return;
      }
    }
  Status = SmbiosProtocol->SmbiosReadStrucByType(
                                 1,
                                 1,
                                 &TypeStrucPtr,
                                 &TypeDataSize);
  if (EFI_ERROR(Status)) {
  	return ;
  }

  SmbiosString = ReadSMBIOSString(TypeStrucPtr, ((SMBIOS_SYSTEM_INFO*)TypeStrucPtr)->SerialNumber);
  if (SmbiosString != NULL) {
    InitString(gPsHiiHandle, STRING_TOKEN(STR_SERIAL_NUMBER_NAME_VALUE), L"%a", SmbiosString);//-Serial Number
  }                            
//U0T02#4 2021.9.29-E

}

// AMI_OVERRIDE_START >>> No need to show SETUP data revision in AMI setup items
#if 0
VOID
UpdateSetUpVarRevisionString (
  EFI_HII_HANDLE HiiHandle
  )
{
  EFI_STATUS Status;
  SA_SETUP SaSetup;
  CPU_SETUP CpuSetup;
  PCH_SETUP PchSetup;
  ME_SETUP MeSetup;
  SI_SETUP SiSetup;
  SETUP_DATA SetupData;
  UINTN VarSize;

  VarSize = sizeof (ME_SETUP);
  Status = gRT->GetVariable (
                  L"MeSetup",
                  &gMeSetupVariableGuid,
                  NULL,
                  &VarSize,
                  &MeSetup
                  );

  if (!EFI_ERROR (Status)) {
    InitString (
      HiiHandle,
      STRING_TOKEN (STR_ME_SETUP_REVISION_VALUE),
      L"%d",
      MeSetup.Revision
      );
  }

  VarSize = sizeof (CPU_SETUP);
  Status = gRT->GetVariable (
                  L"CpuSetup",
                  &gCpuSetupVariableGuid,
                  NULL,
                  &VarSize,
                  &CpuSetup
                  );

  if (!EFI_ERROR (Status)) {
    InitString (
      HiiHandle,
      STRING_TOKEN (STR_CPU_SETUP_REVISION_VALUE),
      L"%d",
      CpuSetup.Revision
      );
  }

  VarSize = sizeof (SA_SETUP);
  Status = gRT->GetVariable (
                  L"SaSetup",
                  &gSaSetupVariableGuid,
                  NULL,
                  &VarSize,
                  &SaSetup
                  );

  if (!EFI_ERROR (Status)) {
    InitString (
      HiiHandle,
      STRING_TOKEN (STR_SA_SETUP_REVISION_VALUE),
      L"%d",
      SaSetup.Revision
      );
  }

  VarSize = sizeof (PCH_SETUP);
  Status = gRT->GetVariable (
                  L"PchSetup",
                  &gPchSetupVariableGuid,
                  NULL,
                  &VarSize,
                  &PchSetup
                  );

  if (!EFI_ERROR (Status)) {
    InitString (
      HiiHandle,
      STRING_TOKEN (STR_PCH_SETUP_REVISION_VALUE),
      L"%d",
      PchSetup.Revision
      );
  }

  VarSize = sizeof (SI_SETUP);
  Status = gRT->GetVariable (
                  L"SiSetup",
                  &gSiSetupVariableGuid,
                  NULL,
                  &VarSize,
                  &SiSetup
                  );

  if (!EFI_ERROR (Status)) {
    InitString (
      HiiHandle,
      STRING_TOKEN (STR_SI_SETUP_REVISION_VALUE),
      L"%d",
      SiSetup.Revision
      );
  }

  VarSize = sizeof (SETUP_DATA);
  Status = gRT->GetVariable (
                  L"Setup",
                  &gSetupVariableGuid,
                  NULL,
                  &VarSize,
                  &SetupData
                  );

  if (!EFI_ERROR (Status)) {
    InitString (
      HiiHandle,
      STRING_TOKEN (STR_SETUP_DATA_REVISION_VALUE),
      L"%d",
      SetupData.Revision
      );
  }
}
#endif
// AMI_OVERRIDE_END <<< No need to show SETUP data revision in AMI setup items

/**
  Update PD Information

  @param[in] HiiHandle    HiiHandle Handle to HII database

**/
VOID
UpdatePDInformation (
  IN EFI_HII_HANDLE         HiiHandle
  )
{
  EFI_STATUS            Status;
  UINT8                 DataBuffer [PD_INFORMATION_LEN];

  DEBUG ((DEBUG_INFO, "<UpdatePDInformation> - Start\n"));

  //
  // PD 0
  //
  SetMem (DataBuffer, PD_INFORMATION_LEN, 0);
  Status = GetPDInformation (0, DataBuffer);

  //
  // if success then update string
  //
  if (Status == EFI_SUCCESS) {
    switch (PcdGet8 (PcdTcssPdType)) {
      case TcssPdTypeCypress:
        DEBUG ((DEBUG_INFO, "PD type is Cypress\n"));
        // Update information for Cypress TCSS PD
        InitString (
          HiiHandle,
          STRING_TOKEN (STR_PD0_APPLICATION_NAME_VALUE),
          L"%c%c",
          DataBuffer [0],
          DataBuffer [1]
          );

        InitString (
          HiiHandle,
          STRING_TOKEN (STR_PD0_EXTERNAL_CIRCUIT_SPECIFIC_VERSION_VALUE),
          L"%d",
          DataBuffer [2]
          );

        InitString (
          HiiHandle,
          STRING_TOKEN (STR_PD0_VERSION_VALUE),
          L"%d.%d",
          ((DataBuffer [3] >> 4) & 0x0F),
          (DataBuffer [3] & 0x0F)
          );
        break;
      case TcssPdTypeTi:
        DEBUG ((DEBUG_INFO, "PD type is TI\n"));
        // Update information for TI TCSS PD
        InitString (
          HiiHandle,
          STRING_TOKEN (STR_PD0_VERSION_VALUE),
          L"%02X%02X.%02X.%02X",
          DataBuffer [3],
          DataBuffer [2],
          DataBuffer [1],
          DataBuffer [0]
          );
        break;
      default:
        DEBUG ((DEBUG_WARN, "PD type unknown\n"));
        break;
    }
  }

  //
  // PD 1
  //
  SetMem (DataBuffer, PD_INFORMATION_LEN, 0);
  Status = GetPDInformation (1, DataBuffer);

  //
  // if success then update string
  //
  if (Status == EFI_SUCCESS) {
    switch (PcdGet8 (PcdTcssPdType)) {
      case TcssPdTypeCypress:
        // Update information for Cypress TCSS PD
        InitString (
          HiiHandle,
          STRING_TOKEN (STR_PD1_APPLICATION_NAME_VALUE),
          L"%c%c",
          DataBuffer [0],
          DataBuffer [1]
          );

        InitString (
          HiiHandle,
          STRING_TOKEN (STR_PD1_EXTERNAL_CIRCUIT_SPECIFIC_VERSION_VALUE),
          L"%d",
          DataBuffer [2]
          );

          InitString (
            HiiHandle,
            STRING_TOKEN (STR_PD1_VERSION_VALUE),
            L"%d.%d",
            ((DataBuffer [3] >> 4) & 0x0F),
            (DataBuffer [3] & 0x0F)
            );
        break;
      case TcssPdTypeTi:
        // Update information for TI TCSS PD
        InitString (
          HiiHandle,
          STRING_TOKEN (STR_PD1_VERSION_VALUE),
          L"%02X%02X.%02X.%02X",
          DataBuffer [3],
          DataBuffer [2],
          DataBuffer [1],
          DataBuffer [0]
          );
        break;
      default:
        break;
    }
  }

  DEBUG ((DEBUG_INFO, "<UpdatePDInformation> - End\n"));
}

/**
  Initialize Platform Strings

  @param[in] HiiHandle    HiiHandle Handle to HII database
  @param[in] Class        Indicates the setup class

**/
VOID
InitPlatformStrings (
  EFI_HII_HANDLE HiiHandle,
  UINT16         Class
  )
{
  EFI_STATUS            Status;
  UINTN                 VariableSize;
// AMI_OVERRIDE_START >>> Tse handle it.
#if 0
  EFI_BOOT_MODE         BootMode;
#endif
// AMI_OVERRIDE_END <<< Tse handle it.
  ME_INFO_SETUP_DATA    MeInfoSetupData;
  UINT8                 *FwMeSku[] = {
     (UINT8 *) ME_FW_IMAGE_TYPE_CONSUMER_STRING,
     (UINT8 *) ME_FW_IMAGE_TYPE_CORPORATE_STRING,
     (UINT8 *) ME_FW_IMAGE_TYPE_UNIDENTIFIED_STRING,
  };
  UINT8                 *MeFwSkuValue;
// AMI_OVERRIDE_START <<< Tse handle it.
#if 0
  EFI_EVENT             SetupEnterEvent;
  VOID                  *pSetupRegistration;
  EFI_EVENT             PlatformSetupEvent;
  VOID                  *Registration;
  BOOLEAN               IsTriggeredAtSetupMenu;
#endif
// AMI_OVERRIDE_END <<< Tse handle it.
  BOOLEAN               HiiDataExport;
  BOOLEAN               XmlCliEnabled;
  CPU_PCIE_HOB          *CpuPcieHob;
  FLASH_PARTITION_DATA  PartitionIdData;

  ///
  /// Get CpuPcieHob HOB
  ///
  CpuPcieHob = NULL;
  CpuPcieHob = (CPU_PCIE_HOB *)GetFirstGuidHob(&gCpuPcieHobGuid);
  if (CpuPcieHob != NULL) {
    InitString (
      HiiHandle,
      STRING_TOKEN (STR_DEKEL_FIRMWARE_VERSION_VALUE),
      L"%d.%d",
      CpuPcieHob->DekelFwVersionMajor,
      CpuPcieHob->DekelFwVersionMinor
    );
  }

// APTIOV_OVERRIDE_RC_START : It's done at once in TSE
#if 0
  if (Class == MAIN_FORM_SET_CLASS) {
#else
  if (Class == SETUP_FORM_SET_CLASS) {
#endif
// APTIOV_OVERRIDE_RC_END

    DEBUG ((DEBUG_INFO, "<InitPlatformStrings>"));
    HiiDataExport = FALSE;
    XmlCliEnabled = FALSE;

    //
    // Preserve HiiHandle to access Strings in callbacks
    //
    if (gPsHiiHandle == INVALID_HII_HANDLE) {
      gPsHiiHandle = HiiHandle;
    }

    VariableSize = sizeof (ME_INFO_SETUP_DATA);
    Status = gRT->GetVariable (
                    L"MeInfoSetup",
                    &gMeInfoSetupGuid,
                    NULL,
                    &VariableSize,
                    &MeInfoSetupData
                    );
    if (!EFI_ERROR (Status)) {
      InitString (
        HiiHandle,
        STRING_TOKEN (STR_ME_FW_REV_VALUE),
        L"%d.%d.%d.%d",
        MeInfoSetupData.MeMajor,
        MeInfoSetupData.MeMinor,
        MeInfoSetupData.MeHotFix,
        MeInfoSetupData.MeBuildNo
        );
    }


// AMI_OVERRIDE_START >>> Tse handle it.
#if 0
    //
    // Check if InitPlatformStrings is triggered via mSetupEnterGuid
    //
    IsTriggeredAtSetupMenu = FALSE;
    VariableSize = sizeof(SETUP_DATA);
    Status = gRT->GetVariable (
                    L"Setup",
                    &gSetupVariableGuid,
                    NULL,
                    &VariableSize,
                    &mSetupData
                    );
    ASSERT_EFI_ERROR(Status);
    if (!EFI_ERROR (Status) && mSetupData.FastBoot) {
      BootMode = GetBootModeHob();
      if ((mSetupData.SkipHIIUpdate) &&
          ((BootMode == BOOT_WITH_MINIMAL_CONFIGURATION) ||
           (BootMode == BOOT_ON_S4_RESUME) ||
           (BootMode == BOOT_ASSUMING_NO_CONFIGURATION_CHANGES))) {
        IsTriggeredAtSetupMenu = TRUE;
      }
    }

    //
    // Call routine to calculate LAN PHY Revision when entering Setup UI
    //
    if (IsTriggeredAtSetupMenu == TRUE) {
      PlatformSetupCallback (NULL, NULL);
      CallbackGetLanPhyRevision (NULL, NULL);
    } else {
      Status = gBS->CreateEvent (
                      EVT_NOTIFY_SIGNAL,
                      TPL_CALLBACK,
                      PlatformSetupCallback,
                      NULL,
                      &PlatformSetupEvent
                      );
      ASSERT_EFI_ERROR (Status);

      Status = gBS->RegisterProtocolNotify (
                      &gSetupEnterGuid,
                      PlatformSetupEvent,
                      &Registration
                      );
      ASSERT_EFI_ERROR (Status);

      Status = gBS->CreateEvent (
                      EVT_NOTIFY_SIGNAL,
                      TPL_CALLBACK,
                      CallbackGetLanPhyRevision,
                      NULL,
                      &SetupEnterEvent
                      );
      ASSERT_EFI_ERROR(Status);

      Status = gBS->RegisterProtocolNotify (
                      &gSetupEnterGuid,
                      SetupEnterEvent,
                      &pSetupRegistration
                      );
      ASSERT_EFI_ERROR(Status);
    }
#endif
// AMI_OVERRIDE_END <<< Tse handle it.

    if (mMeSetup.MeImageType == ME_IMAGE_CONSUMER_SKU_FW) {
      MeFwSkuValue = FwMeSku[0];
    } else if (mMeSetup.MeImageType == ME_IMAGE_CORPORATE_SKU_FW) {
      MeFwSkuValue = FwMeSku[1];
    } else  {
      MeFwSkuValue = FwMeSku[2];
    }
    InitString (
      HiiHandle,
      STRING_TOKEN (STR_ME_FW_SKU_VALUE),
      L"%a",
      MeFwSkuValue
      );

    Status = HeciGetImageFwVersionMsg (FTP_PARTITION_NAME_PMCP, &PartitionIdData);
    if (!EFI_ERROR (Status)) {
      InitString (
        HiiHandle,
        STRING_TOKEN (STR_PMC_FW_REV_VALUE),
        L"%d.%d.%d.%d",
        PartitionIdData.Version.Major,
        PartitionIdData.Version.Minor,
        PartitionIdData.Version.Hotfix,
        PartitionIdData.Version.Build
        );
    }

    //
    // Platform/PCH TXT capability
    //
    if (IsTxtSupportedOnPlatform() == TRUE) {
      InitString (
        HiiHandle,
        STRING_TOKEN (STR_PLATFORM_TXT_VALUE),
        L"%a",
        "Supported"
        );
    } else {
      InitString (
        HiiHandle,
        STRING_TOKEN (STR_PLATFORM_TXT_VALUE),
        L"%a",
        "Unsupported"
        );
    }

    //
    // Production Type
    //
    if (MmioRead32(TXT_PUBLIC_BASE + 0x200) & BIT31) {
      InitString (
        HiiHandle,
        STRING_TOKEN (STR_PRODUCTION_TYPE_VALUE),
        L"%a",
        "Production"
        );
    } else {
      InitString (
        HiiHandle,
        STRING_TOKEN (STR_PRODUCTION_TYPE_VALUE),
        L"%a",
        "Pre-Production"
        );
    }

    //
    // if HiiExport variable is present bios will update the BoardID, FabID, KSC version and LanPhyversion without entering into setup
    //
// AMI_OVERRIDE_START >>> Tse handle it.
#if 0
    if (HiiDataExport || XmlCliEnabled) {
#endif
// AMI_OVERRIDE_END <<< Tse handle it.
      PlatformSetupCallback (NULL, NULL);
      CallbackGetLanPhyRevision (NULL, NULL);
      DisplayIccProfileData ();
// AMI_OVERRIDE_START >>> Tse handle it.
#if 0
    }
#endif
// AMI_OVERRIDE_END <<< Tse handle it.
// APTIOV_OVERRIDE_RC_START : It's done at once in TSE
#if 0
  } else if (Class == ADVANCED_FORM_SET_CLASS) {
    DEBUG ((DEBUG_INFO, "<InitPlatformStrings> - Advanced Form\n"));
#endif
// APTIOV_OVERRIDE_RC_END
    UpdatePDInformation (HiiHandle);
  }

// AMI_OVERRIDE_START >>> No need to show SETUP data revision in AMI setup items. >>
#if 0
  UpdateSetUpVarRevisionString (HiiHandle);
#endif
// AMI_OVERRIDE_END <<< No need to show SETUP data revision in AMI setup items. <<
// AMI_OVERRIDE_START >>> For AMI setup style
  InstallPlatfromReset ();
  InitPlatformSetupCallback();
// AMI_OVERRIDE_END <<< For AMI setup style
}

/**
  Retrieves LAN PHY Revision

  @param[in] Event         - Event based on EFI_SETUP_ENTER_GUID.
  @param[in] Context       - Pointer to the notification function's context.

**/
VOID
EFIAPI
CallbackGetLanPhyRevision (
  IN  EFI_EVENT   Event,
  IN  VOID        *Context
  )
{
  EFI_STATUS      Status;
  UINT16          LanPhyRev;
  UINTN           Index;
  BOOLEAN         LanPhyRevisionUpdated;

  LanPhyRev = 0;
  LanPhyRevisionUpdated = FALSE;

  //
  // Get Phy Version
  //
    Status = GbeGetLanPhyRevision (&LanPhyRev);
  if (Status == EFI_NOT_FOUND) {
    return;
  }
  //
  // Close event, so it will not be invoked again.
  //
  gBS->CloseEvent (Event);

  if (EFI_ERROR (Status)) {
    return;
  }

  //
  // LAN PHY Revision
  //
  if (LanPhyRev) {
    for (Index = 0; Index < (sizeof (LanPhyInfoTable) / sizeof (LAN_PHY_INFO)); Index++) {
      if ((UINT8) LanPhyRev == LanPhyInfoTable[Index].LanPhyRev) {
        InitString (
          gPsHiiHandle,
          STRING_TOKEN (STR_LAN_PHY_REV_VALUE),
          L"%02x %a",
          (UINT8) LanPhyRev,
          LanPhyInfoTable[Index].LanPhyString
          );
        LanPhyRevisionUpdated = TRUE;
        break;
      }
    }

    if (LanPhyRevisionUpdated == FALSE) {
      InitString (
        gPsHiiHandle,
        STRING_TOKEN (STR_LAN_PHY_REV_VALUE),
        L"%02x",
        (UINT8) LanPhyRev
        );
    }
  }

  return;
}

/**
  Determines if Full Sku ME is present.

  @retval TRUE     if fullSku ME is present

**/
BOOLEAN
IsFullSkuMePresent (
  VOID
  )
{
  EFI_STATUS        Status;
  HECI_PROTOCOL     *Heci;
  UINT32            MeMode;
  BOOLEAN           RetVal;

  RetVal = FALSE;
  Status = gBS->LocateProtocol (
                  &gHeciProtocolGuid,
                  NULL,
                  (VOID **) &Heci
                  );
  if (!EFI_ERROR (Status)) {
    Status = Heci->GetMeMode (&MeMode);
    //
    // ASSERT_EFI_ERROR (Status);
    //
    if (!EFI_ERROR (Status)) {
      if (MeMode == ME_MODE_NORMAL) {
        RetVal = TRUE;
      }
    }
  }

  return RetVal;
}

/**
  Determines if SusPwrDnAck needs to be set.
  For IbexPeak Platform with EC support, SusPwrDnAck should be to set.

  @retval TRUE        if SusPwrDnAck needs to be set

**/
BOOLEAN
CheckIfSetSusPwrDnAck (
  VOID
  )
{
  EFI_STATUS          Status;
  UINTN               VariableSize;
  SETUP_VOLATILE_DATA SetupVolatileData;
  BOOLEAN             SusPwrDnAck;

  SusPwrDnAck  = FALSE;

  VariableSize = sizeof (SETUP_VOLATILE_DATA);
  Status = gRT->GetVariable (
                  L"SetupVolatileData",
                  &gSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SetupVolatileData
                  );
  ASSERT_EFI_ERROR (Status);

  if (!EFI_ERROR (Status)) {
    if ((SetupVolatileData.PlatformFlavor == FlavorMobile) ||
        (SetupVolatileData.PlatformFlavor == FlavorEmbedded)) {
      SusPwrDnAck = TRUE;
    }
  }

  return SusPwrDnAck;
}

/**
  Platform Reset function

  @param[in] PlatformResetType          Reset type aligned with EFI_RESET_TYPE

  @retval EFI_RESET_TYPE                final reset type aligned with EFI_RESET_TYPE

**/
EFI_RESET_TYPE
PlatformReset (
  IN  EFI_RESET_TYPE       PlatformResetType
  )
{
  EFI_STATUS               Status;
  UINTN                    VariableSize;

  //
  // Reset Flag
  //
  BOOLEAN                  GlobalResetRequired = FALSE;
  BOOLEAN                  PowerCycleResetRequired = FALSE;

  SETUP_DATA               CurrentData;
  SETUP_DATA               SetupData;
  SA_SETUP                 SaCurrentData;
  SA_SETUP                 SaSetup;
  CPU_SETUP                CpuCurrentData;
  CPU_SETUP                CpuSetup;
  PCH_SETUP                PchCurrentData;
  PCH_SETUP                PchSetup;
  SI_SETUP                 SiSetup;
  SI_SETUP                 SiCurrentData;
  EFI_HANDLE               Handle;

  VariableSize = sizeof (SETUP_DATA);
  Status = gRT->GetVariable (
                  L"Setup",
                  &gSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SetupData
                  );
  //
  // ASSERT_EFI_ERROR (Status);
  //
  if (EFI_ERROR (Status)) {
    return PlatformResetType;
  }

  VariableSize = sizeof (SA_SETUP);
  Status = gRT->GetVariable (
                  L"SaSetup",
                  &gSaSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SaSetup
                  );
  if (EFI_ERROR (Status)) {
    return PlatformResetType;
  }

  VariableSize = sizeof (CPU_SETUP);
  Status = gRT->GetVariable (
                  L"CpuSetup",
                  &gCpuSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &CpuSetup
                  );
  if (EFI_ERROR (Status)) {
    return PlatformResetType;
  }

  VariableSize = sizeof (PCH_SETUP);
  Status = gRT->GetVariable (
                  L"PchSetup",
                  &gPchSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &PchSetup
                  );
  if (EFI_ERROR (Status)) {
    return PlatformResetType;
  }


  VariableSize = sizeof (SI_SETUP);
  Status = gRT->GetVariable(
                  L"SiSetup",
                  &gSiSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SiSetup
                  );
  if (EFI_ERROR(Status)) {
    return PlatformResetType;
  }

  VariableSize = sizeof (SETUP_DATA);
  Status = gRT->GetVariable (
                  L"ColdReset",
                  &gSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &CurrentData
                  );
  if (EFI_ERROR (Status)) {
    return PlatformResetType;
  }

  VariableSize = sizeof (SA_SETUP);
  Status = gRT->GetVariable (
                  L"SaColdReset",
                  &gSaSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SaCurrentData
                  );
  if (EFI_ERROR (Status)) {
    return PlatformResetType;
  }

  VariableSize = sizeof (CPU_SETUP);
  Status = gRT->GetVariable (
                  L"CpuColdReset",
                  &gCpuSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &CpuCurrentData
                  );
  if (EFI_ERROR (Status)) {
    return PlatformResetType;
  }

  VariableSize = sizeof (PCH_SETUP);
  Status = gRT->GetVariable (
                  L"PchColdReset",
                  &gPchSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &PchCurrentData
                  );
  if (EFI_ERROR (Status)) {
    return PlatformResetType;
  }


  VariableSize = sizeof (SI_SETUP);
  Status = gRT->GetVariable(
                  L"SiColdReset",
                  &gSiSetupVariableGuid,
                  NULL,
                  &VariableSize,
                  &SiCurrentData
                  );
  if (EFI_ERROR(Status)) {
    return PlatformResetType;
  }

  //
  // Checks if silicon setup variables has been modified
  //
  if (CompareMem(&PchSetup, &PchCurrentData, sizeof(PchSetup)) != 0 ||
      CompareMem(&CpuSetup, &CpuCurrentData, sizeof(CpuSetup)) != 0 ||
      CompareMem(&SaSetup, &SaCurrentData, sizeof(SaSetup)) != 0 ||
      CompareMem(&SiSetup, &SiCurrentData, sizeof(SiSetup)) != 0
     ) {
    //
    // Install gPlatformConfigChangeProtocolGuid
    //
    Handle = NULL;
    gBS->InstallProtocolInterface(
      &Handle,
      &gPlatformConfigChangeProtocolGuid,
      EFI_NATIVE_INTERFACE,
      NULL
      );
  }

  //
  // Change boot mode for critical setup questions.
  //
// AMI_OVERRIDE_START >>> For AMI setup style
#if 0
  if ((PchSetup.SataInterfaceMode != PchCurrentData.SataInterfaceMode) ||
      (SetupData.PxeRom != CurrentData.PxeRom) ||
      (SetupData.EfiNetworkSupport != CurrentData.EfiNetworkSupport)
#else
#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1) // CSM_SUPPORT turn off will build errors.
  if ((PchSetup.SataInterfaceMode != PchCurrentData.SataInterfaceMode) ||
      (SetupData.PxeOpRom != CurrentData.PxeOpRom)
#else
  if ((PchSetup.SataInterfaceMode != PchCurrentData.SataInterfaceMode)
#endif
#endif
// AMI_OVERRIDE_END <<< For AMI setup style
     ) {
    //
    // Delete BootState variable to force next boot is FullConfiguration boot
    // Boot option enumeration only happens in FullConfiguration boot
    //
    gRT->SetVariable (
           BOOT_STATE_VARIABLE_NAME,
           &gBootStateGuid,
           0,
           0,
           NULL
           );
  }

  if ((SaSetup.EnableVtd != SaCurrentData.EnableVtd) ||
      (PchSetup.PchHdAudio != PchCurrentData.PchHdAudio) ||
      (CpuSetup.Txt != CpuCurrentData.Txt) ||
      (SaSetup.GTTSize != SaCurrentData.GTTSize) ||
      (SaSetup.IgdDvmt50PreAlloc != SaCurrentData.IgdDvmt50PreAlloc) ||
      (SaSetup.MaxTolud != SaCurrentData.MaxTolud) ||
      (SaSetup.InternalGraphics != SaCurrentData.InternalGraphics) ||
      (SaSetup.PrimaryDisplay != SaCurrentData.PrimaryDisplay) ||
      (SaSetup.SpdProfileSelected != SaCurrentData.SpdProfileSelected) ||
      (CpuSetup.BiosGuardToolsInterface != CpuCurrentData.BiosGuardToolsInterface)
      ) {
    PowerCycleResetRequired = TRUE;
  }

// AMI_OVERRIDE_START >>> For AMI setup style
  MeResetHook ();
// AMI_OVERRIDE_END <<< For AMI setup style

  if (mMeReset
    ) {
    GlobalResetRequired = TRUE;
  }

  if (gIccReset) {
    PowerCycleResetRequired = TRUE;
  }

  if ((CpuSetup.ConfigTdpLevel != CpuCurrentData.ConfigTdpLevel) ||
     (CpuSetup.ConfigTdpLock != CpuCurrentData.ConfigTdpLock) ||
     (CpuSetup.Custom1TurboActivationRatio != CpuCurrentData.Custom1TurboActivationRatio) ||
     (CpuSetup.Custom2TurboActivationRatio != CpuCurrentData.Custom2TurboActivationRatio) ||
     (CpuSetup.Custom3TurboActivationRatio != CpuCurrentData.Custom3TurboActivationRatio)
    ) {
    PowerCycleResetRequired = TRUE;
  }

  //
  // CrashLog variable set in PMC needs a G3 or global reset to clear it up.
  //
  if ((SetupData.EnableCrashLog != CurrentData.EnableCrashLog) ||
      (SetupData.CrashLogOnAllReset != CurrentData.CrashLogOnAllReset)) {
    GlobalResetRequired = TRUE;
  }

// AMI_OVERRIDE_START >>> show debug message
  DEBUG ((DEBUG_INFO, "PlatformReset: GlobalResetRequired = %x, PowerCycleResetRequired = %x.\n", GlobalResetRequired, PowerCycleResetRequired));
// AMI_OVERRIDE_END <<< show debug message

  //
  // Doesn't need to do platform special reset
  //
  if (GlobalResetRequired) {
    return EfiResetPlatformSpecific;
  } else if (PowerCycleResetRequired) {
    return EfiResetCold;
  }

  return PlatformResetType;
}



VOID
InitBoardStrings (
  EFI_HII_HANDLE  HiiHandle,
  UINT16          Class
  )
{
  return;
}

/**
  ThermalFunctionCallback() is called when we enter Thermal Configuration Form
  When "Enable All Thermal Functions" setup option value is changed then it updated
  as below:
   "Enable All Thermal Functions" is enabled it enables:
     1. Memory Thermal Management
     2. Active Trip Points
     3. Critical Trip Points
   "Enable All Thermal Functions" option is disabled then "Memory Thermal Management",
   Active ,Critical Trip Points option is disabled
**/

EFI_STATUS
EFIAPI
ThermalFunctionCallback (
//AMI_OVERRIDE_START >>> EIP370013 : Modify TBT setup to AMI setup style
#if 0
  IN CONST EFI_HII_CONFIG_ACCESS_PROTOCOL *This,
  IN EFI_BROWSER_ACTION                   Action,
  IN EFI_QUESTION_ID                      KeyValue,
  IN UINT8                                Type,
  IN EFI_IFR_TYPE_VALUE                   *Value,
  OUT EFI_BROWSER_ACTION_REQUEST          *ActionRequest
#else
  AMI_HII_CALLBACK_PARAMETERS   *CallbackValues
#endif
//AMI_OVERRIDE_END <<< For AMI setup style
  )
{
  SA_SETUP    *SaSetup;
  SETUP_DATA  SetupData;
  UINTN       VarSize;
  EFI_STATUS  Status;
  EFI_STRING  RequestString;
//AMI_OVERRIDE_START >>> For AMI setup style
  EFI_BROWSER_ACTION          Action;
  EFI_QUESTION_ID             KeyValue;
  EFI_IFR_TYPE_VALUE          *Value;
  EFI_BROWSER_ACTION_REQUEST  *ActionRequest;
//AMI_OVERRIDE_END <<< For AMI setup style

//AMI_OVERRIDE_START >>> For AMI setup style
  Action                  = CallbackValues->Action;
  KeyValue                = CallbackValues->QuestionId;
  Value                   = CallbackValues->Value;
  ActionRequest           = CallbackValues->ActionRequest;
//AMI_OVERRIDE_END <<< For AMI setup style
  RequestString = NULL;

  if (Action != EFI_BROWSER_ACTION_CHANGING && Action != EFI_BROWSER_ACTION_CHANGED) {
    return EFI_UNSUPPORTED;
  }

  VarSize = sizeof (SA_SETUP);
  SaSetup = AllocatePool (VarSize);
  ASSERT (SaSetup != NULL);
  if (SaSetup == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  //
  //   "Enable All Thermal Functions" option is enabled then "Memory Thermal Management" option is enabled
  //   "Enable All Thermal Functions" option is disabled then "Memory Thermal Management" option is disabled
  //
  Status = HiiGetBrowserData (&gSaSetupVariableGuid, L"SaSetup", VarSize, (UINT8 *) SaSetup);
  ASSERT_EFI_ERROR (Status);
  if (!EFI_ERROR (Status)) {
    if(!(SaSetup->MemoryThermalManagement == Value->u8) ) {
      SaSetup->MemoryThermalManagement = Value->u8;
      RequestString = NULL;
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SA_SETUP, MemoryThermalManagement),sizeof(SaSetup->MemoryThermalManagement));

      if (RequestString != NULL) {
        Status = HiiSetBrowserData (&gSaSetupVariableGuid, L"SaSetup", VarSize, (UINT8 *) SaSetup, RequestString);
        ASSERT_EFI_ERROR (Status);
        FreePool (RequestString);
      }
    }
  }

  VarSize = sizeof(SETUP_DATA);
  Status = HiiGetBrowserData(&gSetupVariableGuid, L"Setup", VarSize, (UINT8 *) &SetupData);
  ASSERT_EFI_ERROR(Status);

  //
  //   "Enable All Thermal Functions" option is enabled  then  "Active Trip Points", "Critical Trip Points"  option is enabled
  //   "Enable All Thermal Functions" option is disabled then  "Active Trip Points", "Critical Trip Points" option is disabled
  //
  if (!EFI_ERROR (Status)) {
    if(!(SetupData.DisableActiveTripPoints == Value->u8) ) {
      SetupData.DisableActiveTripPoints = Value->u8;
      RequestString = NULL;
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, DisableActiveTripPoints),sizeof(SetupData.DisableActiveTripPoints));

      if (RequestString != NULL) {
        Status = HiiSetBrowserData (&gSetupVariableGuid, L"Setup", VarSize, (UINT8 *) &SetupData, RequestString);
        ASSERT_EFI_ERROR (Status);
        FreePool (RequestString);
      }
    }

    if(!(SetupData.DisableCriticalTripPoints == Value->u8) ) {
      SetupData.DisableCriticalTripPoints = Value->u8;
      RequestString = NULL;
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, DisableCriticalTripPoints),sizeof(SetupData.DisableCriticalTripPoints));
    }
    if (RequestString != NULL) {
      Status = HiiSetBrowserData (&gSetupVariableGuid, L"Setup", VarSize, (UINT8 *) &SetupData, RequestString);
      ASSERT_EFI_ERROR (Status);
      FreePool (RequestString);
    }
  }
  FreePool (SaSetup);
  return Status;
}



/**
  setup reset call back function

  @param[in] ResetType            UEFI defined reset type.
  @param[in] ResetStatus          The status code for the reset.
  @param[in] DataSize             The size of ResetData in bytes.
  @param[in] ResetData            Optional element used to introduce a platform specific reset.
                                  The exact type of the reset is defined by the EFI_GUID that follows
                                  the Null-terminated Unicode string.
**/
VOID
EFIAPI
PlatformSetupResetCallback (
  IN EFI_RESET_TYPE           ResetType,
  IN EFI_STATUS               ResetStatus,
  IN UINTN                    DataSize,
  IN VOID                     *ResetData OPTIONAL
  )
{
  static BOOLEAN              IsExecuted;
  EFI_RESET_TYPE              OrgResetType;
  PCH_RESET_DATA              NewResetData;


  if (IsExecuted) return;
  IsExecuted = TRUE;

  DEBUG ((DEBUG_INFO,"PlatformSetupResetCallback() Executed\n"));


  OrgResetType = ResetType;
  ResetType = PlatformReset (ResetType);
  if(OrgResetType == ResetType) return;

  DEBUG((DEBUG_INFO,"new ResetType is %d\n",ResetType));

  if(ResetType != EfiResetPlatformSpecific) {
    gRT->ResetSystem (ResetType, EFI_SUCCESS, 0, NULL);
  } else {
    DataSize = sizeof (PCH_RESET_DATA);
    CopyMem (&NewResetData.Guid, &gPchGlobalResetGuid, sizeof (EFI_GUID));
    StrCpyS (NewResetData.Description, PCH_RESET_DATA_STRING_MAX_LENGTH, PCH_PLATFORM_SPECIFIC_RESET_STRING);
    gRT->ResetSystem (EfiResetPlatformSpecific, EFI_SUCCESS, DataSize, &NewResetData);
  }
}

/**
  Hook the system reset to properly reset function for platform setup reset

  @param[in]  Event     Event whose notification function is being invoked
  @param[in]  Context   Pointer to the notification function's context
**/
VOID
EFIAPI
OnResetFilterInstall (
  IN EFI_EVENT                      Event,
  IN VOID                           *Context
  )
{
  EFI_STATUS                      Status;
  EFI_RESET_NOTIFICATION_PROTOCOL *ResetNotify;

  Status = gBS->LocateProtocol (&gEdkiiPlatformSpecificResetFilterProtocolGuid, NULL, (VOID **) &ResetNotify);
  if (!EFI_ERROR (Status)) {
    Status = ResetNotify->RegisterResetNotify (ResetNotify, PlatformSetupResetCallback);
    if (Event) gBS->CloseEvent (Event);
  }

}

/**
  add a reset filter protocol call back for setup exit funciton

**/
VOID
InstallPlatfromReset (
  VOID
  )
{
  VOID   *Registration;

  EfiCreateProtocolNotifyEvent (
    &gEdkiiPlatformSpecificResetFilterProtocolGuid,
    TPL_CALLBACK,
    OnResetFilterInstall,
    NULL,
    &Registration
    );
// AMI_OVERRIDE_START >>> For AMI setup style
  RcProcessEnterSetup ();
// AMI_OVERRIDE_END <<< For AMI setup style
}

/**
  Initializes xHCI ACPI Path Name and String Length

  @retval EFI_SUCCESS            Successfully completed updates.
  @retval EFI_NOT_FOUND          Setup data not found.
  @retval EFI_OUT_OF_RESOURCES   Allocation failure for Setup data.
**/
EFI_STATUS
SdevXhciAcpiPathNameUpdate (
  VOID
  )
{
  SETUP_DATA              *CurrentUserSetupData;
  UINTN                   VarSize;
  EFI_STATUS              Status;
  EFI_STRING              RequestString             = NULL;
  UINT16                  Device1AcpiPathName[]     = L"\\_SB.PC00.XHCI.RHUB.HS00.CRGB";
  UINT16                  Device2AcpiPathName[]     = L"\\_SB.PC00.XHCI.RHUB.HS01.CIR";

  VarSize              = sizeof (SETUP_DATA);
  CurrentUserSetupData = AllocatePool (VarSize);
  ASSERT (CurrentUserSetupData != NULL);

  if (CurrentUserSetupData == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  Status = HiiGetBrowserData (&gSetupVariableGuid, L"Setup", VarSize, (UINT8 *) CurrentUserSetupData);
  ASSERT_EFI_ERROR (Status);
  if (Status != TRUE) {
    FreePool (CurrentUserSetupData);
    return EFI_NOT_FOUND;
  }

  ///
  /// Populate xHCI Device 1 ACPI Path Name and Length with default value
  ///
  if (CurrentUserSetupData->SdevXhciAcpiPathNameDevice1[0] == 0x0) {
    ZeroMem (CurrentUserSetupData->SdevXhciAcpiPathNameDevice1, sizeof (CurrentUserSetupData->SdevXhciAcpiPathNameDevice1));
    CurrentUserSetupData->SdevXhciAcpiPathStringLength[0] = (UINT16) (StrLen (Device1AcpiPathName) + 1);
    CopyMem (CurrentUserSetupData->SdevXhciAcpiPathNameDevice1, Device1AcpiPathName, StrSize (Device2AcpiPathName));
  }

  ///
  /// Populate xHCI Device 2 ACPI Path Name and Length with default value
  ///
  if (CurrentUserSetupData->SdevXhciAcpiPathNameDevice2[0] == 0x0) {
    ZeroMem (CurrentUserSetupData->SdevXhciAcpiPathNameDevice2, sizeof (CurrentUserSetupData->SdevXhciAcpiPathNameDevice2));
    CurrentUserSetupData->SdevXhciAcpiPathStringLength[1] = (UINT16) (StrLen (Device2AcpiPathName) + 1);
    CopyMem (CurrentUserSetupData->SdevXhciAcpiPathNameDevice2, Device2AcpiPathName, StrSize (Device2AcpiPathName));
  }

  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, SdevXhciAcpiPathNameDevice1), sizeof (CurrentUserSetupData->SdevXhciAcpiPathNameDevice1));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, SdevXhciAcpiPathNameDevice2), sizeof (CurrentUserSetupData->SdevXhciAcpiPathNameDevice2));
  RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, SdevXhciAcpiPathStringLength), sizeof (CurrentUserSetupData->SdevXhciAcpiPathStringLength));

  if (RequestString != NULL) {
    VarSize = sizeof (SETUP_DATA);
    Status = HiiSetBrowserData (&gSetupVariableGuid, L"Setup", VarSize, (UINT8 *) CurrentUserSetupData, RequestString);
    ASSERT_EFI_ERROR (Status);
    FreePool (RequestString);
    if (Status != TRUE) {
      return EFI_NOT_FOUND;
    }
  }

  FreePool (CurrentUserSetupData);

  return EFI_SUCCESS;
}

/**
  Updates xHCI ACPI Path Name and String Length

  @param[IN]       EFI_FORM_CALLBACK_PROTOCOL   *This
  @param[IN]       EFI_BROWSER_ACTION           Action,
  @param[IN]       EFI_QUESTION_ID              KeyValue
  @param[IN]       UINT8                        Type,
  @param[IN]       EFI_IFR_TYPE_VALUE           *Value,
  @param[IN]       EFI_BROWSER_ACTION_REQUEST   *ActionRequest

  @retval EFI_SUCCESS            Successfully completed updates.
  @retval EFI_NOT_FOUND          Setup data not found.
  @retval EFI_UNSUPPORTED        Unsupported browser action.
  @retval EFI_OUT_OF_RESOURCES   Allocation failure for Setup data.
**/
EFI_STATUS
EFIAPI
VtioFormCallBackFunction (
// AMI_OVERRIDE_START >>> For AMI setup style
#if 0
  IN CONST EFI_HII_CONFIG_ACCESS_PROTOCOL *This,
  IN EFI_BROWSER_ACTION                   Action,
  IN EFI_QUESTION_ID                      KeyValue,
  IN UINT8                                Type,
  IN EFI_IFR_TYPE_VALUE                   *Value,
  OUT EFI_BROWSER_ACTION_REQUEST          *ActionRequest
#else
  IN AMI_HII_CALLBACK_PARAMETERS          *CallbackValues
#endif
// AMI_OVERRIDE_END <<< For AMI setup style
  )
{
  SETUP_DATA              *CurrentUserSetupData;
  UINTN                   VarSize;
  EFI_STATUS              Status;
  EFI_STRING              RequestString = NULL;
  UINT8                   Index = 0;
// AMI_OVERRIDE_START >>> For AMI setup style.
  EFI_BROWSER_ACTION          Action;
  EFI_QUESTION_ID             KeyValue;
  EFI_IFR_TYPE_VALUE          *Value;
  EFI_BROWSER_ACTION_REQUEST  *ActionRequest;
// AMI_OVERRIDE_END <<< For AMI setup style.

// AMI_OVERRIDE_START >>> For AMI setup style.
  Action = CallbackValues->Action;
  KeyValue = CallbackValues->QuestionId;
  Value = CallbackValues->Value;
  ActionRequest = CallbackValues->ActionRequest;
// AMI_OVERRIDE_END <<< For AMI setup style.

  ///
  /// No action to perform on Action Changing
  ///
  if (Action == EFI_BROWSER_ACTION_CHANGING) {
    return EFI_SUCCESS;
  }

  ///
  /// Initializations on form open
  ///
  if (Action == EFI_BROWSER_ACTION_FORM_OPEN) {
    return SdevXhciAcpiPathNameUpdate ();
  }

  ///
  /// No action to perform on Action Changed
  ///
  if (Action != EFI_BROWSER_ACTION_CHANGED) {
    return EFI_UNSUPPORTED;
  }

  VarSize               = sizeof (SETUP_DATA);
  CurrentUserSetupData  = AllocatePool (VarSize);
  ASSERT (CurrentUserSetupData != NULL);

  if (CurrentUserSetupData == NULL) {
    return EFI_OUT_OF_RESOURCES;
  }

  ///
  /// GetBrowserData by VarStore Name (Setup)
  ///
  Status = HiiGetBrowserData (&gSetupVariableGuid, L"Setup", VarSize, (UINT8 *) CurrentUserSetupData);
  ASSERT_EFI_ERROR (Status);
  if (Status != TRUE) {
    FreePool (CurrentUserSetupData);
    return EFI_NOT_FOUND;
  }

  switch (KeyValue) {
    case KEY_SdevXhciAcpiPathNameDevice1:
      ///
      /// Update xHCI ACPI Path Name
      /// Ensure last entry is NULL terminator
      ///
      CurrentUserSetupData->SdevXhciAcpiPathNameDevice1[48] = 0x00;

      ///
      /// Update xHCI ACPI Path String Length
      ///
      if (CurrentUserSetupData->SdevXhciAcpiPathNameDevice1[0] == 0x0) {
        CurrentUserSetupData->SdevXhciAcpiPathStringLength[0] = 0;
      } else {
        Index = 0;
        while (CurrentUserSetupData->SdevXhciAcpiPathNameDevice1[Index] != 0x0) {
          Index++;
        }
        CurrentUserSetupData->SdevXhciAcpiPathStringLength[0] = Index + 1;
      }

      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, SdevXhciAcpiPathStringLength), sizeof (CurrentUserSetupData->SdevXhciAcpiPathStringLength));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, SdevXhciAcpiPathNameDevice1), sizeof (CurrentUserSetupData->SdevXhciAcpiPathNameDevice1));
      if (RequestString != NULL) {
        VarSize = sizeof (SETUP_DATA);
        Status = HiiSetBrowserData (&gSetupVariableGuid, L"Setup", VarSize, (UINT8 *) CurrentUserSetupData, RequestString);
        ASSERT_EFI_ERROR (Status);
        FreePool (RequestString);
        if (Status != TRUE) {
          FreePool (CurrentUserSetupData);
          Status = EFI_NOT_FOUND;
        }
      }
      Status = EFI_SUCCESS;
      break;

    case KEY_SdevXhciAcpiPathNameDevice2:
      ///
      /// Update xHCI ACPI Path Name
      /// Ensure last entry is NULL terminator
      ///
      CurrentUserSetupData->SdevXhciAcpiPathNameDevice2[48] = 0x00;

      ///
      /// Update xHCI ACPI Path String Length
      ///
      if (CurrentUserSetupData->SdevXhciAcpiPathNameDevice2[0] == 0x0) {
        CurrentUserSetupData->SdevXhciAcpiPathStringLength[1] = 0;
      } else {
        Index = 0;
        while (CurrentUserSetupData->SdevXhciAcpiPathNameDevice2[Index] != 0x0) {
          Index++;
        }
        CurrentUserSetupData->SdevXhciAcpiPathStringLength[1] = Index + 1;
      }

      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, SdevXhciAcpiPathStringLength), sizeof (CurrentUserSetupData->SdevXhciAcpiPathStringLength));
      RequestString = HiiConstructRequestString (RequestString, OFFSET_OF (SETUP_DATA, SdevXhciAcpiPathNameDevice2), sizeof (CurrentUserSetupData->SdevXhciAcpiPathNameDevice2));
      if (RequestString != NULL) {
        VarSize = sizeof (SETUP_DATA);
        Status = HiiSetBrowserData (&gSetupVariableGuid, L"Setup", VarSize, (UINT8 *) CurrentUserSetupData, RequestString);
        ASSERT_EFI_ERROR (Status);
        FreePool (RequestString);
        if (Status != TRUE) {
          FreePool (CurrentUserSetupData);
          Status = EFI_NOT_FOUND;
        }
      }
      Status = EFI_SUCCESS;
      break;
  default:
    Status = EFI_UNSUPPORTED;
  }

  FreePool (CurrentUserSetupData);

  return Status;
}

//AMI_OVERRIDE_START >>> For AMI setup style
/**
  Init. Platform setup page callback function.

  @param  VOID                  No parameter

  @return                       No return value
**/
VOID
InitPlatformSetupCallback (
  VOID
  )
{
  AmiSetupRegisterCallbackHandler (KEY_ENABLE_THERMAL_FUN, ThermalFunctionCallback);
  AmiSetupRegisterCallbackHandler (KEY_SdevXhciAcpiPathNameDevice1, VtioFormCallBackFunction);
  AmiSetupRegisterCallbackHandler (KEY_SdevXhciAcpiPathNameDevice2, VtioFormCallBackFunction);
}
//AMI_OVERRIDE_END <<< For AMI setup style
