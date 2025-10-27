/** @file
This file serves as the driver entry point. It initialize the driver
with specific devices.

@copyright
INTEL CONFIDENTIAL
Copyright (C) 2016-2020 Intel Corp. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, is subject to the license provided with the code,
provided that the following conditions (in addition to any in the attendant license) are met:

- Redistributions must comply with all license terms from Intel and reproduce the above copyright notice,
this list of conditions and the following disclaimer within the code or in documentation
and/or other materials provided with the redistributed content.

- Neither the name of Intel Corp. nor the names of its
contributors may be used to endorse or promote products derived from this
software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS ``AS IS''
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL Intel Corp. OR THE CONTRIBUTORS
BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.

**/
#include <Library/UefiBootServicesTableLib.h>

#include "TbtNvmDrvLoader.h"
#include "TbtNvmDrvUtils.h"
#include "TbtNvmDrvDriver.h"
#include "TbtNvmDrvYflLib.h"

static EFI_GUID gTbtRetimerDeviceGuid = {0x1E06E744, 0xD14F, 0x426A, {0xB2, 0x3F, 0x99, 0xCD, 0x87, 0x73, 0xE6, 0x21}};


///
/// Forward declaration for the _EFI_TCSS_RETIMER_PROTOCOL.
///
typedef struct _EFI_TCSS_RETIMER_PROTOCOL EFI_TCSS_RETIMER_PROTOCOL;
typedef struct _EFI_TCSS_RETIMER_PROTOCOL_CAPABILITY EFI_TCSS_RETIMER_PROTOCOL_CAPABILITY;


// {B9AC2BD1-D450-4BEC-BD5B-192601119B84}
#define EFI_TCSS_RETIMER_PROTOCOL_GUID \
  { \
    0xB9AC2BD1, 0xD450, 0x4BEC, { 0xBD, 0x5B, 0x19, 0x26, 0x1, 0x11, 0x9B, 0x84 } \
  }
static EFI_GUID gEfiTcssRetimerProtocolGuid = EFI_TCSS_RETIMER_PROTOCOL_GUID;

#pragma pack (push,1)
//
// Interface structure for the Tcss retimer Protocol
//
typedef
EFI_STATUS
(EFIAPI *EFI_FW_UPDATE_MODE_ENTRY)(
  IN EFI_TCSS_RETIMER_PROTOCOL   *This,
  IN EFI_GUID                   RetimerGuid ///< GUID from ESRT ACPI Table
  );
typedef
EFI_STATUS
(EFIAPI *EFI_FW_UPDATE_MODE_EXIT)(
  IN EFI_TCSS_RETIMER_PROTOCOL   *This,
  IN EFI_GUID                   RetimerGuid ///< GUID from ESRT ACPI Table
  );
struct _EFI_TCSS_RETIMER_PROTOCOL_CAPABILITY {
  UINT8                         RetimerType;
  UINT8                         RetimerDeviceCount;
  UINT16                        RetimerDeviceIndexBitMap;
// TODO:  UINT16                        RetimerDeviceModeBitMapBios;
// TODO:  UINT16                        RetimerDeviceModeBitMapNonBios;
  UINT8                         Reserved[12];
};
typedef
EFI_STATUS
(EFIAPI *EFI_TCSS_RETIMER_INFO)(
  IN EFI_TCSS_RETIMER_PROTOCOL                   *This,
  IN EFI_GUID                                    RetimerGuid, ///< GUID from ESRT ACPI Table
  OUT EFI_TCSS_RETIMER_PROTOCOL_CAPABILITY       *RetimerInfo
  );

struct _EFI_TCSS_RETIMER_PROTOCOL {
  EFI_TCSS_RETIMER_INFO                   GetRetimerInfo;   ///< Get TCSS Retimer Device info
  EFI_FW_UPDATE_MODE_ENTRY                Drive;            ///< Drive TCSS retimer device into FW Update mode.
  EFI_FW_UPDATE_MODE_EXIT                 Restore;          ///< Restore TCSS retimer device into original mode.
};

static EFI_HANDLE gTBTRetimerHandler = NULL;
static EFI_TCSS_RETIMER_PROTOCOL        *gTBTRetimer = NULL;



