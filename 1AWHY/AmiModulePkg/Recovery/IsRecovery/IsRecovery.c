//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file IsRecovery.c
  This file contains code which runs eLinks that have IsRecovery as its parent once the 
  MasterBootMode PPI is installed. 

**/

#include <Ppi/ReadOnlyVariable2.h>
#include <Ppi/MasterBootMode.h>
#include <Ppi/BootInRecoveryMode.h>
#include <Library/DebugLib.h>
#include <Library/PcdLib.h>
#include <Library/PeiServicesLib.h>
#include <Library/ReportStatusCodeLib.h>
//TODO: #include <Library/AmiTopSwapLib.h>
#include <Guid/AmiGlobalVariable.h>
#include <AmiMediaCapsule.h>
#include "IsRecoveryElinks.h"

typedef BOOLEAN (BOOT_MODE_CHANGE_TEST)(
    IN EFI_PEI_SERVICES **PeiServices
);

BOOT_MODE_CHANGE_TEST* IsRecoveryList[] = { IsRecovery NULL };
BOOT_MODE_CHANGE_TEST* IsFlashUpdateList[] = { IsFlashUpdate NULL };

EFI_STATUS
EFIAPI
CheckBootModeChange (
  IN EFI_PEI_SERVICES          **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR  *NotifyDescriptor,
  IN VOID                       *Ppi);

/**
  Registers CheckRecoveryMode as callback on MasterBootMode PPI installation
  
  @param FileHandle  Handle of the file being invoked
  @param PeiServices Pointer to the Pointer to the Pei Services Table

  @retval EFI_STATUS
**/
EFI_STATUS
IsRecoveryEntryPoint(
    IN  EFI_PEI_FILE_HANDLE   FileHandle,
    IN  CONST EFI_PEI_SERVICES    **PeiServices)
{
    EFI_STATUS Status;
    STATIC EFI_PEI_NOTIFY_DESCRIPTOR NotifyDescriptor = {
        (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
        &gEfiPeiMasterBootModePpiGuid, CheckBootModeChange
    };

    // Register CheckRecoveryMode as callback on MasterBootMode PPI
    Status = (*PeiServices)->NotifyPpi(PeiServices, &NotifyDescriptor);
    DEBUG((DEBUG_INFO, "Install CheckBootModeChange callback: %r\n", Status));

    return Status;
}

/**
  Calls IsRecovery eLinks until one returns TRUE or the end of IsRecoveryList is reached

  @param PeiServices Pointer to the Pointer to the Pei Services Table

  @retval TRUE  Boot mode should be changed to BOOT_IN_RECOVERY_MODE
  @retval FALSE Boot mode change is not required
**/
BOOLEAN CheckRecoveryElinks(IN EFI_PEI_SERVICES **PeiServices)
{
    UINTN i;
    BOOLEAN Result = FALSE;
    for(i=0; IsRecoveryList[i] && !Result; i++) 
        Result = IsRecoveryList[i](PeiServices);
    return Result;
}

/**
  Calls IsFlashUpdate eLinks until one returns TRUE or the end of IsFlashUpdateList is reached

  @param PeiServices Pointer to the Pointer to the Pei Services Table

  @retval TRUE  Boot mode should be changed to BOOT_ON_FLASH_UPDATE
  @retval FALSE Boot mode change is not required
**/
BOOLEAN CheckFlashUpdateElinks(IN EFI_PEI_SERVICES **PeiServices)
{
    UINTN i;
    BOOLEAN Result = FALSE;
    for(i=0; IsFlashUpdateList[i] && !Result; i++) 
        Result = IsFlashUpdateList[i](PeiServices);
    return Result;
}

/**
  Function that will force the system into recovery mode

  @param PeiServices Pointer to the Pointer to the Pei Services Table

 **/
VOID InitRecovery(IN CONST EFI_PEI_SERVICES **PeiServices)
{
    STATIC EFI_PEI_PPI_DESCRIPTOR RecoveryModePpi = {
        EFI_PEI_PPI_DESCRIPTOR_PPI | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST,
        &gEfiPeiBootInRecoveryModePpiGuid, NULL
    };

    (*PeiServices)->SetBootMode(PeiServices, BOOT_IN_RECOVERY_MODE);
    (*PeiServices)->InstallPpi(PeiServices, &RecoveryModePpi);
    REPORT_STATUS_CODE(EFI_PROGRESS_CODE, 
                       EFI_SOFTWARE_PEI_MODULE | EFI_SW_PEI_PC_RECOVERY_AUTO);
}

/**
  Function that will force the system into flash update mode

  @param PeiServices Pointer to the Pointer to the Pei Services Table

 **/
VOID InitFlashUpdate(IN CONST EFI_PEI_SERVICES **PeiServices)
{
    //Temporary to avoid AmiCompatibilityPkg dependency
    STATIC EFI_GUID AmiFlashUpdateBootModeGuid = 
        { 0x2a6e902b, 0xf1f3, 0x4275, { 0xbc, 0x7b, 0x40, 0xfd, 0x4b, 0x54, 0x81, 0xe7 }};

    STATIC EFI_PEI_PPI_DESCRIPTOR FlashUpdateModePpi = {
        EFI_PEI_PPI_DESCRIPTOR_PPI | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST,
        &AmiFlashUpdateBootModeGuid, NULL
    };

    (*PeiServices)->SetBootMode(PeiServices, BOOT_ON_FLASH_UPDATE);
    (*PeiServices)->InstallPpi(PeiServices, &FlashUpdateModePpi);
}

/**
  Checks ChangeBootMode eLinks and updates boot mode accordingly
  
  @param PeiServices Pointer to the Pointer to the Pei Services Table
  @param NotifyDescriptor Pointer to the descriptor for the notification event
  @param Ppi Pointer to the PPI that was installed

  @retval EFI_SUCCESS 
**/
EFI_STATUS
EFIAPI
CheckBootModeChange (
  IN EFI_PEI_SERVICES          **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR  *NotifyDescriptor,
  IN VOID                       *Ppi)
{
    EFI_BOOT_MODE BootMode;
    EFI_STATUS Status;

    DEBUG((DEBUG_INFO, "CheckBootModeChange callback called\n"));
    
    Status = (*PeiServices)->GetBootMode((CONST EFI_PEI_SERVICES **)PeiServices, &BootMode);
    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_INFO, "BootMode not set, initialize default\n"));
        BootMode = BOOT_WITH_FULL_CONFIGURATION;
    }

    // Check if we already in recovery mode
    if (BootMode == BOOT_IN_RECOVERY_MODE) {
        return EFI_SUCCESS;
    } else if (CheckRecoveryElinks(PeiServices)) {
        DEBUG((DEBUG_INFO, "Switch to recovery mode\n"));
        InitRecovery((CONST EFI_PEI_SERVICES **)PeiServices);
    } else if (BootMode == BOOT_ON_FLASH_UPDATE) {
        return EFI_SUCCESS;
    } else if (CheckFlashUpdateElinks(PeiServices)) {
        DEBUG((DEBUG_INFO, "Switch to flash update mode\n"));
        InitFlashUpdate((CONST EFI_PEI_SERVICES **)PeiServices);
    }
    
    return EFI_SUCCESS;
}

