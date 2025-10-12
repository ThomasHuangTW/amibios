//*************************************************************************
//*************************************************************************
//**                                                                     **
//**        (C)Copyright 1985-2019, American Megatrends, Inc.            **
//**                                                                     **
//**                       All Rights Reserved.                          **
//**                                                                     **
//**      5555 Oakbrook Parkway, Suite 200, Norcross, GA 30093           **
//**                                                                     **
//**                       Phone: (770)-246-8600                         **
//**                                                                     **
//*************************************************************************
//*************************************************************************

/** @file MultipleVBiosVbtLib.h
    This header file define multiple VBIOS and VBT library
    functions and the necessary structures

*/
#ifndef  __MULTIPLE_VBIOS_VBT_LIB_H__   //To Avoid this header get compiled twice
#define  __MULTIPLE_VBIOS_VBT_LIB_H__

EFI_STATUS
UpdatePcdIntelVBiosVbtFileGuid (
  IN EFI_GUID   VbiosFileGuid,
  IN EFI_GUID   VbtFileGuid
);

#endif // __MULTIPLE_VBIOS_VBT_LIB_H__

//*************************************************************************
//*************************************************************************
//**                                                                     **
//**        (C)Copyright 1985-2019, American Megatrends, Inc.            **
//**                                                                     **
//**                       All Rights Reserved.                          **
//**                                                                     **
//**      5555 Oakbrook Parkway, Suite 200, Norcross, GA 30093           **
//**                                                                     **
//**                       Phone: (770)-246-8600                         **
//**                                                                     **
//*************************************************************************
//*************************************************************************