/** Drives TBT mode thru BIOS->EFI_TCSS_RETIMER_PROTOCOL->Drive

  @retval EFI_SUCCESS       The entry point is executed successfully.
  @retval other             Some error occurs when executing this entry point.
**/
EFI_STATUS
DriveTcssRetimerMode ()
{
  EFI_STATUS                      Status;
  UINTN                           NumHandles;
  EFI_HANDLE                      *HandleBuffer;
  UINTN                           Index;

  gTBTRetimer          = NULL;
  gTBTRetimerHandler  = NULL;

  Status = gBS->LocateHandleBuffer (
                  ByProtocol,
                  &gEfiTcssRetimerProtocolGuid,
                  NULL,
                  &NumHandles,
                  &HandleBuffer
                  );
  if (EFI_ERROR(Status))
  {
	  DEBUG((DEBUG_INFO,"DriveTcssRetimerMode: Cannot LocateHandleBuffer(gEfiTcssRetimerProtocolGuid), status=%r\n", Status));
	  return Status;
  }
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"DriveTcssRetimerMode: NumHandles = %x\n", NumHandles));
#endif

  for (Index = 0; Index < NumHandles; ++Index) {
#ifdef DEBUG_MODE
	DEBUG((DEBUG_INFO,"DriveTcssRetimerMode: gBS->HandleProtocol(Index = %x, %p, %g)\n", Index, HandleBuffer[Index], &gEfiTcssRetimerProtocolGuid));
#endif
    Status = gBS->HandleProtocol (HandleBuffer[Index], &gEfiTcssRetimerProtocolGuid, (VOID **) &gTBTRetimer);
    if (EFI_ERROR(Status))
    {
#ifdef DEBUG_MODE
		DEBUG((DEBUG_INFO,"DriveTcssRetimerMode: gBS->HandleProtocol ret = %s\n", Status));
#endif
		continue;
	}

    // Save the handle
    gTBTRetimerHandler = HandleBuffer[Index];
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"DriveTcssRetimerMode: gTBTRetimerHandler found = %x:%x\n", gTBTRetimerHandler, gTBTRetimer));
#endif
    break;
  }

  if(Status == EFI_SUCCESS && gTBTRetimerHandler != NULL && gTBTRetimer != NULL)
  {
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"DriveTcssRetimerMode: gTBTRetimer->Drive(%g)\n", &gTbtRetimerDeviceGuid));
#endif
    Status = gTBTRetimer->Drive(gTBTRetimer, gTbtRetimerDeviceGuid);

    if (Status == EFI_SUCCESS)
    {
//#ifdef DEBUG_MODE
		DEBUG((DEBUG_INFO,"DriveTcssRetimerMode: gTBTRetimer->Drive call succeed, waiting 20 sec\n"));
//#endif
		gBS->Stall(1000 * 1000 * 2);
	}
	else
	{
      if (Status == EFI_ALREADY_STARTED)
      {
        DEBUG((DEBUG_INFO,"Drive call returned with status of retimer already powered.\n"));
        gTBTRetimerHandler = NULL; // No need to keep the handles as there is nothing to restore
        gTBTRetimer = NULL;
        Status = EFI_SUCCESS;
      }
      else
      {
          DEBUG((DEBUG_INFO,"Drive call failed: with status %r\n", Status));
      }
	}
  }
  else
  {
	  DEBUG((DEBUG_INFO,"DriveTcssRetimerMode: Cannot find gTBTRetimer protocol (%r:%x:%x)\n", Status, gTBTRetimerHandler, gTBTRetimer));
	  gTBTRetimerHandler = NULL;
	  gTBTRetimer = NULL;
  }
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"DriveTcssRetimerMode: gBS->FreePool\n"));
#endif
  (gBS->FreePool)(HandleBuffer);
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"DriveTcssRetimerMode all done: %r\n", Status));
#endif
  return Status;
}

/** Restores original TBT mode thru BIOS->EFI_TCSS_RETIMER_PROTOCOL->Restore

  @retval EFI_SUCCESS       The entry point is executed successfully.
  @retval other             Some error occurs when executing this entry point.
**/

