//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************
/** @file SpsRecoveryProcess.h

*/
#ifndef _EFI_SpsRecoveryProcess_H_
#define _EFI_SpsRecoveryProcess_H_

#ifdef __cplusplus
extern "C" {
#endif
#include <Token.h>
#include <AmiDxeLib.h>
#include <Library/DebugLib.h>
#include <Protocol/AMIPostMgr.h>
#include <AmiHobs.h>
#include <Library/AmiFlashLib.h>
#include <Protocol/SpsSmmHmrfpoProtocol.h>
#include <Register/PchRegsPcr.h>
#include <Register/PchRegsPsf.h>
#include <Register/PchRegsPsfCnl.h>
#include <MeHeciRegs.h>
#include <Library/PchPcrLib.h>
#include <Library/PciLib.h>
#include <Protocol/SpsRecoveryProtocol.h>
#include <Protocol/SpsRecoveryLib.h>
#include <Protocol/SmmCommunication.h>
#include <Library/UefiLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/PrintLib.h>

#define FLASH_VALID_SIGNATURE                       0x0FF0A55A

#define CSP_MEUD_PSF1_PCR_T0_SHDW_HECI1_REG_BASE R_CNL_PCH_H_PSF1_PCR_T0_SHDW_HECI1_REG_BASE
//Definitions of 10GBE update
#define I40E_SR_SIZE_IN_WORDS			            (0x10000 >> 0x01) //64K
#define I40E_SR_VPD_MODULE_MAX_SIZE_IN_WORDS        (0x400 >> 0x01) //1K
#define I40E_SR_PCIE_ALT_MODULE_MAX_SIZE_IN_WORDS   (0x400 >> 0x01) //1K
#define I40E_SR_PCIE_ALT_MODULE_WORD_OFFSET         (I40E_SR_SIZE_IN_WORDS - I40E_SR_PCIE_ALT_MODULE_MAX_SIZE_IN_WORDS)
#define I40E_SR_SW_CHECKSUM_WORD_OFFSET             0x3F
#define I40E_SR_SW_CHECKSUM_BASE                    0xBABA

//BIOS Flash Program Registers
#define R_SPI_MEM_HSFSC                             0x04                          ///< Hardware Sequencing Flash Status and Control Register(32bits)
#define B_SPI_MEM_HSFSC_FDOPSS                      BIT13                         ///< Flash Descriptor Override Pin-Strap Status
#define B_SPI_FLASH_FDBAR_FMBA                      0x000000FF                    ///< Flash Master Base Address
#define R_SPI_MEM_FDOC                              0xB4                          ///< Flash Descriptor Observability Control Register(32 bits)
#define R_SPI_MEM_FDOD                              0xB8                          ///< Flash Descriptor Observability Data Register(32 bits)
#define S_SPI_MEM_FREGX                             4                             ///< Size of Flash Region register
#define V_SPI_MEM_FDOC_FDSS_REGN                    0x2000                        ///< Region

typedef enum
{
    //Old definition
    FDT_BLK,    //Region0 - Descriptor
    PDR_BLK,    //Region4 - Platform Data
    GBE_BLK,    //Region3 - GbE
    ME_BLK,     //Region2 - ME
    ME_OPR_BLK,
    BIOS_BLK,   //Region1 - Bios
    DER_BLK,    //Region5 - DeviceExpansion1
    //Programming guide definition
    REG7_BLK,
    REG8_BLK,   //Region8 - BMC, EC
    REG9_BLK,   //Region9 - DeviceExpansion2
    REGA_BLK,   //Region10 - IE
    REGB_BLK,   //Region11 - 10 GbE
    REGC_BLK,   //Region12 - Oprom
    REGD_BLK,
    PFR_BLK,    //Region14 - PFR region
    REGF_BLK,
    //Confilict with old definition
    BIOS_2ND_BLK,    //Region6 - 2nd BIOS, conflict with DER_BLK
    MAX_BLK
}ME_BLOCK_TYPE;

typedef enum
{
    MeLock,
    MeEnable,
    MeReset
}HMRFPO_COMMAND;

#pragma pack(1)
typedef struct
{
    UINT16  Header;
    UINT16  MacAddress[3];
}PF_MAC_ADDRESS_STRUCTURE;

typedef struct
{
    UINT8   FlashRegion;
    UINT16  Command[5];
}FLASH_REGIONS_DESCRIPTOR;

typedef struct
{
    UINT8       Command;
    EFI_STATUS  Status;
}AMI_SPS_COMMAND;
#pragma pack()

#define AMI_SPS_COMMAND_SIZE (OFFSET_OF(EFI_SMM_COMMUNICATE_HEADER, Data) + sizeof(AMI_SPS_COMMAND))

typedef enum
{
    Save10GbeMac,
    Restore10GbeMac
}BEHAVIOR_OF_10GBE_MAC;

typedef
VOID
(ACCESS_10GBE)(
    IN  VOID    *Source,
    IN  VOID    *Destination,
    IN  UINTN   Length,
    IN  BOOLEAN Restore );

EFI_STATUS
Process10GbeMac(
    IN  VOID    *Region10Gbe,
    IN  UINT8   Behavior
);

/****** DO NOT WRITE BELOW THIS LINE *******/
#ifdef __cplusplus
}
#endif
#endif
