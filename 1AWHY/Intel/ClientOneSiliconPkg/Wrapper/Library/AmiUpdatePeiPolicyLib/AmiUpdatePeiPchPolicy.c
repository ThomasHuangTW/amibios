//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiUpdatePeiPchPolicy.c
    This file provides services for PCH policy update in PEI phase.

**/

#include <Efi.h>
#include <Token.h>
#include <Library/DebugLib.h>
#include <SbChipsetGuid.h>
#include <Library/PchInfoLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/PeiServicesLib.h>
#include <SbSetupData.h>
#include <Library/MmPciLib.h>
#include <Library/PciLib.h>
#include <Ppi/CpuIo.h>
#include <Ppi/Stall.h>
#include <Library/SbHdaVerbTableLib.h>
#include <PlatformInfo.h>
#include <SbPolicyUpdate.h>
//#include <Board/Include/PeiPlatformHookLib.h>
#include <Pi/PiFirmwareVolume.h>
#include <Pi/PiFirmwareFile.h>
#include <Library/PeiServicesTablePointerLib.h>
#include <SioSetup.h>
#if defined(GenericSio_SUPPORT) && (GenericSio_SUPPORT == 1)
#include <Library/AmiSioPeiLib.h>
#endif
#include <Library/EcLib.h>
#include <Library/PchPcieRpLib.h>
#include <Library/ConfigBlockLib.h>
#include <Library/AmiBoardInfoLib.h>
#include <Library/AmiSdlLib.h>
#include <Ppi/Spi.h>
#include <Ppi/ReadOnlyVariable2.h>
#include <Library/HobLib.h>
#include <PcieRegs.h>
#include <Register/PchPcieRpRegs.h>
#include <Register/PchRegs.h>
#include <PchConfigHob.h>
#include <UsbConfig.h>
#include <Library/AmiUpdatePeiPolicyLib.h>
#include <Library/AmiOemUpdatePeiPolicyLib.h>
#if defined(LZMA_SUPPORT) && (LZMA_SUPPORT == 1)
#include <Library/LzmaCustomDecompressLib/LzmaDecompressLibInternal.h>
#else
#include <Library/UefiDecompressLib.h>
#include <Library/MemoryAllocationLib.h>
#endif

#if FixedPcdGetBool(PcdFspModeSelection) == 1
#include <FspsUpd.h>
#endif

#define RETRAIN_DELAY      50

EFI_STATUS
EFIAPI
UpdateSiConfigOemSsidTable(
    IN CONST EFI_PEI_SERVICES   **PeiServices,
    IN OUT SI_POLICY_PPI  *SiPolicy,
    IN VOID               *FspsUpd
);

typedef struct {
    EFI_FFS_FILE_HEADER FfsHdr;
    EFI_COMMON_SECTION_HEADER SecHdr;
    EFI_GUID            SectionGuid;
    UINT8               FwCapHdr[0];
} AMI_FFS_COMMON_SECTION_HEADER;

#define AMI_PCI_DATA_SIG  0x4154414449435024 //"$PCIDATA"

#define ALIGNMENT_4KB     0x1000

typedef enum {
    AmiUndefinedType        = 0,
    AmiDescriptorType       = 1,
    AmiBiosType             = 2,
    AmiMeType               = 3,
    AmiGbeType              = 4,
    AmiPlatformDataType     = 5
} AMI_PCH_SPI_REGION_TYPE;

typedef struct _AMI_SPI_PROTECTED_RANGE_CONIFG{
    AMI_PCH_SPI_REGION_TYPE  AmiPchSpiRegionType;
    BOOLEAN                  WriteProtectionEnable;
    BOOLEAN                  ReadProtectionEnable;
    UINT32                   ProtectedRangeBase;
    UINT32                   ProtectedRangeLength;
} AMI_SPI_PROTECTED_RANGE_CONIFG;

EFI_STATUS
EFIAPI
OverrideFprrEndOfPei(
  IN CONST EFI_PEI_SERVICES     **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR  *NotifyDescriptor,
  IN VOID                       *Ppi
);

static EFI_PEI_NOTIFY_DESCRIPTOR  mOverrideFprrEndOfPeiNotifyList = {
  (EFI_PEI_PPI_DESCRIPTOR_NOTIFY_CALLBACK | EFI_PEI_PPI_DESCRIPTOR_TERMINATE_LIST),
  &gEfiEndOfPeiSignalPpiGuid,
  (EFI_PEIM_NOTIFY_ENTRY_POINT)OverrideFprrEndOfPei
};

//----------------------------------------------------------------------------
// Constant, Macro and Type Definition(s)
//----------------------------------------------------------------------------
static EFI_GUID  gSetupGuid             = SETUP_GUID;
static EFI_GUID  FwFfsGuid              = {0x0cae55c0, 0x65b3, 0x4734, 0x83, 0x2a, 0x74, 0x32, 0x2e, 0x1c, 0x81, 0x3a};