void
RestoreTcssRetimerMode ()
{
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"RestoreTcssRetimerMode, (%x:%x)\n", gTBTRetimerHandler, gTBTRetimer));
#endif

  if(gTBTRetimerHandler == NULL || gTBTRetimer == NULL)
  {
#ifdef DEBUG_MODE
	  DEBUG((DEBUG_INFO,"RestoreTcssRetimerMode: Nothing to restore\n"));
#endif
  }
  else
  {
    EFI_STATUS Status = gTBTRetimer->Restore(gTBTRetimer, gTbtRetimerDeviceGuid);

    if (Status == EFI_SUCCESS)
    {
#ifdef DEBUG_MODE
		DEBUG((DEBUG_INFO,"RestoreTcssRetimerMode: gTBTRetimer->Restore call succeed, waiting 2 sec\n"));
#endif
		gBS->Stall(1000 * 1000 * 2);
	}
	else
	{
#ifdef DEBUG_MODE
		DEBUG((DEBUG_INFO,"RestoreTcssRetimerMode: gTBTRetimer->Restore call failed: %r\n", Status));
#endif
	}
  }

  gTBTRetimer         = NULL;
  gTBTRetimerHandler  = NULL;
}


/** The user Entry Point for Application. The user code starts with this function
  as the real entry point for the application.

  @param[in] ImageHandle    The firmware allocated handle for the EFI image.
  @param[in] SystemTable    A pointer to the EFI System Table.

  @retval EFI_SUCCESS       The entry point is executed successfully.
  @retval other             Some error occurs when executing this entry point.
**/
EFI_STATUS
EFIAPI
TbtRetimerNvmDrvEntryPoint (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  /* This defines how many devices to update. Currently we support only one device per driver */
  EFI_STATUS status;
  TARGET_DEVICE *device = NULL;
  EFI_INPUT_KEY     Key;
  UINTN             EventIndex;
  PCIE_BDF   bdf;


  // gST->ConOut->ClearScreen(gST->ConOut);
  // gST->ConOut->SetAttribute(gST->ConOut, EFI_YELLOW);
  // gST->ConOut->EnableCursor(gST->ConOut, FALSE);
  DEBUG((DEBUG_INFO,"Thunderbolt Capsule update for retimers rev 1.7\n"));
  DEBUG((DEBUG_INFO,"===============================================\n"));
  DEBUG((DEBUG_INFO,"Starting NVM update on the retimer with the GUID = %g\n", &TBT_RETIMER_GUID));
#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"BDF=(%02x|%02x|%02x), TBT_YFL_MASTER_LANE = 0x%02x, TBT_RETIMER_INDEX = 0x%02x\n",
  TBT_DMA_BDF.Bus, TBT_DMA_BDF.Device, TBT_DMA_BDF.Function, TBT_YFL_MASTER_LANE, TBT_RETIMER_INDEX));
#endif

  DEBUG((DEBUG_INFO,"Press any key\n"));
  gBS->WaitForEvent (1, &gST->ConIn->WaitForKey, &EventIndex);
  gST->ConIn->ReadKeyStroke (gST->ConIn, &Key);



  //---------------------------------------------------------------------------
  // Force TBT mode
  //

#ifdef DEBUG_MODE
  DEBUG((DEBUG_INFO,"Forcing TBT mode\n"));
#endif
  status = DriveTcssRetimerMode();

  if (EFI_ERROR(status))
  {
	   DEBUG((DEBUG_INFO,"TbtDrvEntryPoint: DriveTcssRetimerMode failed, status=%r\n", status));
       return status;
  }

  //---------------------------------------------------------------------------
  // Repeat the next lines per device to be updated */
  //
  bdf.Bus    = TBT_DMA_BDF.Bus;
  bdf.Device = TBT_DMA_BDF.Device;
  bdf.Function = TBT_DMA_BDF.Function;
  device = TbtNvmDrvRetimerThruHrCtor(
    bdf,
	TBT_YFL_MASTER_LANE,
    TBT_RETIMER_INDEX,
    TbtNvmDrvYflForcePwrFunc
    );
  if (device == NULL) {
    status = EFI_DEVICE_ERROR;
	DEBUG((DEBUG_INFO,"Failed to create a device context for the retimer.\n"));
    goto free_methods;
  }

  // Init the driver with the target devices.
  status = TbtNvmDrvInit(device, TBT_RETIMER_GUID);
  if (EFI_ERROR(status)) {
    DEBUG((DEBUG_INFO,"TbtDrvEntryPoint: Driver could not load, status=%r\n", status));
    goto free_methods;
  }

  DEBUG((DEBUG_INFO,"TbtDrvEntryPoint: Driver finished loading.\n"));

  return EFI_SUCCESS;

free_methods:
  if (device != NULL) {
    device->Destroy(device);
  }
  TbtNvmDrvDeAllocateMem(device);
  return status;
}