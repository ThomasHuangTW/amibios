//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

DefinitionBlock (
        "OemAti.aml",
        "SSDT",
        1,
        "OemAti",
        "DscAtiBD",
        0x1000
        ){       

External(P8XH, MethodObj) 
#if defined(ASL_SGTPV_ASL_DEBUG) && (ASL_SGTPV_ASL_DEBUG ==1)
#define P8DB(arg0, arg1, arg2) P8XH (0, arg1) P8XH (1, arg0) sleep(arg2)
#else
#define P8DB(arg0, arg1, arg2) 
#endif

External(ASL_PCI_SCOPE, DeviceObj)
External(ASL_PEG_SCOPE, DeviceObj)
External(ASL_DGPU_SCOPE, DeviceObj)
External(ASL_DGPU_BRIDGE_SCOPE, DeviceObj)
External(ASL_IGPU_SCOPE, DeviceObj)
External(ASL_DGPU_BRIDGE_SCOPE._ADR, DeviceObj)
External(ASL_PCI_SCOPE.PGON, MethodObj)
External(ASL_PCI_SCOPE.PGOF, MethodObj)
External(ASL_PCI_SCOPE.SGPO, MethodObj)

#define NV_OP_SUPPORT 0

#include <DscTpvNvs.asl>
#include <DscAtiPowerResource.asl>
#include <DscAtidGPU.asl>
#include <DscAtiGPU.asl>
#include <DscAtiGDmisc.asl>

} // end SSDT       

