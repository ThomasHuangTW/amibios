//***********************************************************************
//*                                                                     *
//*                  Copyright (c) 1985-2021, AMI.                      *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file UcEsrtUpdateDxe.h
    This file contains the Includes, Definitions, typedefs,
    Variable and External Declarations, Structure and
    function prototypes needed for the CpuSpSMI Component

**/

#ifndef _FLASHUCACM_H_
#define _FLASHUCACM_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <Register/Intel/Microcode.h>

#define AMI_UCACM_FMP_GUID  \
    {0x69585D92, 0xB50A, 0x4AD7, {0xB2, 0x65, 0x2E, 0xB1, 0xAE, 0x06, 0x65, 0x74}}

#define AMI_MICROCODE_MODE  BIT0
#define AMI_ACM_MODE        BIT1
#define AMI_CLEAR_VAR_MODE  BIT7

#pragma pack(1)
typedef struct {
  EFI_PHYSICAL_ADDRESS  FlashStartAddress;  /// The flash address of Microcode.
  UINTN               	BufferSize;         /// Microcode size
  UINTN                 OffsetHead;         /// The offset to image body
  UINT8                 FlashMode;          /// bit 0: microcode, bit 1: Acm, bit 7: when 0, flash, when 1 delete.
} AMI_COMMUNICATION_UC_ACM_DATA;

typedef struct {
  EFI_PHYSICAL_ADDRESS  BufferAddress;      /// Microcode address
  UINTN                 BufferSize;         /// Microcode size
  EFI_PHYSICAL_ADDRESS  CommunicateBufferAddress;
  UINTN                 CommunicateBufferSize;
} AMI_FLASH_UC_ACM_PROTOCOL;

typedef struct {
  CPU_MICROCODE_PROCESSOR_SIGNATURE ProcessorSignature;
  UINT32                            ProcessorFlags;
  UINT8                             CapsuleUcHash256Val[32];
} MICROCODE_HASH_DATA;

typedef struct {
  MICROCODE_HASH_DATA               MicrocodeHashData;
  UINT8                             CapsuleAcmHash256Val[32];
} UCACM_HASH_DATA;
#pragma pack()

/**
    Return Uc/Acm SMM initialize status
    
    @retval EFI_SUCCESS           Initialize successfully.
**/
EFI_STATUS
EFIAPI
AmiGetUcAcmInitStatus(
    VOID
    );

/**
    This function clear variable.

    @param FlashMode         Flash Mode.
**/
VOID
EFIAPI
AmiResetVarInSmm(
    IN UINT8        FlashMode
    );

/**
    Perform Uc/Acm write operation dedicated for SPI update
    
    @param FlashAddress      The address of flash device to be accessed.
    @param Buffer            The pointer to the data buffer.
    @param Length            The length of data buffer in bytes.
    @param FlashMode         Flash Mode.
    
    @retval EFI_SUCCESS           The operation returns successfully.
    @retval EFI_UNSUPPORTED       The flash device access is unsupported.
    @retval EFI_DEVICE_ERROR      Flash fail
**/
EFI_STATUS
EFIAPI
AmiUcAcmFmpFlashWrite(
    IN EFI_PHYSICAL_ADDRESS         FlashAddress,
    IN VOID                         *Buffer,
    IN UINTN                        Length,
    IN UINT8                        FlashMode
    );

/****** DO NOT WRITE BELOW THIS LINE *******/
#ifdef __cplusplus
}
#endif

#endif  // _FLASHUCACM_H_

