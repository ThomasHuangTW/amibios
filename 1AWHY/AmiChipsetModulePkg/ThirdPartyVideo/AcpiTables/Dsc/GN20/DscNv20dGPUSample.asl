//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************
External(NVHA)

// OEM should be to follow the below defines to support HPD notification.
// Example:
// HDMI or DP HotPlug evnet GPIO pin
//   1. Connect to PCH
//     GPI event number: _L61
//     "NV_HPD_EVENT_NUMBER" Token : _L61
//     "NV_HPD_EVENT_PATH" Token : \_GPE
//
//   2. Connect to EC
//     Q event number: Q21
//     "NV_HPD_EVENT_NUMBER" Token : Q21
//     "NV_HPD_EVENT_PATH" Token : \_SB.PC00.LPCB.H_EC
//
// DGPU device path: \_SB.PC00.PEG0.PEGP
//     "DGPU_SCOPE" Token : \_SB.PC00.PEG0.PEGP

#if ASL_NV_HPD_EVENT_SUPPORT == 1 
Scope (ASL_NV_HPD_EVENT_PATH)
    {
         Method (ASL_NV_HPD_EVENT_NUMBER, 0, NotSerialized)  // _Lxx: Level-Triggered GPE
            {
                Notify (ASL_DGPU_SCOPE, 0x81) // Information Change
            }
    }
#endif
       
