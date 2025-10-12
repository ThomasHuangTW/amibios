/** @file
Defines the device iecs communication interface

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
#ifndef TBT_NVM_DRV_TARGET_DEVICE_
#define TBT_NVM_DRV_TARGET_DEVICE_

#include "TbtNvmDrvUtils.h"

typedef struct _TARGET_DEVICE TARGET_DEVICE;

typedef enum {
  AFTER_AUTH
} DRIVER_STATE;


/** function to write IECS register in the target device

  @param[in] This The pointer to the interface, where this function is defined.
  @param[in] RegNum IECS register number
  @param[in] Data pointer to 32b data to write
  @param[in] Length how many DWs to write

**/
typedef
TBT_STATUS
(*WRITE_IECS_REG) (
  IN TARGET_DEVICE    *This,
  IN UINT8            RegNum,
  IN UINT32           *Data,
  IN UINT8            Length
  );

/** function to read IECS register from the target device

  @param[in] This The pointer to the interface, where this function is defined.
  @param[in] RegNum IECS register number
  @param[in] DataLength The length of the Data buffer parameter in DWs
  @param[out] Data pointer to the buffer

**/
typedef
TBT_STATUS
(*READ_IECS_REG)(
  IN TARGET_DEVICE    *This,
  IN UINT8            RegNum,
  IN UINT32           DataLength,
  OUT UINT32          *Data
  );

/** Indicate to the device about the flow state

  @param[in] This The pointer to the interface, where this function is defined.
  @param[in] State Indicate to the device about flow state, as it might be required to perform some steps.

**/
typedef
VOID
(*INDICATE_STATE)(
  IN TARGET_DEVICE   *This,
  IN DRIVER_STATE State
  );


/** function to disconnect the interface and release the implementation

@param[in] This The pointer to the interface, where this function is defined.

**/
typedef
VOID
(*DESTROY)(
  IN TARGET_DEVICE   *This
  );


/// The interface to access the target device IECS registers.
struct _TARGET_DEVICE {
  VOID                *Impl;
  WRITE_IECS_REG      WriteIecsReg;
  READ_IECS_REG       ReadIecsReg;
  DESTROY             Destroy;
  INDICATE_STATE      IndicateState;
  EFI_HANDLE          Handle; // AMI_OVERRIDE
};

#endif /* TBT_NVM_DRV_DEVICE_IECS_COMMUNICATION_IF_ */
