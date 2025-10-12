//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

DefinitionBlock (
        "OemNv.aml",
        "SSDT",
        1,
        "OemNv2",
        "OemNv2T",
        0x1000
        ) {       

//#define OPTIMUS_DSM_GUID 1
#define NBCI_DSM_GUID 1
#define NV_OP_SUPPORT 1

External(P8XH, MethodObj) 
#if defined(ASL_SGTPV_ASL_DEBUG) && (ASL_SGTPV_ASL_DEBUG ==1)
#define P8DB(arg0, arg1, arg2) P8XH (0, arg1) P8XH (1, arg0) sleep(arg2)
#else
#define P8DB(arg0, arg1, arg2)
#endif


External(ASL_PCI_SCOPE, DeviceObj)
External(ASL_PEG_SCOPE, DeviceObj)
External(ASL_DGPU_SCOPE, DeviceObj)
External(ASL_IGPU_SCOPE, DeviceObj)
External(ASL_DGPU_SCOPE._ADR, DeviceObj)
External(ASL_IGPU_SCOPE._DSM, MethodObj)
External(ASL_IGPU_SCOPE.DD02._DCS, MethodObj)
External(ASL_PCI_SCOPE.PGON, MethodObj)
External(ASL_PCI_SCOPE.PGOF, MethodObj)
External(ASL_PCI_SCOPE.SGPO, MethodObj)
External(ASL_DGPU_SCOPE._PS0, MethodObj)

External(\HRE0)
External(\HRG0)
External(\HRA0)
External(\HRE1)
External(\HRG1)
External(\HRA1)
External(\PWE0)
External(\PWG0)
External(\PWA0)
External(\SGGP)
External(\P1GP)
External(\HGMD)
External(\HGFL)
External(\SSMP)
External(\OSYS)
External(\XBAS)

#include <DscTpvNvs.asl>
#include <DscNv20PowerResource.asl>
#include <DscNv20dGPU.asl>     // Include DGPU device namespace
#include <DscNv20iGPU.asl>     // Include NVHG DSM calls

#include <DscNv20SmmKernelPanic.asl> // From the build folder of the OUTPUTREGISTER "NvSmmKernelPanicAsl" in NvSmmKernelPanic.sdl 

#if ASL_NV_GPS_SUPPORT == 1
#include <DscNv20GPS.asl>  // Include GPS support
#endif

#if ASL_NV_NVOP_SUPPORT == 1
#include <DscNv20PCF.asl>  // Include NVPCF support
#endif

} // end SSDT   
