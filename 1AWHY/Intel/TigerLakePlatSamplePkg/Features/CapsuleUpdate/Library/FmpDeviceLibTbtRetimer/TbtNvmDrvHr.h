/** @file
Declares the interface for TbtNvmDrvHr class.
This class represents TBT HR abstraction.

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
#ifndef TBT_NVM_DRV_HR_
#define TBT_NVM_DRV_HR_

#include <Protocol/PciIo.h>
#include "TbtNvmDrvUtils.h"


typedef struct _TBT_HR TBT_HR;

typedef struct _TBT_HR_IMPL TBT_HR_IMPL;

typedef
TBT_STATUS
(*WRITE_CIO_DEV_REG) (
  IN TBT_HR   *This,
  IN UINT8    ConfigurationSpace,
  IN UINT8    Adapter,
  IN UINT16   RegNum,
  IN UINT8    Length,
  IN UINT32*  Data
  );

typedef
TBT_STATUS
(*READ_CIO_DEV_REG) (
  IN TBT_HR   *This,
  IN UINT8    ConfigurationSpace,
  IN UINT8    Adapter,
  IN UINT16   RegNum,
  OUT UINT32  *Data
  );

typedef
VOID
(*TBT_HR_DTOR) (
  IN TBT_HR   *This
  );

typedef
TBT_STATUS
(*FORCE_PWR_HR) (
  IN EFI_PCI_IO_PROTOCOL *PciIoProto,
  IN BOOLEAN             Enable 
  );

TBT_HR*
TbtNvmDrvHrCtor (
  IN PCIE_BDF     PcieBdf,
  IN FORCE_PWR_HR ForcePwrFunc OPTIONAL
  );

struct _TBT_HR {
  TBT_HR_IMPL       *Impl;
  WRITE_CIO_DEV_REG WriteCioDevReg;
  READ_CIO_DEV_REG  ReadCioDevReg;
  TBT_HR_DTOR       Dtor;
};

#endif /* TBT_NVM_DRV_HR_ */