VOID
SbPcieDetectNonComplaintPcieDevice (
  IN CONST EFI_PEI_SERVICES       **PeiServices,
  IN EFI_PEI_STALL_PPI      *StallPpi,
  IN UINTN                  Index,
  IN SI_POLICY_PPI          *SiPolicy,
  IN VOID                   *FspsUpd,
  IN PCH_SETUP              *PchSetup
)
{
  UINTN                 Pcie_RP_Dev = 0;
  UINTN                 Pcie_RP_Fun = 0;
  PCH_PCIE_CONFIG       *PcieRpConfig;

  PcieRpConfig = NULL;

#if FixedPcdGetBool(PcdFspModeSelection) == 0
  EFI_STATUS            Status;

  Status = GetConfigBlock ((VOID *) SiPolicy, &gPchPcieConfigGuid, (VOID *) &PcieRpConfig);
  ASSERT_EFI_ERROR (Status);
#endif

#if FixedPcdGetBool(PcdFspModeSelection) == 1
  if ((((FSPS_UPD *) FspsUpd)->FspsConfig.PcieRpPcieSpeed[Index] == PcieAuto) &&
#else
  // cppcheck-suppress nullPointer
  if ((PcieRpConfig->RootPort[Index].PcieRpCommonConfig.PcieSpeed == PcieAuto) &&
#endif
     (PchSetup->PcieRootPortEn[Index]!= 0)) {
     GetPchPcieRpDevFun (Index, &Pcie_RP_Dev, &Pcie_RP_Fun);

     DEBUG ((DEBUG_INFO, "Enhance Detect Non-Compliance PCIE Device @B:0|D:0x%x|F:0x%x Start .\n", Pcie_RP_Dev, Pcie_RP_Fun));

     // Assign temp bus
     DEBUG ((DEBUG_INFO, "Assign temp bus ...\n"));
     PciWrite32 (PCI_LIB_ADDRESS(DEFAULT_PCI_BUS_NUMBER_PCH, Pcie_RP_Dev, Pcie_RP_Fun, R_PCI_BRIDGE_BNUM), 0x00010100);

     //
     // A config write is required in order for the device to re-capture the Bus number,
     // according to PCI Express Base Specification, 2.2.6.2
     // Write to a read-only register VendorID to not cause any side effects.
     //
     PciWrite32 (PCI_LIB_ADDRESS(1, 0, 0, PCI_VENDOR_ID_OFFSET), 0x12345678);

     if (PciRead16 (PCI_LIB_ADDRESS(1, 0, 0, PCI_VENDOR_ID_OFFSET)) == 0xFFFF) {
       DEBUG ((DEBUG_INFO, "Can't find Device... Retrain device first.\n"));
       // Link Disable
       PciWrite8 (PCI_LIB_ADDRESS(DEFAULT_PCI_BUS_NUMBER_PCH, Pcie_RP_Dev, Pcie_RP_Fun, R_PCH_PCIE_CFG_LCTL), B_PCIE_LCTL_LD);
       StallPpi->Stall( PeiServices, StallPpi, (RETRAIN_DELAY * 10) ); //delay 500us
       // Retrain Link
       PciWrite8 (PCI_LIB_ADDRESS(DEFAULT_PCI_BUS_NUMBER_PCH, Pcie_RP_Dev, Pcie_RP_Fun, R_PCH_PCIE_CFG_LCTL), B_PCIE_LCTL_RL);
       StallPpi->Stall( PeiServices, StallPpi, (RETRAIN_DELAY * 8000) ); //delay 400ms
       if (PciRead16 (PCI_LIB_ADDRESS(1, 0, 0, PCI_VENDOR_ID_OFFSET)) == 0xFFFF) {
         DEBUG ((DEBUG_INFO, "Still can't find Device in Gen2 Speed... Speed is setted in Gen1 and delay 200 ms.\n"));
         // Set Speed to Gen1
         PciAndThenOr8 (PCI_LIB_ADDRESS(DEFAULT_PCI_BUS_NUMBER_PCH, Pcie_RP_Dev, Pcie_RP_Fun, R_PCH_PCIE_CFG_LCTL2), ~0x03, 0x01);
         StallPpi->Stall( PeiServices, StallPpi, (RETRAIN_DELAY * 4000) ); //delay 200ms

         PciAndThenOr16 (PCI_LIB_ADDRESS(DEFAULT_PCI_BUS_NUMBER_PCH, Pcie_RP_Dev, Pcie_RP_Fun, R_PCH_PCIE_CFG_MPC), ~BIT13, 0x01);  // V_PCH_PCIE_MPC_PCIESD_GEN1 << N_PCH_PCIE_MPC_PCIESD
         StallPpi->Stall( PeiServices, StallPpi, (RETRAIN_DELAY * 4000) ); //delay 200ms

         if (PciRead16 (PCI_LIB_ADDRESS(1, 0, 0, PCI_VENDOR_ID_OFFSET)) == 0xFFFF) {
           DEBUG ((DEBUG_INFO, "Still can't find Device in Gen1 Speed... Retrain device again !!!\n"));
           // Link Disable
           PciWrite8 (PCI_LIB_ADDRESS(DEFAULT_PCI_BUS_NUMBER_PCH, Pcie_RP_Dev, Pcie_RP_Fun, R_PCH_PCIE_CFG_LCTL), B_PCIE_LCTL_LD);
           StallPpi->Stall( PeiServices, StallPpi, (RETRAIN_DELAY * 10) ); //delay 500us
           // Retrain Link
           PciWrite8 (PCI_LIB_ADDRESS(DEFAULT_PCI_BUS_NUMBER_PCH, Pcie_RP_Dev, Pcie_RP_Fun, R_PCH_PCIE_CFG_LCTL), B_PCIE_LCTL_RL);
           StallPpi->Stall( PeiServices, StallPpi, (RETRAIN_DELAY * 8000) ); //delay 400ms

           if (PciRead16 (PCI_LIB_ADDRESS(1, 0, 0, PCI_VENDOR_ID_OFFSET)) == 0xFFFF) {
             // cppcheck-suppress nullPointer
             UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PcieRpPcieSpeed[Index],
                       PcieRpConfig->RootPort[Index].PcieRpCommonConfig.PcieSpeed,
                       PcieGen1);
           }
         } else {
             // cppcheck-suppress nullPointer
             UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PcieRpPcieSpeed[Index],
                       PcieRpConfig->RootPort[Index].PcieRpCommonConfig.PcieSpeed,
                       PcieGen1);
         }
       }
     }

     // Remove temp bus
     DEBUG ((DEBUG_INFO, "Remove temp bus.\n"));
     PciWrite32 (PCI_LIB_ADDRESS(DEFAULT_PCI_BUS_NUMBER_PCH, Pcie_RP_Dev, Index, PCI_BRIDGE_PRIMARY_BUS_REGISTER_OFFSET), 0xFF000000);

     DEBUG ((DEBUG_INFO, "Enhance Detect Non-Compliance PCIE Device end.\n"));
  }

}

VOID
AmiUpdatePchUsbConfig (
    IN CONST EFI_PEI_SERVICES   **PeiServices,
    IN SB_SETUP_DATA            *SbSetupData,
    IN OUT SI_POLICY_PPI        *SiPolicy,
    IN VOID                     *FspsUpd
)
{
#if FixedPcdGetBool(PcdFspModeSelection) == 0
    EFI_STATUS          Status;
#endif
#if defined USB_OVERCURRENT_PIN_OVERRIDE_SUPPORT && USB_OVERCURRENT_PIN_OVERRIDE_SUPPORT == 1
    UINTN               i;
#endif
    USB_CONFIG          *PchUsbConfig;
#if defined USB_OVERCURRENT_PIN_OVERRIDE_SUPPORT && USB_OVERCURRENT_PIN_OVERRIDE_SUPPORT == 1 && !USB_OVERCURRENT_PIN_OVERRIDE_USE_ELINK
    UINT8 USB20OverCurrentMapping[] = {USB_OVER_CURRENT_MAPPING_SETTINGS};
    UINT8 USB30OverCurrentMapping[] = {USB30_OVER_CURRENT_MAPPING_SETTINGS};
#endif
    DEBUG ((DEBUG_INFO, "AmiUpdatePchUsbConfig() - Start\n"));

    PchUsbConfig = NULL;

#if FixedPcdGetBool(PcdFspModeSelection) == 0
    Status = GetConfigBlock ((VOID *)SiPolicy, &gUsbConfigGuid, (VOID *)&PchUsbConfig);
    ASSERT_EFI_ERROR (Status);

    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_ERROR, "Fail to get PchUsbConfig, Skip updating PchUsbConfig\n"));
        return;
    }
#endif

    if (PcdGetBool(PcdAmiOemUsbPerPortDisableSupport) == TRUE) {
	// cppcheck-suppress nullPointer
        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.UsbPdoProgramming, PchUsbConfig->PdoProgramming, FALSE);
    }

