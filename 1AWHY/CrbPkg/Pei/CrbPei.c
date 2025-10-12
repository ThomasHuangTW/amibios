//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file CrbPei.c
    This file contains code for Chipset Reference Board Template
    initialization in the PEI stage

**/

//----------------------------------------------------------------------------
// Include(s)
//----------------------------------------------------------------------------

#include <Efi.h>
#include <Pei.h>
#include <Token.h>
#include <Library/PciLib.h>
#include <Library/AmiCspFlashLib.h>
#include <Ppi/CrbInfo.h>
#include <Library/BaseMemoryLib.h>
// EIP512347 >>> Fault Tolerance feature support through TopSwap
#include <AmiPeiLib.h>
#include <Library/HobLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#if 0
#include <Guid/FspHeaderFile.h>
#include <Library/FspWrapperApiLib.h>
#endif
// EIP512347 <<< Fault Tolerance feature support through TopSwap

//----------------------------------------------------------------------------
// Constant, Macro and Type Definition(s)
//----------------------------------------------------------------------------
// Constant Definition(s)

// Macro Definition(s)

// Type Definition(s)

// Function Prototype(s)
UINT8
EFIAPI
CrbPeiGetChipsetVendorNo (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
);

UINT32
EFIAPI
CrbPeiGetCpuId (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
);

UINT32
EFIAPI
CrbPeiGetNorthBridgePciId (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
);

UINT32
EFIAPI
CrbPeiGetSouthBridgePciId (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
);

CHAR8*
EFIAPI
CrbPeiGetProjectId (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
);

UINT16
EFIAPI
CrbPeiGetBiosRevision (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
);

// EIP512347 >>> Fault Tolerance feature support through TopSwap
#if 0
EFI_STATUS
EFIAPI
PeiMemoryDiscoveredNotify (
  IN EFI_PEI_SERVICES          **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDesc,
  IN VOID                      *Ppi
);
#endif
// EIP512347 <<< Fault Tolerance feature support through TopSwap
//----------------------------------------------------------------------------
// Variable and External Declaration(s)
//----------------------------------------------------------------------------
// Variable Declaration(s)
CHAR8 ProjectTag[6] = CONVERT_TO_STRING(CRB_PROJECT_TAG);

// GUID Definition(s)

// PPI Definition(s)
AMI_PEI_CRBINFO_PPI gAmiCrbInforPpi = {
    CrbPeiGetChipsetVendorNo,
    CrbPeiGetCpuId,
    CrbPeiGetNorthBridgePciId,
    CrbPeiGetSouthBridgePciId,
    CrbPeiGetProjectId,
    CrbPeiGetBiosRevision,
};

// Function Definition(s)

