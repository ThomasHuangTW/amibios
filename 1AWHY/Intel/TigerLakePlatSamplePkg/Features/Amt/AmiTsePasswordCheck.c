//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

#include <Token.h>
#include <Efi.h>
#include "PwdLib.h"

VOID *SavePostScreen(UINTN *SizeOfX, UINTN *SizeOfY);
void SaveActiveBuffer(void **TempScreenBuffer);
void RestoreActiveBuffer(void **TempScreenBuffer);
VOID RestorePostScreen(VOID *UgaBlt, UINTN SizeOfX, UINTN SizeOfY);

#if OVERRIDE_TSEIDEPasswordCheck
/**
    Hook function for the IDE Password fuctionality based on
    the security token SETUP_IDE_SECURITY_SUPPORT

    @param VOID

    @retval VOID

**/
VOID TSEIDEPasswordCheck()
{
	VOID    *UgaBlt = NULL;
	UINTN   SizeOfX = 0;
	UINTN   SizeOfY = 0;
	VOID    *TempScreenBuffer = (VOID*)NULL;

	//
	// If PcdSkipHddPasswordPrompt is true, skip Hdd Password Prompt.
	//
    if (PcdGetBool (PcdSkipHddPasswordPrompt)) {
      return;
    }

#if defined SECURITY_SUPPORT && SECURITY_SUPPORT == 1
	UgaBlt = SavePostScreen(&SizeOfX, &SizeOfY);
	//Save the contents of Active buffer so password code can use it
	SaveActiveBuffer(&TempScreenBuffer);
	IDEPasswordCheck();
	//Restore the original active buffer contents
	RestoreActiveBuffer(&TempScreenBuffer);
	RestorePostScreen( UgaBlt, SizeOfX, SizeOfY);
#endif
}
#endif