#if defined USB_OVERCURRENT_PIN_OVERRIDE_SUPPORT && USB_OVERCURRENT_PIN_OVERRIDE_SUPPORT == 1
#if USB_OVERCURRENT_PIN_OVERRIDE_USE_ELINK
    DEBUG((EFI_D_INFO, "AMI USB overcurrent pin override by Setup\n"));
    if (SbSetupData->UsbOverCurrentPinMapping.UsbOverCurrentPinOverride == 1) {
        if (SbSetupData->UsbOverCurrentPinMapping.Usb20PinNum == GetPchUsb2MaxPhysicalPortNum()) {
            for (i = 0; i < GetPchUsb2MaxPhysicalPortNum(); i++) {
                UPDATE_POLICY (((FSPS_UPD *)FspsUpd)->FspsConfig.Usb2OverCurrentPin[i],
                        PchUsbConfig->PortUsb20[i].OverCurrentPin,
                        SbSetupData->UsbOverCurrentPinMapping.Usb20PinMapping[i]);
#if FixedPcdGetBool(PcdFspModeSelection) == 1
                DEBUG((EFI_D_INFO, "PortUsb20[%d] = %d\n", i, ((FSPS_UPD *)FspsUpd)->FspsConfig.Usb2OverCurrentPin[i]));
#else
                DEBUG((EFI_D_INFO, "PortUsb20[%d] = %d\n", i, PchUsbConfig->PortUsb20[i].OverCurrentPin));
#endif
            }
            for (; i < MAX_USB2_PORTS; i++) {
                UPDATE_POLICY (((FSPS_UPD *)FspsUpd)->FspsConfig.Usb2OverCurrentPin[i],
                        PchUsbConfig->PortUsb20[i].OverCurrentPin,
                        USB_OC_SKIP);
            }
        }

        if (SbSetupData->UsbOverCurrentPinMapping.Usb30PinNum == GetPchXhciMaxUsb3PortNum()) {
            for (i = 0; i < GetPchXhciMaxUsb3PortNum(); i++) {
                UPDATE_POLICY (((FSPS_UPD *)FspsUpd)->FspsConfig.Usb3OverCurrentPin[i],
                        PchUsbConfig->PortUsb30[i].OverCurrentPin,
                        SbSetupData->UsbOverCurrentPinMapping.Usb30PinMapping[i]);
#if FixedPcdGetBool(PcdFspModeSelection) == 1
                DEBUG((EFI_D_INFO, "PortUsb30[%d] = %d\n", i, ((FSPS_UPD *)FspsUpd)->FspsConfig.Usb3OverCurrentPin[i]));
#else
                DEBUG((EFI_D_INFO, "PortUsb30[%d] = %d\n", i, PchUsbConfig->PortUsb30[i].OverCurrentPin));
#endif
            }
            for (; i < MAX_USB3_PORTS; i++) {
                UPDATE_POLICY (((FSPS_UPD *)FspsUpd)->FspsConfig.Usb3OverCurrentPin[i],
                        PchUsbConfig->PortUsb30[i].OverCurrentPin,
                        USB_OC_SKIP);
            }
        }
    }
#else
    DEBUG((EFI_D_INFO, "AMI USB overcurrent pin override by ELINK\n"));
    if (sizeof(USB20OverCurrentMapping) == GetPchUsb2MaxPhysicalPortNum()) {
        for (i = 0; i < GetPchUsb2MaxPhysicalPortNum(); i++) {
            UPDATE_POLICY (((FSPS_UPD *)FspsUpd)->FspsConfig.Usb2OverCurrentPin[i],
                    PchUsbConfig->PortUsb20[i].OverCurrentPin,
                    USB20OverCurrentMapping[i]);
#if FixedPcdGetBool(PcdFspModeSelection) == 1
            DEBUG((EFI_D_INFO, "PortUsb20[%d] = %d\n", i, ((FSPS_UPD *)FspsUpd)->FspsConfig.Usb2OverCurrentPin[i]));
#else
            DEBUG((EFI_D_INFO, "PortUsb20[%d] = %d\n", i, PchUsbConfig->PortUsb20[i].OverCurrentPin));
#endif
        }
        for (; i < MAX_USB2_PORTS; i++) {
            UPDATE_POLICY (((FSPS_UPD *)FspsUpd)->FspsConfig.Usb2OverCurrentPin[i],
                    PchUsbConfig->PortUsb20[i].OverCurrentPin,
                    USB_OC_SKIP);
        }
    }

    if (sizeof(USB30OverCurrentMapping) == GetPchXhciMaxUsb3PortNum()) {
        for (i = 0; i < GetPchXhciMaxUsb3PortNum(); i++) {
            UPDATE_POLICY (((FSPS_UPD *)FspsUpd)->FspsConfig.Usb3OverCurrentPin[i],
                    PchUsbConfig->PortUsb30[i].OverCurrentPin,
                    USB30OverCurrentMapping[i]);
#if FixedPcdGetBool(PcdFspModeSelection) == 1
            DEBUG((EFI_D_INFO, "PortUsb30[%d] = %d\n", i, ((FSPS_UPD *)FspsUpd)->FspsConfig.Usb3OverCurrentPin[i]));
#else
            DEBUG((EFI_D_INFO, "PortUsb30[%d] = %d\n", i, PchUsbConfig->PortUsb30[i].OverCurrentPin));
#endif
        }
        for (; i < MAX_USB3_PORTS; i++) {
            UPDATE_POLICY (((FSPS_UPD *)FspsUpd)->FspsConfig.Usb3OverCurrentPin[i],
                    PchUsbConfig->PortUsb30[i].OverCurrentPin,
                    USB_OC_SKIP);
        }
    }
#endif
#endif

    DEBUG ((DEBUG_INFO, "AmiUpdatePchUsbConfig() - End\n"));
}

VOID
AmiUpdatePchAudioConfig (
    IN CONST EFI_PEI_SERVICES   **PeiServices,
    IN PCH_SETUP                *PchSetup,
    IN OUT SI_POLICY_PPI        *SiPolicy,
    IN VOID                     *FspsUpd
)
{
    DEBUG ((DEBUG_INFO, "AmiUpdatePchAudioConfig() - Start, PchHdAudio = %x\n", PchSetup->PchHdAudio));

    if(PchSetup->PchHdAudio != 0) {
#ifdef OEM_HDA_VERB_TABLE_INSTALL
        // Install OEM Verb Table
        AmiInstallOemHdaVerbTables(PeiServices, SiPolicy, FspsUpd);
#endif
    } // PchHdAudio is enable

    DEBUG ((DEBUG_INFO, "AmiUpdatePchAudioConfig() - End\n"));
}

/**
    This Parses SDL Data Table Buffer and return pointer to the data table
    with given "Signature"


    @param DataPtr Pointer to the SDL Data Buffer.
    @param DataLen Total Data Buffer Length in bytes.
    @param Signature Total Data Buffer Length in bytes.
    @param TblPtr Pointer to the data table with "Signature".

    @retval EFI_SUCCESS Function executed successfully,
    @retval EFI_ALREADY_STARTED driver already started
    @retval EFI_OUT_OF_RESOURCES not enough memory to perform operation

**/
EFI_STATUS ParseAmiSdlData(UINT8 *DataPtr, UINTN DataLen, UINT64 Signature, OUT VOID **TblPtr){
    UINT8   *start=DataPtr;
    UINT64  *sig;
    UINTN   i;
//-----------------
    if(start==NULL || TblPtr==NULL || DataLen==0 ) return EFI_INVALID_PARAMETER;

    for(i=0; i<DataLen-sizeof(UINT64); i++){
        sig=(UINT64*)(&start[i]);
        if(*sig == Signature) {
            *TblPtr=sig;
            return EFI_SUCCESS;
        }
    }
    return EFI_NOT_FOUND;
}

