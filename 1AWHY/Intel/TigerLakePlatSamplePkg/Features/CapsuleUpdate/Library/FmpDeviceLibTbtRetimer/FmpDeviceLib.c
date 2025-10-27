/** @file
  FmpDeviceLib instance to support TBT Retimer Firmware update

@copyright
  INTEL CONFIDENTIAL
  Copyright 2019 - 2021 Intel Corporation.

  The source code contained or described herein and all documents related to the
  source code ("Material") are owned by Intel Corporation or its suppliers or
  licensors. Title to the Material remains with Intel Corporation or its suppliers
  and licensors. The Material may contain trade secrets and proprietary and
  confidential information of Intel Corporation and its suppliers and licensors,
  and is protected by worldwide copyright and trade secret laws and treaty
  provisions. No part of the Material may be used, copied, reproduced, modified,
  published, uploaded, posted, transmitted, distributed, or disclosed in any way
  without Intel's prior express written permission.

  No license under any patent, copyright, trade secret or other intellectual
  property right is granted to or conferred upon you by disclosure or delivery
  of the Materials, either expressly, by implication, inducement, estoppel or
  otherwise. Any license under such intellectual property rights must be
  express and approved by Intel in writing.

  Unless otherwise agreed by Intel in writing, you may not remove or alter
  this notice or any other notice embedded in Materials by Intel or
  Intel's suppliers or licensors in any way.

  This file contains a 'Sample Driver' and is licensed as such under the terms
  of your license agreement with Intel or your vendor. This file may be modified
  by the user, subject to the additional terms of the license agreement.

@par Specification Reference:

**/

#include <PiDxe.h>
#include <Library/FmpDeviceLib.h>

#include <Library/DebugLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Library/PcdLib.h>
// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
#if 0
#include <Library/PrintLib.h>
#endif
// APTIOV_OVERRIDE_RC_END
#include <Library/TcssRetimerNvmUpdateLib.h>
#include <Library/SeamlessRecoverySupportLib.h>
#include <Protocol/RetimerCapsuleUpdate.h>
#include <Library/TimerLib.h>
// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
#include "TbtNvmDrvDriver.h"
#include "TbtNvmDrvYflLib.h"
#include "TbtNvmDrvDevice.h"
// APTIOV_OVERRIDE_RC_END

//
// Data structures used in Retimer image payload
//
#define RETIMER_PAYLOAD_HEADER_SIGNATURE SIGNATURE_32 ('R', 'T', 'M', 'R')

#pragma pack(1)
typedef struct {
  UINT32  Signature;
  UINT32  HeaderSize;
  UINT32  RetimerCount;
  UINT32  Reserved;
  ///
  /// Variable length array of dimension [EmbeddedDriverCount + PayloadItemCount]
  /// containing offsets of each of the drivers and payload items contained within the capsule
  ///
  // RETIMER_ITEM RetimerItem[];
} RETIMER_PAYLOAD_HEADER;

typedef struct {
  RETIMER_DEV_ADDRESS      RetimerDevAddress;
  UINT32                   ImageOffest;
  UINT32                   ImageSize;
  UINT8                    Reserve[8];
} RETIMER_ITEM;
#pragma pack()

// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
EFI_STATUS
DriveTcssRetimerMode ();

EFI_STATUS
TbtNvmDrvInit (
  IN TARGET_DEVICE   *DeviceCommunicationMethods,
  IN EFI_GUID        Guid
  );

EFI_STATUS
TbtDrvReadNvmVersion (
  IN TARGET_DEVICE *DevCom,
  OUT UINT32       *Version
  );
// APTIOV_OVERRIDE_RC_END

/**
  Provide a function to install the Firmware Management Protocol instance onto a
  device handle when the device is managed by a driver that follows the UEFI
  Driver Model.  If the device is not managed by a driver that follows the UEFI
  Driver Model, then EFI_UNSUPPORTED is returned.

  @param[in] FmpInstaller  Function that installs the Firmware Management
                           Protocol.

  @retval EFI_SUCCESS      The device is managed by a driver that follows the
                           UEFI Driver Model.  FmpInstaller must be called on
                           each Driver Binding Start().
  @retval EFI_UNSUPPORTED  The device is not managed by a driver that follows
                           the UEFI Driver Model.
  @retval other            The Firmware Management Protocol for this firmware
                           device is not installed.  The firmware device is
                           still locked using FmpDeviceLock().

**/
EFI_STATUS
EFIAPI
RegisterFmpInstaller (
  IN FMP_DEVICE_LIB_REGISTER_FMP_INSTALLER  Function
  )
{
  return EFI_UNSUPPORTED;
}

/**
  Provide a function to uninstall the Firmware Management Protocol instance from a
  device handle when the device is managed by a driver that follows the UEFI
  Driver Model.  If the device is not managed by a driver that follows the UEFI
  Driver Model, then EFI_UNSUPPORTED is returned.

  @param[in] FmpUninstaller  Function that installs the Firmware Management
                             Protocol.

  @retval EFI_SUCCESS      The device is managed by a driver that follows the
                           UEFI Driver Model.  FmpUinstaller must be called on
                           each Driver Binding Stop().
  @retval EFI_UNSUPPORTED  The device is not managed by a driver that follows
                           the UEFI Driver Model.
  @retval other            The Firmware Management Protocol for this firmware
                           device is not installed.  The firmware device is
                           still locked using FmpDeviceLock().

**/
EFI_STATUS
EFIAPI
RegisterFmpUninstaller (
  IN FMP_DEVICE_LIB_REGISTER_FMP_UNINSTALLER  FmpUninstaller
  )
{
  //
  // This is a system firmware update that does not use Driver Binding Protocol
  //
  return EFI_UNSUPPORTED;
}

