//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************
/** @file SpsRecoveryLib.c
**/
//----------------------------------------------------------------------------
// Includes
// Statements that include other files
#include <Protocol/SpsRecoveryLib.h>

//----------------------------------------------------------------------------
// Function Externs
extern volatile UINT8   *gSpiBase;
VOID InitializeSpiBase( VOID );

//----------------------------------------------------------------------------
// Local prototypes

//----------------------------------------------------------------------------
// Local Variables
#define FLASH_VALID_SIGNATURE               0x0FF0A55A

//BIOS Flash Program Registers
#define S_SPI_MEM_FREGX                     4                             ///< Size of Flash Region register
#define B_SPI_MEM_FREGX_LIMIT_MASK          0x7FFF0000                    ///< Flash Region Limit [30:16] represents [26:12], [11:0] are assumed to be FFFh
#define N_SPI_MEM_FREGX_LIMIT               16                            ///< Region limit bit position
#define N_SPI_MEM_FREGX_LIMIT_REPR          12                            ///< Region limit bit represents position
#define B_SPI_MEM_FREGX_BASE_MASK           0x00007FFF                    ///< Flash Region Base, [14:0] represents [26:12]
#define N_SPI_MEM_FREGX_BASE                0                             ///< Region base bit position
#define N_SPI_MEM_FREGX_BASE_REPR           12                            ///< Region base bit represents position
#define R_SPI_MEM_FDOC                      0xB4                          ///< Flash Descriptor Observability Control Register(32 bits)
#define V_SPI_MEM_FDOC_FDSS_FSDM            0x0000                        ///< Flash Signature and Descriptor Map
#define V_SPI_MEM_FDOC_FDSS_COMP            0x1000                        ///< Component
#define V_SPI_MEM_FDOC_FDSS_REGN            0x2000                        ///< Region
#define R_SPI_MEM_FDOD                      0xB8                          ///< Flash Descriptor Observability Data Register(32 bits)
#define B_SPI_FLASH_FDBAR_NC                0x00000300                    ///< Number Of Components
#define N_SPI_FLASH_FDBAR_NC                8                             ///< Number Of Components
#define B_SPI_FLASH_FLCOMP_COMP0_MASK       0x0F                          ///< Flash Component 0 Size MASK
#define B_SPI_FLASH_FLCOMP_COMP1_MASK       0xF0                          ///< Flash Component 1 Size MASK
#define N_SPI_FLASH_FLCOMP_COMP1            4                             ///< Flash Component 1 Size bit position

//----------------------------------------------------------------------------
// Function Definitions

/**
    Mapping AMI defined region type to EDS defined

    @param AmiRegDef

    @retval UINT8
**/
UINT8
RegionMapping(
    IN  UINT8   AmiRegDef
)
{
    UINT8 EdsRegion;

    switch( AmiRegDef )
    {
        //Mapping old definition to region number
        case 1: //PDR_BLK
            EdsRegion = 4;
        break;

        case 2: //GBE_BLK
            EdsRegion = 3;
        break;

        case 3: //ME_BLK
            EdsRegion = 2;
        break;

        case 5: //BIOS_BLK
            EdsRegion = 1;
        break;

        case 6: //DER_BLK
            EdsRegion = 5;
        break;
            
        case 16: //BIOS_2ND_BLK
            EdsRegion = 6;
        break;

        default:
            EdsRegion = AmiRegDef;
        break;
    }

    return EdsRegion;
}

/**
    Get size of flash part by Component Density

    @param UINT8  ComponentDen

    @retval UINT32
**/
UINT32
ComponentDensity(
    IN  UINT8  ComponentDen
)
{
    switch( ComponentDen )
    {
        case 0x00:
            return 0x80000; //512K
        case 0x01:
            return 0x100000; //1M
        case 0x02:
            return 0x200000; //2M
        case 0x03:
            return 0x400000; //4M
        case 0x04:
            return 0x800000; //8M
        case 0x05:
            return 0x1000000; //16M
        case 0x06:
            return 0x2000000; //32M
        case 0x07:
            return 0x4000000; //64M
        default:
            return 0;
    }

    return 0;
}