VOID
AmiUpdatePchDevIntConfig (
    IN CONST EFI_PEI_SERVICES   **PeiServices,
    IN OUT SI_POLICY_PPI        *SiPolicy,
    IN VOID                     *FspsUpd
)
{
    EFI_STATUS                      Status;
    EFI_FIRMWARE_VOLUME_HEADER      *pFV;
    UINTN                           FvNum=0;
    BOOLEAN                         Found = FALSE;
    EFI_FFS_FILE_HEADER             *pFile;
    AMI_SDL_PCI_DATA                *DataPtr;
    UINT8                           NumOfDevIntConfig;
    PCH_DEVICE_INTERRUPT_CONFIG     *DevIntConfig;
    UINT32                          PciDevCount;
    AMI_SDL_PCI_DEV_INFO            *PciDevice;
    UINT8                           i, Index, Index2, Func;
//AMI_OVERRIDE_START >>> EIP499799 Fix EDK2 build can't boot
    UINT8                           SkipDeviceTable[] = {18, 21, 25, 30};
//AMI_OVERRIDE_START >>> EIP499799  Fix EDK2 build can't boot
    BOOLEAN                         SkipDevFound;
#if defined(LZMA_SUPPORT) && (LZMA_SUPPORT == 1)
    UINT8                           *Data;
    UINTN                           DataLen;
    UINT32                          DestinationSize;
    UINT32                          ScratchSize;
    UINT8                           *DecompressData;
    EFI_PHYSICAL_ADDRESS            ScratchBuf;
#else
    EFI_COMMON_SECTION_HEADER       *Section;
    UINT32                          FileSize;
    VOID                            *CompressionSource;
    UINT32                          UncompressedLength;
    UINT8                           CompressionType;
    UINT32                          DstBufferSize;
    UINT32                          ScratchBufferSize;
    UINT8                           *DstBuffer;
    UINT8                           *ScratchBuffer;
    UINT32                          CompressionSourceSize;
    EFI_COMPRESSION_SECTION         *CompressionSection;
#endif
#if FixedPcdGetBool(PcdFspModeSelection) == 0
    PCH_INTERRUPT_CONFIG            *InterruptConfig;

    InterruptConfig = NULL;
#endif

    DEBUG ((DEBUG_INFO, "AmiUpdatePchDevIntConfig() - Start\n"));

#if FixedPcdGetBool(PcdFspModeSelection) == 0
    Status = GetConfigBlock ((VOID *) SiPolicy, &gInterruptConfigGuid, (VOID *) &InterruptConfig);
    ASSERT_EFI_ERROR (Status);
#endif

    //
    //  Skip FV_BB Firmware Volume
    //
    Status = (*PeiServices)->FfsFindNextVolume (PeiServices, FvNum, (EFI_PEI_FV_HANDLE *)&pFV);

    while (TRUE) {
      Status = (*PeiServices)->FfsFindNextVolume( PeiServices, FvNum, (EFI_PEI_FV_HANDLE *)&pFV );
      if ( EFI_ERROR( Status ) ) {
        return;
      }

      pFile = NULL;

      while (TRUE) {
        Status = (*PeiServices)->FfsFindNextFile( PeiServices,
                                                  EFI_FV_FILETYPE_ALL,
                                                  pFV,
                                                  (EFI_PEI_FILE_HANDLE *)&pFile );

        if (Status == EFI_NOT_FOUND) {
          break;
        }

        if (CompareGuid(&FwFfsGuid, &(pFile->Name))) {
          Found = TRUE;
          break;
        }
      }

      if (Found) {
        break;
      } else {
        FvNum++;
      }
    }
    if (Found == FALSE) {
      DEBUG((EFI_D_ERROR, "Can't found AMI Board Info FFS\n"));
      return;
    }

    DEBUG((EFI_D_INFO, "Found AMI Board Info FFS\n"));

#if defined(LZMA_SUPPORT) && (LZMA_SUPPORT == 1)
    DEBUG((EFI_D_INFO, "LZMA Decompress\n"));

    DataLen = pFile->Size[0] | (UINTN)LShiftU64(pFile->Size[1], 8) | (UINTN)LShiftU64(pFile->Size[2], 16);
    DataLen = DataLen - sizeof(EFI_FFS_FILE_HEADER) - sizeof(EFI_GUID_DEFINED_SECTION);
    Data = (UINT8 *)((UINT32)pFile + sizeof(EFI_FFS_FILE_HEADER) + sizeof(EFI_GUID_DEFINED_SECTION));


    Status = LzmaUefiDecompressGetInfo(Data, DataLen, &DestinationSize, &ScratchSize);
    if ( EFI_ERROR( Status ) ) {
      return;
    }

    Status = (*PeiServices)->AllocatePool(PeiServices, DestinationSize, (VOID **)&DecompressData);
    if ( EFI_ERROR( Status ) ) {
      DEBUG((DEBUG_ERROR, "Fail to allocate pool for DecompressData.\n"));
      return;
    }

    Status = (*PeiServices)->AllocatePages(PeiServices, EfiBootServicesData, EFI_SIZE_TO_PAGES(ScratchSize), &ScratchBuf);
    if ( EFI_ERROR( Status ) ) {
      DEBUG((DEBUG_ERROR, "Fail to allocate pages for ScratchBuf.\n"));
      return;
    }

    Status = LzmaUefiDecompress((VOID *)Data, DataLen, (VOID *)DecompressData, (VOID *)(UINTN)ScratchBuf);
    if ( EFI_ERROR( Status ) ) {
      DEBUG((DEBUG_ERROR, "Fail to decompress data.\n"));
      return;
    }

    Status=ParseAmiSdlData(DecompressData, DestinationSize, AMI_PCI_DATA_SIG, (VOID **)&DataPtr);
    ASSERT_EFI_ERROR(Status);
#else
    DEBUG((EFI_D_INFO, "UEFI Standard Decompress\n"));

    Section = (EFI_COMMON_SECTION_HEADER *) ((UINT8 *) pFile + sizeof (EFI_FFS_FILE_HEADER));
    FileSize = FFS_FILE_SIZE (pFile) - sizeof (EFI_FFS_FILE_HEADER);
    CompressionSection = (EFI_COMPRESSION_SECTION*)Section;

    if (IS_SECTION2 (CompressionSection)) {
      CompressionSource = (VOID *) ((UINT8 *) CompressionSection + sizeof (EFI_COMPRESSION_SECTION2));
      CompressionSourceSize = (UINT32) (SECTION2_SIZE (CompressionSection) - sizeof (EFI_COMPRESSION_SECTION2));
      UncompressedLength = ((EFI_COMPRESSION_SECTION2 *) CompressionSection)->UncompressedLength;
      CompressionType = ((EFI_COMPRESSION_SECTION2 *) CompressionSection)->CompressionType;
    } else {
      CompressionSource = (VOID *) ((UINT8 *) CompressionSection + sizeof (EFI_COMPRESSION_SECTION));
      CompressionSourceSize = (UINT32) (SECTION_SIZE (CompressionSection) - sizeof (EFI_COMPRESSION_SECTION));
      UncompressedLength = CompressionSection->UncompressedLength;
      CompressionType = CompressionSection->CompressionType;
    }

    if (CompressionSection->CommonHeader.Type != EFI_SECTION_COMPRESSION) {
      DEBUG ((DEBUG_ERROR, "CompressionSectionType is not UEFI Standard Compresstion\n"));
      return;
    }

    DEBUG((EFI_D_INFO, "CompressionType = %d\n", CompressionType));

    //
    // Load EFI standard compression.
    // For compressed data, decompress them to destination buffer.
    //
    Status = UefiDecompressGetInfo (
               CompressionSource,
               CompressionSourceSize,
               &DstBufferSize,
               &ScratchBufferSize
               );
    if (EFI_ERROR (Status)) {
      //
      // GetInfo failed
      //
      DEBUG ((DEBUG_ERROR, "Decompress GetInfo Failed - %r\n", Status));
      return;
    }

    //
    // Allocate scratch buffer
    //
    ScratchBuffer = AllocatePages (EFI_SIZE_TO_PAGES (ScratchBufferSize));
    if (ScratchBuffer == NULL) {
      return;
    }

    //
    // Allocate destination buffer, extra one page for adjustment
    //
    DstBuffer = AllocatePages (EFI_SIZE_TO_PAGES (DstBufferSize) + 1);
    if (DstBuffer == NULL) {
      return;
    }

    //
    // DstBuffer still is one section. Adjust DstBuffer offset, skip EFI section header
    // to make section data at page alignment.
    //
    DstBuffer = DstBuffer + EFI_PAGE_SIZE - sizeof (EFI_COMMON_SECTION_HEADER);

    //
    // Call decompress function
    //
    Status = UefiDecompress (
               CompressionSource,
               DstBuffer,
               ScratchBuffer
               );
    if (EFI_ERROR (Status)) {
      //
      // Decompress failed
      //
      DEBUG ((DEBUG_ERROR, "Decompress Failed - %r\n", Status));
      return;
    }

    Status=ParseAmiSdlData(DstBuffer, DstBufferSize, AMI_PCI_DATA_SIG, &DataPtr);
    ASSERT_EFI_ERROR(Status);
#endif

    PciDevCount = DataPtr->PciDevCount;
    PciDevice = DataPtr->PciDevices;
#if FixedPcdGetBool(PcdFspModeSelection) == 1
    NumOfDevIntConfig = ((FSPS_UPD *)FspsUpd)->FspsConfig.NumOfDevIntConfig;
    DevIntConfig = (PCH_DEVICE_INTERRUPT_CONFIG *)((FSPS_UPD *)FspsUpd)->FspsConfig.DevIntConfigPtr;
#else
    NumOfDevIntConfig = InterruptConfig->NumOfDevIntConfig;
    DevIntConfig = InterruptConfig->DevIntConfig;
#endif

#ifndef MDEPKG_NDEBUG
    DEBUG((EFI_D_INFO, "Before Update PCI IRQ\n"));
    for (i = 0; i < NumOfDevIntConfig; i++) {
        DEBUG((EFI_D_INFO, "{%d, %d, %d, %d}\n", DevIntConfig[i].Device, DevIntConfig[i].Function, DevIntConfig[i].IntX, DevIntConfig[i].Irq));
    }
#endif

    for (Index = 18; Index < 32; Index++) {

        SkipDevFound = FALSE;
        for (i = 0; i < sizeof(SkipDeviceTable); i++) {
            if (Index == SkipDeviceTable[i]) {
                DEBUG((EFI_D_INFO, "Skip Dev %d\n", Index));
                SkipDevFound  = TRUE;
            }
        }

        if (SkipDevFound)
            continue;

        // Find B0 D18~31 Func 0 PciDevice
        for (i = 0; i < PciDevCount; i++) {
            if ((PciDevice[i].Bus == 0) && (PciDevice[i].Device == Index) && (PciDevice[i].Function == 0)) {
                break;
            }
        }

        if (i != PciDevCount) {
            for (Index2 = 0; Index2 < NumOfDevIntConfig; Index2++) {
                if (DevIntConfig[Index2].Device == Index) {
                    Func = DevIntConfig[Index2].Function;
                    //if (PciDevice[i].PicIrq[Func % 4].ChipsetReg != 0)
                    DevIntConfig[Index2].IntX = (Func % 4) + 1;
                    //if (PciDevice[i].ApicIrq[Func % 4].IoApicItin != 0)
                    DevIntConfig[Index2].Irq = PciDevice[i].ApicIrq[Func % 4].IoApicItin;
                }
            }
        }
    }

    for (i = 0; i < PciDevCount; i++) {
        if ((PciDevice[i].Bus != 0) || (PciDevice[i].Device < 18) || (PciDevice[i].Device > 31))
            continue;

        for (Index = 0; Index < NumOfDevIntConfig; Index++) {
            if ((DevIntConfig[Index].Device == PciDevice[i].Device) && (DevIntConfig[Index].Function == PciDevice[i].Function))
                break;
        }

        if (Index != NumOfDevIntConfig) {
            for (Index2 = 0; Index2 < 4; Index2++) {
                if ((PciDevice[i].PicIrq[Index2].ChipsetReg != 0) || (PciDevice[i].ApicIrq[Index2].IoApicItin != 0)) {
                    DevIntConfig[Index].IntX = Index2 + 1;
                    DevIntConfig[Index].Irq = PciDevice[i].ApicIrq[Index2].IoApicItin;
                    break;
                }
            }
        }
    }

#ifndef MDEPKG_NDEBUG
    DEBUG((EFI_D_INFO, "After Update PCI IRQ\n"));
    for (i = 0; i < NumOfDevIntConfig; i++) {
        DEBUG((EFI_D_INFO, "{%d, %d, %d, %d}\n", DevIntConfig[i].Device, DevIntConfig[i].Function, DevIntConfig[i].IntX, DevIntConfig[i].Irq));
    }
#endif

    DEBUG ((DEBUG_INFO, "AmiUpdatePchDevIntConfig() - End\n"));
}

