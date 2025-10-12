/** @file
DMA header.
DMA serves as abstraction of TBT DMA.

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

#ifndef TBT_NVM_DRV_DMA_
#define TBT_NVM_DRV_DMA_

// APTIOV_OVERRIDE_RC_START : Avoid Linux build error
#include <Protocol/PciIo.h>
// APTIOV_OVERRIDE_RC_END
#include "TbtNvmDrvUtils.h"
#include "TbtNvmDrvCioProtocol.h"

#define TBT_ARC_DEBUG_REG_MMIO_OFFSET 0x39944

typedef struct _TBT_DMA TBT_DMA;

typedef struct _TBT_DMA_IMPL TBT_DMA_IMPL;

/**
  Send DMA frame with the given parameters

  @param This   Pointer to the DMA instance on which the function is activated
  @param Sof    Start of frame identifier
  @param Eof    End of frame identifier
  @param Length The length of the frame in byte
  @param Data   Pointer to the byte data

**/
typedef
TBT_STATUS
(*TX_CFG_PKT) (
  IN TBT_DMA    *This,
  IN PDF_VALUE  Eof,
  IN UINT16     Length,
  IN UINT8      *Data
  );

/**
  DMA will poll it's receive queue until the frame with the given parameters
  is received.

  In case the received frame has length bigger than expected, the error will be returned.

  @param This   Pointer to the DMA instance on which the function is activated
  @param Eof    End of frame identifier
  @param[in]    Length The length of the expected frame
  @param[out]   Length The length of the received frame
  @param Data   Pointer to the byte data where to store the received data

**/
typedef
TBT_STATUS
(*RX_CFG_PKT) (
  IN TBT_DMA      *This,
  IN PDF_VALUE    Eof,
  IN OUT UINT16   *Length OPTIONAL,
  OUT UINT8       *Data OPTIONAL
  );

/**
Write DMA MMIO register.

@param This Pointer to the TBT_DMA instance on which the function is activated.
@param RegOffset Offset in DMA MMIO to write to.
@param Data Data to write.

**/
typedef
VOID
(*WRITE_MMIO) (
  IN TBT_DMA *This,
  IN UINT32  RegOffset,
  IN UINT32  Data
  );

/**
  Read DMA MMIO register.

  @param This Pointer to the TBT_DMA instance on which the function is activated.
  @param RegOffset Offset in DMA MMIO to read from.

**/
typedef
UINT32
(*READ_MMIO) (
  IN TBT_DMA *This,
  IN UINT32  RegOffset
  );

/**
  Prints the DMA state for debug

  @param This  Pointer to the instance on which this method is activated.

**/
typedef
VOID
(*DEBUG_PRINT) (
  TBT_DMA *This
  );

/**
  Dma destructor. Deallocates all the required resources.

  @param This  Pointer to the instance on which this method is activated.

**/
typedef 
VOID
(*DMA_DTOR) (
  TBT_DMA *This
  );

/**
  Dma constructor. Allocates all the required resources for DMA operation

  @param PciIoProto  Pointer to the PCI Protocol instance.

**/
TBT_DMA*
TbtNvmDrvDmaCtor(
  EFI_PCI_IO_PROTOCOL *PciIoProto
  );

struct _TBT_DMA {
  TBT_DMA_IMPL      *Impl;
  TX_CFG_PKT        TxCfgPkt;
  RX_CFG_PKT        RxCfgPkt;
  WRITE_MMIO        WriteMmio;
  READ_MMIO         ReadMmio;
  DEBUG_PRINT       DbgPrint;
  DMA_DTOR          Dtor;
};

#endif /* TBT_NVM_DRV_DMA_ */