/** @file
This used to configure the TBT NVM update driver for retimers.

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

#ifndef TBT_NVM_DRV_LOADER_
#define TBT_NVM_DRV_LOADER_

#include <Uefi.h>

#include "TbtNvmDrvRetimerThruHr.h"

/**
  The following should be defined for the driver to be functional
    Retimer guid
    Connection type
        yfl bdf
        master_lane num
        retimer index
*/

/* Target device GUID */
CONST EFI_GUID TBT_RETIMER_GUID = { 0xeed54281, 0x1c11, 0x4358,{ 0xbf, 0x5a, 0xf6, 0x49, 0x95, 0xfb, 0xf1, 0x1b } };

/* TBT DMA bdf through which the update to the target retimer should be performed */
//CONST PCIE_BDF TBT_DMA_BDF = {0x0, 0xd, 0x2}; // Retimers 0, 1
CONST PCIE_BDF TBT_DMA_BDF = {0x0, 0xd, 0x3}; // Retimers 2, 3

/* YFL Master lane */
CONST USB4_LANE TBT_YFL_MASTER_LANE = FIRST_MASTER_LANE; // To be selected when the adapater A is enabled for YFL.
//CONST USB4_LANE TBT_YFL_MASTER_LANE = SECOND_MASTER_LANE;  // To be selected when the adapater B is enabled for YFL.

/* Target retimer's index on the path */
CONST RETIMER_INDEX TBT_RETIMER_INDEX = FIRST_RETIMER; // To be selected when the adapater has only one retimer or for SOC facing retimer when the adapter has cascading retimers.
//CONST RETIMER_INDEX TBT_RETIMER_INDEX = SECOND_RETIMER;  // To be selected when the adapater has cascading retimers and the retimer to be updated is the Connector facing retimer

#endif // TBT_NVM_DRV_LOADER_
