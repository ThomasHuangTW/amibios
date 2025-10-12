//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file NbSystemMemoryConfigLib.c
    This header file define North bridge System Memory Interface Override
    function and the necessary structures

*/

// Module specific Includes
#include <Efi.h>
#include <Token.h>
#include <Include/ConfigBlock.h>
#include <MemoryConfig.h>
#include <ConfigBlock/SaMiscPeiPreMemConfig.h>
#include <Library/BaseMemoryLib.h>
#include <Library/PcdLib.h>
#include <Library/DebugLib.h>
#include <PolicyUpdateMacro.h>
#include <MemoryConfig.h>
#if FixedPcdGetBool(PcdFspModeSelection) == 1
#include <FspmUpd.h>
#endif

BOOLEAN
SaMemoryDownInfoOverride (
  VOID
  );

EFI_STATUS
NbMemoryConfigurationUpdate (
    IN OUT VOID       *pMiscConfig,
    IN OUT VOID       *pMemConfig,
    IN OUT VOID       *pMemConfigNoCrc,
    IN OUT VOID       *FspmUpd
)
{
#if defined(MRC_MEMORY_DOWN_SUPPORT) && (MRC_MEMORY_DOWN_SUPPORT == 1)
  SA_MISC_PEI_PREMEM_CONFIG   *MiscPeiPreMemConfig = (SA_MISC_PEI_PREMEM_CONFIG*) pMiscConfig;
  MEMORY_CONFIGURATION        *MemConfig = (MEMORY_CONFIGURATION*) pMemConfig;
  MEMORY_CONFIG_NO_CRC        *MemConfigNoCrc = (MEMORY_CONFIG_NO_CRC*) pMemConfigNoCrc;
  SA_MEMORY_RCOMP             *RcompData;
  UINTN                       Index;
  UINT16                      MemorySpdDataLen;
  UINT16                      mRcompTarget[MRC_MAX_RCOMP_TARGETS];

  RcompData = NULL;

#if (FixedPcdGetBool(PcdFspModeSelection) == 0) || (FSP_WRAPPER_ENABLE == 0)
  RcompData = MemConfigNoCrc->RcompData;
#endif

  DEBUG ((DEBUG_INFO, "NbMemoryConfigurationUpdate - START\n"));

  /************************************************************************************/
  /** Customers can override this function to pass their System Memory Configuration **/
  /************************************************************************************/
  if (SaMemoryDownInfoOverride()) {
    DEBUG ((DEBUG_INFO, "MemoryDownInfoOverride() Success!\n"));
  }

  //
  // DDR RCOMP resistors and target values
  // - RCOMP target values for DqOdt, DqDrv, CmdDrv, CtlDrv, ClkDrv
  //
  if (PcdGet32 (PcdMrcRcompTarget)) {
	COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.RcompTarget, (VOID *)RcompData->RcompTarget, (VOID *)(UINTN)PcdGet32 (PcdMrcRcompTarget), sizeof (UINT16) * MRC_MAX_RCOMP_TARGETS);
  }

  //
  // DQS byte swizzling between CPU and DRAM.
  //
  if (PcdGet32 (PcdMrcDqsMapCpu2Dram)) {
    COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.DqsMapCpu2DramMc0Ch0, (VOID *)MemConfigNoCrc->DqDqsMap->DqsMapCpu2Dram, (VOID *)(UINTN)PcdGet32 (PcdMrcDqsMapCpu2Dram), sizeof (UINT8) * MEM_CFG_MAX_CONTROLLERS * MEM_CFG_MAX_CHANNELS * MEM_CFG_NUM_BYTES_MAPPED);
  }

  if (PcdGet32 (PcdMrcDqMapCpu2Dram)) {
    COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.DqMapCpu2DramMc0Ch0, (VOID *)MemConfigNoCrc->DqDqsMap->DqMapCpu2Dram, (VOID *)(UINTN)PcdGet32 (PcdMrcDqMapCpu2Dram), sizeof (UINT8) * MEM_CFG_MAX_CONTROLLERS * MEM_CFG_MAX_CHANNELS * MEM_CFG_NUM_BYTES_MAPPED * 8);
  }

  DEBUG ((DEBUG_INFO, "PcdSpdPresent is %x\n", PcdGetBool (PcdSpdPresent)));
  if (!PcdGetBool (PcdSpdPresent)) {
    //
    // Dimm SPD address is 0 if using internal SPD table
    // According to the 575683_TGL_EDS_Vol1_Addendum_Rev0p71.pdf, it mentions that all DRAM devices should
    // be from the same vendor and have the same part number.
    //
    for (Index = 0 ; Index < MEM_CFG_MAX_SOCKETS; Index++) {
      UPDATE_POLICY (((FSPM_UPD *) FspmUpd)->FspmConfig.SpdAddressTable[Index], MiscPeiPreMemConfig->SpdAddressTable[Index], 0x0);
    }
    if (PcdGet32 (PcdMrcSpdData)) {
      MemorySpdDataLen = PcdGet16 (PcdMrcSpdDataSize);
      COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.MemorySpdPtr000, (VOID *)MemConfigNoCrc->SpdData->SpdData[0][0][0], (VOID *)(UINTN)PcdGet32 (PcdMrcSpdData), MemorySpdDataLen);
      COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.MemorySpdPtr010, (VOID *)MemConfigNoCrc->SpdData->SpdData[0][1][0], (VOID *)(UINTN)PcdGet32 (PcdMrcSpdData), MemorySpdDataLen);
      COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.MemorySpdPtr020, (VOID *)MemConfigNoCrc->SpdData->SpdData[0][2][0], (VOID *)(UINTN)PcdGet32 (PcdMrcSpdData), MemorySpdDataLen);
      COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.MemorySpdPtr030, (VOID *)MemConfigNoCrc->SpdData->SpdData[0][3][0], (VOID *)(UINTN)PcdGet32 (PcdMrcSpdData), MemorySpdDataLen);
      COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.MemorySpdPtr100, (VOID *)MemConfigNoCrc->SpdData->SpdData[1][0][0], (VOID *)(UINTN)PcdGet32 (PcdMrcSpdData), MemorySpdDataLen);
      COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.MemorySpdPtr110, (VOID *)MemConfigNoCrc->SpdData->SpdData[1][1][0], (VOID *)(UINTN)PcdGet32 (PcdMrcSpdData), MemorySpdDataLen);
      COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.MemorySpdPtr120, (VOID *)MemConfigNoCrc->SpdData->SpdData[1][2][0], (VOID *)(UINTN)PcdGet32 (PcdMrcSpdData), MemorySpdDataLen);
      COPY_POLICY ((VOID *)((FSPM_UPD *) FspmUpd)->FspmConfig.MemorySpdPtr130, (VOID *)MemConfigNoCrc->SpdData->SpdData[1][3][0], (VOID *)(UINTN)PcdGet32 (PcdMrcSpdData), MemorySpdDataLen);
    }
  }

  CopyMem (mRcompTarget, (VOID *)(UINTN)PcdGet32 (PcdMrcRcompTarget), sizeof (UINT16) * MRC_MAX_RCOMP_TARGETS);
  for(Index=0;Index<MRC_MAX_RCOMP_TARGETS;Index++){
    if (mRcompTarget[Index] == 0) {
      UPDATE_POLICY (((FSPM_UPD *) FspmUpd)->FspmConfig.DdrMemoryDown, MemConfig->DdrMemoryDown, 1);
      break;
    }
  }

  DEBUG ((DEBUG_INFO, "NbMemoryConfigurationUpdate - END\n"));

#endif // MRC_MEMORY_DOWN_SUPPORT

  return EFI_SUCCESS;
}

