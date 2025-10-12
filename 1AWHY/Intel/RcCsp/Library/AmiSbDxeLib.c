//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiSbDxeLib.c
    Functions for AmiSbDxeLib

*/

#include <Token.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Protocol/AcpiTable.h>
#include <Library/DebugLib.h>
#include <Library/HobLib.h>
#include <Protocol/PlatformDriverOverride.h>
#include <SetupDataDefinition.h>
#include <AmiSetupVariable.h>
#include <PchConfigHob.h>
#include <Library/SataLib.h>

#if (defined(AHCI_SUPPORT) && (AHCI_SUPPORT != 0))
//#include <AmiDxeLib.h>
struct _DLINK;
typedef struct _DLINK DLINK;
struct _DLINK{
    DLINK *pNext, *pPrev;
};

typedef struct _DLIST{
  UINTN Size;
  DLINK *pHead, *pTail;
} DLIST;
#include <Protocol/AmiAhciBus.h>
#endif



#if RaidDriver_SUPPORT
#define PCH_EFI_RAID_DRIVER_EXECUTION_GUID \
    {0x99D5757C, 0xD906, 0x11E0, 0x8D, 0x78, 0x8D, 0xE4, 0x48, 0x24, 0x01, 0x9B}
#endif

extern BOOLEAN    gSataRstCpuAttachedStorage;

EFI_STATUS
EFIAPI
RaidGetDriver(
    IN EFI_PLATFORM_DRIVER_OVERRIDE_PROTOCOL *This,
    IN EFI_HANDLE                            ControllerHandle,
    IN OUT EFI_HANDLE                        *DriverImageHandle
);

EFI_STATUS
EFIAPI
RaidGetDriverPath(
    IN EFI_PLATFORM_DRIVER_OVERRIDE_PROTOCOL *This,
    IN EFI_HANDLE                            ControllerHandle,
    IN OUT EFI_DEVICE_PATH_PROTOCOL          **DriverImagePath
);

EFI_STATUS
EFIAPI
RaidDriverLoaded(
    IN EFI_PLATFORM_DRIVER_OVERRIDE_PROTOCOL *This,
    IN EFI_HANDLE                            ControllerHandle,
    IN EFI_DEVICE_PATH_PROTOCOL              *DriverImagePath,
    IN EFI_HANDLE                            DriverImageHandle
);

#if (defined(AHCI_SUPPORT) && (AHCI_SUPPORT != 0))
static AHCI_PLATFORM_POLICY_PROTOCOL gAhciPlatformPolicy= {
    FALSE,                              // Legacy Raid option selected 
    TRUE,                               // AhciBus driver handles the ATAPI devices
    FALSE,                              // Drive LED on ATAPI Enable (DLAE)
#ifdef POWERUP_IN_STANDBY_SUPPORT
    POWERUP_IN_STANDBY_SUPPORT,         // PowerUpInStandby feature is supported or not
#else
    FALSE,
#endif
#ifdef POWERUP_IN_STANDBY_MODE
    POWERUP_IN_STANDBY_MODE,            // PowerUpInStandby mode
#else
    FALSE,
#endif
#ifdef DiPM_SUPPORT
    DiPM_SUPPORT,                       // Device Initiated power management
#else
    FALSE,
#endif
#ifdef ENABLE_DIPM
    ENABLE_DIPM,
#else
    FALSE,
#endif
    FALSE,                              // DeviceSleepSupport
    FALSE,                              // DeviceSleepEnable
#ifdef USE_PCIIO_MAP_ADDRESS_FOR_DATA_TRANSFER
    USE_PCIIO_MAP_ADDRESS_FOR_DATA_TRANSFER
#else
    FALSE
#endif
};
#endif

static EFI_PLATFORM_DRIVER_OVERRIDE_PROTOCOL RaidPlatformDriverOverride = {
    RaidGetDriver,
    RaidGetDriverPath,
    RaidDriverLoaded
};