#ifndef AMI_CRB_EC_SUPPORT_FLAG
#if defined(GenericSio_SUPPORT) && (GenericSio_SUPPORT == 1)
VOID
OemUpdateLpcDecode (
  IN EFI_PEI_SERVICES       **PeiServices
  )
{
    EFI_STATUS                          Status;
    EFI_PEI_READ_ONLY_VARIABLE2_PPI     *ReadOnlyVariable;
    SIO_DEV_NV_DATA                     SioDevNvData;
    EFI_GUID                            ssg = SIO_VARSTORE_GUID;
    UINTN                               VariableSize;

    DEBUG((EFI_D_INFO, "OemUpdateLpcDecode\n"));

    Status = (*PeiServices)->LocatePpi (PeiServices,
                                        &gEfiPeiReadOnlyVariable2PpiGuid,
                                        0,
                                        NULL,
                                        &ReadOnlyVariable);
    if (EFI_ERROR(Status)) return;

    VariableSize = sizeof(SIO_DEV_NV_DATA);
    // Get COMA decode setting from variable
    Status = ReadOnlyVariable->GetVariable (ReadOnlyVariable,
                                            L"NV_SIO0_LD0",
                                            &ssg,
                                            NULL,
                                            &VariableSize,
                                            &SioDevNvData);

    if(!EFI_ERROR(Status) && (SioDevNvData.DevEnable != 0)) {
      switch(SioDevNvData.DevPrsId) {
        default:
        case 0:
        case 1:
        case 2:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x3F8, 0, dsUART);
            break;
        case 3:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x2F8, 0, dsUART);
            break;
        case 4:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x3E8, 0, dsUART);
            break;
        case 5:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x2E8, 0, dsUART);
            break;
      }
    }

    // Get COMB decode setting from variable
    Status = ReadOnlyVariable->GetVariable (ReadOnlyVariable,
                                            L"NV_SIO0_LD1",
                                            &ssg,
                                            NULL,
                                            &VariableSize,
                                            &SioDevNvData);

    if(!EFI_ERROR(Status) && (SioDevNvData.DevEnable != 0)) {
      switch(SioDevNvData.DevPrsId) {
        default:
        case 0:
        case 1:
        case 2:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x3F8, 1, dsUART);
            break;
        case 3:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x2F8, 1, dsUART);
            break;
        case 4:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x3E8, 1, dsUART);
            break;
        case 5:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x2E8, 1, dsUART);
            break;
      }
    }

    // Get LPT decode setting from variable
    Status = ReadOnlyVariable->GetVariable (ReadOnlyVariable,
                                            L"NV_SIO0_LD2",
                                            &ssg,
                                            NULL,
                                            &VariableSize,
                                            &SioDevNvData);

    if(!EFI_ERROR(Status) && (SioDevNvData.DevEnable != 0)) {
      switch(SioDevNvData.DevPrsId) {
        default:
        case 0:
        case 1:
        case 2:
        case 5:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x378, 0, dsLPT);
            break;
        case 3:
        case 6:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x278, 0, dsLPT);
            break;
        case 4:
        case 7:
            AmiSioLibSetLpcDeviceDecoding(NULL, 0x3BC, 0, dsLPT);
            break;
      }
    }
}
#endif
#endif

