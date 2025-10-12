//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************
/*
    == Readme ==
    For GPS support, SBIOS has to adjust below code to meet platform:
    * OEM/IBV should check "_customize" keyword for TO-DO *
    - \_ SB.PCI0.LPCB.EC.GPUP -> EC flag to release GPIO 12
*/
#define GPS_REVISION_ID        0x00000100               // Revision number
#define GPS_ERROR_SUCCESS      0x00000000               // Generic Success
#define GPS_ERROR_UNSPECIFIED  0x00000001               // Generic unspecified error code
#define GPS_ERROR_UNSUPPORTED  0x00000002               // Sub-Function not supported

#define GPS_FUNC_SUPPORT       0x00000000               // Bit list of supported functions
#define GPS_FUNC_GETCALLBACKS  0x00000013               // Get system requested callback
#define GPS_FUNC_PSHARESTATUS  0x00000020               // Get system requested Power Steering Setting
#define GPS_FUNC_PSHAREPARAMS  0x0000002A               // Get sensor information and capabilities

Scope (ASL_DGPU_SCOPE)
{

        Name(NLIM, Zero)                                // OEM_customize // System parameter limit update
                                                        // 0: No new limits
                                                        // 1: System requesting new limits (GPU Boost will call GPS_FUNC_PSHAREPARAMS)

        Name(PSLS, Zero)                                // OEM_customize // Power supply limit support
                                                        // 0: Basic AC/battery mode control only (default)
                                                        // 1: System uses both a GPIO and ACPI notification codes to set multiple GPU power limits (to support handling power supply overdraw events)
#if (defined(ASL_NV_NVOP_SUPPORT) && (ASL_NV_NVOP_SUPPORT == 1)) && (defined(ASL_NV_TGP_CONFIG_MODE2_SUPPORT) && (ASL_NV_TGP_CONFIG_MODE2_SUPPORT == 1))
        Name(PTGP, Zero)                                // OEM_customize // Platform customization to user opt-in configurable TGP mode support
                                                        // 0: Platform customization support is not available
                                                        // 1: Platform customization support is available
#endif
#if (defined(ASL_NV_NVOP_SUPPORT) && (ASL_NV_NVOP_SUPPORT == 1)) && (defined(ASL_NV_TGP_CONFIG_MODE2_SUPPORT) && (ASL_NV_TGP_CONFIG_MODE2_SUPPORT == 1))
        Name(TGPV, 10000)                               // OEM_customize // Platform customizable user opt-in configurable TGP offset value in MilliWatts. Ex. 10000 mW 
#endif
        Name(CTGP, Zero)                                // OEM_customize // Current GPU user opt-in configurable TGP mode status 
                                                        // 0: GPU user opt-in configurable TGP mode disabled
                                                        // 1: GPU user opt-in configurable TGP mode enabled                                                        
                                                        
#if (defined(ASL_NV_NVOP_SUPPORT) && (ASL_NV_NVOP_SUPPORT == 1)) && (defined(ASL_NV_TGP_CONFIG_MODE2_SUPPORT) && (ASL_NV_TGP_CONFIG_MODE2_SUPPORT == 1))
        Name(GPSP, Buffer(0x28) {})
#else
        Name(GPSP, Buffer(0x24) {})
#endif
        CreateDWordField(GPSP, 0, RETN)
        CreateDWordField(GPSP, 4, VRV1)
        CreateDWordField(GPSP, 8, TGPU)
        CreateDWordField(GPSP, 12, PDTS)
        CreateDWordField(GPSP, 16, SFAN)
        CreateDWordField(GPSP, 20, SKNT)
        CreateDWordField(GPSP, 24, CPUE)
        CreateDWordField(GPSP, 28, TMP1)
        CreateDWordField(GPSP, 32, TMP2)
#if (defined(ASL_NV_NVOP_SUPPORT) && (ASL_NV_NVOP_SUPPORT == 1)) && (defined(ASL_NV_TGP_CONFIG_MODE2_SUPPORT) && (ASL_NV_TGP_CONFIG_MODE2_SUPPORT == 1))
        CreateDWordField(GPSP, 36, PCGP)
#endif

//<AMI_PHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    GPS
//
// Description:  Called from _DSM -Device Specific Method for dGPU device.
//               Implement Ventura specific callback functions
//
// Input:
// Arg0:   UUID      Unique function identifier. 
//               Ventura DSM_GUID A3132D01-8CDA-49BA-A52E-BC9D46DF6B81
// Arg1:   Integer   Revision Level
// Arg2:   Integer   Function Index (0 = Return Supported Functions)
// Arg3:   Package   Parameters
//
// Output:
//  Sub-function 0 and unsupported function calls always returns a buffer. 
//  Other subfunctions may return a buffer or a package as defined in the function.
//  When a single DWord is returned the following values have special meaning,
//  controlled by reserved Bit31 as follows:
//      MXM_ERROR_SUCCESS 0x00000000 Success
//      MXM_ERROR_UNSPECIFIED 0x80000001 Generic unspecified error code
//      MXM_ERROR_UNSUPPORTED 0x80000002 FunctionCode or SubFunctionCode not
//          supported by this system
//-------------------------------------------------------------------------
//<AMI_PHDR_END>
    Method (GPS, 4, NotSerialized)
    {
        Store("------- NV GPS DSM --------", Debug)
        If (LNotEqual(Arg1, 0x0200))
        {
                Return(0x80000002)
        }

        P8DB(0xDD, Arg2, 1000)
        // (Arg2) Sub-Function
        Switch (ToInteger(Arg2))
        {

            case (GPS_FUNC_SUPPORT)
            {
              Store("GPS fun 0", Debug)
                return (Buffer (0x08)                        
                            ASL_GPS20_SUPPORT_FUNCTION
                        )
            }
            //
            // Function 19: GPS_FUNC_GETCALLBACKS, 
            //
	        case(GPS_FUNC_GETCALLBACKS)
    		{
                Store("GPS fun 19", Debug)
                CreateDWordField(Arg3, Zero, TEMP)
                If (LEqual(TEMP, Zero))                   // first call , sbios need set which event had callback.
                {
                    Return(0x4)
                }
                          
                If(LAnd(TEMP, 0x04))                  // bit 2 just for power state transition
                {                          
                    // IBV_customize: EC flag. Need to release GPIO12                 
                    // Below is a sample code, customer needs further port it by its board's design.
                    // Store(0x2 ,\_ SB.PCI0.LPCB.H_EC.GPUP) 
                    Return(0x04)
                }
    		}
	
            //
            // Function 32: GPS_FUNC_PSHARESTATUS, 
            //
	        case(GPS_FUNC_PSHARESTATUS)
    		{
                Store("GPS fun 32", Debug)

                Name(RET1, Zero)                          //Notify dGPU 0xC0 then driver will query this sub-function
                CreateBitField(Arg3, 2, SPBI)           //SMBPBI (SMBUS to GPU postbox registers) interface support (GPU side)

                If (NLIM)
                {
                    Or(RET1, 0x00000001, RET1)          // bit[0]=1: System requesting new limits
                }
                
                If (PSLS)
                {
                    Or(RET1, 0x00000002, RET1)          // bit[1]=1: System uses both a GPIO and ACPI notification codes to set multiple GPU power limits
                }

#if (defined(ASL_NV_NVOP_SUPPORT) && (ASL_NV_NVOP_SUPPORT == 1)) && (defined(ASL_NV_TGP_CONFIG_MODE2_SUPPORT) && (ASL_NV_TGP_CONFIG_MODE2_SUPPORT == 1))
                If (PTGP)
                {
                    Or(RET1, 0x00100000, RET1)          // bit[20]=1: Platform customization support is available
                }
#endif                
                If (CTGP)
                {
                    Or(RET1, 0x00400000, RET1)          // bit[22]=1: GPU user opt-in configurable TGP mode enabled.
                }

                Return(RET1)
    		}

            //
            // Function 42: GPS_FUNC_PSHAREPARAMS, Get Power Steering platform parameters
            //
	        case(GPS_FUNC_PSHAREPARAMS)
    		{
                Store("GPS fun 42", Debug)

                CreateField    (Arg3,  0, 4, PSH0)
                CreateBitField (Arg3,  8,    GPUT)
                Store(0x00010000, VRV1)
#if (defined(ASL_NV_NVOP_SUPPORT) && (ASL_NV_NVOP_SUPPORT == 1)) && (defined(ASL_NV_TGP_CONFIG_MODE2_SUPPORT) && (ASL_NV_TGP_CONFIG_MODE2_SUPPORT == 1))
                Store(TGPV, PCGP)                       // Platform customizable user opt-in configurable TGP offset value in MilliWatts
#endif
                Switch (ToInteger(PSH0))
                {
                    Case(0)
                    {
                        Return(GPSP)
                    }
                    Case(1)
                    {
                        Store(0x00000100, RETN)
                        Or(RETN, ToInteger(PSH0), RETN)
#if (defined(ASL_NV_NVOP_SUPPORT) && (ASL_NV_NVOP_SUPPORT == 1)) && (defined(ASL_NV_TGP_CONFIG_MODE2_SUPPORT) && (ASL_NV_TGP_CONFIG_MODE2_SUPPORT == 1))
                        If (PTGP)
                        {
                            Or(RETN, 0x00008000, RETN)  // [15] Platform customizable user opt-in configurable TGP offset status bit
                        }
#endif                        
                        Return(GPSP)
                    }
                    Case(2)
                    {
                        Store(0x102, RETN)              // [3:0]=2:Request system to provide current system requested limits.  [8] to limit GPU target temperature
                        Store(0x00000000, TGPU)         // OEM_customize // The GPU Target Temperature must in range of "Product Specification". Set 'Zero' if no specific limit
#if (defined(ASL_NV_NVOP_SUPPORT) && (ASL_NV_NVOP_SUPPORT == 1)) && (defined(ASL_NV_TGP_CONFIG_MODE2_SUPPORT) && (ASL_NV_TGP_CONFIG_MODE2_SUPPORT == 1))                        
                        If (PTGP)
                        {
                            Or(RETN, 0x00008000, RETN)  // [15] Platform customizable user opt-in configurable TGP offset status bit
                        }
#endif                         
                        Return(GPSP)
                    }
                }                  
                   Return (0x80000002)                
    		}
        } // end of switch

        Return(0x80000002)
    } // end GPS


} // end DGPU_SCOPE scope