#if (defined(AHCI_SUPPORT) && (AHCI_SUPPORT != 0))
/**
    This function is the entry point for this DXE. This function
    initializes the chipset SB

    @param ImageHandle Image handle
    @param SystemTable Pointer to the system table

    @retval Return Status based on errors that occurred while waiting for
        time to expire.

**/
EFI_STATUS
EFIAPI
InstallAhciPlatformPolicy (
    VOID
    )
{
    UINT8                   PortIndex;
    EFI_HANDLE              AhciHandle = NULL;
    EFI_PEI_HOB_POINTERS    HobPtr;
    PCH_CONFIG_HOB          *PchConfigHob;
    EFI_GUID                PchConfigHobGuid = {0x524ed3ca, 0xb250, 0x49f5, {0x94, 0xd9, 0xa2, 0xba, 0xff, 0xc7, 0x0e, 0x14}};
    EFI_STATUS              Status;

    //
    // Get PCH Data HOB.
    //
    HobPtr.Guid = GetFirstGuidHob(&PchConfigHobGuid);
    ASSERT(HobPtr.Guid != NULL);
    PchConfigHob = (PCH_CONFIG_HOB *)GET_GUID_HOB_DATA(HobPtr.Guid);
    
    for (PortIndex = 0; PortIndex < MaxSataPortNum(SATA_1_CONTROLLER_INDEX); PortIndex++) {
        if (PchConfigHob->Sata[SATA_1_CONTROLLER_INDEX].PortSettings[PortIndex].DevSlp != 0) {
            // Enable DeviceSleepSupport and DeviceSleepEnable while PxDevSlp is enabled.
            gAhciPlatformPolicy.DeviceSleepSupport = TRUE;
            gAhciPlatformPolicy.DeviceSleepEnable  = TRUE;
            break;
        }
    }
    
    Status = gBS->InstallProtocolInterface(
                    &AhciHandle,
                    &gAmiAhciPlatformPolicyProtocolGuid,
                    EFI_NATIVE_INTERFACE,
                    &gAhciPlatformPolicy
                    );
    return Status;
}
#endif

#if RaidDriver_SUPPORT
/**
    Install SATA UEFI RAID driver GUID for PCH SataDriver.

    @param VOID

    @retval VOID
**/
VOID
InstallPchSataUefiDriver(
    VOID
)
{
    SETUP_DATA  SetupData;
    PCH_SETUP   PchSetup;
    UINTN       Size;
#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1)
    UINT8       SecData = 0;
#endif // CSM_SUPPORT
    BOOLEAN     InstallRaidDriver = TRUE;
    EFI_HANDLE  Handle = NULL;
    EFI_STATUS  Status;
    EFI_HANDLE  RaidDriverHandle;
    EFI_GUID    PchEfiRaidDriverExecutionGuid = PCH_EFI_RAID_DRIVER_EXECUTION_GUID;

    Size = sizeof(SETUP_DATA);
    Status = gRT->GetVariable (L"Setup", &gAmiSetupVariableGuid, NULL, &Size, &SetupData);
    ASSERT_EFI_ERROR(Status);

    Size = sizeof(PCH_SETUP);
    Status = gRT->GetVariable (L"PchSetup", &gPchSetupVariableGuid, NULL, &Size, &PchSetup);
    ASSERT_EFI_ERROR(Status);

    if (PchSetup.SataInterfaceMode == SATA_MODE_RAID) {
#if defined(CSM_SUPPORT) && (CSM_SUPPORT == 1)
      Size = sizeof(UINT8);
      Status = gRT->GetVariable (L"SecureBoot", &gEfiGlobalVariableGuid, NULL, &Size, &SecData);

      if (!EFI_ERROR(Status) && (SecData != 0)) {
          // No CSM in secure boot mode
      }
      else {
          // If CsmSupport is 0, InstallRaidDriver is always TRUE.
          if ((SetupData.CsmSupport == 1) && (PchSetup.SataLegacyOrom == 1)) {
              InstallRaidDriver = FALSE;
          }
      }
#endif // CSM_SUPPORT

    DEBUG((DEBUG_INFO, "SB: InstallRaidDriver = %x\n", InstallRaidDriver));
    if (InstallRaidDriver) {
        Status = gBS->InstallProtocolInterface(
                      &Handle,
                      &PchEfiRaidDriverExecutionGuid,
                      EFI_NATIVE_INTERFACE,
                      NULL);
        ASSERT_EFI_ERROR(Status);
#if (defined(AHCI_SUPPORT) && (AHCI_SUPPORT != 0))
        //
        // UEFI Raid driver enabled
        //
        gAhciPlatformPolicy.RaidDriverMode = TRUE;
        //
        // Uefi Raid driver supports the ATAPI device. So Ahcibus doesn't need to handle the ATAPI devices
        //
        gAhciPlatformPolicy.AhciBusAtapiSupport = FALSE;
#endif
    }

    //
    // Install the  platform override protocol on the Raid Controller Handle
    //
    RaidDriverHandle = NULL;

    if(PchSetup.SataRstCpuAttachedStorage){
        gSataRstCpuAttachedStorage = TRUE;
    }

    Status = gBS->InstallMultipleProtocolInterfaces(
                    &RaidDriverHandle,
                    &gEfiPlatformDriverOverrideProtocolGuid,
                    &RaidPlatformDriverOverride,
                    NULL
                    );
    ASSERT_EFI_ERROR(Status);
  }
}
#endif

/**
    Get PcdSmbusBaseAddress value.

    @param None 

    @retval UINT16  PcdSmbusBaseAddress value

**/
UINT16
GetSmbusBaseAddress(
    VOID
)
{
    return PcdGet16 (PcdSmbusBaseAddress);
}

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

