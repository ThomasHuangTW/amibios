//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2021, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiOemGpioLibSample.c
    This file contains PEI stage board component code for
    Ami GetOemGpioTable function

**/


// Module specific Includes
#include <Efi.h>
#include <Pei.h>
#include <Token.h>
#include <AmiLib.h>
#include <AmiPreMemGpioTable.h>
#include <AmiGpioTable.h>
#include <PlatformBoardId.h>
#include <Library/PreSiliconEnvDetectLib.h>

// Produced PPIs

// GUID Definitions

// Portable Constants

// Function Prototypes

// PPI interface definition

// Function Definition

/**************************************/
/** GPIO Elink Sample code --- START **/
/**************************************/
EFI_STATUS GetOemGpioTable (
    IN  UINT16                   BoardId,
    OUT GPIO_INIT_CONFIG         **EarlyPreMemGpioTable,
    OUT UINTN                    *EarlyPreMemTableSize,
    OUT GPIO_INIT_CONFIG         **PreMemGpioTable,
    OUT UINTN                    *PreMemTableSize,
    OUT GPIO_INIT_CONFIG         **PostMemGpioTable,
    OUT UINTN                    *PostMemTableSize
)
{
  switch (BoardId)
  {
  //
  // GPIO Table Init.
  //
#if ((CRB_BOARD & 0x10) == 0x10) //UP3 Series is 1X
    case BoardIdTglUDdr4:
      *PreMemGpioTable = mGpioTablePreMemTglUDdr4;
      *PreMemTableSize = sizeof(mGpioTablePreMemTglUDdr4) / sizeof(GPIO_INIT_CONFIG);
      //U0T01#1
      *PostMemGpioTable = mGpioTableTglUp3Ddr4;
      *PostMemTableSize = sizeof(mGpioTableTglUp3Ddr4) / sizeof(GPIO_INIT_CONFIG);
       MmioWrite32(0xFD6E0AE0, MmioRead32(0xFD6E0AE0) | BIT10); //GPP_A20 - DDSP_HPD2
      // MmioWrite32(0xFD6A0AF0, MmioRead32(0xFD6A0AF0) | BIT10); //GPP_E8 - SATA_LED#
      // //MmioWrite32(0xFD6E0860, (MmioRead32(0xFD6E0860) | BIT31 | BIT0) & ~BIT30); //GPP_B22 - Out high
      // MmioWrite32(0xFD6E0740, (MmioRead32(0xFD6E0740) | BIT8 ) & ~BIT9); //GPP_B4 - Intput mode
      if (IsSimicsEnvironment()) {
        *PostMemGpioTable = mGpioTableTglUDdr4Simics;
        *PostMemTableSize = sizeof(mGpioTableTglUDdr4Simics) / sizeof(GPIO_INIT_CONFIG);
        *PreMemGpioTable = mGpioTablePreMemTglUDdr4Simics;
        *PreMemTableSize = sizeof(mGpioTablePreMemTglUDdr4Simics) / sizeof(GPIO_INIT_CONFIG);
      }
      break;
    case BoardIdTglULp4Type4:
    case BoardIdTglULp4Exs:
    case BoardIdTglULp5Type3:
    case BoardIdTglULp5Type4:
      *PreMemGpioTable = mGpioTablePreMemTglUDdr4;
      *PreMemTableSize = sizeof(mGpioTablePreMemTglUDdr4) / sizeof(GPIO_INIT_CONFIG);
      //U0T01#1
      *PostMemGpioTable = mGpioTableTglUDdr4;
      *PostMemTableSize = sizeof(mGpioTableTglUDdr4) / sizeof(GPIO_INIT_CONFIG);
      if (IsSimicsEnvironment()) {
        *PostMemGpioTable = mGpioTableTglUDdr4Simics;
        *PostMemTableSize = sizeof(mGpioTableTglUDdr4Simics) / sizeof(GPIO_INIT_CONFIG);
        *PreMemGpioTable = mGpioTablePreMemTglUDdr4Simics;
        *PreMemTableSize = sizeof(mGpioTablePreMemTglUDdr4Simics) / sizeof(GPIO_INIT_CONFIG);
      }
      break;
    case BoardIdTglULp4Aep:
      *PostMemGpioTable = mGpioTableTglULp4Aep;
      *PostMemTableSize = sizeof(mGpioTableTglULp4Aep) / sizeof(GPIO_INIT_CONFIG);
      break;
    case BoardIdTglULp4Dg1Aep:
      *PreMemGpioTable = mGpioTablePreMemTglUDg1Aep;
      *PreMemTableSize = sizeof(mGpioTablePreMemTglUDg1Aep) / sizeof(GPIO_INIT_CONFIG);
      *PostMemGpioTable = mGpioTableTglULp4Dg1Aep;
      *PostMemTableSize = sizeof(mGpioTableTglULp4Dg1Aep) / sizeof(GPIO_INIT_CONFIG);
      break;
    case BoardIdTglULp4Gcs:
      *PostMemGpioTable = mGpioTableTglULp4Gcs;
      *PostMemTableSize = sizeof(mGpioTableTglULp4Gcs) / sizeof(GPIO_INIT_CONFIG);
      break;
#endif
#if ((CRB_BOARD & 0x20) == 0x20) //UP4 Series is 2X
    case BoardIdTglYLp4Sv:
    case BoardIdTglYExsLp4Type4:
      *PreMemGpioTable = mGpioTablePreMemTglYLp4;
      *PreMemTableSize = sizeof(mGpioTablePreMemTglYLp4) / sizeof(GPIO_INIT_CONFIG);
      *PostMemGpioTable = mGpioTableTglYLp4Crb;
      *PostMemTableSize = sizeof(mGpioTableTglYLp4Crb) / sizeof(GPIO_INIT_CONFIG);
      break;
    case BoardIdTglYLp4Type4:
    case BoardIdTglYLp5Type4:
      *PreMemGpioTable = mGpioTablePreMemTglYLp4;
      *PreMemTableSize = sizeof(mGpioTablePreMemTglYLp4) / sizeof(GPIO_INIT_CONFIG);
      *PostMemGpioTable = mGpioTableTglYLp4;
      *PostMemTableSize = sizeof(mGpioTableTglYLp4) / sizeof(GPIO_INIT_CONFIG);
      break;
    case BoardIdTglYLp4Aep:
      *PostMemGpioTable = mGpioTableTglYLp4Aep;
      *PostMemTableSize = sizeof(mGpioTableTglYLp4Aep) / sizeof(GPIO_INIT_CONFIG);
      break;
#endif
#if ((CRB_BOARD & 0x40) == 0x40) //UP4 Series is 2X
    case BoardIdTglHDdr4SODimmBEP:
      *PreMemGpioTable = mGpioTablePreMemTglHDdr4Bep;
      *PreMemTableSize = sizeof(mGpioTablePreMemTglHDdr4Bep) / sizeof(GPIO_INIT_CONFIG);
      *PostMemGpioTable = mGpioTableTglHDdr4SODimmBep;
      *PostMemTableSize = sizeof(mGpioTableTglHDdr4SODimmBep) / sizeof(GPIO_INIT_CONFIG);
    case BoardIdTglHDdr4SODimm:
      if (PcdGet16(PcdBoardBomId) == BomIdTglHDdr4SODimmCfg3) {
        *PostMemGpioTable = mGpioTableTglHDdr4SODimmCfg3;
        *PostMemTableSize = sizeof(mGpioTableTglHDdr4SODimmCfg3) / sizeof(GPIO_INIT_CONFIG);
      } else if (PcdGet16(PcdBoardBomId) == BomIdTglHDdr4SODimmCfg5) {
        *PostMemGpioTable = mGpioTableTglHDdr4SODimmCfg5;
        *PostMemTableSize = sizeof(mGpioTableTglHDdr4SODimmCfg5) / sizeof(GPIO_INIT_CONFIG);
        *PreMemGpioTable = mGpioTablePreMemTglHDdr4Cfg5;
        *PreMemTableSize = sizeof(mGpioTablePreMemTglHDdr4Cfg5) / sizeof(GPIO_INIT_CONFIG);
        *EarlyPreMemGpioTable = mGpioTableEarlyPreMemTglHDdr4Cfg5;
        *EarlyPreMemTableSize = sizeof(mGpioTableEarlyPreMemTglHDdr4Cfg5) / sizeof(GPIO_INIT_CONFIG);
      } else {
        *PostMemGpioTable = mGpioTableTglHDdr4SODimm;
        *PostMemTableSize = sizeof(mGpioTableTglHDdr4SODimm) / sizeof(GPIO_INIT_CONFIG);
        *PreMemGpioTable = mGpioTablePreMemTglHDdr4;
        *PreMemTableSize = sizeof(mGpioTablePreMemTglHDdr4) / sizeof(GPIO_INIT_CONFIG);
        *EarlyPreMemGpioTable = mGpioTableEarlyPreMemTglHDdr4;
        *EarlyPreMemTableSize = sizeof(mGpioTableEarlyPreMemTglHDdr4) / sizeof(GPIO_INIT_CONFIG);
      }
      if (IsSimicsEnvironment()) {
        *PostMemGpioTable = mGpioTablePreMemTglHDdr4Simics;
        *PostMemTableSize = sizeof(mGpioTablePreMemTglHDdr4Simics) / sizeof(GPIO_INIT_CONFIG);
      }
      break;
#endif
    default:
      DEBUG ((EFI_D_ERROR, "AmiBoardInitPeiLib: Please fill in the existing value of CRB_BOARD in SDL file.\n"));
      ASSERT_EFI_ERROR (EFI_NOT_FOUND);
      return EFI_NOT_FOUND;
  }

  return EFI_SUCCESS;
}

/**************************************/
/** GPIO Elink Sample code ---   END **/
/**************************************/
