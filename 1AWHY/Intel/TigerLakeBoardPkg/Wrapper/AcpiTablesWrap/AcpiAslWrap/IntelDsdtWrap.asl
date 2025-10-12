//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file IntelDsdtWrap.asl
    Add the asl files with some conditions into AMI DSDT.
*/

If(LNotEqual(CVFS,0)) {
  Include("Cvf.asl")
}

If(LEqual(VMDE,1)) {
  Name(VDSD, 1) // VMD _DSD Method - 1: Expose 0: Hide
  Include("Vmd.asl")
}