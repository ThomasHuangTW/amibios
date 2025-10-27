/** @file
CIO protocol defitions.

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

#ifndef TBT_NVM_DRV_CIO_PROTO_
#define TBT_NVM_DRV_CIO_PROTO_

#include "TbtNvmDrvUtils.h"

typedef enum {
  PDF_READ_CONFIGURATION_REGISTERS = 1,
  PDF_WRITE_CONFIGURATION_REGISTERS = 2,
  /*
  // The PDFs below are not supported
  PDF_ERROR_NOTIFICATION,
  PDF_ERROR_ACKNOWLEDGMENT,
  PDF_PLUG_EVENT_NOTIFICATION,
  PDF_INTER_DOMAIN_REQUEST,
  PDF_INTER_DOMAIN_RESPONSE,
  PDF_CM_OVERRIDE,
  PDF_RESET_CIO_SWITCH,
  PDF_FW_TO_SW_NOTIFICATION,
  */
  PDF_SW_TO_FW_COMMAND = 11,
  PDF_FW_TO_SW_RESPONSE = 12
} PDF_VALUE;

// The configuration space that is accessed by request
typedef enum {
  /*PATH_CONFIG_SPACE,*/
  ADAPTER_CONFIG_SPACE=1,
  DEVICE_CONFIG_SPACE=2
  //COUNTERS_CONFIG_SPACE
} CIO_CONFIGURATION_SPACE;

typedef struct _USB4_PORT_CAPABILITY_REGS
{
  // DWORD 0
  UINT32         NextCapabilityPtr : BITFIELD_RANGE(0, 7);
  UINT32         CapabilityID : BITFIELD_RANGE(8, 15);
  UINT32         :   BITFIELD_RANGE(16, 31);
  // DWORD 1
  UINT32         Addess : BITFIELD_RANGE(0, 7);
  UINT32         Length : BITFIELD_RANGE(8, 15);
  UINT32         Target : BITFIELD_RANGE(16, 18);
  UINT32         :   BITFIELD_BIT(19);
  UINT32         RetimerIndex : BITFIELD_RANGE(20, 23);
  UINT32         WnR :   BITFIELD_BIT(24);
  UINT32         NoResp :   BITFIELD_BIT(25);
  UINT32         ResultCode :   BITFIELD_BIT(26);
  UINT32         : BITFIELD_RANGE(27, 30);
  UINT32         Pending :   BITFIELD_BIT(31);

  // DWORDs 2-17
  UINT32         Data[16];
  
  // DWORDs 18-19
  UINT32         NotUsed[2];
} USB4_PORT_CAPABILITY_REGS;

typedef struct _READ_CONFIGURATION_REGISTERS_REQUEST
{
  // DWORD 0 - 1
  UINT64         RouteString;

  // DWORD 2
  UINT32         DwIndex : BITFIELD_RANGE(0, 12);
  UINT32         Length : BITFIELD_RANGE(13, 18);
  UINT32         Adapter : BITFIELD_RANGE(19, 24);
  UINT32         ConfigurationSpace : BITFIELD_RANGE(25, 26);
  UINT32         SequenceNumber : BITFIELD_RANGE(27, 28);
  UINT32         :   BITFIELD_RANGE(29, 31);

  // DWORD 3
  UINT32         Crc;
} READ_CONFIGURATION_REGISTERS_REQUEST;


typedef struct _READ_CONFIGURATION_REGISTERS_RESPONSE
{
  // DWORD 0 - 1
  UINT64         RouteString;

  // DWORD 2
  UINT32         DwIndex : BITFIELD_RANGE(0, 12);
  UINT32         Length : BITFIELD_RANGE(13, 18);
  UINT32         Adapter : BITFIELD_RANGE(19, 24);
  UINT32         ConfigurationSpace : BITFIELD_RANGE(25, 26);
  UINT32         SequenceNumber : BITFIELD_RANGE(27, 28);
  UINT32         : BITFIELD_RANGE(29, 31);

  // DWORD 3
  UINT32         ReadData;
  // DWORD 4
  UINT32         Crc;
  
} READ_CONFIGURATION_REGISTERS_RESPONSE;

typedef struct _WRITE_CONFIGURATION_REGISTERS_REQUEST
{
  // DWORD 0 - 1
  UINT64         RouteString;

  // DWORD 2
  UINT32         DwIndex : BITFIELD_RANGE(0, 12);
  UINT32         Length : BITFIELD_RANGE(13, 18);
  UINT32         Adapter : BITFIELD_RANGE(19, 24);
  UINT32         ConfigurationSpace : BITFIELD_RANGE(25, 26);
  UINT32         SequenceNumber : BITFIELD_RANGE(27, 28);
UINT32: BITFIELD_RANGE(29, 31);

  // DWORD 3 - 19
  UINT32         WrData[17];            // Data + CRC
} WRITE_CONFIGURATION_REGISTERS_REQUEST;

typedef struct _WRITE_CONFIGURATION_REGISTERS_RESPONSE
{
  // DWORD 0 - 1
  UINT64         RouteString;

  // DWORD 2
  UINT32         DwIndex : BITFIELD_RANGE(0, 12);
  UINT32         Length : BITFIELD_RANGE(13, 18);
  UINT32         Adapter : BITFIELD_RANGE(19, 24);
  UINT32         ConfigurationSpace : BITFIELD_RANGE(25, 26);
  UINT32         SequenceNumber : BITFIELD_RANGE(27, 28);
UINT32: BITFIELD_RANGE(29, 31);

  // DWORD 3
  UINT32         Crc;
} WRITE_CONFIGURATION_REGISTERS_RESPONSE;


#endif /* TBT_NVM_DRV_CIO_PROTO_ */