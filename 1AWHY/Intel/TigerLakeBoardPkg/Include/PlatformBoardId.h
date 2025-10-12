/** @file
Defines Platform BoardIds

@copyright
  INTEL CONFIDENTIAL
  Copyright 2017 - 2020 Intel Corporation.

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

#ifndef _PLATFORM_BOARD_ID_H_
#define _PLATFORM_BOARD_ID_H_

#define FlavorUnknown                       0x0
#define FlavorMobile                        0x1
#define FlavorDesktop                       0x2
#define FlavorWorkstation                   0x3
#define FlavorUpServer                      0x4
#define FlavorEmbedded                      0x5
#define FlavorPlatformMax                   0x6

#define TypeUnknown                         0x0
#define TypeTrad                            0x1
#define TypeUltUlx                          0x2

// TigerLake Sku IDs
#define SkuIdTglU                           0x1
#define SkuIdTglY                           0x2
#define SkuIdTglH                           0x3

// TigerLake TCSS PD types
#define TcssPdTypeUnknown                   0x0
#define TcssPdTypeCypress                   0x1
#define TcssPdTypeTi                        0x2

//
// TigerLake Board Id 0x00 - 0x3F
//

// BoardId Reserved for PCD Default SkuId usage
#define BoardIdReserved                  0x00

// TigerLake Board Id 0x01
#define BoardIdTglUDdr4                   0x01
#define BomIdTglUDdr4Main                 0x00
#define BomIdTglUDdr4Ppv                  0x01
#define BomIdTglUDdr4TInterposer          0x02
#define BomIdTglUDdr4DualEdp              0x03

// TigerLake Board Id 0x02
#define BoardIdTglUDdr4Sv                 0x02
#define BomIdTglUDdr4SvMain               0x00
// TigerLake Board Id 0x03
#define BoardIdTglULp4Type4               0x03
#define BomIdTglULp4Type4Socketed         0x00
#define BomIdTglULp4Type4SolderDown       0x01
#define BomIdTglULpDdr4DualEdp            0x03

// TigerLake Board Id 0x04
#define BoardIdTglULp5Type4               0x04
#define BoardIdTglULp5Type3               0x17
#define BomIdTglULp5Type4Socketed         0x00
#define BomIdTglULp5Type4SolderDown       0x01
#define BomIdTglULpDdr5DualEdp            0x03
#define BomIdTglULpDdr5MipiOnDdiA         0x04


// TigerLake Board Id 0x05
#define BoardIdTglYExsLp4Type4            0x05
#define BomIdTglYExsLp4                   0x02
#define BomIdTglYLp4Type4ErbSocketed      0x00

// TigerLake Board Id 0x06
#define BoardIdTglYLp4Type4               0x06
#define BomIdTglYLp4Type4RvpSocketed      0x00
#define BomIdTglYLpDdr4DualEdp            0x03
#define BomIdTglYLpDdr4MipiOnDdiA         0x04
#define BomIdTglYLpDdr4DualMipi           0x05
#define BomIdTglYLpDdrxEdpMipi            0x01
#define BomIdTglYLpDdrxMipiEdp            0x07

// TigerLake Board Id 0x07
#define BoardIdTglYLp4Sv                  0x07
#define BoardIdTglYLp4Type4Crb            0x07
#define BomIdTglYLp4SvSocketed            0x00

#define BoardIdTglULp4Exs                 0x08

// TigerLake Board Id 0x08
#define BoardIdTglYLp5Type4               0x0C
#define BomIdTglYLp5Type4Socketed         0x00
#define BomIdTglYLp5Type4SolderDown       0x01
#define BomIdTglYLpDdr5MipiOnDdiA         0x04
#define BomIdTglYLpDdr5DualMipi           0x05

// TigerLake Board Id 0x0A
#define BoardIdTglUDdr4Erb                0x0A
#define BomIdTglUDdr4Main                 0x00

// TigerLake Board ID 0x0E
#define BoardIdTglYLp4Aep                 0x0E
// TigerLake Board ID 0x0D
#define BoardIdTglULp4Aep                 0x0D
// TigerLake Board ID 0x10
#define BoardIdTglULp4Dg1Aep              0x10

#define BoardIdTglULp4Gcs                 0x0F

#define BoardIdTglHDdr4SODimmErb          0x20

#define BoardIdTglHDdr4SODimm             0x21
#define BomIdTglHDdr4SODimmCfg3           0x03
#define BomIdTglHDdr4SODimmCfg5           0x05

#define BoardIdTglHLp4Erb                 0x22
#define BoardIdTglHLp4                    0x23
#define BoardIdTglHDdr5SODimmErb          0x24
#define BoardIdTglHDdr5SODimm             0x25
#define BoardIdTglHLp5Erb                 0x26
#define BoardIdTglHLp5                    0x27
#define BoardIdTglHDdr4SODimmOcErb        0x28
#define BoardIdTglHDdr4SODimmOc           0x29
#define BoardIdTglHDdr4SODimmBEP          0x2A

#define BoardIdTglSDdr4UDimmErb           0x30
#define BoardIdTglSDdr4UDimm              0x31
#define BoardIdTglSDdr5UDimmErb           0x32
#define BoardIdTglSDdr5UDimm              0x33
#define BoardIdTglSDdr5SODimmErb          0x34
#define BoardIdTglSDdr5SODimm             0x35
#define BoardIdTglSDdr5UDimmOcErb         0x36
#define BoardIdTglSDdr5UDimmOc            0x37

#define BoardIdUnknown1                   0xffff

#endif // _PLATFORM_BOARD_ID_H_
