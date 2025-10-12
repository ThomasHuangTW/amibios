//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file SmBusPei.c
    SMBUS driver PEI functions implementation

*/

#include <Library/DebugLib.h>
#include <Library/PeiServicesLib.h>
#include <Library/PeimEntryPoint.h>
#include <FspmUpd.h>
#include "SmBusPei.h"
#include <Library/PcdLib.h>

static
EFI_PEI_NOTIFY_DESCRIPTOR SmBusPeiNotifyList[] = {
#if FixedPcdGetBool(PcdFspModeSelection) == 1
  { EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK,
    &gAmiPeiBeforeMrcGuid,
    SmBusBeforeMrc
  },
#endif
  { EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST,
    &gEfiPeiSmbus2PpiGuid,
    Smbus2PpiNotify
  }
};

/**
    Call ArpDevice to check if Smbus slave address conflicts after installing gEfiPeiSmbus2PpiGuid before MRC.
    
    @param PeiServices      An indirect pointer to the EFI_PEI_SERVICES table published by the PEI Foundation
    @param NotifyDescriptor Address of the notification descriptor data structure.
    @param Ppi              Address of the PPI that was installed.

    @retval EFI_SUCCESS     Call ArpDevice successfully.         
    @return if not EFI_SUCESS, Fail to locate gEfiPeiSmbus2PpiGuid or Fail to Call ArpDevice.

**/
EFI_STATUS
EFIAPI
Smbus2PpiNotify(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
)
{
    EFI_STATUS             Status;
    EFI_PEI_SMBUS2_PPI     *SmbusPpi;

    if (PcdGetBool(PcdSmbusArpSupport)) {
        Status = (*PeiServices)->LocatePpi (PeiServices, &gEfiPeiSmbus2PpiGuid, 0, NULL, (VOID **) &SmbusPpi);
        if(!EFI_ERROR (Status)){
            Status = SmbusPpi->ArpDevice(SmbusPpi, TRUE, NULL, NULL);
        }
        return Status;
    }
    return EFI_SUCCESS;
}

#if FixedPcdGetBool(PcdFspModeSelection) == 1
/**
    Install gEfiPeiSmbus2PpiGuid before MRC.

    @param PeiServices      An indirect pointer to the EFI_PEI_SERVICES table published by the PEI Foundation
    @param NotifyDescriptor Address of the notification descriptor data structure.
    @param Ppi              Address of the PPI that was installed.

    @retval EFI_SUCCESS     gEfiPeiSmbus2PpiGuid is installed.
    @return if not EFI_SUCESS, Fail to install gEfiPeiSmbus2PpiGuid.

**/
EFI_STATUS
EFIAPI
SmBusBeforeMrc(
    IN EFI_PEI_SERVICES             **PeiServices,
    IN EFI_PEI_NOTIFY_DESCRIPTOR    *NotifyDescriptor,
    IN VOID                         *InvokePpi
)
{
    EFI_STATUS              Status;
    SMBUS_INSTANCE          *Private;
    PCH_SMBUS_PREMEM_CONFIG *SmbusPreMemConfig;
    VOID                    *FspmUpd;
    UINT8                   NumRsvdSmbusTable;
    UINT8                   *RsvdSmbusTable;

    Private = (SMBUS_INSTANCE *)AllocatePool(sizeof(SMBUS_INSTANCE));

    if (Private == NULL) {
        DEBUG((DEBUG_ERROR, "Failed to allocate memory for Private! \n"));
        return EFI_OUT_OF_RESOURCES;
    }

    FspmUpd = (FSPM_UPD *) PcdGet32 (PcdFspmUpdDataAddress);
    ASSERT (FspmUpd != NULL);

    SmbusPreMemConfig = (PCH_SMBUS_PREMEM_CONFIG *) AllocatePool (sizeof(PCH_SMBUS_PREMEM_CONFIG));

    SmbusPreMemConfig->ArpEnable               = (UINT32)((FSPM_UPD *)FspmUpd)->FspmConfig.SmbusArpEnable;
    SmbusPreMemConfig->NumRsvdSmbusAddresses   = ((FSPM_UPD *) FspmUpd)->FspmConfig.PchNumRsvdSmbusAddresses;

    NumRsvdSmbusTable = ((FSPM_UPD *)FspmUpd)->FspmConfig.PchNumRsvdSmbusAddresses;
    RsvdSmbusTable = (UINT8 *)((FSPM_UPD *)FspmUpd)->FspmConfig.RsvdSmbusAddressTablePtr;
    ZeroMem (
      SmbusPreMemConfig->RsvdSmbusAddressTable,
      PCH_MAX_SMBUS_RESERVED_ADDRESS * sizeof (UINT8)
      );
    CopyMem (
      SmbusPreMemConfig->RsvdSmbusAddressTable,
      RsvdSmbusTable,
      NumRsvdSmbusTable * sizeof (UINT8)
      );

    InitializePeiPrivate(Private, SmbusPreMemConfig);

    Status = PeiServicesInstallPpi(&Private->PpiDescriptor);
    ASSERT_EFI_ERROR(Status);

    return Status;
}
#endif

/**
    SMBUS driver PEI entry point

    @param FileHandle  - File handle from which the image was loaded
    @param PeiServices - Pointer to the PEI services table

    @retval Return Status based on errors that occurred while waiting for
            time to expire.

**/
EFI_STATUS
EFIAPI
SmBusPeiEntryPoint(
    IN       EFI_PEI_FILE_HANDLE  FileHandle,
    IN CONST EFI_PEI_SERVICES     **PeiServices
)
{
    EFI_STATUS  Status;

    Status = (*PeiServices)->NotifyPpi(PeiServices, SmBusPeiNotifyList);
    ASSERT_EFI_ERROR(Status);

    return EFI_SUCCESS;
}
