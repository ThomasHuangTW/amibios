/** @file

 @copyright
  INTEL CONFIDENTIAL
  Copyright 2020 Intel Corporation.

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

@par Specification
**/

#ifndef _SWITCH_STACK_H
#define _SWITCH_STACK_H

extern UINT32 SwapStack( UINT32 NewStack );

UINT32
GetOldStack (
  VOID
  );

#ifndef __GNUC__  // Not GCC compiler

#define P2LSWITCHSTACK __asm \
  {                          \
    __asm pushfd             \
    __asm cli                \
    __asm pushad             \
    __asm sub     esp, 8     \
    __asm sidt    [esp]      \
    __asm push    esp        \
    __asm call    SwapStack  \
    __asm mov     esp, eax   \
    __asm lidt    [esp]      \
  }

#define L2PSWITCHSTACK __asm \
  {                          \
    __asm cli                \
    __asm push    esp        \
    __asm call    SwapStack  \
    __asm mov     esp, eax   \
    __asm lidt    [esp]      \
    __asm add     esp, 8     \
    __asm popad              \
    __asm popfd              \
  }

#define SWITCHIDT __asm      \
  {                          \
    __asm pushfd             \
    __asm cli                \
    __asm pushad             \
    __asm sub     esp, 8     \
    __asm sidt    [esp]      \
    __asm call    GetOldStack\
    __asm lidt    [eax]      \
    __asm mov     ecx, DWORD PTR [esp + 4]  \
    __asm mov     DWORD PTR [eax + 4], ecx  \
    __asm mov     ecx, DWORD PTR [esp]      \
    __asm mov     DWORD PTR [eax], ecx      \
    __asm add     esp, 8     \
    __asm popad              \
    __asm popfd              \
  }

#else

#define P2LSWITCHSTACK \
  __asm__ __volatile__ (        \
    "  pushfl\n"                \
    "  cli\n"                   \
    "  pushal\n"                \
    "  sub      $0x8, %%esp\n"  \
    "  sidt     (%%esp)\n"      \
    "  push     %%esp\n"        \
    "  call     %P0\n"          \
    "  mov      %%eax, %%esp\n" \
    "  lidt     (%%esp)\n"      \
    :                           \
    :  "i"(SwapStack)           \
    :"memory", "esi", "edi", "eax", "ebx", "ecx", "edx" \
  );

#define L2PSWITCHSTACK \
  __asm__ __volatile__ (        \
    "  cli\n"                   \
    "  push     %%esp\n"        \
    "  call     %P0\n"          \
    "  mov      %%eax, %%esp\n" \
    "  lidt     (%%esp)\n"      \
    "  add      $0x8, %%esp\n"  \
    "  popal\n"                 \
    "  popfl\n"                 \
    :                           \
    :  "i"(SwapStack)           \
    :"memory", "esi", "edi", "eax", "ebx", "ecx", "edx" \
  );

#define SWITCHIDT \
  __asm__ __volatile__ (            \
    "  push     %%eax\n"            \
    "  pushfl\n"                    \
    "  cli\n"                       \
    "  pushal\n"                    \
    "  sub      $0x8, %%esp\n"      \
    "  sidt     (%%esp)\n"          \
    "  call     %P0\n"              \
    "  lidt     (%%eax)\n"          \
    "  mov      0x4(%%esp), %%ecx\n"\
    "  mov      %%ecx, 0x4(%%eax)\n"\
    "  mov      (%%esp), %%ecx\n"   \
    "  mov      %%ecx, (%%eax)\n"   \
    "  add      $0x8, %%esp\n"      \
    "  popal\n"                     \
    "  popfl\n"                     \
    "  add      $0x4, %%esp\n"      \
    :                               \
    :  "i"(GetOldStack)             \
    :"memory", "esi", "edi", "eax", "ebx", "ecx", "edx" \
  );
#endif

#endif

