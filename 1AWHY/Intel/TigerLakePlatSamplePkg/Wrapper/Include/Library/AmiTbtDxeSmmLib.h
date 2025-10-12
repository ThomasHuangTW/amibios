//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/** @file AmiTbtDxeSmmLib.h
  Provide function to resource adjustment and update PCI_DEV_INFO after PCI Bus assigning resource.

**/

#include <Efi.h>
#include <Token.h>
#include <AmiLib.h>
#include <PciBus.h>
#include <AmiDxeLib.h>
#include <Library/TbtCommonLib.h>


#ifndef __AMITBTDXESMMLIB_H__
#define __AMITBTDXESMMLIB_H__

#ifdef __cplusplus
extern "C" {
#endif


VOID TbtDxeInvokeSmiHandler();

#ifdef __cplusplus
}
#endif

#endif