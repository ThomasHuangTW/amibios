//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2019, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

/*
    == Readme ==
    For NVPCF support, SBIOS has to adjust below code to meet platform:
    - Please refer to NVIDIA SW design guide (DG-08778-001) to generate the NVPCF buffer in sub-func#1
    - Remember to update the checksum byte if NVPCF buffer changed
    - NVPCF is a virture device under \_SB, do not change the device path
    - OEM has to create a EC IO address by "IOBS" for the PPAB v2.0 access
    - OEM should to define ITBMT_IOTRAP for ITBM using SMI
    - OEM should check the GPE _Lxx event for ITBM using SCI event
    - OEM need store MSR 0x1AD value to EC IO when the AutoFL_State InActivate
    - OEM has to update the CPC2/CPTB method. Please consult NVIDIA SW AE for for more detail
*/
EXTERNAL(\_SB.PR00, DeviceObj)
External(IOBS)
External(\CHPV)
External(\_GPE.ITBH, MethodObj)
External(\_SB.PR00, DeviceObj)
External(\_SB.PR01, ProcessorObj)
External(\_SB.PR02, ProcessorObj)
External(\_SB.PR03, ProcessorObj)
External(\_SB.PR04, ProcessorObj)
External(\_SB.PR05, ProcessorObj)
External(\_SB.PR06, ProcessorObj)
External(\_SB.PR07, ProcessorObj)
External(\_SB.PR08, ProcessorObj)
External(\_SB.PR09, ProcessorObj)
External(\_SB.PR10, ProcessorObj)
External(\_SB.PR11, ProcessorObj)
External(\_SB.PR12, ProcessorObj)
External(\_SB.PR13, ProcessorObj)
External(\_SB.PR14, ProcessorObj)
External(\_SB.PR15, ProcessorObj)
External(\_SB.PR16, ProcessorObj)
External(\_SB.PR17, ProcessorObj)
External(\_SB.PR18, ProcessorObj)
External(\_SB.PR19, ProcessorObj)
External(\TCNT, FieldUnitObj)