VOID
EFIAPI
GetPchSetupData (
    IN CONST EFI_PEI_SERVICES     **PeiServices,
    IN OUT PCH_SETUP        *PchSetup,
    IN OUT SETUP_DATA       *SetupData
    )
{
    EFI_STATUS                      Status;
    EFI_PEI_READ_ONLY_VARIABLE2_PPI *ReadOnlyVariable2;
    UINTN                           VariableSize;

    Status = (*PeiServices)->LocatePpi (PeiServices,
                                        &gEfiPeiReadOnlyVariable2PpiGuid,
                                        0,
                                        NULL,
                                        (VOID **)&ReadOnlyVariable2
                                        );
    ASSERT_EFI_ERROR (Status);

    VariableSize = sizeof(PCH_SETUP);

    Status = ReadOnlyVariable2->GetVariable (
                                  ReadOnlyVariable2,
                                  L"PchSetup",
                                  &gPchSetupVariableGuid,
                                  NULL,
                                  &VariableSize,
                                  PchSetup
                                  );
    ASSERT_EFI_ERROR (Status);

    VariableSize = sizeof(SETUP_DATA);

    Status = ReadOnlyVariable2->GetVariable (
                                  ReadOnlyVariable2,
                                  L"Setup",
                                  &gSetupVariableGuid,
                                  NULL,
                                  &VariableSize,
                                  SetupData
                                  );
    ASSERT_EFI_ERROR (Status);
}

/**
  Clear FPRR settings at the end of Pei if the system is not in the recovery mode.

  @param PeiServices       An indirect pointer to the EFI_PEI_SERVICES table published by the PEI Foundation
  @param NotifyDescriptor  Address of the notification descriptor data structure.
  @param Ppi               Address of the PPI that was installed.

  @retval EFI_SUCCESS    FPRR settings is cleared at the end of Pei if the system is not in the recovery mode.

**/

EFI_STATUS
EFIAPI
OverrideFprrEndOfPei(
  IN CONST EFI_PEI_SERVICES     **PeiServices,
  IN EFI_PEI_NOTIFY_DESCRIPTOR  *NotifyDescriptor,
  IN VOID                       *Ppi
)
{
    EFI_BOOT_MODE           BootMode;
    UINTN                   Index;
    PCH_CONFIG_HOB          *PchConfigHob;

    BootMode = GetBootModeHob();

    if (BootMode != BOOT_IN_RECOVERY_MODE) {
        return EFI_SUCCESS;
    }

    DEBUG((DEBUG_INFO, "Clear FPRR settings\n"));

#ifdef FSP_WRAPPER_FLAG
{
    EFI_HOB_GUID_TYPE       *GuidHob;
    VOID                    **FspHobListPtr;
    EFI_PEI_HOB_POINTERS    FspHob;

    PchConfigHob = NULL;
    GuidHob = GetFirstGuidHob(&gFspHobGuid);
    if (GuidHob != NULL) {
        FspHobListPtr = *(VOID **)GET_GUID_HOB_DATA(GuidHob);
        FspHob.Raw = (UINT8 *)FspHobListPtr;
        while (!END_OF_HOB_LIST(FspHob)) {
            if (CompareGuid(&FspHob.Guid->Name, &gPchConfigHobGuid)) {
                PchConfigHob = (PCH_CONFIG_HOB *)GET_GUID_HOB_DATA(FspHob.Guid);
                break;
            }
            FspHob.Raw = GET_NEXT_HOB (FspHob);
        }
    }
}
#else
{
    EFI_PEI_HOB_POINTERS    HobPtr;

    HobPtr.Guid = GetFirstGuidHob(&gPchConfigHobGuid);
    ASSERT (HobPtr.Guid != NULL);
    PchConfigHob = (PCH_CONFIG_HOB *)GET_GUID_HOB_DATA(HobPtr.Guid);
}
#endif

    if (PchConfigHob == NULL) {
        DEBUG((DEBUG_ERROR, "Can't find PchConfigHob\n"));
        return EFI_NOT_FOUND;
    }

    for (Index = 0; Index < PCH_FLASH_PROTECTED_RANGES; Index++) {
        PchConfigHob->ProtectRange[Index].WriteProtectionEnable = 0;
        PchConfigHob->ProtectRange[Index].ReadProtectionEnable = 0;
        PchConfigHob->ProtectRange[Index].ProtectedRangeBase = 0;
        PchConfigHob->ProtectRange[Index].ProtectedRangeLimit = 0;
    }
    return EFI_SUCCESS;
}

/**
  Update FPRR settings according to SPI_PROTECTED_RANGE_0, SPI_PROTECTED_RANGE_1,
  SPI_PROTECTED_RANGE_2 and SPI_PROTECTED_RANGE_3

  @param PeiServices An indirect pointer to the EFI_PEI_SERVICES table published by the PEI Foundation
  @param PchSetup A pointer to system PchSetup data.
  @param SiPolicy A pointer to Si Policy.

  @retval VOID

**/

VOID
AmiUpdatePchFlashProtectedRange(
    IN CONST EFI_PEI_SERVICES   **PeiServices,
    IN PCH_SETUP                *PchSetup,
    IN OUT SI_POLICY_PPI        *SiPolicy,
    IN VOID                     *FspsUpd
)
{
    EFI_STATUS                      Status;
    PCH_FLASH_PROTECTION_CONFIG     *FlashProtectionConfig;
    AMI_SPI_PROTECTED_RANGE_CONIFG  AmiSpiProtectedRange[] = {SPI_PROTECTED_RANGE_0, SPI_PROTECTED_RANGE_1, SPI_PROTECTED_RANGE_2, SPI_PROTECTED_RANGE_3, SPI_PROTECTED_RANGE_4};
    UINTN                           Index;
    PCH_SPI_PPI                     *SpiPpi;
    UINT32                          BaseAddr;
    UINT32                          RegionSize;
    EFI_BOOT_MODE                   BootMode;

    BootMode = GetBootModeHob();

    FlashProtectionConfig = NULL;

    // if Setup is not enable or bootmode is BOOT_ON_FLASH_UPDATE/BOOT_IN_RECOVERY_MODE, skip program FPRR register.
    if (PchSetup->FprrEnable == 0 || (BootMode == BOOT_ON_FLASH_UPDATE) || (BootMode == BOOT_IN_RECOVERY_MODE)) {
        DEBUG((DEBUG_INFO, "Skip programming FlashProtectedRange(BootMode = %x)\n", BootMode));
        return;
    }

#if FixedPcdGetBool(PcdFspModeSelection) == 0
    Status = GetConfigBlock((VOID *) SiPolicy, &gFlashProtectionConfigGuid, (VOID *) &FlashProtectionConfig);
    ASSERT_EFI_ERROR(Status);
    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_ERROR, "ERROR! Fail to get FlashProtectionConfig.(%r)\n", Status));
        return;
    }
