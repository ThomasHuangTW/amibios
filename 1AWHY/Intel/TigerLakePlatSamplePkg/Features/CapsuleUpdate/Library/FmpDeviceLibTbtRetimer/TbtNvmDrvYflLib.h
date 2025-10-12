#pragma once
#include "TbtNvmDrvUtils.h"
// APTIOV_OVERRIDE_RC_START : Avoid Linux build error
#include <Protocol/PciIo.h>
// APTIOV_OVERRIDE_RC_END

/**
  A function to perform force power on YFL router
**/
TBT_STATUS
TbtNvmDrvYflForcePwrFunc(
  IN EFI_PCI_IO_PROTOCOL *PciIoProto,
  IN BOOLEAN             Enable 
  );
