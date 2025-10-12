//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

#include "SpsRecoverySmm.h"

SPS_SMM_HMRFPO_PROTOCOL       *gSpsSmmHmrfpo = NULL;

/**
  Install gSpsSmmHmrfpo.

  @param[in] Protocol   Points to the protocol's unique identifier.
  @param[in] Interface  Points to the interface instance.
  @param[in] Handle     The handle on which the interface was installed.

  @retval EFI_SUCCESS   Notification runs successfully.
**/
EFI_STATUS
EFIAPI
LocateSmmHmrfpoNotify(
    IN  CONST EFI_GUID  *Protocol,
    IN  VOID            *Interface,
    IN  EFI_HANDLE      Handle
)
{
    EFI_STATUS  Status;

    Status = gSmst->SmmLocateProtocol(
                        &gSpsSmmHmrfpoProtocolGuid,
                        NULL,
                        (VOID **)&gSpsSmmHmrfpo );
    DEBUG((EFI_D_INFO, "LocateSmmHmrfpoNotify locate gSpsSmmHmrfpo protocol: %r\n", Status));

    return EFI_SUCCESS;
}

/**
    Main AmiSpsSmmHmrfpoHandler function.

    @param DispatchHandle The unique handle assigned to this handler by SmiHandlerRegister()
    @param Context Points to an optional handler context which was specified when the handler was registered
    @param CommBuffer A pointer to memory will be conveyed from a non-SMM environment into an SMM environment
    @param CommBufferSize The size of the CommBuffer

    @return EFI_STATUS

**/
EFI_STATUS
EFIAPI
AmiSpsSmmHmrfpoHandler(
    IN      EFI_HANDLE  DispatchHandle,
    IN      CONST VOID  *Context        OPTIONAL,
    IN  OUT VOID        *CommBuffer     OPTIONAL,
    IN  OUT UINTN       *CommBufferSize OPTIONAL
)
{
    AMI_SPS_COMMAND   *AmiSpsCommand;
    EFI_STATUS      Status;

    DEBUG((EFI_D_INFO, "AmiSpsSmmHmrfpoHandler\n"));

    if( gSpsSmmHmrfpo == NULL )
        return EFI_SUCCESS;

    if( CommBuffer == NULL )
        return EFI_SUCCESS;

    AmiSpsCommand = (AMI_SPS_COMMAND*)CommBuffer;

    Status = AmiValidateMemoryBuffer(
                (VOID*)AmiSpsCommand,
                sizeof(AMI_SPS_COMMAND) );
    if( EFI_ERROR(Status) )
        return EFI_SUCCESS;

    DEBUG((EFI_D_INFO, "AmiSpsCommand->Command:%x\n", AmiSpsCommand->Command));

    switch(AmiSpsCommand->Command)
    {
        case 0://Lock
            AmiSpsCommand->Status = gSpsSmmHmrfpo->Lock();
        break;

        case 1: //Enable
            AmiSpsCommand->Status = gSpsSmmHmrfpo->Enable();
        break;

        case 2: //Reset
            AmiSpsCommand->Status = gSpsSmmHmrfpo->MeReset();
        break;
    }

    return EFI_SUCCESS;
}

/**
   This hook is Module SMM driver entry.
   
   @param ImageHandle The handle associated with this image being loaded into memory
   @param SystemTable Pointer to the system table
   
   @return EFI_STATUS
**/

EFI_STATUS
EFIAPI
SpsRecoverySmmEntry(
    IN  EFI_HANDLE          ImageHandle,
    IN  EFI_SYSTEM_TABLE    *SystemTable
)
{
    EFI_STATUS  Status;
    EFI_HANDLE  Handle;

    //Locate SpsHmrfpoProtocol
    Status = gSmst->SmmLocateProtocol(
                        &gSpsSmmHmrfpoProtocolGuid,
                        NULL,
                        (VOID **)&gSpsSmmHmrfpo );
    if( EFI_ERROR(Status) )
    {
        VOID    *SpsSmmHmrfpoReg;

        DEBUG((EFI_D_INFO, "SpsRecoverySmmEntry can't locate SmmHmrfpo protocol\n"));

        SpsSmmHmrfpoReg = NULL;
        Status = gSmst->SmmRegisterProtocolNotify(
                            &gSpsSmmHmrfpoProtocolGuid,
                            LocateSmmHmrfpoNotify,
                            &SpsSmmHmrfpoReg );
        DEBUG((EFI_D_INFO, "Register callback for locating SmmHmrfpo protocol: %r\n", Status));
    }

    //Register smm handler for SmmHmrfpo
    Handle = NULL;
    Status = gSmst->SmiHandlerRegister(
                        AmiSpsSmmHmrfpoHandler,
                        &gSpsSmmHmrfpoProtocolGuid,
                        &Handle );

    return EFI_SUCCESS;
}
