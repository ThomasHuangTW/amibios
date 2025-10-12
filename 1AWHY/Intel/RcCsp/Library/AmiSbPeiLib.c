//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiSbPeiLib.c
    Functions for AmiSbPeiLib

*/

#include <Token.h>
#include <Library/PeiServicesLib.h>
#include <Library/PeiServicesTablePointerLib.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <Library/DebugLib.h>
#include <Ppi/Capsule.h>
#include <Guid/CapsuleVendor.h>
#include <Library/SiPolicyLib.h>
#include <Library/PchInfoLib.h>
#include <PolicyUpdateMacro.h>
#include <Sb.h>
#if FixedPcdGet8(PcdFspModeSelection) == 1
#include <FspmUpd.h>
#endif


BOOLEAN
SbIsWarmBoot (
    VOID
);

/**
    Get PcdSiliconInitTempMemBaseAddr value.

    @param None 

    @retval UINT32  PcdSiliconInitTempMemBaseAddr value

**/
UINT32
GetSiliconInitTempMemBaseAddr(
    VOID
)
{
    return PcdGet32(PcdSiliconInitTempMemBaseAddr);
}

/**
    This function can be used to program any SB regisater before
    memory is detected.

    @param PeiServices      - Pointer to the PEI services table
    @param NotifyDescriptor - Pointer to the descriptor for the
        notification event.
    @param InvokePpi        - Pointer to the PPI that was installed

    @retval EFI_STATUS
**/

EFI_STATUS
EFIAPI
ProgramSBRegBeforeMrc(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
)
{
    EFI_STATUS                      Status;
    EFI_BOOT_MODE                   BootMode;
    EFI_PEI_READ_ONLY_VARIABLE2_PPI *ReadOnlyVariable;
    UINTN                           VariableSize;
    EFI_GUID                        WarmResetGuid = SB_WARM_RESET_GUID;
    CHAR16                          WarmResetVar[] = SB_WARM_RESET_VARIABLE;
    UINT32                          WarmResetFlag = 0;
    PEI_CAPSULE_PPI                 *Capsule;
    VOID                            *FspmUpd = NULL;
    MEMORY_CONFIG_NO_CRC            *MemConfigNoCrc = NULL;
#if FixedPcdGetBool(PcdFspModeSelection) == 0
    SI_PREMEM_POLICY_PPI            *SiPreMemPolicyPpi = NULL;
#endif

    DEBUG((DEBUG_INFO, "ProgramSBRegBeforeMrc(): Start.\n"));

    Status = (*PeiServices)->GetBootMode((CONST EFI_PEI_SERVICES **)PeiServices, &BootMode);
    if (EFI_ERROR(Status)) {
        return Status;
    }

    //
    // To prevent memory is cleaned when PTT is enabled and do Windows Firmware update with MEUD.
    //
    Status = (*PeiServices)->LocatePpi((CONST EFI_PEI_SERVICES **)PeiServices, \
                                       &gEfiPeiReadOnlyVariable2PpiGuid, \
                                       0, \
                                       NULL, \
                                        (VOID **)&ReadOnlyVariable );

    DEBUG((DEBUG_INFO, "LocatePpi gEfiPeiReadOnlyVariable2PpiGuid Status :%x\n", Status ));
    if (!EFI_ERROR(Status)) {
#if FixedPcdGetBool(PcdFspModeSelection) == 1
        FspmUpd = (FSPM_UPD *) PcdGet32 (PcdFspmUpdDataAddress);
        ASSERT (FspmUpd != NULL);
#endif
        if (BootMode != BOOT_ON_S3_RESUME && SbIsWarmBoot()) {
            VariableSize = sizeof(WarmResetFlag);
            Status = ReadOnlyVariable->GetVariable(ReadOnlyVariable, \
                                                   WarmResetVar, \
                                                   &WarmResetGuid, \
                                                   NULL, \
                                                   &VariableSize, \
                                                   &WarmResetFlag);
            if (!EFI_ERROR(Status)) {
                if (WarmResetFlag == SB_WARM_RESET_TAG) {
                    //
                    // Update BootMode, if Capsule 2.0 PPI is available.
                    //
                    Status = (*PeiServices)->LocatePpi((CONST EFI_PEI_SERVICES **)PeiServices, \
                                                       &gPeiCapsulePpiGuid, \
                                                       0, \
                                                       NULL, \
                                                       (VOID **)&Capsule);
                    if (!EFI_ERROR(Status)) {
                        DEBUG((DEBUG_INFO, "Capsule 2.0 PPI is available, Update BootMode to Flash Update.\n"));
                        BootMode = BOOT_ON_FLASH_UPDATE;
#if FixedPcdGetBool(PcdFspModeSelection) == 1
                        // Need to update BootMode in FSP to skip BaseMemoryTest.
                        ((FSPM_UPD *)FspmUpd)->FspmArchUpd.BootMode = BOOT_ON_FLASH_UPDATE;
#endif
                        (*PeiServices)->SetBootMode((CONST EFI_PEI_SERVICES **)PeiServices, BootMode);
#if FixedPcdGetBool(PcdFspModeSelection) == 0
                        Status = (*PeiServices)->LocatePpi((CONST EFI_PEI_SERVICES **)PeiServices, \
                                                    &gSiPreMemPolicyPpiGuid, \
                                                    0, \
                                                    NULL, \
                                                    (VOID **)&SiPreMemPolicyPpi );
                        ASSERT_EFI_ERROR(Status);
                        DEBUG((DEBUG_INFO, "LocatePpi gSiPreMemPolicyPpiGuid Status :%r\n", Status));
                        Status = GetConfigBlock ((VOID *)SiPreMemPolicyPpi, &gMemoryConfigNoCrcGuid, (VOID *) &MemConfigNoCrc);
                        ASSERT_EFI_ERROR(Status);
                        DEBUG((DEBUG_INFO, "GetConfigBlock gMemoryConfigNoCrcGuid Status :%r\n", Status));
                        if (!EFI_ERROR(Status)) {
                            DEBUG((DEBUG_INFO, "MemConfigNoCrc->CleanMemory :%x\n", MemConfigNoCrc->CleanMemory));
                            if (MemConfigNoCrc->CleanMemory != 0) {
#endif
                                // cppcheck-suppress nullPointer
                                UPDATE_POLICY (((FSPM_UPD *) FspmUpd)->FspmConfig.CleanMemory, MemConfigNoCrc->CleanMemory, 0);

#if FixedPcdGetBool(PcdFspModeSelection) == 0
                            }
                        }
#endif
                    }
                }
            }
        }
    }
    DEBUG((DEBUG_INFO, "ProgramSBRegBeforeMrc(): End.\n"));

    return EFI_SUCCESS;
}