Scope(ASL_DGPU_SCOPE)
{       
//<AMI_SHDR_START>
//------------------------------------------------------------------------
//
// Procedure: PCI2   
//
// Description: For save/store PCIE NV PCI register from 0 to 256 byte by Dword access while do _ON & OFF
//
//-------------------------------------------------------------------------
//<AMI_SHDR_END>

    OperationRegion(PCIM, SystemMemory, Add(\XBAS,ShiftLeft(ASL_PEG_SCOPE.PRBN,20)), 0x0500)
    Field(PCIM, DWordAcc, NoLock, Preserve)
    {
        Offset(0x4),
        CMDR,   8,
        VGAR,   2000,
        Offset (0x48B),
            ,   1,
        NHDA,   1
    }
    Name(VGAB, Buffer(0xFA)
    {
	0x00
    })
    
//<AMI_SHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    NVHM
//
// Description:  Nvidia NVHG (dGPU) OperationRegion
//               OpRegion address (NVHA)is defined in IDG Nvs OpRegion
//
//-------------------------------------------------------------------------
//<AMI_SHDR_END>    
    OperationRegion(NVHM,SystemMemory, NVHA, 0x30400)
    Field(NVHM, DWordAcc, NoLock, Preserve)
    {
        // OpRegion Header

        NVSG,   0x80,  // (000h) Signature-"NVSG".
        NVSZ,   0x20,  // (010h) OpRegion Size in KB.
        NVVR,   0x20,  // (014h) OpRegion Version.

        // NVHG data

        NVHO,   0x20,   // (018h)NVHM opregion address
        RVBS,   0x20,   // (01Ch)NVIDIA VBIOS image size
                        // (020h)for _ROM 
        RBF1,   0x40000, // 0x8000 bytes in bits
        RBF2,   0x40000, // 0x8000 bytes in bits
        RBF3,   0x40000, // 0x8000 bytes in bits
        RBF4,   0x40000, // 0x8000 bytes in bits
        RBF5,   0x40000, // 0x8000 bytes in bits
        RBF6,   0x40000, // 0x8000 bytes in bits
        MXML,   0x20,    // Mxm3 buffer length
#if MXM30_SUPPORT
        MXM3,   MXM_ROM_MAX_SIZE_bits // MXM 3.0 Data buffer
#else
        MXM3,   0x640 // MXM 3.0 Data buffer
#endif

    }

    Name(OMPR, 2)   // Optimus Power-Control ENABLE
                    // 2: The platform should not power down the GPU subsystem 
                    //    in the _PS3 method (Default)
                    // 3: The platform should power down the GPU subsystem
                    //    at the end of the _PS3 ACPI method

    Name(DGPS, Zero)// Power State. dummy control field. Can be a GPIO in EC or PCH
    Name(DPST, One)
    Name(NCSM, Zero)         // Combination Sequence Mask
    Name(NCIN, Zero)         // Number of combination index
    Name(GPRF, Zero)
    
    Method(_DOD,0)
    {
      Return (Package (0x01)
      {
        0x8000A410
      }) 
    }
//
//Device for eDP
//
Device(EDP1)
{
  Method (_ADR, 0, Serialized)  // _ADR: Address
  {
    Return (0x8000A410)
  }
  
  Method(_DCS,0)
  {
    Return (ASL_IGPU_SCOPE.DD02._DCS ())
  }

  Method (_DSS, 1, NotSerialized)  // _DSS: Device Set State
  {
  }
  Method(_BCL,0)
  {
    ASL_DGPU_LCD_BCL_METHOD
  }

  //
  // Set the Brightness Level.
  //
  Method (_BCM,1)
  {
    //
    // Set the requested level if it is between 0 and 100%.
    //
    // It is by OEM board to port it, below sample code is for Intel IGFX
        
    //If(LAnd(LGreaterEqual(Arg0,0),LLessEqual(Arg0,100)))
    //{
    //  \_SB.PCI0.GFX0.AINT(1, Arg0)
    //  Store(Arg0,BRTL)  // Store Brightness Level.
    //}
  }
}
//<AMI_PHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    SGST
//
// Description:  
//
//-------------------------------------------------------------------------
//<AMI_PHDR_END>
  Method(SGST,0,Serialized)
  {
      //
      // Check SGMode and dGPU Present Detect GPIO for SG system
      //
      If(And(HGMD,0x0F))
      {
        If(LNotEqual(SGGP,0x01))
        {
           Return(0x0F)
        }
        Return(0x00)
      }
      //
      // For non-SG system check for valid Vendor Id
      //
      If(LNotEqual(ASL_DGPU_SCOPE.VEID,0xFFFF))
      {
          Return(0x0F)
      }
      Return(0x00)      
  }

//<AMI_PHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    _PSC
//
// Description:  Curent dGPU power state, 0-D0, 3-D3, etc.
//
//-------------------------------------------------------------------------
//<AMI_PHDR_END>

//<AMI_PHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    _PS0
//
// Description:  dGPU power ON control method
//
//-------------------------------------------------------------------------
//<AMI_PHDR_END>

    Method(_PS0, 0, NotSerialized)
    {
        If(LNotEqual(DGPS, Zero))
        {
            _ON()   // with Optimus w/a
            Store(Zero, DGPS)
        }
    }

//<AMI_PHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    _PS3
//
// Description:  dGPU power OFF control method
//
//-------------------------------------------------------------------------
//<AMI_PHDR_END>

    Method(_PS3, 0, NotSerialized)
    {
        If(LEqual(OMPR, 0x3)) 
        {
            If(LEqual(DGPS, Zero))
            {
                _OFF()   // w Optimus w/a
                Store(One, DGPS)
            }
            Store(0x2, OMPR) // Reset NV GPU power down flag
        }
    }

//<AMI_PHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    _ROM
//
// Description:  Video ROM data buffer
//
// Input:
//          Arg0:   Integer     Offset of the graphics device ROM data
//          Arg1:   Integer     Size of the buffer to fill in (up to 4K)
//
//  Output:
//          Buffer      Buffer of requested video ROM bytes
//-------------------------------------------------------------------------
//<AMI_PHDR_END> 
    Method(_ROM,2)
    {

        Store (Arg0, Local0)
        Store (Arg1, Local1)

    P8DB(0x44, Local1, 100)

  
        If (LGreater (Local1, 0x1000))
        {
                Store (0x1000, Local1)
        }
        If (LGreater (Local0, 0x30000))
        {
                Return(Buffer(Local1){0})
        }

        
        Multiply (Local1, 0x08, Local3)
        Name (ROM1, Buffer (0x8000) {0})
        Name (ROM2, Buffer (Local1) {0})

		If(LLess(Local0, 0x8000)){
            Store(RBF1, ROM1)
		}
		ElseIf(LLess(Local0, 0x10000)){
            Subtract(Local0,0x8000,Local0)
            Store(RBF2, ROM1)
		}
		ElseIf(LLess(Local0, 0x18000)){
            Subtract(Local0,0x10000,Local0)
			Store(RBF3, ROM1)
		}
		ElseIf(LLess(Local0, 0x20000)){
            Subtract(Local0,0x18000,Local0)
			Store(RBF4, ROM1)
        }
        ElseIf(LLess(Local0, 0x28000)){
            Subtract(Local0,0x20000,Local0)
            Store(RBF5, ROM1)
        }
        ElseIf(LLess(Local0, 0x30000)){
            Subtract(Local0,0x28000,Local0)
            Store(RBF6, ROM1)
        }  
   
        Multiply (Local0, 0x08, Local2)
        CreateField (ROM1, Local2, Local3, TMPB)
        Store (TMPB, ROM2)
        Return (ROM2)
    }

//<AMI_PHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    _DSM Device Specific Method for dGPU device 
//
// Description:  Implement Mxm and SG specific callback functions
//
// Input:
// Arg0:   UUID      Unique function identifier. 
//                         MXM dGPU GUID :9D95A0A0-0060-4D48-B34D-7E5FEA129FD4
//                          NBCI    GUID :D4A50B75-65C7-46F7-BfB7-41514CEA0244
//                          Ventura GUID :95DB88FD-940A-4253-A446-70CE0504AEDF
//                      Optimus DSM_GUID :A486D8F8-0BDA-471B-A72B-6042A6B5BEE0
//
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
    Method(_DSM,4,SERIALIZED)
    {
        CreateByteField (Arg0, 3, GUID)
        P8DB(0xDD, GUID, 1000)
            If(LEqual(Arg0, ToUUID("D4A50B75-65C7-46F7-BfB7-41514CEA0244")))
            {
                Return( NBCI(Arg0, Arg1, Arg2, Arg3) )
            }                    
            ElseIf(LEqual(Arg0, ToUUID("A486D8F8-0BDA-471B-A72B-6042A6B5BEE0")))
            {
                Return( NVOP(Arg0, Arg1, Arg2, Arg3) )            
            }

#if ASL_NV_GPS_SUPPORT == 1
            ElseIf(LEqual(Arg0, ToUUID("A3132D01-8CDA-49BA-A52E-BC9D46DF6B81")))
            {
                Return( ASL_DGPU_SCOPE.GPS(Arg0, Arg1, Arg2, Arg3) )
            }
#endif
#if ASL_NV20_GC6_SUPPORT == 1 
            ElseIf(LEqual(Arg0, ToUUID("CBECA351-067B-4924-9CBD-B46B00B86F34")))
            {
                Return( ASL_DGPU_SCOPE.NVJT(Arg0, Arg1, Arg2, Arg3) )
            }
#endif
            Else
            {
                Return (0x80000002)
            }
    }        
        // NVIDIA NBCI related start
        Name(OPVK, Buffer()       
        ASL_NV_DSC_dGPU_NBCI_VK_KEY2        
        )
        Name (OPDR, Buffer ()
        ASL_NV_DSC_dGPU_NBCI_DR_KEY2       
        )
        
        Method(NBCI, 4, Serialized)
        {
            If(LNotEqual(Arg1, 0x0102))
            {
                Return(0x80000002)
            }
            If(LEqual(Arg2, Zero))              // NBCI_FUNC_SUPPORT
            {
                Return(Buffer(0x04)
                ASL_NBCI20_SUPPORT_FUNCTION                     
                )
            }
            If(LEqual(Arg2, One))               // NBCI_FUNC_PLATCAPS
            {
                Name(TEMP, Buffer(0x04)
                {
                    0x00, 0x00, 0x00, 0x00
                })
                CreateDWordField(TEMP, Zero, STS0)
                Or(STS0, Zero, STS0)
                Return(TEMP)
            }
            If(LEqual(Arg2, 0x10))              // NBCI_FUNC_GETOBJBYTYE
            {
                CreateWordField(Arg3, 0x02, USRG)
                If(LEqual(USRG, 0x564B))        // Check VK object
                {
                    Return(OPVK)
                }
                If(LEqual(USRG, 0x4452))        // Check DR object
                {
                    Return(OPDR)
                }
            }                   
            If(LEqual(Arg2, 0x14))              // NBCI_FUNC_GETBACKLIGHT
            {
                Return (Package (0x20)
                  ASL_NV_dGPU_NBCI_GETBACKLIGHT2
                )
            }
            
        }
        // NVIDIA NBCI related end                
//#ifdef OPTIMUS_DSM_GUID
        Method(NVOP, 4, Serialized)
        {
            Store("------- NV OPTIMUS DSM --------", Debug)
            // Only Interface Revision 0x0100 is supported
            If (LNotEqual(Arg1, 0x100))
            {
                Return(0x80000001)
            }
            Switch (ToInteger(Arg2))
            {
                case (0x00)     // Optimus function support
                {
                    Return(Buffer(0x04)
                    {
                        0x01, 0x00, 0x00, 0x0C              // sub-func: 0,26,27 supported
                    })
                }
                case(0x1A)      // Flags that affect Optimus behavior
                {
                    CreateField(Arg3, 0, 1, FLCH)
                    CreateField(Arg3, 1, 1, DVSR)              // Modify Optimus DSM 0x1A for GC6 TDR support. 
                    CreateField(Arg3, 2, 1, DVSC)              // Modify Optimus DSM 0x1A for GC6 TDR support. 
                    CreateField(Arg3, 0x18, 2, OPCE) 

                    If(And(ToInteger(FLCH), LNotEqual(ToInteger(OPCE), OMPR)))
                    {
                        Store(OPCE, OMPR)                   // Optimus Power Control Enable - From DD
                    }
                    Store(Buffer(4) {0, 0, 0, 0}, Local0)
                    CreateField(Local0,0,1,OPEN)
                    CreateField(Local0,3,2,CGCS)
                    CreateField(Local0,6,1,SHPC)            // Shared discrete GPU Hot-Plug Capabilities
                    CreateField(Local0,8,1,SNSR)            // Modify Optimus DSM 0x1A for GC6 TDR support. 
                    CreateField(Local0,0x18,3,DGPC)
                    CreateField(Local0,0x1B,2,OHAC)
                    Store(One, OPEN)                        // Optimus Enabled
                    Store(One, SHPC)                        // Set '1' indicates there are discrete GPU Display Hot-Plug signals co-connected to the platform
                    Store(One, DGPC)                        // Dynamic GPU Power Control
                    Store(0x03, OHAC)
                    If(ToInteger(DVSC))
                    {
                        If(ToInteger(DVSR))
                        {
                            Store(One, GPRF)
                        }
                        Else
                        {
                            Store(Zero, GPRF)
                        }
                    }
                    Store(GPRF, SNSR)

                    If(LEqual(ASL_DGPU_SCOPE.DGPS, Zero))  //IBV_customize: root port path
                    {
                        Store(0x3, CGCS)                    // Current GPU Control status: On
                    }
                    Else
                    {
                        Store(0x0, CGCS)                    // Current GPU Control status: Off
                    }
                    Return(Local0)
                }
                case(0x1B)
                {
                    CreateField(Arg3, 0x00, 1, OACC)        // Optimus Audio Codec Control
                    CreateField(Arg3, 0x01, 1, UOAC)        // Update Optimus Audio Codec Control
                    CreateField(Arg3, 0x02, 8, OPDA)        // Count of the number of applications running on the dGPU
                    CreateField(Arg3, 0x0A, 1, OPDE)        // Indicate bit 9:2 valid or not

                    Store(Zero, Local1)
                    Store(ASL_DGPU_SCOPE.NHDA, Local1) // Returns the currnet status of the audio device
                    Return(Local1)
                }                
            } // end of switch
            Return(0x80000002)
        
        } // NVIDIA Optimus related end

    Name(CTXT, Zero)// Save Context flag

//<AMI_PHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    _ON
//
// Description:  Optimus w/a for before dGPU _ON
//
//-------------------------------------------------------------------------
//<AMI_PHDR_END> 

    Method(_ON, 0, Serialized)
    {
        P8DB(0x01, 0x11, 2000)
        // OEM Mxm Power status 
        ASL_PCI_SCOPE.PGON(ASL_SG_H_PEGNum)
    
        If(LNotEqual(GPRF, One))
        {
            Store(CMDR,local0)
            Store(Zero, CMDR)
            Store(VGAB, VGAR)
            Store(0x06, CMDR)
            Store(0x0,NHDA)  //NV HDMI audio did not need enable
    	    Store(local0,CMDR)
        }

    }

//<AMI_PHDR_START>
//------------------------------------------------------------------------
//
// Procedure:    _OFF
//
// Description:  Optimus w/a before dGPU _OFF
//
//-------------------------------------------------------------------------
//<AMI_PHDR_END> 

    Method(_OFF, 0, Serialized)
    {

        P8DB(0x0F, 0xFF, 2000)
        If(LEqual(CTXT, Zero))
        {
            If(LNotEqual(GPRF, One))
            {
                Store(VGAR, VGAB)
            }
            Store(1, CTXT)
        }

         ASL_PCI_SCOPE.PGOF(ASL_SG_H_PEGNum)

    }
} // end Scope(ASL_DGPU_SCOPE)