#endif

    Status = (*PeiServices)->LocatePpi(PeiServices,
                                       &gPchSpiPpiGuid,
                                       0,
                                       NULL,
                                       (VOID **)&SpiPpi);
    if (EFI_ERROR(Status)) {
        DEBUG((DEBUG_ERROR, "ERROR! Fail to locate Spi ppi.(%r)\n", Status));
        return;
    }

    for (Index =0; Index < PCH_FLASH_PROTECTED_RANGES; Index++) {
        //
        // Initialize flash protection
        //
	// cppcheck-suppress nullPointer
        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchWriteProtectionEnable[Index], FlashProtectionConfig->ProtectRange[Index].WriteProtectionEnable, FALSE);
        // cppcheck-suppress nullPointer
        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchReadProtectionEnable[Index], FlashProtectionConfig->ProtectRange[Index].ReadProtectionEnable, FALSE);
        //
        // Assign FPRR ranges
        //
	// cppcheck-suppress nullPointer
        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchProtectedRangeBase[Index], FlashProtectionConfig->ProtectRange[Index].ProtectedRangeBase, 0);
        // cppcheck-suppress nullPointer
        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchProtectedRangeLimit[Index], FlashProtectionConfig->ProtectRange[Index].ProtectedRangeLimit, 0);

        if ((AmiSpiProtectedRange[Index].WriteProtectionEnable == FALSE) &&
             (AmiSpiProtectedRange[Index].ReadProtectionEnable == FALSE)) {
            DEBUG ((DEBUG_INFO, "WriteProtectionEnable(%d) and ReadProtectionEnable(%d) are disabled\n", Index, Index));
            continue;
        }

        if ((AmiSpiProtectedRange[Index].ProtectedRangeLength == 0) ||
             (AmiSpiProtectedRange[Index].ProtectedRangeLength % ALIGNMENT_4KB != 0) ||
             (AmiSpiProtectedRange[Index].ProtectedRangeBase % ALIGNMENT_4KB != 0)) {
           DEBUG ((DEBUG_INFO, "Please check ProtectedRangeLength(%d) or ProtectedRangeBase(%d) is incorrect\n", Index, Index));
           ASSERT (0);
           continue;
        }

        switch (AmiSpiProtectedRange[Index].AmiPchSpiRegionType) {
            case (AmiUndefinedType):
                UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchWriteProtectionEnable[Index],
                        FlashProtectionConfig->ProtectRange[Index].WriteProtectionEnable,
                        AmiSpiProtectedRange[Index].WriteProtectionEnable);
                UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchReadProtectionEnable[Index],
                        FlashProtectionConfig->ProtectRange[Index].ReadProtectionEnable,
                        AmiSpiProtectedRange[Index].ReadProtectionEnable);

                UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchProtectedRangeBase[Index],
                        FlashProtectionConfig->ProtectRange[Index].ProtectedRangeBase,
                        (UINT16)RShiftU64(AmiSpiProtectedRange[Index].ProtectedRangeBase, 12));
                UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchProtectedRangeLimit[Index],
                        FlashProtectionConfig->ProtectRange[Index].ProtectedRangeLimit,
                        (UINT16)RShiftU64((AmiSpiProtectedRange[Index].ProtectedRangeBase + AmiSpiProtectedRange[Index].ProtectedRangeLength -1), 12));
                continue;
                break;

            case (AmiDescriptorType):
                Status = SpiPpi->GetRegionAddress(SpiPpi, FlashRegionDescriptor, &BaseAddr, &RegionSize);
                break;

            case (AmiBiosType):
                Status = SpiPpi->GetRegionAddress(SpiPpi, FlashRegionBios, &BaseAddr, &RegionSize);
                break;

            case (AmiMeType):
                Status = SpiPpi->GetRegionAddress(SpiPpi, FlashRegionMe, &BaseAddr, &RegionSize);
                break;

            case (AmiGbeType):
                Status = SpiPpi->GetRegionAddress(SpiPpi, FlashRegionGbE, &BaseAddr, &RegionSize);
                break;

            case (AmiPlatformDataType):
                Status = SpiPpi->GetRegionAddress(SpiPpi, FlashRegionPlatformData, &BaseAddr, &RegionSize);
                break;

            default:
                DEBUG((DEBUG_INFO, "The AmiPchSpiRegionType(%d) = %d is incorrect.\n", Index, AmiSpiProtectedRange[Index].AmiPchSpiRegionType));
                ASSERT (0);
                break;
        }

        if (EFI_ERROR(Status)) {
            DEBUG((DEBUG_ERROR, "Index(%d) Region type(%d) Status(%r)\n", Index, AmiSpiProtectedRange[Index].AmiPchSpiRegionType, Status));
            ASSERT_EFI_ERROR (Status);
            continue;
        }

        DEBUG((DEBUG_INFO, "Index(%d), Region Type(%d), BaseAddr = %x, RegionSize = %x\n", Index, AmiSpiProtectedRange[Index].AmiPchSpiRegionType, BaseAddr, RegionSize));

        if (AmiSpiProtectedRange[Index].AmiPchSpiRegionType == AmiBiosType) {
            UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchProtectedRangeBase[Index],
                    FlashProtectionConfig->ProtectRange[Index].ProtectedRangeBase,
                    (UINT16)RShiftU64((BaseAddr + AmiSpiProtectedRange[Index].ProtectedRangeBase), 12));
            UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchProtectedRangeLimit[Index],
                    FlashProtectionConfig->ProtectRange[Index].ProtectedRangeLimit,
                    (UINT16)RShiftU64((BaseAddr + AmiSpiProtectedRange[Index].ProtectedRangeBase + AmiSpiProtectedRange[Index].ProtectedRangeLength -1), 12));
        } else {
            UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchProtectedRangeBase[Index],
                    FlashProtectionConfig->ProtectRange[Index].ProtectedRangeBase,
                    (UINT16)RShiftU64(BaseAddr, 12));
            UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchProtectedRangeLimit[Index],
                    FlashProtectionConfig->ProtectRange[Index].ProtectedRangeLimit,
                    (UINT16)RShiftU64((BaseAddr + RegionSize), 12));
        }

        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchWriteProtectionEnable[Index],
                FlashProtectionConfig->ProtectRange[Index].WriteProtectionEnable,
                AmiSpiProtectedRange[Index].WriteProtectionEnable);
        UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchReadProtectionEnable[Index],
                FlashProtectionConfig->ProtectRange[Index].ReadProtectionEnable,
                AmiSpiProtectedRange[Index].ReadProtectionEnable);
    }

    Status = PeiServicesNotifyPpi(&mOverrideFprrEndOfPeiNotifyList);
    ASSERT_EFI_ERROR(Status);
}

/**
    Ami override policy function.

    @param PeiServices pointer to PEI services
    @param SI_POLICY_PPI pointer to Pch Pet policy

    @retval EFI_STATUS Return EFI status.
**/

VOID
AmiUpdatePeiPchPolicyInit(
    IN CONST EFI_PEI_SERVICES   **PeiServices,
    IN PCH_SETUP                PchSetup,
    IN SETUP_DATA               SetupData,
    IN SI_POLICY_PPI            *SiPolicy
)
{
    EFI_STATUS                        Status;
    UINTN                             Index = 0;
    EFI_PEI_STALL_PPI                 *StallPpi;
    PCH_PCIE_CONFIG                   *PcieRpConfig = NULL;
    PCH_PM_CONFIG                     *PmConfig = NULL;
    VOID                              *FspsUpd = NULL;
#if MmioSerialUart_SUPPORT == 1
    SERIAL_IO_CONFIG              *SerialIoConfig = NULL;
#endif

#if FixedPcdGetBool(PcdFspModeSelection) == 1
  FspsUpd = (FSPS_UPD *) PcdGet32 (PcdFspsUpdDataAddress);
  ASSERT (FspsUpd != NULL);
#else
    Status = GetConfigBlock((VOID *) SiPolicy, &gPchPcieConfigGuid, (VOID *) &PcieRpConfig);
    ASSERT_EFI_ERROR(Status);

    Status = GetConfigBlock((VOID *) SiPolicy, &gPmConfigGuid, (VOID *) &PmConfig);
    ASSERT_EFI_ERROR(Status);

#if MmioSerialUart_SUPPORT == 1
    Status = GetConfigBlock ((VOID *) SiPolicy, &gSerialIoConfigGuid, (VOID *) &SerialIoConfig);
    ASSERT_EFI_ERROR (Status);
#endif
#endif

#if defined(GenericSio_SUPPORT) && (GenericSio_SUPPORT == 1)
#ifndef AMI_CRB_EC_SUPPORT_FLAG
    // Update LPC Decode,
    OemUpdateLpcDecode(PeiServices);
#endif
#endif

    // Locate Pei Stall Ppi
    Status = (*PeiServices)->LocatePpi(PeiServices, &gEfiPeiStallPpiGuid, 0, NULL, (VOID **)&StallPpi);
    ASSERT_EFI_ERROR (Status);

    //
    // Update PCIE Setting for OEM
    //
    for (Index = 0; Index < GetPchMaxPciePortNum (); Index++) {
      // cppcheck-suppress nullPointer
      UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PcieRpPhysicalSlotNumber[Index], PcieRpConfig->RootPort[Index].PcieRpCommonConfig.PhysicalSlotNumber, (UINT8) Index + 4);
      //Enhance Detect Non-Compliance PCIE Device
      if ((SetupData.PcieRPDetectNonComplaint[Index] == 1) && (PchSetup.PcieRootPortEn[Index] != 0))
         SbPcieDetectNonComplaintPcieDevice(PeiServices, StallPpi, Index, SiPolicy, FspsUpd, &PchSetup);
    }

