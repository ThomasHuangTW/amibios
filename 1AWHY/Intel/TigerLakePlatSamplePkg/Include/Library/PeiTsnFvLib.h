/** @file
  Header file for PeiTsnFvFile

@copyright
  INTEL CONFIDENTIAL
  Copyright 2019 - 2020 Intel Corporation.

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

#ifndef _PEI_TSN_FV_LIB_H_
#define _PEI_TSN_FV_LIB_H_

#define MAC_ADDR_SUB_REGION_SIZE_MAX          4096
#ifndef TSN_PORT_MAX
#define TSN_PORT_MAX                          2
#endif
#define MAC_ADDR_SUB_REGION_SIGNATURE_SIZE    256                        // Assume SHA256

#pragma pack(1)

typedef struct {
  UINT32 Seg     : 8;
  UINT32 Bus     : 8;
  UINT32 Dev     : 5;
  UINT32 Func    : 3;
  UINT32 PcieCap : 8;
} SBDF;

//
// This struct will be consumes by BIOS FW
//
typedef struct {
  SBDF                  Bdf;                                             // Associated PCI (Bus:Dev:Fnc), ECAM format
  union {
    UINT64              U64MacAddr;                                      // MAC address associated with this port
    UINT32              U32MacAddr[2];                                   // MAC address associated with this port
    UINT8               U8MacAddr[6];                                    // MAC address associated with this port
  } MacAddr;
} TSN_MAC_ADDR_DATA;

typedef struct {
  UINT32                Version;                                         // Data format version
  UINT32                NumPorts;                                        // Number of valid ia_tsn_mac_addrs in this sturctures
  TSN_MAC_ADDR_DATA     Port[TSN_PORT_MAX];                              // TSN MAC address structures
  UINT8                 Signature[MAC_ADDR_SUB_REGION_SIGNATURE_SIZE];   // Signature of the relevant data in this structure
} MAC_CONFIG_DATA;

typedef union {
  UINT8                 Data[MAC_ADDR_SUB_REGION_SIZE_MAX];              // Ensures the data structure consumes SIZE_MAX
  MAC_CONFIG_DATA       MacConfigData;
} TSN_MAC_ADDR_SUB_REGION;

#pragma pack()

/**
  Install Base and Size Info Ppi for TSN MAC address Firmware Volume.

  @retval     EFI_SUCCESS  Always returns success.

**/
EFI_STATUS
EFIAPI
InstallTsnMacAddrFv (
  VOID
  );

/**
  Install Base and Size Info Ppi for TSN Firmware Volume.

  @retval     EFI_SUCCESS  Always returns success.

**/
EFI_STATUS
EFIAPI
LoadFlashTsnFv (
  VOID
  );

/*
  Reads TSN MAC Address sub region data from FV. Returns pointer to data.

  @param[out]  SubRegion Pointer to sub region data.
  @param[out]  Pointer to sub region size.

  @retval     EFI_SUCCESS  Function has completed successfully.
  @retval     Others       TSN region was not found
*/
EFI_STATUS
GetTsnMacAddrSubRegion (
  OUT TSN_MAC_ADDR_SUB_REGION**   SubRegion,
  OUT UINT32                      *SubRegionSize
  );

#endif