/**
  Set the device context for the FmpDeviceLib services when the device is
  managed by a driver that follows the UEFI Driver Model.  If the device is not
  managed by a driver that follows the UEFI Driver Model, then EFI_UNSUPPORTED
  is returned.  Once a device context is set, the FmpDeviceLib services
  operate on the currently set device context.

  @param[in]      Handle   Device handle for the FmpDeviceLib services.
                           If Handle is NULL, then Context is freed.
  @param[in, out] Context  Device context for the FmpDeviceLib services.
                           If Context is NULL, then a new context is allocated
                           for Handle and the current device context is set and
                           returned in Context.  If Context is not NULL, then
                           the current device context is set.

  @retval EFI_SUCCESS      The device is managed by a driver that follows the
                           UEFI Driver Model.
  @retval EFI_UNSUPPORTED  The device is not managed by a driver that follows
                           the UEFI Driver Model.
  @retval other            The Firmware Management Protocol for this firmware
                           device is not installed.  The firmware device is
                           still locked using FmpDeviceLock().

**/
EFI_STATUS
EFIAPI
FmpDeviceSetContext (
  IN EFI_HANDLE  Handle,
  IN OUT VOID    **Context
  )
{
  //
  // This is a system firmware update that does not use Driver Binding Protocol
  //
  return EFI_UNSUPPORTED;
}

