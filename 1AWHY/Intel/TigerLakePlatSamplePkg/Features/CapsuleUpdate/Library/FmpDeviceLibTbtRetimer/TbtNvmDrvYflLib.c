#include <Library/UefiBootServicesTableLib.h>
#include "TbtNvmDrvYflLib.h"


#define FORCE_PWR_REG_OFFSET 0xFC
#define FORCE_PWR_REG_BIT_INDEX 1
#define FW_READY_REG_OFFSET 0xC8
#define FW_READY_REG_BIT_INDEX 31

#define TOTAL_WAIT_FOR_PWR_ON_MS 10000

/**
  A function to perform force power on YFL router
  Operation:
    Read modify write PCI CFG space, byte offset - 0xfc[1] = 1
    Wait for PCI CFG space, byte offset - 0xC8[31] to be set.
**/
TBT_STATUS
TbtNvmDrvYflForcePwrFunc(
  IN EFI_PCI_IO_PROTOCOL   *PciIoProto,
  IN BOOLEAN               Enable
  )
{
  UINT32 reg;
  EFI_STATUS status;
  UINT32 i;
#ifdef DEBUG_MODE
  // Force power
  if (Enable)
  {
    DEBUG((DEBUG_INFO,"Performing force power on TBT Controller\n"));
  }
  else
  {
    DEBUG((DEBUG_INFO,"Disabling force power on TBT Controller\n"));
  }
#endif
  status = PciIoProto->Pci.Read(PciIoProto, EfiPciIoWidthUint32, FORCE_PWR_REG_OFFSET, 1, &reg);
  if (EFI_ERROR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvYflForcePwrFunc: Couldn't read from PCIe register - 0x%x, status - %r\n", FORCE_PWR_REG_OFFSET, status));
    return TBT_STATUS_NON_RECOVERABLE_ERROR;
  }
  if (Enable) {
    reg = reg | BIT(FORCE_PWR_REG_BIT_INDEX);
  }
  else {
    reg = reg & ~BIT(FORCE_PWR_REG_BIT_INDEX);
  }
  status = PciIoProto->Pci.Write(PciIoProto, EfiPciIoWidthUint32, FORCE_PWR_REG_OFFSET, 1, &reg);
  if (EFI_ERROR(status)) {
    DEBUG((DEBUG_INFO,"TbtNvmDrvYflForcePwrFunc: Couldn't write to PCIe register - 0x%x, status - %r\n", FORCE_PWR_REG_OFFSET, status));
    return status;
  }

  // In case the operation is disable, no need to verify FW is ready.
  if (!Enable) {
    return TBT_STATUS_SUCCESS;
  }

  // Wait for FW is ready
  for (i = 0; i < TOTAL_WAIT_FOR_PWR_ON_MS; i++) {
    status = PciIoProto->Pci.Read(PciIoProto, EfiPciIoWidthUint32, FW_READY_REG_OFFSET, 1, &reg);
    if (EFI_ERROR(status)) {
      continue;
    }
    reg = reg & MASK(FW_READY_REG_BIT_INDEX, FW_READY_REG_BIT_INDEX);
    if (reg != 0) {
#ifdef DEBUG_MODE
      DEBUG((DEBUG_INFO,"FW of TBT controller is ready.\n"));
#endif
      return TBT_STATUS_SUCCESS;
    }
#ifdef DEBUG_MODE
    DEBUG((DEBUG_INFO,"FW of TBT controller is not yet ready.\n"));
#endif
    gBS->Stall(1000);   // Wait 1ms
  }
  DEBUG((DEBUG_INFO,"TbtNvmDrvYflForcePwrFunc: Waiting too much on power on. Exiting...\n"));
  return TBT_STATUS_NON_RECOVERABLE_ERROR;

}