#define ITBMT_IOTRAP     0x820

    /* Add the code for ITBM supported */
    Scope (ASL_DGPUPCH_SCOPE)
    {
        Name(AFST, 0xFF)    // Set default InActivate for AutoFL_State

        /*
         * Check AutoFL state
         * Read ITBM CPU ratio value & store to EC IO if AutoFL_State InActivate 
         */
        Method(CAFL, 0, Serialized)
        {
            /* AutoFL InActivate, Store the CPU Ratio to EC-IO */
            If(LEqual(AFST, 0xFF))
            {
                /* IBV_customize/OEM_customize need define ITBMT_IOTRAP */
                OperationRegion (SMIP, SystemIO, ITBMT_IOTRAP, 1)
                Field (SMIP, ByteAcc, NoLock, Preserve)
                {
                    IOB2, 8
                }
                /* EC IO */
                OperationRegion(NVIO, SystemIO, IOBS, 0x10)
                Field(NVIO, ByteAcc, NoLock, Preserve)
                {
                  CPUC,  8
                }

                /* Read CPU Ratio */
                Store(IOB2, Local0)
                /* Store CPU Ratio to EC IO */
                Store(Local0, CPUC)
            }
        }
    }
    
    Scope (\_SB)                            // DO NOT MODIFY THE PATH
    {
        Device (NPCF)
        {
            Name(PABS, One)                 // Platform Power Aware Boot Controller Switch
                                            // 0: Disable Platform Power Aware Boot Controller
                                            // 1: Enable Platform Power Aware Boot Controller

            Name(HPCT, 2)                   // Get _CPC "HighestPerformance" configuration Control Type
                                            // 0: NVIDIA Default
                                            // 1: Reserved
                                            // 2: Embedded Controller IO Space
                                            
            Name (_HID, "NVDA0820")         // ACPI HW ID for NVPCF
            Name (_UID, "NPCF")
            Method (_DIS) {}                // _DIS: Method to disable PCF device
            Method (_DSM, 4, Serialized)
            {
                // NVPCF_DSM_GUID =  36b49710-2483-11e7-9598-0800200c9a66
                If(LEqual(Arg0, ToUUID("36b49710-2483-11e7-9598-0800200c9a66")))
                {
                    Return (NPCF(Arg0, Arg1, Arg2, Arg3))
                }
            }
            
            Method (RCHV, 0) {
              If(LNotEqual(IOBS,0x0)) {
                OperationRegion(NVIO, SystemIO, IOBS, 0x10)    // IBV_customize/OEM_customize // Example port: 0x25F
                Field(NVIO, ByteAcc, NoLock, Preserve) {
                  CPUC,  8
                }
                Store(CHPV, CPUC)
              } 
            } 

            Method (NTCU, 0) {
              Switch (ToInteger(TCNT)) {
                Case(20) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                  Notify(\_SB.PR07, 0x85)
                  Notify(\_SB.PR08, 0x85)
                  Notify(\_SB.PR09, 0x85)
                  Notify(\_SB.PR10, 0x85)
                  Notify(\_SB.PR11, 0x85)
                  Notify(\_SB.PR12, 0x85)
                  Notify(\_SB.PR13, 0x85)
                  Notify(\_SB.PR14, 0x85)
                  Notify(\_SB.PR15, 0x85)
                  Notify(\_SB.PR16, 0x85)
                  Notify(\_SB.PR17, 0x85)
                  Notify(\_SB.PR18, 0x85)
                  Notify(\_SB.PR19, 0x85)
                }
                Case(19) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                  Notify(\_SB.PR07, 0x85)
                  Notify(\_SB.PR08, 0x85)
                  Notify(\_SB.PR09, 0x85)
                  Notify(\_SB.PR10, 0x85)
                  Notify(\_SB.PR11, 0x85)
                  Notify(\_SB.PR12, 0x85)
                  Notify(\_SB.PR13, 0x85)
                  Notify(\_SB.PR14, 0x85)
                  Notify(\_SB.PR15, 0x85)
                  Notify(\_SB.PR16, 0x85)
                  Notify(\_SB.PR17, 0x85)
                  Notify(\_SB.PR18, 0x85)
                }
                Case(18) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                  Notify(\_SB.PR07, 0x85)
                  Notify(\_SB.PR08, 0x85)
                  Notify(\_SB.PR09, 0x85)
                  Notify(\_SB.PR10, 0x85)
                  Notify(\_SB.PR11, 0x85)
                  Notify(\_SB.PR12, 0x85)
                  Notify(\_SB.PR13, 0x85)
                  Notify(\_SB.PR14, 0x85)
                  Notify(\_SB.PR15, 0x85)
                  Notify(\_SB.PR16, 0x85)
                  Notify(\_SB.PR17, 0x85)
                }
                Case(17) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                  Notify(\_SB.PR07, 0x85)
                  Notify(\_SB.PR08, 0x85)
                  Notify(\_SB.PR09, 0x85)
                  Notify(\_SB.PR10, 0x85)
                  Notify(\_SB.PR11, 0x85)
                  Notify(\_SB.PR12, 0x85)
                  Notify(\_SB.PR13, 0x85)
                  Notify(\_SB.PR14, 0x85)
                  Notify(\_SB.PR15, 0x85)
                  Notify(\_SB.PR16, 0x85)
                }
                Case(16) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                  Notify(\_SB.PR07, 0x85)
                  Notify(\_SB.PR08, 0x85)
                  Notify(\_SB.PR09, 0x85)
                  Notify(\_SB.PR10, 0x85)
                  Notify(\_SB.PR11, 0x85)
                  Notify(\_SB.PR12, 0x85)
                  Notify(\_SB.PR13, 0x85)
                  Notify(\_SB.PR14, 0x85)
                  Notify(\_SB.PR15, 0x85)
                }
                Case(14) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                  Notify(\_SB.PR07, 0x85)
                  Notify(\_SB.PR08, 0x85)
                  Notify(\_SB.PR09, 0x85)
                  Notify(\_SB.PR10, 0x85)
                  Notify(\_SB.PR11, 0x85)
                  Notify(\_SB.PR12, 0x85)
                  Notify(\_SB.PR13, 0x85)
                }
                Case(12) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                  Notify(\_SB.PR07, 0x85)
                  Notify(\_SB.PR08, 0x85)
                  Notify(\_SB.PR09, 0x85)
                  Notify(\_SB.PR10, 0x85)
                  Notify(\_SB.PR11, 0x85)
                }
                Case(10) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                  Notify(\_SB.PR07, 0x85)
                  Notify(\_SB.PR08, 0x85)
                  Notify(\_SB.PR09, 0x85)
                }
                Case(8) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                  Notify(\_SB.PR07, 0x85)
                }
                Case(7) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                  Notify(\_SB.PR06, 0x85)
                }
                Case(6) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                  Notify(\_SB.PR05, 0x85)
                }
                Case(5) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                  Notify(\_SB.PR04, 0x85)
                }
                Case(4) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                  Notify(\_SB.PR03, 0x85)
                }
                Case(3) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                  Notify(\_SB.PR02, 0x85)
                }
                Case(2) {
                  Notify(\_SB.PR00, 0x85)
                  Notify(\_SB.PR01, 0x85)
                }
                Default {
                  Notify(\_SB.PR00, 0x85)
                }
              }
            }
          
            Method (NPCF, 4, Serialized)
            {
                Store("------- NVPCF DSM --------", Debug)
                If (LNotEqual(ToInteger(Arg1), 0x100))   // Revision check
                {
                    Return(0x80000001)
                }
                Switch(ToInteger(Arg2))
                {
                    //
                    // NVPCF_FUNC_GET_SUPPORTED
                    //
                    Case(0x0)
                    {
                        Store("   NVPCF sub-func#0", Debug)
                        Return (Buffer() {0x07, 0x00, 0x00, 0x00})  // sub-func#0,1,2 supported
                    }
                    //
                    // NVPCF_FUNC_GET_STATIC_CONFIG_TABLES
                    //
                    Case(0x1)
                    {
                        Store("   NVPCF sub-func#1", Debug)
                        //OEM_customize
                        Return (Buffer() {
                                         // Device header
                                         0x10,0x04,0x09,0x02,
                                         // Device object entry 0
                                         0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
                                         // Device object entry 1
                                         0x02,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
                                         // Topology header
                                         0x10,0x04,0x05,0x05,
                                         // Topology object entry 0
                                         0x01,0x00,0x00,0x00,0x00,
                                         // Topology object entry 1
                                         0x02,0x01,0x00,0x00,0x00,
                                         // Topology object entry 2
                                         0x02,0x01,0x01,0x00,0x00,
                                         // Topology object entry 3
                                         0x02,0x01,0x02,0x00,0x00,
                                         // Topology object entry 4
                                         0x02,0x01,0x03,0x00,0x00,
                                         // Controller header
                                         0x10,0x06,0x23,0x01,
                                         0x64,0x00,
                                         // Controller object entry 0
                                         0x01,
                                         0x01,0x00,
                                         0x00,0xE8,0x00,0x00,
                                         0x01,0x02,0x03,0x04,
                                         0x00,0x00,0x00,0x00,
                                         0x2D,0x00,0x23,0x00,
                                         0x00,0xFF,0xFF,0xFF,
                                         0xFF,0xFF,0xFF,0xFF,
                                         0x66,0x0E,0x00,0x10,
                                         0x00,0x00,0x00,0x00,
                                         // Single byte checksum value
                                         0x4E
                        })
                    }
                    //
                    // NVPCF_FUNC_UPDATE_DYNAMIC_PARAMS
                    //
                    Case(0x2)
                    {
                        Store("   NVPCF sub-func#2", Debug)

                        Name(PBD2, Buffer(0x08) {})               
                        CreateByteField(PBD2, Zero, NDPT)   // Dynamic Params Table Version (0x10)
                        CreateByteField(PBD2, 0x01, NSDP)   // Size of Dynamic Params Table Header in byte (0x4)
                        CreateByteField(PBD2, 0x02, NNDT)   // Number of Dynamic Params Table Entries (0x1) 
                        CreateByteField(PBD2, 0x03, NRES)   // Reserved (0x0)
                        Store(0x10,NDPT)
                        Store(0x04,NSDP) 
                        Store(0x01,NNDT) 
                        Store(0x00,NRES) 
                        CreateByteField(PBD2, 0x04, NOIC)   // Output Entry0 [7:0]
                        CreateByteField(PBD2, 0x05, NICC)   // Output Entry0 [15:8]: "HighestPerformance" Value
                        CreateWordField(PBD2, 0x06, NICA)   // Output Entry0 [31:16]: IO Space Address
                                                
                        CreateByteField(Arg3, 0x04, NICM)   // Input Command
                        CreateByteField(Arg3, 0x06, NCA0)   // Command Arg0

                        If(LEqual(ToInteger(NICM), 0x0))    // Get Platform Power Aware Boot Controller status
                        {
                            Store(PABS , NOIC)              // Return PPAB status
                        } 
                        If(LEqual(ToInteger(NICM), 0x1))    // Set Platform Power Aware Boot Controller status  
                        {
                            If(LEqual(ToInteger(NCA0),0x0)) // Disable PPAB
                            {
                                Store(Zero, PABS)
                                Store(PABS, NOIC)
                                // IBV_customize/OEM_customize
                                // Reduce PL2 limit to avoid AC adapter OCP
                                // SBIOS control here ...
                            } 
                            If(LEqual(ToInteger(NCA0),0x1))  // Enable PPAB 
                            {
                                Store(One , PABS)
                                Store(PABS, NOIC)
                                // IBV_customize/OEM_customize
                                // Adjust PL2 limit to normal
                                // SBIOS control here ...
                            } 
                        }
                        If(LNotEqual(IOBS,0x0))
                        {
                            // Enable a IO port if HPCT == 2
                            OperationRegion(NVIO, SystemIO, IOBS, 0x10)    // IBV_customize/OEM_customize // Example port: 0x25F
                            Field(NVIO, ByteAcc, NoLock, Preserve)
                            {
                                  CPUC,  8
                            }
                            If(LEqual(ToInteger(NICM), 0x2))    // Get _CPC "Highest Performance" configuration
                            {
                                Store(HPCT, NOIC)               // Return Control Type
                                Store(CPUC, NICC)               // Return Highest Performance value
                                Store(IOBS, NICA)               // Return IO Space Address
                            } 

                            If(LEqual(ToInteger(NICM), 0x3))    // Set _CPC "Highest Performance" value 
                            {
                                If(LNotEqual(ToInteger(NCA0), 0xFF))
                                {
                                    Store(0, ASL_DGPUPCH_SCOPE.AFST) // Set Activated AutoFL_State
                                    Store(HPCT, NOIC)               // Return Control Type				    
                                    Store(NCA0, CPUC)               // Store HighestPerformance value to Embedded IO Space 
                                    Store(NCA0, NICC)               // Return Highest Performance value 
                                    Store(IOBS, NICA)               // Return IO Space Address
				    				    
                                    /* IBV_customize/OEM_customize should add code to Notify All CPU */
                                      NTCU()                // Notify All CPU
                                }
                                Else
                                {
                                    Store(0xFF, ASL_DGPUPCH_SCOPE.AFST) // Set InActivate AutoFL_State
                                    /* IBV_customize/OEM_customize need store the MSR 0x1AD value to EC IO */
                                    Store(CHPV, CPUC)
                                }
                            
                            }
                        }
                        Else
                        {
                            Return(0x80000001)
                        }
                        Return (PBD2)
                    }
                }
                Return (0x80000002)
            }
        }
    }