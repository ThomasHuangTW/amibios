//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************
#ifndef _TPV_S3SAVE_H_
#define _TPV_S3SAVE_H_
#include <Protocol/BootScriptSave.h>
#include <Nb.h>
#include <Library/AmiChipsetIoLib.h>

// Function Prototype(s)
VOID 
EFIAPI
SgTpvAcpiS3Save (
  IN EFI_EVENT        Event,
  IN VOID             *Context
);

#endif