// PPI that are installed
static EFI_PEI_PPI_DESCRIPTOR gCrbPpiList[] =
{
    {
        (EFI_PEI_PPI_DESCRIPTOR_PPI | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
        &gAmiPeiCrbInfoPpiGuid,
        &gAmiCrbInforPpi
    }
};

// PPI that are notified
// EIP512347 >>> Fault Tolerance feature support through TopSwap
#if 0
EFI_PEI_NOTIFY_DESCRIPTOR mPeiMemoryDiscoveredNotifyDesc = {
  (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
  &gEfiPeiMemoryDiscoveredPpiGuid,
  PeiMemoryDiscoveredNotify
};
#endif
// EIP512347 <<< Fault Tolerance feature support through TopSwap
//----------------------------------------------------------------------------

/**
    Provide the chipset vendor number.

    @param VOID

    @retval 0 Unknown.
    @retval 1 Intel.
    @retval 2 AMD.

    @note  .
**/
UINT8
EFIAPI
CrbPeiGetChipsetVendorNo (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
  )
{
    UINT32      Index;
    UINT32      RegisterEax;
    UINT32      RegisterEbx;
    UINT32      RegisterEcx;
    UINT32      RegisterEdx;
    // Intel
    // EBX 756E6547 "uneG"
    // ECX 6C65746E "letn"
    // EDX 49656e69 "Ieni"
    // AMD
    //EBX 68747541 "htuA"
    //ECX 444D4163 "DMAc"
    //EDX 69746E65 "itne"
    CHAR8 CONST Intel[6] = "letnI";
    CHAR8 CONST Amd[4] = "DMA";
    CHAR8 MyString[5];
    UINT8 CpuString;
    UINT8 ChipsetVendorNo = 0;

    Index = 0;
    Index = AsmCpuid(Index, &RegisterEax, &RegisterEbx, &RegisterEcx, &RegisterEdx);
    CpuString = (UINT8)(RegisterEdx >> 24);
    MyString[4] = (CHAR8)CpuString;
    CpuString = (UINT8)(RegisterEcx & 0xFF);
    MyString[3] = (CHAR8)CpuString;
    CpuString = (UINT8)((RegisterEcx >> 8) & 0xFF);
    MyString[2] = (CHAR8)CpuString;
    CpuString = (UINT8)((RegisterEcx >> 16) & 0xFF);
    MyString[1] = (CHAR8)CpuString;
    CpuString = (UINT8)((RegisterEcx >> 24) & 0xFF);
    MyString[0] = (CHAR8)CpuString;

    if (CompareMem(MyString, Intel, 5) == 0) {
        ChipsetVendorNo = 1;
    } else if (CompareMem(MyString, Amd, 3) == 0) {
        ChipsetVendorNo = 2;
    }

    return ChipsetVendorNo;
}

/**
    Provide the CPU ID.

    @param
        AMI_PEI_CRBINFO_PPI   *This

    @retval EAX : Version Information (Type, Family, Model, and Stepping ID)

    @note  .
**/
UINT32
EFIAPI
CrbPeiGetCpuId (
  IN  CONST AMI_PEI_CRBINFO_PPI     *This
  )
{
    UINT32  Index = 1;
    UINT32  RegisterEax = (UINT32)-1;
    // EAX : Version Information (Type, Family, Model, and Stepping ID)
    Index = AsmCpuid(Index, &RegisterEax, NULL, NULL, NULL);
    return RegisterEax;
}

/**
    Provide the PCI DID/VID of the north bridge.

    @param VOID

    @retval -1 - Undefined.
    @retval others PCI DID/VID.

    @note  .
**/
UINT32
EFIAPI
CrbPeiGetNorthBridgePciId (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
  )
{
    UINT32 PciId = (UINT32)-1;

    if (This->GetChipsetVendorNo(This) == 1) {
        PciId = PciRead32(PCI_LIB_ADDRESS(0, 0, 0, 0));
    } else if (This->GetChipsetVendorNo(This) == 2) {
        PciId = PciRead32(PCI_LIB_ADDRESS(0, 0, 0, 0));
    }

    return PciId;
}

/**
    Provide the PCI DID/VID of the south bridge.

    @param VOID

    @retval -1 - Undefined.
    @retval others PCI DID/VID.

    @note  .
**/
UINT32
EFIAPI
CrbPeiGetSouthBridgePciId (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
  )
{
    UINT32 PciId = (UINT32)-1;

    if (This->GetChipsetVendorNo(This) == 1) {
        PciId = PciRead32(PCI_LIB_ADDRESS(0, 31, 0, 0));
    } else if (This->GetChipsetVendorNo(This) == 2){
        PciId = PciRead32(PCI_LIB_ADDRESS(0, 20, 0, 0));
    }

    return PciId;
}

/**
    Provide the project ID.

    @param VOID

    @retval NULL Undefined / error.
    @retval others Project ID.

    @note  .
**/
CHAR8*
EFIAPI
CrbPeiGetProjectId (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
  )
{
    return ProjectTag;
}

/**
    Provide the BIOS revision.

    @param VOID

    @retval -1 - Undefined / error.
    @retval others BIOS revision.

    @note  .
**/
UINT16
EFIAPI
CrbPeiGetBiosRevision (
  IN  CONST AMI_PEI_CRBINFO_PPI  *This
  )
{
    return (CRB_PROJECT_MAJOR_VERSION << 8) | CRB_PROJECT_MINOR_VERSION;
}

// EIP512347 >>> Fault Tolerance feature support through TopSwap
#if 0
/**
    Function that will force the system into recovery mode

    @param PeiServices Pointer to the Pointer to the Pei Services Table
**/
VOID InitRecovery(
    IN EFI_PEI_SERVICES **PeiServices
)
{
    static EFI_PEI_PPI_DESCRIPTOR RecoveryModePpi = {
        EFI_PEI_PPI_DESCRIPTOR_PPI | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST,
        &gEfiPeiBootInRecoveryModePpiGuid, NULL
    };

    EFI_BOOT_MODE BootMode;
    EFI_STATUS Status;

    Status = (*PeiServices)->GetBootMode(PeiServices, &BootMode);

    if(EFI_ERROR(Status) || (BootMode != BOOT_IN_RECOVERY_MODE)) {
        (*PeiServices)->SetBootMode(PeiServices, BOOT_IN_RECOVERY_MODE);
        (*PeiServices)->InstallPpi(PeiServices, &RecoveryModePpi);
        PEI_PROGRESS_CODE(PeiServices, PEI_RECOVERY_AUTO);
    }
}

/**
    Function that will set recovery mode if backup FVs signature invalid for RunTime flash case.

    @param PeiServices Pointer to the Pointer to the Pei Services Table
**/
EFI_STATUS
EFIAPI
IsBackupFvValid(
    IN EFI_PEI_SERVICES **PeiServices
)
{
    EFI_STATUS                  Status = EFI_SUCCESS;
    EFI_FIRMWARE_VOLUME_HEADER  *BackupFvHdr;
    
    BackupFvHdr = (EFI_FIRMWARE_VOLUME_HEADER*)FV_BB_BACKUP_BASE;
    if(BackupFvHdr->Signature != EFI_FVH_SIGNATURE) {
        Status = EFI_VOLUME_CORRUPTED;
    }

    BackupFvHdr = (EFI_FIRMWARE_VOLUME_HEADER*)FV_FSP_M_T_BACKUP_BASE;
    if(BackupFvHdr->Signature != EFI_FVH_SIGNATURE) {
        Status = EFI_VOLUME_CORRUPTED;
    }

    BackupFvHdr = (EFI_FIRMWARE_VOLUME_HEADER*)FV_FSP_S_BACKUP_BASE;
    if(BackupFvHdr->Signature != EFI_FVH_SIGNATURE) {
        Status = EFI_VOLUME_CORRUPTED;
    }

    BackupFvHdr = (EFI_FIRMWARE_VOLUME_HEADER*)FV_BB_AFTER_MEMORY_BACKUP_BASE;
    if(BackupFvHdr->Signature != EFI_FVH_SIGNATURE) {
        Status = EFI_VOLUME_CORRUPTED;
    }

    BackupFvHdr = (EFI_FIRMWARE_VOLUME_HEADER*)FV_DATA_BACKUP_BASE;
    if(BackupFvHdr->Signature != EFI_FVH_SIGNATURE) {
        Status = EFI_VOLUME_CORRUPTED;
    }

    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_INFO, "IsBackupFvValid: Backup FVs invalid, InitRecovery.\n"));
        InitRecovery(PeiServices);
    }
    
    return Status;
}