#ifdef OEM_SSID_POLICY_UPDATE_FLAG
    //
    // Update Ssid Table Setting for OEM
    //
    Status = UpdateSiConfigOemSsidTable(PeiServices, SiPolicy, FspsUpd);
    ASSERT_EFI_ERROR(Status);
#endif

    // cppcheck-suppress nullPointer
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchPmSlpS3MinAssert,
            PmConfig->PchSlpS3MinAssert,
            PCH_SLP_S3_MIN_ASSERT_VALUE);
    // cppcheck-suppress nullPointer
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchPmSlpS4MinAssert,
            PmConfig->PchSlpS4MinAssert,
            PCH_SLP_S4_MIN_ASSERT_VALUE);
    // cppcheck-suppress nullPointer
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchPmSlpSusMinAssert,
            PmConfig->PchSlpSusMinAssert,
            PCH_SLP_SUS_MIN_ASSERT_VALUE);
    // cppcheck-suppress nullPointer
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchPmSlpAMinAssert,
            PmConfig->PchSlpAMinAssert,
            PCH_SLPA_MIN_ASSERT);
    // cppcheck-suppress nullPointer
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchPmPwrCycDur,
            PmConfig->PchPwrCycDur,
            PCH_RESET_CYCLE_DURATION);
    // cppcheck-suppress nullPointer
    UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.PchPmSlpStrchSusUp,
            PmConfig->SlpStrchSusUp,
            SLP_STRCH_SUS_UP);

#if MmioSerialUart_SUPPORT == 1
    // Set PchUartPowerGating as Enabled
    for (Index = 0; Index < GetPchMaxSerialIoUartControllersNum(); Index++) {
        if (PcdGet8(PcdSerialIoUartNumber) == Index){
            UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.SerialIoUartPowerGating[Index], SerialIoConfig->UartDeviceConfig[Index].PowerGating, 0x1);
        }
    }
#endif
}

VOID
AmiUpdatePchIoApicConfig (
    IN CONST EFI_PEI_SERVICES   **PeiServices,
    IN SETUP_DATA               *SetupData, 
    IN OUT SI_POLICY_PPI        *SiPolicy,
    IN VOID                     *FspsUpd
)
{
    PCH_IOAPIC_CONFIG   *IoApicConfig;
#if FixedPcdGet8(PcdFspModeSelection) == 0
    EFI_STATUS          Status;

    Status = GetConfigBlock ((VOID *) SiPolicy, &gIoApicConfigGuid, (VOID *) &IoApicConfig);
    ASSERT_EFI_ERROR (Status);
    if (EFI_ERROR (Status)) {
      return;
    }
#else
    IoApicConfig = NULL;
#endif
    
#if (defined(CSM_SUPPORT) && (CSM_SUPPORT != 0))  
    if (SetupData->CsmSupport == 1) {      
      //
      // To support SLP_S0, it's required to disable 8254 timer.
      // Note that CSM may require this option to be disabled for correct operation.
      // Once 8254 timer disabled, some legacy OPROM and legacy OS will fail while using 8254 timer.
      // For some OS environment that it needs to set 8254CGE in late state it should
      // set this policy to FALSE and use PmcSet8254ClockGateState (TRUE) in SMM later.
      // This is also required during S3 resume.
      //
      // The Enable8254ClockGatingOnS3 is only applicable when Enable8254ClockGating is disabled.
      // If Enable8254ClockGating is enabled, RC will do 8254 CGE programming on S3 as well.
      // else, RC will do the programming on S3 when Enable8254ClockGatingOnS3 is enabled.
      // This avoids the SMI requirement for the programming.
      //        
      // cppcheck-suppress nullPointer
      UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.Enable8254ClockGating, IoApicConfig->Enable8254ClockGating, FALSE);
      // cppcheck-suppress nullPointer
      UPDATE_POLICY (((FSPS_UPD *) FspsUpd)->FspsConfig.Enable8254ClockGatingOnS3, IoApicConfig->Enable8254ClockGatingOnS3, TRUE);
    }    
#endif        
}

/**
    AmiUpdatePeiPchPolicy

    @param PeiServices
    @param PchPolicy
    @retval EFI_SUCCESS

**/
EFI_STATUS
EFIAPI
AmiUpdatePeiPchPolicy (
    IN OUT SI_POLICY_PPI        *SiPolicy
    )
{
    EFI_STATUS                        Status;
    CONST EFI_PEI_SERVICES            **PeiServices;
    PCH_SETUP                         PchSetup;
    SB_SETUP_DATA                     SbSetupData = {0};
    SETUP_DATA                        SetupData;
    UINT16                            BoardId;
    VOID                              *FspsUpd = NULL;

    DEBUG ((DEBUG_INFO, "AmiUpdatePeiPchPolicy() - Start\n"));

#if FixedPcdGetBool(PcdFspModeSelection) == 1
  FspsUpd = (FSPS_UPD *) PcdGet32 (PcdFspsUpdDataAddress);
  ASSERT (FspsUpd != NULL);
#endif

    PeiServices = GetPeiServicesTablePointer();

    Status = AmiGetBoardInfo(&BoardId);
    ASSERT_EFI_ERROR (Status);

    GetPchSetupData(PeiServices, &PchSetup, &SetupData);

#if USB_OVERCURRENT_PIN_OVERRIDE_SUPPORT == 1
    GetSbSetupData(PeiServices, &SbSetupData, TRUE);
#endif

    //
    // Update Policy
    //
    AmiUpdatePeiPchPolicyInit (PeiServices, PchSetup, SetupData, SiPolicy);

    // Update Audio Setting for OEM
    AmiUpdatePchAudioConfig(PeiServices, &PchSetup, SiPolicy, FspsUpd);

    //
    // Update Usb Setting for OEM
    //
    AmiUpdatePchUsbConfig(PeiServices, &SbSetupData, SiPolicy, FspsUpd);

    //
    // Update Pch Device Interrupt setting
    //
    AmiUpdatePchDevIntConfig(PeiServices, SiPolicy, FspsUpd);

    //
    // Update Pch FPRR settings
    //
    AmiUpdatePchFlashProtectedRange(PeiServices, &PchSetup, SiPolicy, FspsUpd);

    AmiOemUpdatePeiPchPolicy(PeiServices, SiPolicy, FspsUpd, BoardId);
    
    AmiUpdatePchIoApicConfig(PeiServices, &SetupData, SiPolicy, FspsUpd);

    DEBUG ((DEBUG_INFO, "AmiUpdatePeiPchPolicy() - End\n"));

    return EFI_SUCCESS;
}