/**
  Returns the size, in bytes, of the firmware image currently stored in the
  firmware device.  This function is used to by the GetImage() and
  GetImageInfo() services of the Firmware Management Protocol.  If the image
  size can not be determined from the firmware device, then 0 must be returned.

  @param[out] Size  Pointer to the size, in bytes, of the firmware image
                    currently stored in the firmware device.

  @retval EFI_SUCCESS            The size of the firmware image currently
                                 stored in the firmware device was returned.
  @retval EFI_INVALID_PARAMETER  Size is NULL.
  @retval EFI_UNSUPPORTED        The firmware device does not support reporting
                                 the size of the currently stored firmware image.
  @retval EFI_DEVICE_ERROR       An error occurred attempting to determine the
                                 size of the firmware image currently stored in
                                 in the firmware device.

**/
EFI_STATUS
EFIAPI
FmpDeviceGetSize (
  OUT UINTN  *Size
  )
{
  if (Size == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  *Size = 0;
  return EFI_UNSUPPORTED;
}

/**
  Returns the GUID value used to fill in the ImageTypeId field of the
  EFI_FIRMWARE_IMAGE_DESCRIPTOR structure that is returned by the GetImageInfo()
  service of the Firmware Management Protocol.  If EFI_UNSUPPORTED is returned,
  then the ImageTypeId field is set to gEfiCallerIdGuid.  If EFI_SUCCESS is
  returned, then ImageTypeId is set to the Guid returned from this function.

  @param[out] Guid  Double pointer to a GUID value that is updated to point to
                    to a GUID value.  The GUID value is not allocated and must
                    not be modified or freed by the caller.

  @retval EFI_SUCCESS            EFI_FIRMWARE_IMAGE_DESCRIPTOR ImageTypeId GUID is set
                                 to the returned Guid value.
  @retval EFI_INVALID_PARAMETER  Guid is NULL.
  @retval EFI_UNSUPPORTED        EFI_FIRMWARE_IMAGE_DESCRIPTOR ImageTypeId GUID is set
                                 to gEfiCallerIdGuid.

**/
EFI_STATUS
EFIAPI
FmpDeviceGetImageTypeIdGuidPtr (
  OUT EFI_GUID  **Guid
  )
{
  if (Guid == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  return EFI_UNSUPPORTED;
}

/**
  Returns values used to fill in the AttributesSupported and AttributesSettings
  fields of the EFI_FIRMWARE_IMAGE_DESCRIPTOR structure that is returned by the
  GetImageInfo() service of the Firmware Management Protocol.  The following
  bit values from the Firmware Management Protocol may be combined:
    IMAGE_ATTRIBUTE_IMAGE_UPDATABLE
    IMAGE_ATTRIBUTE_RESET_REQUIRED
    IMAGE_ATTRIBUTE_AUTHENTICATION_REQUIRED
    IMAGE_ATTRIBUTE_IN_USE
    IMAGE_ATTRIBUTE_UEFI_IMAGE

  @param[out] Supported  Attributes supported by this firmware device.
  @param[out] Setting    Attributes settings for this firmware device.

  @retval EFI_SUCCESS            The attributes supported by the firmware
                                 device were returned.
  @retval EFI_INVALID_PARAMETER  Supported is NULL.
  @retval EFI_INVALID_PARAMETER  Setting is NULL.

**/
EFI_STATUS
EFIAPI
FmpDeviceGetAttributes (
  OUT UINT64    *Supported,
  OUT UINT64    *Setting
  )
{
  if (Supported == NULL || Setting == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  *Supported = (IMAGE_ATTRIBUTE_IMAGE_UPDATABLE         |
                IMAGE_ATTRIBUTE_RESET_REQUIRED          |
                IMAGE_ATTRIBUTE_AUTHENTICATION_REQUIRED |
                IMAGE_ATTRIBUTE_IN_USE
                );
  *Setting   = (IMAGE_ATTRIBUTE_IMAGE_UPDATABLE         |
                IMAGE_ATTRIBUTE_RESET_REQUIRED          |
                IMAGE_ATTRIBUTE_AUTHENTICATION_REQUIRED |
                IMAGE_ATTRIBUTE_IN_USE
                );

  return EFI_SUCCESS;
}

/**
  Returns the value used to fill in the LowestSupportedVersion field of the
  EFI_FIRMWARE_IMAGE_DESCRIPTOR structure that is returned by the GetImageInfo()
  service of the Firmware Management Protocol.  If EFI_SUCCESS is returned, then
  the firmware device supports a method to report the LowestSupportedVersion
  value from the currently stored firmware image.  If the value can not be
  reported for the firmware image currently stored in the firmware device, then
  EFI_UNSUPPORTED must be returned.  EFI_DEVICE_ERROR is returned if an error
  occurs attempting to retrieve the LowestSupportedVersion value for the
  currently stored firmware image.

  @note It is recommended that all firmware devices support a method to report
        the LowestSupportedVersion value from the currently stored firmware
        image.

  @param[out] LowestSupportedVersion  LowestSupportedVersion value retrieved
                                      from the currently stored firmware image.

  @retval EFI_SUCCESS            The lowest supported version of currently stored
                                 firmware image was returned in LowestSupportedVersion.
  @retval EFI_INVALID_PARAMETER  LowestSupportedVersion is NULL.
  @retval EFI_UNSUPPORTED        The firmware device does not support a method to
                                 report the lowest supported version of the currently
                                 stored firmware image.
  @retval EFI_DEVICE_ERROR       An error occurred attempting to retrieve the lowest
                                 supported version of the currently stored firmware
                                 image.

**/
EFI_STATUS
EFIAPI
FmpDeviceGetLowestSupportedVersion (
  OUT UINT32  *LowestSupportedVersion
  )
{
  EFI_STATUS  Status;
  UINTN       VariableSize;
  // Retrieve the lowest support version from a non-volatile variable
  // NOTE: This method of using a non-volvatile variable can only be used for
  //       the system firmware FMP instance, which is updated every time the
  //       system firmware is updated. If system firmware updates support
  //       partial updates that would not include the system firmware FMP
  //       instance, then this variable cannot be used and the value must come
  //       from the currently running system firmware image.
  //
  VariableSize = sizeof (UINT32);
  Status = gRT->GetVariable (
                  SYSFW_ME_LSV_SVN_VARIABLE_NAME,
                  &gSysFwMeLsvSvnGuid,
                  NULL,
                  &VariableSize,
                  LowestSupportedVersion
                  );
  if (Status != EFI_SUCCESS) {
    *LowestSupportedVersion = PcdGet32 (PcdFmpDeviceBuildTimeLowestSupportedVersion);
    Status = gRT->SetVariable (
                    SYSFW_ME_LSV_SVN_VARIABLE_NAME,
                    &gSysFwMeLsvSvnGuid,
                    EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                    sizeof(UINT32),
                    (UINTN *)(VOID *)LowestSupportedVersion
                    );
  }
  return EFI_SUCCESS;
}

/**
  Returns the Null-terminated Unicode string that is used to fill in the
  VersionName field of the EFI_FIRMWARE_IMAGE_DESCRIPTOR structure that is
  returned by the GetImageInfo() service of the Firmware Management Protocol.
  The returned string must be allocated using EFI_BOOT_SERVICES.AllocatePool().

  @note It is recommended that all firmware devices support a method to report
        the VersionName string from the currently stored firmware image.

  @param[out] VersionString  The version string retrieved from the currently
                             stored firmware image.

  @retval EFI_SUCCESS            The version string of currently stored
                                 firmware image was returned in Version.
  @retval EFI_INVALID_PARAMETER  VersionString is NULL.
  @retval EFI_UNSUPPORTED        The firmware device does not support a method
                                 to report the version string of the currently
                                 stored firmware image.
  @retval EFI_DEVICE_ERROR       An error occurred attempting to retrieve the
                                 version string of the currently stored
                                 firmware image.
  @retval EFI_OUT_OF_RESOURCES   There are not enough resources to allocate the
                                 buffer for the version string of the currently
                                 stored firmware image.

**/
EFI_STATUS
EFIAPI
FmpDeviceGetVersionString (
  OUT CHAR16  **VersionString
  )
{
  if (VersionString == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  return EFI_UNSUPPORTED;
}

/**
  Returns the value used to fill in the Version field of the
  EFI_FIRMWARE_IMAGE_DESCRIPTOR structure that is returned by the GetImageInfo()
  service of the Firmware Management Protocol.  If EFI_SUCCESS is returned, then
  the firmware device supports a method to report the Version value from the
  currently stored firmware image.  If the value can not be reported for the
  firmware image currently stored in the firmware device, then EFI_UNSUPPORTED
  must be returned.  EFI_DEVICE_ERROR is returned if an error occurs attempting
  to retrieve the LowestSupportedVersion value for the currently stored firmware
  image.

  @note It is recommended that all firmware devices support a method to report
        the Version value from the currently stored firmware image.

  @param[out] Version  The version value retrieved from the currently stored
                       firmware image.

  @retval EFI_SUCCESS            The version of currently stored firmware image was
                                 returned in Version.
  @retval EFI_INVALID_PARAMETER  Version is NULL.
  @retval EFI_UNSUPPORTED        The firmware device does not support a method to
                                 report the version of the currently stored firmware
                                 image.
  @retval EFI_DEVICE_ERROR       An error occurred attempting to retrieve the version
                                 of the currently stored firmware image.

**/
EFI_STATUS
EFIAPI
FmpDeviceGetVersion (
  OUT UINT32  *Version
  )
{
  if (Version == NULL) {
    return EFI_INVALID_PARAMETER;
  }
  //
  // @ToDo: Enable GetVersion after ensuring manipulation of multiple Retimer firmwares is working
  //        and there is no sigificant POST time impact.
  //
  return EFI_UNSUPPORTED;
}

/**
  Returns the value used to fill in the HardwareInstance field of the
  EFI_FIRMWARE_IMAGE_DESCRIPTOR structure that is returned by the GetImageInfo()
  service of the Firmware Management Protocol.  If EFI_SUCCESS is returned, then
  the firmware device supports a method to report the HardwareInstance value.
  If the value can not be reported for the firmware device, then EFI_UNSUPPORTED
  must be returned.  EFI_DEVICE_ERROR is returned if an error occurs attempting
  to retrieve the HardwareInstance value for the firmware device.

  @param[out] HardwareInstance  The hardware instance value for the firmware
                                device.

  @retval EFI_SUCCESS       The hardware instance for the current firmware
                            devide is returned in HardwareInstance.
  @retval EFI_UNSUPPORTED   The firmware device does not support a method to
                            report the hardware instance value.
  @retval EFI_DEVICE_ERROR  An error occurred attempting to retrieve the hardware
                            instance value.

**/
EFI_STATUS
EFIAPI
FmpDeviceGetHardwareInstance (
  OUT UINT64  *HardwareInstance
  )
{
  return EFI_UNSUPPORTED;
}

/**
  Returns a copy of the firmware image currently stored in the firmware device.

  @note It is recommended that all firmware devices support a method to retrieve
        a copy currently stored firmware image.  This can be used to support
        features such as recovery and rollback.

  @param[out]     Image     Pointer to a caller allocated buffer where the
                            currently stored firmware image is copied to.
  @param[in, out] ImageSize Pointer the size, in bytes, of the Image buffer.
                            On return, points to the size, in bytes, of firmware
                            image currently stored in the firmware device.

  @retval EFI_SUCCESS            Image contains a copy of the firmware image
                                 currently stored in the firmware device, and
                                 ImageSize contains the size, in bytes, of the
                                 firmware image currently stored in the
                                 firmware device.
  @retval EFI_BUFFER_TOO_SMALL   The buffer specified by ImageSize is too small
                                 to hold the firmware image currently stored in
                                 the firmware device. The buffer size required
                                 is returned in ImageSize.
  @retval EFI_INVALID_PARAMETER  The Image is NULL.
  @retval EFI_INVALID_PARAMETER  The ImageSize is NULL.
  @retval EFI_UNSUPPORTED        The operation is not supported.
  @retval EFI_DEVICE_ERROR       An error occurred attempting to retrieve the
                                 firmware image currently stored in the firmware
                                 device.

**/
EFI_STATUS
EFIAPI
FmpDeviceGetImage (
  OUT    VOID   *Image,
  IN OUT UINTN  *ImageSize
  )
{
  return EFI_UNSUPPORTED;
}

/**
  Updates the firmware image of the device.

  This function updates the hardware with the new firmware image.  This function
  returns EFI_UNSUPPORTED if the firmware image is not updatable.  If the
  firmware image is updatable, the function should perform the following minimal
  validations before proceeding to do the firmware image update.
    - Validate the image is a supported image for this device.  The function
      returns EFI_ABORTED if the image is unsupported.  The function can
      optionally provide more detailed information on why the image is not a
      supported image.
    - Validate the data from VendorCode if not null.  Image validation must be
      performed before VendorCode data validation.  VendorCode data is ignored
      or considered invalid if image validation failed.  The function returns
      EFI_ABORTED if the data is invalid.

  VendorCode enables vendor to implement vendor-specific firmware image update
  policy.  Null if the caller did not specify the policy or use the default
  policy.  As an example, vendor can implement a policy to allow an option to
  force a firmware image update when the abort reason is due to the new firmware
  image version is older than the current firmware image version or bad image
  checksum.  Sensitive operations such as those wiping the entire firmware image
  and render the device to be non-functional should be encoded in the image
  itself rather than passed with the VendorCode.  AbortReason enables vendor to
  have the option to provide a more detailed description of the abort reason to
  the caller.

  @param[in]  Image             Points to the new image.
  @param[in]  ImageSize         Size of the new image in bytes.
  @param[in]  VendorCode        This enables vendor to implement vendor-specific
                                firmware image update policy. Null indicates the
                                caller did not specify the policy or use the
                                default policy.
  @param[in]  Progress          A function used by the driver to report the
                                progress of the firmware update.
  @param[in]  CapsuleFwVersion  FMP Payload Header version of the image.
  @param[in]  LsvUpdate         The Lowest Supported Version of the new firmware
                                image from the update capsule that provided the
                                new firmware image.
  @param[out] AbortReason       A pointer to a pointer to a null-terminated
                                string providing more details for the aborted
                                operation. The buffer is allocated by this
                                function with AllocatePool(), and it is the
                                caller's responsibility to free it with a call
                                to FreePool().

  @retval EFI_SUCCESS            The device was successfully updated with the
                                 new image.
  @retval EFI_ABORTED            The operation is aborted.
  @retval EFI_INVALID_PARAMETER  The Image was NULL.
  @retval EFI_UNSUPPORTED        The operation is not supported.

**/
EFI_STATUS
EFIAPI
FmpDeviceSetImageDeferredLsvCommit (
  IN  CONST VOID                                     *Image,
  IN  UINTN                                          ImageSize,
  IN  CONST VOID                                     *VendorCode,
  IN  EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS  Progress,
  IN  UINT32                                         CapsuleFwVersion,
  IN  UINT32                                         LsvUpdate,
  OUT CHAR16                                         **AbortReason
  )
{
  EFI_STATUS Status;

  Status = FmpDeviceSetImage (
             Image,
             ImageSize,
             VendorCode,
             Progress,
             CapsuleFwVersion,
             AbortReason
             );
  if (EFI_ERROR (Status)) {
    return Status;
  }

  if (LsvUpdate != 0) {
    Status = gRT->SetVariable (
                    SYSFW_ME_LSV_SVN_VARIABLE_NAME,
                    &gSysFwMeLsvSvnGuid,
                    EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS,
                    sizeof(UINT32),
                    (UINTN *)(VOID *)&LsvUpdate
                    );
    DEBUG ((DEBUG_INFO, "UpdateMeFirmware LSV (%r)\n", Status));
  }
  return Status;
}

/**
  Checks if a new firmware image is valid for the firmware device.  This
  function allows firmware update operation to validate the firmware image
  before FmpDeviceSetImage() is called.

  @param[in]  Image           Points to a new firmware image.
  @param[in]  ImageSize       Size, in bytes, of a new firmware image.
  @param[out] ImageUpdatable  Indicates if a new firmware image is valid for
                              a firmware update to the firmware device.  The
                              following values from the Firmware Management
                              Protocol are supported:
                                IMAGE_UPDATABLE_VALID
                                IMAGE_UPDATABLE_INVALID
                                IMAGE_UPDATABLE_INVALID_TYPE
                                IMAGE_UPDATABLE_INVALID_OLD
                                IMAGE_UPDATABLE_VALID_WITH_VENDOR_CODE

  @retval EFI_SUCCESS            The image was successfully checked.  Additional
                                 status information is returned in
                                 ImageUpdatable.
  @retval EFI_INVALID_PARAMETER  Image is NULL.
  @retval EFI_INVALID_PARAMETER  ImageUpdatable is NULL.

**/
EFI_STATUS
EFIAPI
FmpDeviceCheckImage (
  IN  CONST VOID  *Image,
  IN  UINTN       ImageSize,
  OUT UINT32      *ImageUpdatable
  )
{
  RETIMER_PAYLOAD_HEADER    *PayloadHeader;
  RETIMER_ITEM              *PayloadItem;
  UINTN                     Index;

  PayloadHeader = NULL;
  PayloadItem   = NULL;

  if (ImageUpdatable == NULL) {
    DEBUG((DEBUG_ERROR, "CheckImage - ImageUpdatable Pointer Parameter is NULL.\n"));
    return EFI_INVALID_PARAMETER;
  }

  //
  //Set to valid and then if any tests fail it will update this flag.
  //
  *ImageUpdatable = IMAGE_UPDATABLE_VALID;

  if (Image == NULL) {
    DEBUG ((DEBUG_ERROR, "CheckImage - Image Pointer Parameter is NULL.\n"));
    *ImageUpdatable = IMAGE_UPDATABLE_INVALID;
    return EFI_INVALID_PARAMETER;
  }

  if ((ImageSize < sizeof (RETIMER_PAYLOAD_HEADER)) || \
      (*(UINT32 *)Image != RETIMER_PAYLOAD_HEADER_SIGNATURE)) {
    DEBUG ((DEBUG_ERROR, "CheckImage - Retimer payload signature is not detected.\n"));
    *ImageUpdatable = IMAGE_UPDATABLE_INVALID;
    return EFI_INVALID_PARAMETER;
  }

  PayloadHeader = (RETIMER_PAYLOAD_HEADER *) Image;

  if (PayloadHeader->RetimerCount == 0) {
    DEBUG ((DEBUG_ERROR, "CheckImage - RetimerCount in header is 0, nothing to update.\n"));
    *ImageUpdatable = IMAGE_UPDATABLE_INVALID;
    return EFI_INVALID_PARAMETER;
  }

  //
  // @ToDo: We are not able to support consecutive Retimer FW updates in one shot so far.
  //        This check can be removed once the issue is resolved.
  //
  if (PayloadHeader->RetimerCount > 1) {
    DEBUG ((DEBUG_ERROR, "Current BIOS only supports a single Retimer update.\n"));
    return EFI_UNSUPPORTED;
  }

  if (ImageSize < (sizeof (RETIMER_PAYLOAD_HEADER) + \
      (PayloadHeader->RetimerCount * sizeof (RETIMER_ITEM)))) {
    DEBUG ((DEBUG_ERROR, "CheckImage - Retimer payload size too small\n"));
    *ImageUpdatable = IMAGE_UPDATABLE_INVALID;
    return EFI_INVALID_PARAMETER;
  }

  PayloadItem = (RETIMER_ITEM *)(PayloadHeader + 1);

  for (Index = 0; Index < PayloadHeader->RetimerCount; Index++, PayloadItem++) {
    if ((PayloadItem->ImageOffest + PayloadItem->ImageSize) > ImageSize) {
      DEBUG ((DEBUG_ERROR, "CheckImage - Retimer payload is out of bounds\n"));
      *ImageUpdatable = IMAGE_UPDATABLE_INVALID;
      return EFI_INVALID_PARAMETER;
    }
  }

  return EFI_SUCCESS;
}

/**
  Updates a firmware device with a new firmware image.  This function returns
  EFI_UNSUPPORTED if the firmware image is not updatable.  If the firmware image
  is updatable, the function should perform the following minimal validations
  before proceeding to do the firmware image update.
    - Validate that the image is a supported image for this firmware device.
      Return EFI_ABORTED if the image is not supported.  Additional details
      on why the image is not a supported image may be returned in AbortReason.
    - Validate the data from VendorCode if is not NULL.  Firmware image
      validation must be performed before VendorCode data validation.
      VendorCode data is ignored or considered invalid if image validation
      fails.  Return EFI_ABORTED if the VendorCode data is invalid.

  VendorCode enables vendor to implement vendor-specific firmware image update
  policy.  Null if the caller did not specify the policy or use the default
  policy.  As an example, vendor can implement a policy to allow an option to
  force a firmware image update when the abort reason is due to the new firmware
  image version is older than the current firmware image version or bad image
  checksum.  Sensitive operations such as those wiping the entire firmware image
  and render the device to be non-functional should be encoded in the image
  itself rather than passed with the VendorCode.  AbortReason enables vendor to
  have the option to provide a more detailed description of the abort reason to
  the caller.

  @param[in]  Image             Points to the new firmware image.
  @param[in]  ImageSize         Size, in bytes, of the new firmware image.
  @param[in]  VendorCode        This enables vendor to implement vendor-specific
                                firmware image update policy.  NULL indicates
                                the caller did not specify the policy or use the
                                default policy.
  @param[in]  Progress          A function used to report the progress of
                                updating the firmware device with the new
                                firmware image.
  @param[in]  CapsuleFwVersion  The version of the new firmware image from the
                                update capsule that provided the new firmware
                                image.
  @param[out] AbortReason       A pointer to a pointer to a Null-terminated
                                Unicode string providing more details on an
                                aborted operation. The buffer is allocated by
                                this function with
                                EFI_BOOT_SERVICES.AllocatePool().  It is the
                                caller's responsibility to free this buffer with
                                EFI_BOOT_SERVICES.FreePool().

  @retval EFI_SUCCESS            The firmware device was successfully updated
                                 with the new firmware image.
  @retval EFI_ABORTED            The operation is aborted.  Additional details
                                 are provided in AbortReason.
  @retval EFI_INVALID_PARAMETER  The Image was NULL.
  @retval EFI_UNSUPPORTED        The operation is not supported.

**/
EFI_STATUS
EFIAPI
FmpDeviceSetImage (
  IN  CONST VOID                                     *Image,
  IN  UINTN                                          ImageSize,
  IN  CONST VOID                                     *VendorCode,       OPTIONAL
  IN  EFI_FIRMWARE_MANAGEMENT_UPDATE_IMAGE_PROGRESS  Progress,          OPTIONAL
  IN  UINT32                                         CapsuleFwVersion,
  OUT CHAR16                                         **AbortReason
  )
{
  EFI_STATUS                          Status;
// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
#if 0
  EFI_STATUS                          RestoreStatus;
  TCSS_RETIMER_PROTOCOL               *TcssRetimerProtocol;
#endif
// APTIOV_OVERRIDE_RC_END
  RETIMER_PAYLOAD_HEADER              *PayloadHeader;
  RETIMER_ITEM                        *PayloadItem;
  UINTN                               Index;
// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
#if 0
  RETIMER_DEV_INSTANCE                RetimerDevice;
#endif
// APTIOV_OVERRIDE_RC_END
  UINT32                              RetimerVersion;
// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
  TARGET_DEVICE                       *Device;
  PCIE_BDF                            Bdf;
  EFI_FIRMWARE_MANAGEMENT_PROTOCOL    *RetimerFmp;
  EFI_GUID                            RetimerEsrtDeviceGuid = RETIMER_ESRT_DEVICE_GUID;
  UINTN                               InfoSize;
  EFI_FIRMWARE_IMAGE_DESCRIPTOR       *Info;
  UINT32                              DescVer;
  UINT8                               DescCnt;
  UINTN                               DescSize;
  UINT32                              PackVer;
  CHAR16                              *PackName;
  UINT8                               CioLan;
// APTIOV_OVERRIDE_RC_END

  DEBUG ((DEBUG_INFO, "FmpDeviceSetImage (TCSS Retimer) - Start\n"));

  if (Image == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  if (Progress == NULL) {
    DEBUG((DEBUG_ERROR, "FmpDeviceSetImage - Invalid progress callback\n"));
    return EFI_INVALID_PARAMETER;
  }

  //
  // Test Progress Callback function
  //
  Status = Progress (5);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "FmpDeviceSetImage - Progress Callback failed with Status %r.\n", Status));
  }

// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.7 support.
// EIP611190
  DEBUG((DEBUG_INFO,"Thunderbolt Capsule update for retimers rev 1.7\n"));
  DEBUG((DEBUG_INFO,"===============================================\n"));
// APTIOV_OVERRIDE_RC_END
// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
  DEBUG((DEBUG_INFO,"Starting NVM update on the retimer with the GUID = %g\n", &RetimerEsrtDeviceGuid));
// APTIOV_OVERRIDE_RC_END

  //
  // Enforce all TBT ports into TBT mode
  //
// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
#if 0
  Status = gBS->LocateProtocol (&gTcssRetimerProtocolGuid, NULL, &TcssRetimerProtocol);
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "FmpDeviceSetImage - Failed to locate TcssRetimerProtocol (%r).\n", Status));
    return Status;
  }

  DEBUG ((DEBUG_INFO, "Drive all TBT ports to TBT mode...\n"));

  Status = TcssRetimerProtocol->Drive (TcssRetimerProtocol, gAllTbtRetimerDeviceGuid);
  if (EFI_ERROR (Status)) {
    if (Status != EFI_ALREADY_STARTED) {
      DEBUG ((DEBUG_ERROR, "FmpDeviceSetImage - Failed to drive ports to TBT mode (%r).\n", Status));
      return Status;
    }
  } else {
    // Add 2 seconds delay to make sure retimer is ready
    // for communication after Drive to TBT mode.
    MicroSecondDelay (2000);
#else
  DEBUG((DEBUG_INFO,"Forcing TBT mode\n"));
  Status = DriveTcssRetimerMode();
  if (EFI_ERROR(Status))
  {
    DEBUG((DEBUG_INFO,"TbtDrvEntryPoint: DriveTcssRetimerMode failed, status=%r\n", Status));
#endif
// APTIOV_OVERRIDE_RC_END
    return Status;
  }

  DEBUG ((DEBUG_INFO, "Update TBT Retimer - Start\n"));

  //
  // Boundary check is supposed to be taken case by FmpDeviceCheckImage above already.
  //
  PayloadHeader = (RETIMER_PAYLOAD_HEADER *) Image;
  PayloadItem = (RETIMER_ITEM *) (PayloadHeader + 1);

  //
  // Start to update Retimer firmware
  //
  for (Index = 0; Index < PayloadHeader->RetimerCount; Index++, PayloadItem++) {
    if ((PayloadItem->ImageOffest + PayloadItem->ImageSize) > ImageSize) {
      DEBUG ((DEBUG_ERROR, "Retimer payload is out of bounds\n"));
      Status = EFI_INVALID_PARAMETER;
      break;
    }

    DEBUG ((DEBUG_INFO, "Update retimer (%d/%d).\n", Index + 1, PayloadHeader->RetimerCount));
    DEBUG ((DEBUG_INFO, "ImageOffset=0x%x, size=0x%x\n", PayloadItem->ImageOffest, PayloadItem->ImageSize));
    DEBUG ((
      DEBUG_INFO,
      "B%d D%d F%d, Port %d, Retimer index %d\n",
      PayloadItem->RetimerDevAddress.Bus,
      PayloadItem->RetimerDevAddress.Device,
      PayloadItem->RetimerDevAddress.Function,
      PayloadItem->RetimerDevAddress.Channel.Port,
      PayloadItem->RetimerDevAddress.RetimerIndex
      ));

// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
#if 0
    //
    // Initialize Retimer device
    //
    RetimerDevice = NULL;
    RetimerVersion = 0;
    Status = CreateRetimerDevInstance (&PayloadItem->RetimerDevAddress, &RetimerDevice);
    if (EFI_ERROR (Status) || (RetimerDevice == NULL)) {
      DEBUG ((DEBUG_ERROR, "Retimer initializtion failed (%r) at image index %d\n", Status, Index));
#else
    Bdf.Bus       = (UINTN)PayloadItem->RetimerDevAddress.Bus;
    Bdf.Device    = (UINTN)PayloadItem->RetimerDevAddress.Device;
    Bdf.Function  = (UINTN)PayloadItem->RetimerDevAddress.Function;

    if (PayloadItem->RetimerDevAddress.Channel.Port == 0) {
      CioLan = FIRST_MASTER_LANE;
    } else if (PayloadItem->RetimerDevAddress.Channel.Port == 1) {
      CioLan = SECOND_MASTER_LANE;
    } else {
      Status = EFI_DEVICE_ERROR;
      DEBUG ((DEBUG_ERROR, "Retimer initializtion failed at image port %d\n", PayloadItem->RetimerDevAddress.Channel.Port));
      break;
    }

    Device        = TbtNvmDrvRetimerThruHrCtor(
                      Bdf,
                      CioLan,
                      PayloadItem->RetimerDevAddress.RetimerIndex,
                      TbtNvmDrvYflForcePwrFunc
                      );
    if (Device == NULL) {
      Status = EFI_DEVICE_ERROR;
      DEBUG ((DEBUG_ERROR, "Retimer initializtion failed at image index %d\n", Index));
#endif
// APTIOV_OVERRIDE_RC_END
      break;
    }

// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
#if 0
    Status = UpdateRetimerNvmFirmware (
               RetimerDevice,
               (UINT8 *) Image + PayloadItem->ImageOffest,
               PayloadItem->ImageSize,
               Progress,
               6 + (90 / PayloadHeader->RetimerCount) * Index,
               6 + (90 / PayloadHeader->RetimerCount) * (Index + 1)
               );
#else
    // Init the driver with the target devices.
    Status = TbtNvmDrvInit(Device, RetimerEsrtDeviceGuid);
    if (EFI_ERROR(Status)) {
      DEBUG ((DEBUG_ERROR, "TbtDrvEntryPoint: Driver could not load, Status=%r\n", Status));
      Device->Destroy(Device);
      break;
    }
    DEBUG((DEBUG_INFO,"TbtDrvEntryPoint: Driver finished loading.\n"));

    RetimerFmp = NULL;
    Status = gBS->HandleProtocol (Device->Handle, &RetimerEsrtDeviceGuid, (VOID **) &RetimerFmp);

    Status = RetimerFmp->SetImage( 
                          RetimerFmp, \
                          1, \
                          (UINT8 *) Image + PayloadItem->ImageOffest, \
                          PayloadItem->ImageSize, \
                          VendorCode, \
                          Progress, \
                          AbortReason);
#endif
// APTIOV_OVERRIDE_RC_END
    if (!EFI_ERROR (Status)) {
// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
#if 0
      Status = ReadRetimerNvmVersion (RetimerDevice, &RetimerVersion);
#else
      RetimerVersion = 0;
      InfoSize = 0;
      Info = NULL;
      PackName = NULL;
      Status = TbtDrvReadNvmVersion (Device, &RetimerVersion);
      Status = RetimerFmp->GetImageInfo(
                            RetimerFmp,\
                            &InfoSize,\
                            Info,\
                            &DescVer,\
                            &DescCnt,\
                            &DescSize,\
                            &PackVer,\
                            &PackName);
      if (Status == EFI_BUFFER_TOO_SMALL) {
        Info = AllocatePool (InfoSize);
        if (Info != NULL) {
          Status = RetimerFmp->GetImageInfo(
                                RetimerFmp,\
                                &InfoSize,\
                                Info,\
                                &DescVer,\
                                &DescCnt,\
                                &DescSize,\
                                &PackVer,\
                                &PackName);
          if (!EFI_ERROR (Status)) {
            RetimerVersion = Info->Version;
          }
        }
      }
#endif
// APTIOV_OVERRIDE_RC_END
      DEBUG ((DEBUG_ERROR, "Retimer version after the update is %x (%r) at image index %d\n", RetimerVersion, Status, Index));
    }

// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
#if 0
    //
    // Destroy Retimer device when we are done with it.
    //
    DestroyRetimerDevInstance (RetimerDevice);

    if (EFI_ERROR (Status)) {
      DEBUG ((DEBUG_ERROR, "Retimer update failed (%r) at image index %d\n", Status, Index));
      break;
    }
  }

  //
  // Brings all TBT ports back to the original mode
  //
  RestoreStatus = TcssRetimerProtocol->Restore (TcssRetimerProtocol, gAllTbtRetimerDeviceGuid);
  if (EFI_ERROR (RestoreStatus)) {
    DEBUG ((DEBUG_ERROR, "FmpDeviceSetImage - Restore to TBT ports to original mode (%r).\n", RestoreStatus));
#endif
// APTIOV_OVERRIDE_RC_END
  }

// APTIOV_OVERRIDE_RC_START : Tiger Lake Burnside Bridge Retimer Capsule Update SDK 1.6 support.
// EIP557729
  gBS->Stall(1000 * 1000 * 5);
// APTIOV_OVERRIDE_RC_END
  
  Progress (100);

  DEBUG ((DEBUG_INFO, "FmpDeviceSetImage (TBT Retimer) - %r\n", Status));

  return Status;
}

/**
  Lock the firmware device that contains a firmware image.  Once a firmware
  device is locked, any attempts to modify the firmware image contents in the
  firmware device must fail.

  @note It is recommended that all firmware devices support a lock method to
        prevent modifications to a stored firmware image.

  @note A firmware device lock mechanism is typically only cleared by a full
        system reset (not just sleep state/low power mode).

  @retval  EFI_SUCCESS      The firmware device was locked.
  @retval  EFI_UNSUPPORTED  The firmware device does not support locking

**/
EFI_STATUS
EFIAPI
FmpDeviceLock (
  VOID
  )
{
  DEBUG ((DEBUG_INFO, "FmpDeviceLib(TBT Retimer): FmpDeviceLock() for system FLASH\n"));
  return EFI_UNSUPPORTED;
}
