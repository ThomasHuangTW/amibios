/** @file
Declares TbtNvmDrv common utilities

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

#ifndef TBT_NVM_DRV_UTILS_
#define TBT_NVM_DRV_UTILS_

#include <Uefi.h>
#include <Library/UefiLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/DebugLib.h>

//#define DEBUG_MODE
//#define DEBUG_MODE_FULL

#define BITFIELD_RANGE(startbit, endbit)  ((endbit) - (startbit) + 1)
#define BITFIELD_BIT(bit)                 1
#define BIT(x) (1UL << (x))
#define MASK(endbit, startbit)   (((1 << ((endbit) - (startbit) + 1)) - 1) << \
                                  (startbit))

#define TBT_STATUS_ERR(status) (status != TBT_STATUS_SUCCESS)
#define TBT_STATUS_FATAL_ERR(status) (status == TBT_STATUS_NON_RECOVERABLE_ERROR)

typedef enum {
  TBT_STATUS_SUCCESS,
  TBT_STATUS_NON_RECOVERABLE_ERROR,
  TBT_STATUS_TIMEOUT,
  TBT_STATUS_RETRY,
  TBT_STATUS_GENERIC_ERR,
  TBT_STATUS_INVALID_PARAM
} TBT_STATUS;

typedef struct {
  UINTN Bus;
  UINTN Device;
  UINTN Function;
} PCIE_BDF;

/** Allocates the memory

  @param    AllocationSize The size in bytes of the allocation request
  @retval   Pointer to the allocated memory, NULL in case of failure

**/
VOID*
TbtNvmDrvAllocateMem (
  IN UINTN  AllocationSize
  );

/** Deallocates previously allocated memory using TbtNvmDrvAllocateMem interface

  @param Mem pointer to the memory

**/
VOID
TbtNvmDrvDeAllocateMem (
  IN VOID*  Mem
  );


/** Swaps the endianess of the given data

  @param Src    Data to swap
  @param Length Length of the data to swap, assumption multiply of 4.
  @param Dst    Swapped data

**/
VOID
TbtNvmDrvSwapEndianess (
  IN UINT32 *Src,
  IN UINT32 Length,
  OUT UINT32 *Dst
  );

#endif /* TBT_NVM_DRV_UTILS_ */