/**
This function is called after PEI core discover memory and finish migration.

@param[in] PeiServices    Pointer to PEI Services Table.
@param[in] NotifyDesc     Pointer to the descriptor for the Notification event that
caused this function to execute.
@param[in] Ppi            Pointer to the PPI data associated with this function.

@retval EFI_STATUS        Always return EFI_SUCCESS
**/
EFI_STATUS
EFIAPI
PeiMemoryDiscoveredNotify (
  IN EFI_PEI_SERVICES          **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR *NotifyDesc,
  IN VOID                      *Ppi
  )
{    
    const UINTN FvRecoveryBase = FV_BB_AFTER_MEMORY_BASE;
    EFI_FIRMWARE_VOLUME_HEADER *FvRecoveryHdr = (EFI_FIRMWARE_VOLUME_HEADER*)FV_BB_AFTER_MEMORY_BASE;    
    EFI_FIRMWARE_VOLUME_HEADER *FvNewBackupRecoveryHdr = (EFI_FIRMWARE_VOLUME_HEADER*)FV_NEW_BB_AFTER_MEMORY_BACKUP_ADDRESS;
    VOID            *MemBuffer;
    FSP_INFO_HEADER *FspsHeaderPtr;
    
    DEBUG((DEBUG_INFO, "CrbPei PeiMemoryDiscoveredNotify()\n"));

    if (BUILD_TIME_BACKUP) {
        if (!IsTopSwapOn()) {
#if BUILD_TIME_BACKUP
            IsBackupFvValid(PeiServices);
#endif
            return EFI_SUCCESS;
        }
    } else {
        if (!IsTopSwapOn() && (FvRecoveryHdr->Signature == EFI_FVH_SIGNATURE))  //TopSwap if OFF - do nothing
            return EFI_SUCCESS;
    }
    
    MemBuffer = (VOID *)AllocatePages (EFI_SIZE_TO_PAGES ((UINTN)FV_FSP_S_BACKUP_SIZE));
    if (MemBuffer != NULL) {
        if (!BUILD_TIME_BACKUP) {
          if (FvNewBackupRecoveryHdr->Signature == EFI_FVH_SIGNATURE) {
            CopyMem( MemBuffer, (VOID *)FV_NEW_FSP_S_BACKUP_ADDRESS, FV_FSP_S_BACKUP_SIZE);
          } else {            
            CopyMem( MemBuffer, (VOID *)FV_FSP_S_BACKUP_ADDRESS, FV_FSP_S_BACKUP_SIZE);
          }
        
          if (IsTopSwapOn()) {
            CopyMem( MemBuffer, (VOID *)FV_FSP_S_BACKUP_ADDRESS, FV_FSP_S_BACKUP_SIZE);
          }
        } else {
            CopyMem( MemBuffer, (VOID *)FV_FSP_S_BACKUP_ADDRESS, FV_FSP_S_BACKUP_SIZE);
        }
        
        DEBUG ((DEBUG_INFO, "Before PcdFspsBaseAddress - 0x%x\n", PcdGet32 (PcdFspsBaseAddress)));
        PcdSet32S(PcdFspsBaseAddress, (PcdGet32(PcdFspsBaseAddress) - (FV_FSP_S_BASE - (UINT32)MemBuffer)));
        DEBUG ((DEBUG_INFO, "After PcdFspsBaseAddress - 0x%x\n", PcdGet32 (PcdFspsBaseAddress)));
        
        FspsHeaderPtr = (FSP_INFO_HEADER *)FspFindFspHeader (PcdGet32 (PcdFspsBaseAddress));
        DEBUG ((DEBUG_INFO, "FspsHeaderPtr - 0x%x\n", FspsHeaderPtr));
        FspsHeaderPtr->ImageBase = PcdGet32 (PcdFspsBaseAddress); 
        
    } else {
        DEBUG((DEBUG_ERROR, "Fail to allocate memory for FV_FSP_S\n"));
    }
    
    return EFI_SUCCESS;
}
#endif
// EIP512347 <<< Fault Tolerance feature support through TopSwap

/**
    This function is the entry point for this PEI. This function
    initializes the chipset CRB

    @param FfsHeader   Pointer to the FFS file header
    @param PeiServices Pointer to the PEI services table

    @retval Return Status based on errors that occurred while waiting for
        time to expire.

    @note  This function could initialize CRB for anything.

**/

EFI_STATUS EFIAPI CrbPeiInit (
    IN       EFI_PEI_FILE_HANDLE   FileHandle,
    IN CONST EFI_PEI_SERVICES     **PeiServices )
{
    EFI_STATUS  Status;

    Status = (*PeiServices)->InstallPpi(PeiServices, &gCrbPpiList[0]);
    ASSERT_EFI_ERROR (Status);

// EIP512347 >>> Fault Tolerance feature support through TopSwap
#if 0
    Status = (*PeiServices)->NotifyPpi(PeiServices, &mPeiMemoryDiscoveredNotifyDesc);
    ASSERT_EFI_ERROR(Status);
#endif
// EIP512347 <<< Fault Tolerance feature support through TopSwap

    return EFI_SUCCESS;
}
