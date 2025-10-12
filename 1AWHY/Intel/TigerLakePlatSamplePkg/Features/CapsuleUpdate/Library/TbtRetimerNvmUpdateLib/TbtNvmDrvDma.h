/** @file
  DMA header.
  DMA serves as abstraction of TBT DMA.

@copyright
  INTEL CONFIDENTIAL
  Copyright 2019 Intel Corporation.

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

#ifndef TBT_NVM_DRV_DMA_
#define TBT_NVM_DRV_DMA_
// AMI_OVERRIDE_START >>> Fix GCC build Error
#include <Protocol/PciIo.h>
// AMI_OVERRIDE_END <<< Fix GCC build Error
#include "TbtNvmDrvUtils.h"
#include "TbtNvmDrvCioProtocol.h"

#define TBT_ARC_DEBUG_REG_MMIO_OFFSET 0x39944

typedef struct _TBT_DMA TBT_DMA;

typedef struct _TBT_DMA_IMPL TBT_DMA_IMPL;

/**
  Send DMA frame with the given parameters

  @param[in] This   Pointer to the DMA instance on which the function is activated
  @param[in] Eof    End of frame identifier
  @param[in] Length The length of the frame in byte
  @param[in] Data   Pointer to the byte data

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

  @param[in]     This   Pointer to the DMA instance on which the function is activated
  @param[in]     Eof    End of frame identifier
  @param[in,out] Length In:  The length of the expected frame
                        Out: The length of the received frame
  @param[out]    Data   Pointer to the byte data where to store the received data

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

  @param[in] This        Pointer to the TBT_DMA instance on which the function is activated.
  @param[in] RegOffset   Offset in DMA MMIO to write to.
  @param[in] Data        Data to write.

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

  @param[in] This        Pointer to the TBT_DMA instance on which the function is activated.
  @param[in] RegOffset   Offset in DMA MMIO to read from.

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
TbtNvmDrvDmaCtor (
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
