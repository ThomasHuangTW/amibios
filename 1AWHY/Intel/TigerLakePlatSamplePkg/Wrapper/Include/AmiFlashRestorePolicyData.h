//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiFlashRestorePolicyData.h
    AmiFlashRestorePolicyData header file
**/

#ifndef  __AMI_FLASH_RESTORE_POLICY_DATA_H_
#define  __AMI_FLASH_RESTORE_POLICY_DATA_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <SetupVariable.h>
//---------------------------------------------------------------------------

typedef struct {
  UINT8 HybridStorageMode;
  UINT8 VmdSupported;
  UINT8 VmdEnable;
  UINT8 VmdGlobalMapping;
  UINT8 RaidR0;
  UINT8 RaidR1;
  UINT8 RaidR5;
  UINT8 RaidR10;
  UINT8 Rrt;
  UINT8 RrtOnlyEsata;
  UINT8 OptaneMemory;
  UINT8 VmdPort[VMD_MAX_DEVICES];
  UINT8 VmdPortDev[VMD_MAX_DEVICES];
  UINT8 VmdPortFunc[VMD_MAX_DEVICES];
} FLASH_RESTORE_SETUP_POLICY;

#define FLASH_RESTORE_SETUP_POLICY_GUID { 0x99f59721, 0xf9a2, 0x469a, { 0xaf, 0xde, 0x77, 0xee, 0xf3, 0xa5, 0x86, 0x7d } }
#define FLASH_RESTORE_SETUP_POLICY_NAME L"FlashRestoreSetupPolicyVar"

/****** DO NOT WRITE BELOW THIS LINE *******/
#ifdef __cplusplus
}
#endif

#endif
