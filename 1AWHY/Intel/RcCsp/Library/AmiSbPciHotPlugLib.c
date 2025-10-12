//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiSbPciHotPlugLib.c
    This file contains code for AmiSbPciHotPlugLib

**/

#include <Uefi.h>
#include <Token.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/DebugLib.h>
//AMI_OVERRIDE_START >>> EIP371451 : Modify SbPciHotPlugLib for Thunderbolt to get resource padding
#if defined(Thunderbolt_SUPPORT) && Thunderbolt_SUPPORT
#include <Register/ItbtPcieRegs.h>
#include <Protocol/ITbtPolicy.h>
#include <ConfigBlock/Tbt/DxeITbtConfig.h>
#include <Library/TbtCommonLib.h>
#include <Library/ItbtPcieRpLib.h>
//AMI_OVERRIDE_START >>> EIP388095 : Reduce override DxeTbtCommonDefinition.h
#include <ITbtInfoHob.h>
//AMI_OVERRIDE_END <<< EIP388095 : Reduce override DxeTbtCommonDefinition.h
#endif
//AMI_OVERRIDE_END <<< EIP371451 : Modify SbPciHotPlugLib for Thunderbolt to get resource padding



#if defined(Thunderbolt_SUPPORT) && Thunderbolt_SUPPORT
/**

    @param

    @retval

**/
BOOLEAN
UpdateTbtRsvdResource(
  IN OUT  TBT_RESOURCE_CONFIG       *TbtResourceConfig,
  IN      UINT64                    HpcPciAddress
  )
{
  EFI_STATUS                        Status;
//AMI_OVERRIDE_START >>> EIP371451 : Modify SbPciHotPlugLib for Thunderbolt to get resource padding
  ITBT_POLICY_PROTOCOL              *ITbtPolicy = NULL;
  DXE_ITBT_CONFIG                   *DxeITbtConfig = NULL;
  UINTN                             RpIndex = 0;
  UINTN                             RpBus;
  UINTN                             RpSeg;
//AMI_OVERRIDE_START >>> EIP388095 : Reduce override DxeTbtCommonDefinition.h
  ITBT_INFO_HOB                     *ITbtInfoHob = NULL;
//AMI_OVERRIDE_END <<< EIP388095 : Reduce override DxeTbtCommonDefinition.h
//AMI_OVERRIDE_END <<< EIP371451 : Modify SbPciHotPlugLib for Thunderbolt to get resource padding
  UINTN                             RpDev;
  UINTN                             RpFun;

//AMI_OVERRIDE_START >>> EIP371451 EIP380283 : Modify SbPciHotPlugLib for Thunderbolt to get resource padding
  RpSeg = (UINTN) (RShiftU64(HpcPciAddress, 32) & 0xFFFF);
  RpBus = (UINTN) ((HpcPciAddress >> 24) & 0xFF);
  RpDev = (UINTN) ((HpcPciAddress >> 16) & 0xFF);
  RpFun = (UINTN) ((HpcPciAddress >>  8) & 0xFF);

  Status = gBS->LocateProtocol (
                  &gITbtPolicyProtocolGuid,
                  NULL,
                  (VOID **) &ITbtPolicy
                  );

  if (ITbtPolicy != NULL) {
    Status = GetConfigBlock (
               (VOID *) ITbtPolicy,
               &gDxeITbtConfigGuid,
               (VOID *)&DxeITbtConfig
               );
  }

//AMI_OVERRIDE_START >>> EIP388095 : Reduce override DxeTbtCommonDefinition.h
  ITbtInfoHob = (ITBT_INFO_HOB *) GetFirstGuidHob (&gITbtInfoHobGuid);
//AMI_OVERRIDE_END <<< EIP388095 : Reduce override DxeTbtCommonDefinition.h


//AMI_OVERRIDE_START >>> EIP388095 : Reduce override DxeTbtCommonDefinition.h
  if (DxeITbtConfig != NULL && ITbtInfoHob != NULL) {
//AMI_OVERRIDE_END <<< EIP388095 : Reduce override DxeTbtCommonDefinition.h
    //
    //  Integrated Thunderbolt
    //
    Status = GetItbtPciePortIndex (RpSeg, RpBus, RpDev, RpFun, &RpIndex);

//AMI_OVERRIDE_START >>> EIP388095 : Reduce override DxeTbtCommonDefinition.h
    if ((Status == EFI_SUCCESS) && (ITbtInfoHob->ITbtRootPortConfig[RpIndex].ITbtPcieRootPortEn)) {
//AMI_OVERRIDE_END <<< EIP388095 : Reduce override DxeTbtCommonDefinition.h
      TbtResourceConfig->TbtPcieExtraBusRsvd    = DxeITbtConfig->ITbtResourceConfig[RpIndex].TbtPcieExtraBusRsvd;
      TbtResourceConfig->TbtPcieMemRsvd         = DxeITbtConfig->ITbtResourceConfig[RpIndex].TbtPcieMemRsvd;
      TbtResourceConfig->TbtPciePMemRsvd        = DxeITbtConfig->ITbtResourceConfig[RpIndex].TbtPciePMemRsvd;
      TbtResourceConfig->TbtPcieMemAddrRngMax   = DxeITbtConfig->ITbtResourceConfig[RpIndex].TbtPcieMemAddrRngMax;
      TbtResourceConfig->TbtPciePMemAddrRngMax  = DxeITbtConfig->ITbtResourceConfig[RpIndex].TbtPciePMemAddrRngMax;

      DEBUG((DEBUG_INFO, "\nUpdate Resource for Integrated Thunderbolt used.\n"));
      DEBUG((DEBUG_INFO, "  RpBus:%x  RpDev:%x  RpFun:%x\n", RpBus, RpDev, RpFun));
      DEBUG((DEBUG_INFO, "  RsvdExtraBusNum[%d]       = 0x%08x\n", RpIndex, TbtResourceConfig->TbtPcieExtraBusRsvd));
      DEBUG((DEBUG_INFO, "  RsvdPcieMegaMem[%d]       = 0x%08x\n", RpIndex, TbtResourceConfig->TbtPcieMemRsvd));
      DEBUG((DEBUG_INFO, "  RsvdPcieMegaPFMem[%d]     = 0x%08x\n", RpIndex, TbtResourceConfig->TbtPciePMemRsvd));
      DEBUG((DEBUG_INFO, "  RsvdPcieMegaMemalig[%d]   = 0x%08x\n", RpIndex, TbtResourceConfig->TbtPcieMemAddrRngMax));
      DEBUG((DEBUG_INFO, "  RsvdPcieMegaPFMemalig[%d] = 0x%08x\n", RpIndex, TbtResourceConfig->TbtPciePMemAddrRngMax));

      return TRUE;
    }
  }

  return FALSE;
}
#endif
