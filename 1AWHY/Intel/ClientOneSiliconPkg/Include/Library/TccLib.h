/** @file
  Header file for TCC Lib.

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

  This file contains an 'Intel Peripheral Driver' and is uniquely identified as
  "Intel Reference Module" and is licensed for Intel CPUs and chipsets under
  the terms of your license agreement with Intel or your vendor. This file may
  be modified by the user, subject to additional terms of the license agreement.

@par Specification Reference:
**/
#ifndef _TCC_LIB_H_
#define _TCC_LIB_H_

#define NUM_BIT_FIELD_UINT32      32

typedef enum {
  MemHeirL2CacheType       = 0x2,
  MemHeirL3CacheType       = 0x3,
  MemHeirDramCacheType     = 0x100
} MEMORY_HIERARCHY_TYPES;

/**
  Check if TCC SKU. Used to indicate if TCC mode is set by default.

  @retval TRUE                    TCC SKU
  @retval FALSE                   Non-TCC SKU
**/
BOOLEAN
IsTccSku (
  VOID
  );

/*
  Check to make sure there multiples of Continuous 1's in binary number

  @param[in] UINT32   Number to check for Continuous bits of 1's

  @return  TRUE      Multiple Continuous bits of 1's
  @return  FALSE     Single or Less Continuous bits of 1's
*/
BOOLEAN
IsMultiContinuousOnes (
  IN UINT32   Number
  );

/*
  Check to make sure Way mask is within limits of cache level

  @param[in] WayMask     Way Mask to check
  @param[in] CacheLevel  Cache Level

  @return  TRUE          Way Mask is within limits of Cache Level
  @return  FALSE         Way Mask isn't within limits of Cache Level
*/
BOOLEAN
IsWayMaskWithInLimits (
  IN UINT32   WayMask,
  IN UINT32   CacheLevel
  );

#endif // _TCC_LIB_H_