/**
  eLink that allows forcing recovery

  @param PeiServices Pointer to the Pointer to the Pei Services Table

  @retval TRUE  Force recovery
  @retval FALSE Do not force recovery
**/
/*TODO
BOOLEAN ForceRecovery(EFI_PEI_SERVICES **PeiServices)
{
    return (PcdGet8(AmiPcdForceBootMode) == 1);
}
*/

/**
  eLink that allows forcing flash update

  @param PeiServices Pointer to the Pointer to the Pei Services Table

  @retval TRUE  Force flash update
  @retval FALSE Do not force update
**/
/*TODO
BOOLEAN ForceFlashUpdate(EFI_PEI_SERVICES **PeiServices)
{
    return (PcdGet8(AmiPcdForceBootMode) == 2);
}
*/

/**
  Using AmiTopSwapLib to check if top swap is set

  @param PeiServices Pointer to the Pointer to the Pei Services Table

  @retval TRUE  Top swap is set
  @retval FALSE Top swap is not set
**/
/*TODO
BOOLEAN IsTopSwapRecovery(
    IN EFI_PEI_SERVICES **PeiServices
)
{
    DEBUG((DEBUG_INFO, "IsTopSwapRecovery: Calling AmiIsTopSwapOn\n"));
    return AmiIsTopSwapOn();
}
*/

/**
  eLink that checks if recovery key combination was pressed

  @param PeiServices Pointer to the Pointer to the Pei Services Table

  @retval TRUE  Combination was pressed
  @retval FALSE Combination wasn't pressed
**/
/*TODO
BOOLEAN IsRecoveryKeyPressed(EFI_PEI_SERVICES **PeiServices)
{
    //TODO: Add actual implementation
    return FALSE;
}
*/

/**
  eLink that checks if media capsule is present

  @param PeiServices Pointer to the Pointer to the Pei Services Table

  @retval TRUE  Media capsule present
  @retval FALSE Media capsule not present
**/
BOOLEAN IsMediaCapsule(IN EFI_PEI_SERVICES **PeiServices)
{
    EFI_STATUS  Status;
    EFI_PEI_READ_ONLY_VARIABLE2_PPI *ReadOnlyVariable;
    UINTN Size = 0;
    Status = PeiServicesLocatePpi (
             &gEfiPeiReadOnlyVariable2PpiGuid,
             0, NULL, (VOID **) &ReadOnlyVariable);
    if (EFI_ERROR (Status))
        return FALSE;
    
    Status = ReadOnlyVariable->GetVariable (
             ReadOnlyVariable,
             AmiMediaCapsuleVariableName,
             &gAmiGlobalVariableGuid,
             NULL,
             &Size,
             NULL);
    return (Status == EFI_BUFFER_TOO_SMALL);
}