/**
    Get capacity of flash part by FDOC register

    @param VOID

    @retval UINT32
**/
UINT32
GetFlashCapacity(
    IN  VOID
)
{
    volatile UINT32 *Fdoc;
    volatile UINT32 *Fdod;
    UINT32          TotalDensity = 0;
    UINT16          NumberOfComponents;
    UINT32          Flcomp;
    UINT8           CompDensity;

    InitializeSpiBase();

    Fdoc = (UINT32*)(gSpiBase + R_SPI_MEM_FDOC);
    Fdod = (UINT32*)(gSpiBase + R_SPI_MEM_FDOD);

    // Signature section 0x0000 + offset 0x0 which points to Descriptor offset 0x10
    *Fdoc = V_SPI_MEM_FDOC_FDSS_FSDM;
    if( *Fdod != FLASH_VALID_SIGNATURE )
        return 0;

    // Signature section 0x0000 + offset 0x4 which points to Descriptor offset 0x14
    *Fdoc = 0x04;
    NumberOfComponents = ((*Fdod) & B_SPI_FLASH_FDBAR_NC) >> N_SPI_FLASH_FDBAR_NC;

    // Component section 0x1000 + offset 0x0 which points to Descriptor offset 0x30
    *Fdoc = V_SPI_MEM_FDOC_FDSS_COMP;
    Flcomp = *Fdod;

    //Calculate Component Density 0
    CompDensity = (UINT8)(Flcomp & B_SPI_FLASH_FLCOMP_COMP0_MASK);
    TotalDensity += ComponentDensity( CompDensity );

    //Platform has two Components if the Density is 0x01
    if( NumberOfComponents == 0x01 )
    {
        CompDensity = (UINT8)((Flcomp & B_SPI_FLASH_FLCOMP_COMP1_MASK) >> N_SPI_FLASH_FLCOMP_COMP1);
        TotalDensity += ComponentDensity( CompDensity );
    }
    
    return TotalDensity;
}

/**
    Get offset and length of region by FDOC and FDOD register.

    @param Region
    @param Offset
    @param Length

    @retval EFI_STATUS
**/
EFI_STATUS
GetRegionOffset(
    UINT8   Region,
    UINT32  *Offset,
    UINT32  *Length
)
{
    volatile UINT32 *Fdoc;
    volatile UINT32 *Fdod;
    UINT8           EdsRegion;
    UINT32          Flreg;
    UINT32          RegBase;
    UINT32          RegLimit;
    UINT32          RegLength;

    InitializeSpiBase();

    Fdoc = (UINT32*)(gSpiBase + R_SPI_MEM_FDOC); 
    Fdod = (UINT32*)(gSpiBase + R_SPI_MEM_FDOD);

    // Signature section 0x0000 + offset 0x0 which points to Descriptor offset 0x10
    *Fdoc = V_SPI_MEM_FDOC_FDSS_FSDM;
    if( *Fdod != FLASH_VALID_SIGNATURE )
        return EFI_UNSUPPORTED;

    EdsRegion = RegionMapping( Region );

    // Signature section 0x2000 which points to Flash Descriptor
    if( EdsRegion != 0xFF )
        *Fdoc = (V_SPI_MEM_FDOC_FDSS_REGN + (EdsRegion * S_SPI_MEM_FREGX));
    else
        return EFI_UNSUPPORTED;

    Flreg = *Fdod;

    //If the region is unused
    if( Flreg == 0x00007FFF )
        return EFI_UNSUPPORTED;
    
    //Calculate region base and region limit, please refer the SPI program guide for more detail.
    RegBase = (Flreg & B_SPI_MEM_FREGX_BASE_MASK) << N_SPI_MEM_FREGX_BASE_REPR;
    RegLimit = (((Flreg & B_SPI_MEM_FREGX_LIMIT_MASK) >> N_SPI_MEM_FREGX_LIMIT) + 1) << N_SPI_MEM_FREGX_LIMIT_REPR;
    RegLength = RegLimit - RegBase;

    *Offset = RegBase;
    *Length = RegLength;

    return EFI_SUCCESS;
}
