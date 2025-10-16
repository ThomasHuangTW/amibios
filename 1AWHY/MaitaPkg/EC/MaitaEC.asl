External(\_SB.PC00.OCTD, MethodObj)
External(\_SB.PC00.OCTN, MethodObj)

Scope(\_SB.PCI0.LPCB)
{
	//External(\_TZ.TZ00.THPP)	//FBDBG
        //External(\_SB.PC00.PEG0.PEGP.EDP1, DeviceObj)

	//
	// Memory window to the CTDP registers starting at MCHBAR+5000h.
	//
	//OperationRegion (MBAR, SystemMemory, Add(\_SB.PC00.GMHB(),0x5000), 0x1000)
	//Field (MBAR, ByteAcc, NoLock, Preserve)
	//{
	//	Offset (0x930), // PACKAGE_POWER_SKU (MCHBAR+0x5930)
	//	PTDP, 15,       // TDP Package Power [14:0]
	//	Offset (0x9A0), // TURBO_POWER_LIMIT1 (MCHBAR+0x59A0)
	//	PPL1, 15,       // PKG_PWR_LIM_1 [14:0]
	//	PL1E,1,         // PKG_PWR_LIM1_EN [15]
	//	,    1,       // reserved [16]
	//	PL1T, 7,        // PKG_PWR_LIM_1_TIME [23:17]
	//	Offset (0x9A4), // TURBO_POWER_LIMIT2 (MCHBAR+0x59A4)
	//	PPL2, 15,       // PKG_PWR_LIM_2 [14:0]
	//	PL2E,1,         // PKG_PWR_LIM2_EN [15]
	//}

	//Name(PL1B, 0x00)	//PL1 setting backup
	//Name(PL2B, 0x00)	//PL2 setting backup
	//;OOOXXX-S
	//Name(ECAV, Zero)   // OS Bug Checks if EC OpRegion accessed before Embedded Controller Driver loaded
	//Name(ECTK, One)
	  // EC Mutex
        //Mutex(ECMT, 0)
	//;OOOXXX-E
	//
	//CMOS define
	//
    OperationRegion(CMS2, SystemIO, 0x072, 0x2)	// Extended CMOS Address
    Field(CMS2, ByteAcc, NoLock, Preserve) 
    {
	     INDX, 8,
	     DATA, 8
    }

    IndexField(INDX, DATA, ByteAcc, NoLock, Preserve) 
    {
    }


 	Device(EC0)	// Embedded Controller
 	{
		Name(_HID, EISAID("PNP0C09"))
//		Method(_GPE)
//		{
//			Store (GGPE(ASL_EC_EXT_SMI_GPE_NUMBER), Local0)  //EC_EXTSMI#
//			Return(Local0)
//		}		
        //;Name(_GPE, 0)
        //Name(_GPE, ASL_EC_EXTSMI_GPE_NUMBER)
        Method(_GPE)
        {
                Store (0x6E,  Local0)   // GPI6E for eSPI
                return (Local0)
        }
		OperationRegion(ECMP,EmbeddedControl,0,0xFF)
		Field(ECMP,ByteAcc,Lock,Preserve)
		{
			Offset(0x7B),  DEVS   , 8,	// BIT0 BIOS Release Flag
		}					
		Name(_CRS,ResourceTemplate()			// Current Resources
		{
			IO(Decode16, 0x62, 0x62, 0, 1)		// Data Port
			IO(Decode16, 0x66, 0x66, 0, 1)		// Status(R)/Command(W) Port
		})						// END of _CRS

      		//
      		// Operational region for Smi port access
      		//
      		OperationRegion (SMIP, SystemIO, 0xB2, 1)
      		Field (SMIP, ByteAcc, NoLock, Preserve)
      		{ 
          		IOB2, 8
      		}
		
		OperationRegion(IO_, SystemIO, 0x60, 7)
		Field(IO_, ByteAcc, Lock, Preserve )
		{
			CMD0, 8,                // 60h
			Offset(0x02),
			CMD2, 8,                // 62h
			Offset(0x04),
			CMD4, 8,                // 64h
			Offset(0x06),
			CMD6, 8,                // 66h
		}

		Field(IO_, ByteAcc, Lock, Preserve )
		{
			KBDT, 8,                // EC data
			Offset(0x02),
			ECDT, 8,                // EC data
			Offset(0x04),
			OutS, 1,                // KBC output buffer flag
			InpS, 1,                // KBC input buffer flag
			Offset(0x06),
			Out6, 1,                // EC output buffer flag
			Inp6, 1,                // EC input buffer flag
		}

		Name(FGEC, 0x00)
		//Name(\CPSZ, 0)
		Name(OSEC, 0x05)
		Method(_REG,2)
		{
                P8XH(0, 0xAA)       //-CHECKPOST-               
                P8XH(0, Arg0)       //-CHECKPOST-               
			If(LEqual(Arg0,0x3))
			{
				Store(Arg1,FGEC)
                if(LGreaterEqual(OSYS, 2012))	//W8 and later
				{
						Store(0x06, OSEC)
				}
				Else				//Others
				{
						Store(0x05, OSEC)
				}
				Store(OSEC, XSEC)
			}// End of If(LEqual(Arg0,0x3))
		}// End of Method(_REG,2)
	
//--------------------------------------------------------------//
		OperationRegion(ECXP,EmbeddedControl,0,0x100)
		Field(ECXP,ByteAcc,Lock,Preserve)
		{
//**************************************************************//
//	Secondary Battery Spaces  	    			                //
//**************************************************************//
			Offset(0x00), XIF0, 16, // Power Unit
			Offset(0x02), XIF1, 16, // Design Capacity
			Offset(0x04), XIF2, 16, // Last Full Charge Capacity
			Offset(0x06), XIF3, 16, // Battery Technology
			Offset(0x08), XIF4, 16, // Design Voltage
			Offset(0x0A), XIF5, 16, // Design Capacity of Warning
			Offset(0x0C), XIF6, 16, // Design Capacity of Low
			Offset(0x0E), XIF7, 16, // Battery capacity Granularity 1.
			Offset(0x10), XIF8, 16, // Battery Capacity Granularity 2.
			Offset(0x12), XIF9, 64, // Modle Number
			Offset(0x1A), XIFA, 64, // Serial Number
			Offset(0x22), XIFB, 64, // Battery Type
			Offset(0x2A), XIFC, 64, // OEM information
	//;--- < _BST Method > ---;
			Offset(0x32), XST0, 16, // Battery status
			Offset(0x34), XST1, 16, // Battery present Rate
			Offset(0x36), XST2, 16, // Battery Remaining Capacity
			Offset(0x38), XST3, 16, // Battery present Voltage
			//;--- < _BTP Method > ---;
			Offset(0x3A), XTP0, 16, // Battery trip point
	//;--- < _PSR Method > ---;
			Offset(0x3C), XCIN, 1,	// 0x3C:0 AC status
                              , 1,
                          XTIN, 1,	// 0x3C:2 BAT status
                              , 5,
//**************************************************************//
//	EC Block						                            //
//**************************************************************//
			Offset(0x3E), XHPP, 7,	// Host CPU Temperature
												, 1,
			Offset(0x40), XSEC, 8,	// Current System OS 04:XP, 05:Vista/Win7, 08:Linux
			Offset(0x41), XLPT, 8,	// Sleep state
			Offset(0x42), WOLF, 8,  // Wake On LAN flag.
			Offset(0x43), XBRL, 3,	// Current Brightness Level
                              , 4, 
                          XBKL, 1,	// Bit7=1,Backlight off, Bit7=0,Backlight on,
			Offset(0x4E), XDGT, 7,	// dGPU Temperature
			Offset(0x56),	  , 4,
                          MDTP, 2,	// Model Type, 0=F50II0, 1=F50IN0, 2=F50IN5
			Offset(0x5A), DEXS, 8,	// Device exist status
			Offset(0x5B), XSLT, 1,	// Silent Mode Type
                              , 7,   
			Offset(0x5C), PSET, 8,  // Thermal Control P state request by EC
			Offset(0x5D), ECTM, 8,	// EC WakeUp Timer
			Offset(0x72), 	  , 4,
                          XS4F, 1,	// 0472h bit4 = 1 = S4

			Offset(0x78), HBTN, 8,	// Vista HotStartButton
			Offset(0x79), BRTS, 8,	// Vista Brightness 
			Offset(0x7A), W8BR, 8,	// Win8 Brightness			//-STC831A-
			Offset(0x7B), 	  , 1,	// BIT0 BIOS Release Flag
                          TOPD, 1,  // Touchpad Status
	                      WUSB, 1,  // WirelessUSB Status
                          FGPT, 1,  // FingerPrinter Status
                          WEBC, 1,  // WebCam Status
                          BLTH, 1,  // Bluetooth Status
                          DV3G, 1,	// Device3G Status
                          WLAN, 1,  // WirelessLAN Status     
// Vick add for AP/Driver communication via ASL file, >>>>>	[Access_EC_From_WMI]
			Offset(0x7C), OSDF, 8, 
			Offset(0x8A), LDAT, 8, 	// Control Method Data Low Byte Register
			Offset(0x8B), HDAT, 8, 	// Control Method Data High Byte Register
			Offset(0x8C), RFLG, 1, 	// Control Method Status(Read Active Flag) Register
                          WFLG, 1,	// Control Method Status(Write Active Flag) Register
                          BFLG, 1,	// Control Method Status(Busy Flag) Register
                          CFLG, 1,	// Control Method Set Command=1/Get/set Data=0 Register
		                      , 3,
                          DRDY, 1,	// Control Method Status(Data Ready Flag) Register
			Offset(0x8D), CMDL, 8,	// Control Method Command/Retrieve Data Low Byte Register
			Offset(0x8E), CMDH, 8,	// Control Method Command/Retrieve Data High Byte Register
      		Offset(0x8F), LIDS, 1,      // 0x8F:0 Lid State, 0- Lid open, 1- Lid close
                              , 7,
      Offset(0x90),               // 0x90 : System Power Source
      ACPS, 1,                    // bit0 : AC PRESENT
      DCPS, 1,                    // bit1 : Battery PRESENT
      , 6,
// Vick add for AP/Driver communication via ASL file, <<<<<	[Access_EC_From_WMI]
//**************************************************************//
//	Main Battery Spaces					                        //
//**************************************************************//
			Offset(0xC0), BIF0, 16, // Power Unit
			Offset(0xC2), BIF1, 16, // Design Capacity
			Offset(0xC4), BIF2, 16, // Last Full Charge Capacity
			Offset(0xC6), BIF3, 16, // Battery Technology
			Offset(0xC8), BIF4, 16, // Design Voltage
			Offset(0xCA), BIF5, 16, // Design Capacity of Warning
			Offset(0xCC), BIF6, 16, // Design Capacity of Low
			Offset(0xCE), BIF7, 16, // Battery capacity Granularity 1.
			Offset(0xD0), BIF8, 16, // Battery Capacity Granularity 2.
			Offset(0xD2), BIF9, 64, // Modle Number
			Offset(0xDA), BIFA, 64, // Serial Number
//			Offset(0xE2), BIFB, 64, // Battery Type
			Offset(0xE5), KBBL, 8,  // Keyboard Backlight Level.
			Offset(0xE6), FNLV, 8,  // Fan Performance Level.
			Offset(0xEA), MSTB, 64, // OEM information (Modern standby funciton)
	//;--- < _BST Method > ---;
			Offset(0xF2), BST0, 16, // Battery status
			Offset(0xF4), BST1, 16, // Battery present Rate
			Offset(0xF6), BST2, 16, // Battery Remaining Capacity
			Offset(0xF8), BST3, 16, // Battery present Voltage
	//;--- < _BTP Method > ---;
			Offset(0xFA), BTP0, 16, // Battery trip point
	//;--- < _PSR Method > ---;
			Offset(0xFC), ACIN, 1,	// 0xFC:0 AC status
                              , 1,
		                  BTIN, 1,	// 0xFC:2 BAT status
			                  , 5,
		}
//;OOOXXX-S
/*
  OperationRegion(ECF2,EmbeddedControl,0,0xFF)
  Field(ECF2,ByteAcc,Lock,Preserve)
  {
    Offset(1),
    PLMX, 8,      // 1       Max Platform temprature
    LTMP, 8,      // 2       Sensor Temperature
    RPWR, 1,      // 3.0     Real AC Power (AC Present = 1)
        , 2,      // 3.2:1   Reserved
    CFAN, 1,      // 3.3     CPU Fan (Fan On = 1)
        , 2,      // 3.5:4   Reserved
    LSTE, 1,      // 3.6     Lid State (Lid Open = 1)
        , 1,      // 3.7     Reserved
    MGI0, 8,  //Offset 4, PPM->OPM Message In, 128 bits, 16 bytes
    MGI1, 8,
    MGI2, 8,
    MGI3, 8,
    MGI4, 8,
    MGI5, 8,
    MGI6, 8,
    MGI7, 8,
    MGI8, 8,
    MGI9, 8,
    MGIA, 8,
    MGIB, 8,
    MGIC, 8,
    MGID, 8,
    MGIE, 8,
    MGIF, 8,
    MGO0, 8,  //  Offset 20, OPM->PPM Message Out, 128 bits, 16 bytes
    MGO1, 8,
    MGO2, 8,
    MGO3, 8,
    MGO4, 8,
    MGO5, 8,
    MGO6, 8,
    MGO7, 8,
    MGO8, 8,
    MGO9, 8,
    MGOA, 8,
    MGOB, 8,
    MGOC, 8,
    MGOD, 8,
    MGOE, 8,
    MGOF, 8,
    CCI0, 8,  //  Offset 36, PPM->OPM CCI indicator, 4 bytes,
    CCI1, 8,
    CCI2, 8,
    CCI3, 8,
    Offset(47),
    CTMP, 8,      // 47      EC Critical Temperature
        , 1,      // 48.0    Reserved
        , 2,      // 48.2:1  Reserved
    PBNS, 1,      // 48.3    Power Button State (0 = Pressed)
    VPWR, 1,      // 48.4    Virtual AC Power (AC Present = 1)
        , 3,      // 48.7:5  Reserved
    SCAN, 8,      // 49      Hot-Key Scan Code
    B1ST, 8,      // 50      Battery 1 Status
    Offset(54),
    B2ST, 8,      // 54      Battery 2 Status
    Offset(58),
    CMDR, 8,      // 58      KSC command register
    Offset(65),
    PPSL, 8,      // 65      PWM Port Select low byte
    PPSH, 8,      // 66      PWM Port Select high byte
    PINV, 8,      // 67      PWM initial value
    PENV, 8,      // 68      PWM ending value
    PSTP, 8,      // 69      PWM ms delay between steps
    Offset(71),
    CPUP, 16,     // 71,72   CPU Power mW
    BPWR, 16,     // 73,74   Brick Power cW(100ths)
    PPWR, 16,     // 75,76   Platform Power cW(100ths)
    //
    // PwrSrcType Bit[0] = 0 <DC>, Bit[0] = 1 <AC>, Bit[1] = 1 <USB-PD>, Bit[2] = 1 <Wireless Charging>
    // Bit[7:4]  = Power Delivery State Change Sequence Number
    Offset(78),
    PWRT, 8,     // 78
    PBOK, 8,     // 79       PBOK offset where BIOS will update the Power Delivery State Change Sequence Number
    Offset(80),
    TSI,  4,      // 80      TemSnsrSelct Select Thermal Sensor
                  //          # 0 = SEN1
                  //          # 1 = SEN2
                  //          # 2 = SEN3
                  //          # 3 = SEN4
                  //          # 4 = SEN5
                  //          # 5 = SEN6
                  //          # 6 = SEN7
                  //          # 7 = SEN8
                  //          # 8 = SEN9
                  //          # 9 = SEN10
                  //          # A = SEN11
                  //          # B = SEN12
                  //          # C = SEN13
                  //          # D = SEN14
                  //          # E = SEN15
                  //          # F = SEN16
    HYST, 4,      // Hysteresis selection is global and meant for all sensors
    TSHT, 16,     // 81-82   TempThrshldH Sensor High Trip Point
    TSLT, 16,     // 83-84   TempThrshldL Sensor Low Trip Point
    Offset(85),
    TSSR, 16,     // 85- 86  TSSR- thermal sensor status register:
                  //         Responsible for triggering _QF1:
                  //          BIT0:  SEN1
                  //          BIT1:  SEN2
                  //          BIT2:  SEN3
                  //          BIT3:  SEN4
                  //          BIT4:  SEN5
    Offset(87),
    B1DC, 16,     // 87      Battery 1 Design Capacity (mWh)
    B1RC, 16,     // 89      Battery 1 Remaining Capacity (mWh)
    B1FC, 16,     // 91      Battery 1 Full Charge Capacity (mWh)
    B1FV, 16,     // 93      Battery 1 Full Resolution Voltage (mV)
    B1DI, 16,     // 95      Battery 1 Full Resolution Discharge Current (mA)
    B1CI, 16,     // 97      Battery 1 Full Resolution Charge Current (mA)
    B2RC, 16,     // 99      Battery 2 Remaining Capacity (mWh)
    B2FC, 16,     // 101     Battery 2 Full Charge Capacity (mWh)
    B2FV, 16,     // 103     Battery 2 Full Resolution Voltage (mV)
    B2DI, 16,     // 105     Battery 2 Full Resolution Discharge Current (mA)
    B2CI, 16,     // 107     Battery 2 Full Resolution Charge Current (mA)
    VMIN, 16,     // 109,110 Min voltage below which platform activates OC protection and shuts down (mV).
    PROP, 16,     // 111,112 Worst case rest of platform power in (W).
    Offset(115),
    CFSP, 16,     // 115,116 CPU Fan speed in rpm
    Offset(120),  // (0x78)
    DLED, 1,      // 120.0   EC Connected Standby Debug LED (CAPS LOCK)
        , 2,      // 120.2:1   Reserved
    DOCO, 1,      // 120.3   Dock Orientation - 1 if normal, 0 for reverse
    Offset(122),
    AVOL, 16,     // 122,123 Returns the AC source nominal voltage in (mV).
    Offset(125),
    ACUR, 16,     // 125,126 Returns the AC source operational current in (mA).
    Offset(128),
    PMAX, 8,      // 128     CPU,MCH & PCH Max temp
    PPDT, 8,      // 129     PCH DTS reading from PCH
    PECL, 8,      // 130     CPU PECI reading fractional value (1/64 Celcius)
    PECH, 8,      // 131     CPU PECI reading integer value (unit Celicus)
    Offset(135),
    ARTG, 16,     // 135,136 AC adapter rating in 10 mW. Max adapter power supported. Because of EC-space constraint EC can only send 2bytes=15000mW but system uses 150000mW hence bios will multiply this value by 10 and return.
    CTYP, 8,      // 137     Charger type, Traditional or Hybrid
    AP01, 8,      // 138     Returns AC source 1ms period percentage overload in 1% unit.
    AP02, 8,      // 139     Returns AC source 2ms period percentage overload in 1% unit.
    AP10, 8,      // 140     Returns AC source 10ms period percentage overload in 1% unit.
    PBSS, 16,     // 141,142 Max sustained power for battery (mW)
    BICC, 16,     // 143,144 _BIX.Cycle Count
    Offset(145),
    TSR1, 16,     // 145,146 Sensor SEN1
    TSR2, 16,     // 147,148 Sensor SEN2
    TSR3, 16,     // 149,150 Sensor SEN3
    TSR4, 16,     // 151,152 Sensor SEN4
    TSR5, 16,     // 153,154 Sensor SEN5
    Offset(161),
    PCAD, 8,      // 161     Peci Clinet Addess
    PEWL, 8,      // 162     Write Length
    PWRL, 8,      // 163     Read lenght
    PECD, 8,      // 164     Command Code
    PEHI, 8,      // 165     Host ID
    PECI, 8,      // 166     Index
    PEPL, 8,      // 167     Parameter (LSB)
    PEPM, 8,      // 168     Parameter (MSB)
    PWFC, 8,      // 169     Write FCS
    PECC, 8,      // 170     Completion code
    PDT0, 8,      // 171     Data 0
    PDT1, 8,      // 172     Data 1
    PDT2, 8,      // 173     Data 2
    PDT3, 8,      // 174     Data 3
    PRFC, 8,      // 175     Read FCS
    PRS0, 8,      // 176     Reserved
    PRS1, 8,      // 177     Reserved
    PRS2, 8,      // 178     Reserved
    PRS3, 8,      // 179     Reserved
    PRS4, 8,      // 180     Reserved
    Offset(187),
    PRCS, 8,      // 187     Peci Repeat Command Status
    PEC0, 8,      // 188     Peci Error Count(LSB)
    PEC1, 8,      // 189     Peci Error Count
    PEC2, 8,      // 190     Peci Error Count
    PEC3, 8,      // 191     Peci Error Count(MSB)
    Offset(196),
    WTMS, 8,      // 196     Wake timer Settings
                  //          196.0   Timer Enabled in S3
                  //          196.1   Timer Enabled in S4
                  //          196.2   Timer Enabled in S5
                  //          196.3:6 Reserved
                  //          196.7   Enable/Disable EC Timer
    AWT2, 8,      // 197     ACPIWakeTmrByte2 - Wake timer value (BIT23-16)
    AWT1, 8,      // 198     ACPIWakeTmrByte1 - Wake timer value (BIT15-8)
    AWT0, 8,      // 199     ACPIWakeTmrByte0 - Wake timer value (BIT7-0)
    SPT2, 1,      // 200.0   SATA Por2 - Cable connect power control. 1=ON;0=OFF
    ,7,           // 200.7-1  Reserved
    Offset(201),
    BTEN, 8,      // 201     Button Enable/Disable
                  //          201.0: Power Button N/A to disable
                  //          201.1: Windows Button
                  //          201.2: Volume Up Button
                  //          201.3: Volume Down Button
                  //          201.4: Rotation Lock Button
                  //          201.5-8: Reserved
    Offset(209),
    B2DC, 16,     // 209     Battery 2 Design Capacity (mWh)
    B1DV, 16,     // 211     Battery 1 Design Voltage (mV)
    B2DV, 16,     // 213     Battery 2 Design Voltage (mV)
    Offset(215),
    BMAX, 16,     // 215     Battery A maximum
    B2ML, 8,      // 217     BattBPmaxL - Battery Pack B maximum low byte
    B2MH, 8,      // 218     BattBPmaxH - Battery Pack B maximum high byte
    BTP1, 8,      // 219     Battery 1 Trip Point in %
    B1TL, 8,      // 220     Battery 1 Trip Point lower byte in mAh
    B1TH, 8,      // 221     Battery 1 Trip Point higher byte in mAh
    KBDB, 8,      // 222     Keyboard brightness Percentage
    CHGR, 16,     // 223     Charge Rate
    Offset(231),
    SCCK, 8,      // 231     Ctrl+Alt+Shit(CAS)+Key Scan Code
    PVOL, 8,      // 232     Pmic Vendor ID and Voltage Margining byte
    FCHG, 8,      // 233     Fast Charging Enabled.
    CTL0, 8,      // 234     OPM->PPM Control message, 8 bytes,
    CTL1, 8,
    CTL2, 8,
    CTL3, 8,
    CTL4, 8,
    CTL5, 8,
    CTL6, 8,
    CTL7, 8,
    Offset(244),  // 244 (0xF4)
    VBUS, 1,      // BIT0 -  VBUS Sense
    OTGI, 1,      // BIT1 -  OTG ID
    Offset(245),
    RBHF, 16,     // 245-246 Battery high frequency impedance
    VBNL, 16,     // 247-248 Battery No-Load Voltage
    CMPP, 16,     // 249-250 Battery Maximum peak current
    Offset(251),
    UVTH, 16,     // 251-252 Under Voltage Threshold
  }

  
  // ECRD (Embedded Read Method)
  //
  // Handle all commands sent to EC by BIOS
  //
  //  Arguments: (1)
  //    Arg0 - Object to Read
  //  Return Value:
  //    Read Value
  //
  Method(ECRD,1,Serialized, 0, IntObj, FieldUnitObj)
  {
    //
    // Check for ECDT support, set ECAV to One if ECDT is supported by OS
    // Only check once at beginning since ECAV might be clear later in certain conditions
    //
    If (ECTK) {
      If (LGreaterEqual (_REV, 2)) {
        Store (One, ECAV)
      }
      Store (Zero, ECTK)   // Clear flag for checking once only
    }

    Store (Acquire(ECMT, 1000), Local0)  // save Acquire result so we can check for Mutex acquired
    If (LEqual(Local0, Zero))  // check for Mutex acquired
    {
      If (ECAV) {
        //If (LEqual(\ECUP,Zero)) {// If EC has been sent to low power mode
          // Set EC Wake GPIO
          //\_SB.SGOV(ELPM, 1)
          // check "EC Low Power Exit" pin
          //If (LEqual(\_SB.GGIV(ELPS), 0)) {
          //  Sleep(16)
          //}
        //}
        Store(DerefOf (Arg0), Local1) // Execute Read from EC
        Release(ECMT)
        Return(Local1)
      }
      Else
      {
        Release(ECMT)
      } // If (ECAV)
    } // If EC Acquired
    Return(0)
  }  

  // ECWT (Embedded Write Method)
  //
  // Handle all commands sent to EC by BIOS
  //
  //  Arguments: (2)
  //    Arg0 - Value to Write
  //    Arg1 - Object to Write to
  //
  Method(ECWT,2,Serialized,,,{IntObj, FieldUnitObj})
  {
    //
    // Check for ECDT support, set ECAV to One if ECDT is supported by OS
    // Only check once at beginning since ECAV might be clear later in certain conditions
    //
    If (ECTK) {
      If (LGreaterEqual (_REV, 2)) {
        Store (One, ECAV)
      }
      Store (Zero, ECTK)   // Clear flag for checking once only
    }

    Store (Acquire(ECMT, 1000), Local0)  // save Acquire result so we can check for Mutex acquired
    If (LEqual(Local0, Zero))  // check for Mutex acquired
    {
      If (ECAV) {
        //If (LEqual(\ECUP,Zero)) {// If EC has been sent to low power mode
          // Set EC Wake GPIO
          //\_SB.SGOV(ELPM, 1)
          // check "EC Low Power Exit" pin
          //If (LEqual(\_SB.GGIV(ELPS), 0)) {
          //  Sleep(16)
          //}
        //}
        Store(Arg0,Arg1) // Execute Write to EC
      } // If (ECAV)
      Release(ECMT)
    } // If EC Acquired
  }
    
  // ECMD (Embedded Controller Command)
  //
  // Handle all commands sent to EC by BIOS
  //
  //  Arguments: (1)
  //    Arg0 - EC command
  //  Return Value:
  //    0x00 = Success
  //    0xFF = Failure
  //
  Method(ECMD,1,Serialized)
  {
    //
    // Check for ECDT support, set ECAV to One if ECDT is supported by OS
    // Only check once at beginning since ECAV might be clear later in certain conditions
    //
    If (ECTK) {
      If (LGreaterEqual (_REV, 2)) {
        Store (One, ECAV)
      }
      Store (Zero, ECTK)   // Clear flag for checking once only
    }

    If (ECAV) {
      While(ECRD(RefOf(\_SB.PC00.LPCB.EC0.CMDR))){Stall(20)} // make sure no command is currently being processed so we don't overwrite it
      ECWT(Arg0, RefOf(\_SB.PC00.LPCB.EC0.CMDR))
      Return (0x00)
    }
    Return (0xFF)
  }
*/  
  // ECNT (Embedded Controller Notify)
  //
  // Handle all commands sent to EC by BIOS
  //
  //  Arguments: (1)
  //    Arg0 - 3 = Idle Resiliency Entry Notify
  //           2 = Idle Resiliency Exit Notify
  //           1 = CS Entry Notify
  //           0 = CS Exit Notify
  //  Return Value:
  //    0x00 = Success
  //    0xFF = Failure
  //
  Method (ECNT,1,Serialized) {
    Switch (ToInteger(Arg0)) {
      Case (0) { // exit CS
        //D8XH (0, 0xAA)
        //Sleep(1000)
        //D8XH (1, 0xAA)
        //Sleep(1000)
        //Store( 0, \_SB.PC00.LPCB.EC0.MSTB) 
        //if (LEqual(ECNO,0x01)) { // Check EC notification enabled in Setup
          //Store (Acquire(\EHLD, 0xFFFF), Local0) // Wait for Mutex for telling EC to exit Low Power Mode
          //if (LEqual(Local0, Zero)) {
            //\_SB.PC00.LPCB.EC0.ECMD (0x2D) // Notify EC of CS exit
            //If (LEqual(ECLP, 0x1)) {
            //  Store (One,\ECUP)
            //}
          //  Release (\EHLD)
          //}
          //if (LEqual(ECDB,0x01)) {
          //  \_SB.PC00.LPCB.H_EC.ECWT (0, RefOf(\_SB.PC00.LPCB.H_EC.DLED)) //Clear EC CS Debug Light (CAPS LOCK)
          //}
        //}
        Return (0x00)
      }

      Case(1) { // enter CS
        //D8XH (0, 0xBB)
        //Sleep(1000)
        //D8XH (1, 0xBB)
        //Sleep(1000)
        //Store( 1, \_SB.PC00.LPCB.EC0.MSTB)
        //if (LEqual(ECNO,0x01)) { // Check EC notification enabled in Setup
          //if (LEqual(ECDB,0x01)) {
          //  \_SB.PC00.LPCB.H_EC.ECWT (1, RefOf(\_SB.PC00.LPCB.H_EC.DLED)) //Set EC CS Debug Light (CAPS LOCK)
          //}
           //\_SB.PC00.LPCB.EC0.ECMD (0x2C) // Notify EC of CS entry
          //If (LEqual(ECLP, 0x1)) {
          //  Store (Zero,\ECUP)
          //}
        //}
        Return (0x00)
      }

      Default {
        Return (0xFF)  // Error invalid argument
      }
    }
  }
//;OOOXXX-E
//**************************************************************//
//	Battery Status Change Event				                    //
//**************************************************************//
		Method(_Q06)		
		{	  
			P8XH(0, 0x06)		//-CHECKPOST-    
/*
        #if defined(ASL_ACPI_POWER_DEVICE_SUPPORT) && (ASL_ACPI_POWER_DEVICE_SUPPORT == 1)   
//			If(LAnd(LEqual(BAEX,0x1), LEqual(AIOF,0x0)))		//-STC710A-
            If(LEqual(BAEX,0x1))        //-STC710A-
			{				
				Sleep(20)
				Notify(\_SB.AC0,0x80)
				Sleep(20)	   
				Notify(\_SB.BAT0,0x80)
				Sleep(20)
				Notify(\_SB.BAT0,0x81)
				Sleep(20)
			}				//-STC710A-
			Store (0x91, IOB2)	
        #endif
*/        
		}

//**************************************************************//
//	AC Status Change Event					                    //
//**************************************************************//
		Method(_Q07)		 
		{		  
			P8XH(0, 0x07)		//-CHECKPOST-
/*			
        #if defined(ASL_ACPI_POWER_DEVICE_SUPPORT) && (ASL_ACPI_POWER_DEVICE_SUPPORT == 1)   
			If(LEqual(BAEX,0x1))		
			{				
				Sleep(20)
				Notify(\_SB.AC0,0x80)
				Sleep(20)	        
				Notify(\_SB.BAT0,0x80)
				Sleep(20)
			}
#if defined (ASL_ShuttleASLSMI_SUPPORT) && (ASL_ShuttleASLSMI_SUPPORT == 1) 
#if defined (ASL_Shuttle_Powerlimit_SMI_Support) && (ASL_Shuttle_Powerlimit_SMI_Support == 1) 
            If(LEqual(\_SB.PCI0.LPCB.EC0.XCIN,0x01))
            {
                UVAR(ASL_CPU_THROTTLE_LEVEL_VARIABLE_ADDRESS, 0, ASL_SetDataToVar)    
                Store (ASL_Powerlimit_SMI, IOB2)
            }
            Else
            {
                UVAR(ASL_CPU_THROTTLE_LEVEL_VARIABLE_ADDRESS, 4, ASL_SetDataToVar)    
                Store (ASL_Powerlimit_SMI, IOB2)
            }
#endif            
#endif
//			Store (0x91, IOB2)	
        #endif
      #if defined(ASL_OEM_CONFIG_CTDP_DOWN_DC_MODE_SUPPORT) && (ASL_OEM_CONFIG_CTDP_DOWN_DC_MODE_SUPPORT == 1)
      If (\_SB.PCI0.LPCB.EC0.FGEC) {  // EC ready
        If ( LEqual(ACPS, 1) ){      // AC mode - release PL1/PL2
          \_SB.PCI0.OCTN()
        }else{                       // DC mode - config PL1/PL2
          \_SB.PCI0.OCTD(ASL_OEM_CTDP_DOWN_PL2_DC_MODE,ASL_OEM_CTDP_DOWN_PL1_DC_MODE)
        }
      }
      #endif
*/
		}
        Method(_Q50) //;
        {      
            P8XH(0, 0x0A)
            Notify(\_SB.PWRB, 0x80)     // Notify OS Of Sleep Request Event
        }
#if defined(ASL_NB_FN_KEY_SUPPORT) && (ASL_NB_FN_KEY_SUPPORT == 1)   
//**************************************************************//
//	Fn + F1 => Suspend / Sleep Button 			                //
//**************************************************************//
		Method(_Q0A)
		{	   
			P8XH(0, 0x0A)
			Notify(\_SB.SLPB, 0x80)		// Notify OS Of Sleep Request Event
		}
//**************************************************************//
//	Fn + F2 => Silent Mode  				//
//**************************************************************//
		Method(_Q0B)
		{    
			P8XH(0, 0x0B)		//-CHECKPOST-
		}
//**************************************************************//
//  Fn + F3 Design to Windows + P                               //
//**************************************************************//
		Method(_Q0C)
		{
			P8XH(0, 0x0C)		//-CHECKPOST-
		}
//**************************************************************//
//	Fn + F4 => WirelessLAN/RF on/off			                //
//**************************************************************//
		Method(_Q0D)
		{
			P8XH(0, 0x0D)				//-CHECKPOST-
		}
//**************************************************************//
//	Fn + F5 => 3G on/off 					                    //
//**************************************************************//
		Method(_Q0E)
		{  
			P8XH(0, 0x0E)		//-CHECKPOST-
		}
//**************************************************************//
//	Fn + F6 => Touchpad Disable/Enable			                //
//**************************************************************//
		Method(_Q0F)
		{   	  
			P8XH(0, 0x0F)		//-CHECKPOST-
		}
//**************************************************************//
//	Fn + F7 => Webcam on/off				                    //
//**************************************************************//
		Method(_Q10)
		{	  
			P8XH(0, 0x10)		//-CHECKPOST-
		}
//**************************************************************//
//	Fn + F8 => Mute						                        //
//**************************************************************//
		Method(_Q11)
		{
			P8XH(0, 0x11)		//-CHECKPOST-
		}		
//**************************************************************//
//	Fn + F9 => Volume Down					                    //
//**************************************************************//
		Method(_Q12)
		{
			P8XH(0, 0x12)		//-CHECKPOST-
		}
//**************************************************************//
//	Fn + F10 = Volume Up					                    //
//**************************************************************//
		Method(_Q13)
		{	  
			P8XH(0, 0x13)		//-CHECKPOST-
		}
//--------------------------------------------------------------//
//  ACPI_Notify_CYCLE_Brightness_Hotkey     0x85
//  ACPI_Notify_INC_Brightness_Hotkey       0x86
//  ACPI_Notify_DEC_Brightness_Hotkey       0x87
//  ACPI_Notify_ZERO_Brightness_Hotkey      0x88
//**************************************************************//
//	Fn + F11 = Brightness Down	//Decrease Brightness	        //
//**************************************************************//
		Method(_Q14)
		{
			P8XH(0, 0x14)		//-CHECKPOST-
			//Notify(\_SB.PCI0.GFX0.DD1F, 0x87)	//iGPU eDP
			//Notify(\_SB.PCI0.PEG0.PEGP.EDP1, 0x87)	//dGPU eDP
		}	
//**************************************************************//
//	Fn + F12 = Brightness Up	//Increase Brightness	        //
//**************************************************************//
		Method(_Q15)
		{
			P8XH(0, 0x15)		//-CHECKPOST-
			//Notify(\_SB.PCI0.GFX0.DD1F, 0x86)	//iGPU eDP
			//Notify(\_SB.PCI0.PEG0.PEGP.EDP1, 0x86)	//dGPU eDP
		}
//**************************************************************//
//  Fn+ ESC - Bluetooth Enable/Disable                          //
//**************************************************************//
		Method(_Q2D)
		{
			P8XH(0, 0x2D)		//-CHECKPOST-
		}
#endif
//**************************************************************//
//	Silent/Turbo Mode - Enable				                    //
//**************************************************************//
		Method(_Q2E)
		{
			P8XH(0, 0x2E)		//-CHECKPOST-
//[Shuttle] Remove useless asl code >>>
#if 0
/*
            If(PSCP)
            {
                If (LAnd(CondRefOf(\_SB.PR00._PSS), CondRefOf(\_SB.PR00._PPC)))
          	    {
          	         If(LEqual(PSET,0x01))
				     {
				     	Store(0x01,\_SB.CPPC)		//P1
					    PNOT()
				     }
				     If(LEqual(PSET,0x02))
				     {
					    Store(0x0C,\_SB.CPPC)		//P12
					    PNOT()
				     }
				     If(LEqual(PSET,0x03))
				     {
					    Store(0x0F,\_SB.CPPC)		//P15
					    PNOT()
				     }
			    }
			}
*/
#endif
//[Shuttle] Remove useless asl code <<<
		}
//**************************************************************//
//	Silent/Turbo Mode - Disable				                    //
//**************************************************************//
		Method(_Q2F)
		{
			P8XH(0, 0x2F)
//[Shuttle] Remove useless asl code >>>
#if 0
/*
            If(PSCP)
            {
          	    If (LAnd(CondRefOf(\_SB.PR00._PSS), CondRefOf(\_SB.PR00._PPC)))
          	    {
				    Store(0, \_SB.CPPC)	//Set max P-state
				    PNOT()
			    }
			}
*/			
#endif
//[Shuttle] Remove useless asl code <<<
		}
//;#if defined(ASL_LID_DEVICE_SUPPORT) && (ASL_LID_DEVICE_SUPPORT == 1)  
#if 0
//**************************************************************//
//  LID Open                                                    //
//**************************************************************//
		Method(_Q16)
		{
			P8XH(0, 0x16)		//-CHECKPOST-
/*
            If(LAnd(LEqual(AIOF,0x0),LEqual(ASL_LID_DEVICE_SUPPORT,0x1)))
			{				
				Store(0x01, \_SB.LID1.LIDS)
				Notify(\_SB.LID1, 0x80)
                \_SB.PCI0.GFX0.GLID(3) // both external and internal open
			}
*/			
		}
//**************************************************************//
//  LID Close                                                   //
//**************************************************************//
		Method(_Q19)
		{
			P8XH(0, 0x19)		//-CHECKPOST-		//-CHECKPOST-
/*
            If(LAnd(LEqual(AIOF,0x0),LEqual(ASL_LID_DEVICE_SUPPORT,0x1)))
            {               
                Store(0x00, \_SB.LID1.LIDS)
                Notify(\_SB.LID1,0x80)
                \_SB.PCI0.GFX0.GLID(2) // external lid open
			}
		}
*/
#endif
//**************************************************************//
//  SCI Shutdown                                                //
//**************************************************************//
		Method(_Q27)				//-Shutdown
		{
			P8XH(0, 0x27)		//-CHECKPOST-		//-CHECKPOINT-
			//Store(106,\_TZ.TZ00.THPP)	//FBDBG
			//Notify(\_TZ.TZ00, 0x80)
		}
//**************************************************************//
//	Get LUX for Light Sensor reference variable                 //
//**************************************************************//
		Method(_Q30)
		{
			P8XH(0, 0x30)		//-CHECKPOST-
		}
//**************************************************************//
//  CPU Throttle disable                                        //
//**************************************************************//
		Method(_Q31)
		{
			P8XH(0, 0x31)		//-CHECKPOST-
/*
#if defined (ASL_ShuttleASLSMI_SUPPORT) && (ASL_ShuttleASLSMI_SUPPORT == 1) 
#if defined (ASL_Shuttle_Powerlimit_SMI_Support) && (ASL_Shuttle_Powerlimit_SMI_Support == 1) 
            UVAR(ASL_CPU_THROTTLE_LEVEL_VARIABLE_ADDRESS, 0, ASL_SetDataToVar)    
            Store (ASL_Powerlimit_SMI, IOB2)  
#endif            
#endif
*/
		}
//**************************************************************//
//  CPU Throttle level1                                         //
//**************************************************************//
		Method(_Q32)
		{
			P8XH(0, 0x32)		//-CHECKPOST-
/*			
#if defined (ASL_ShuttleASLSMI_SUPPORT) && (ASL_ShuttleASLSMI_SUPPORT == 1) 
#if defined (ASL_Shuttle_Powerlimit_SMI_Support) && (ASL_Shuttle_Powerlimit_SMI_Support == 1) 
            UVAR(ASL_CPU_THROTTLE_LEVEL_VARIABLE_ADDRESS, 1, ASL_SetDataToVar)    
		    Store (ASL_Powerlimit_SMI, IOB2)	
#endif            
#endif
*/
		}
//**************************************************************//
//  CPU Throttle level2                                         //
//**************************************************************//
		Method(_Q33)
		{
			P8XH(0, 0x33)		//-CHECKPOST-
/*			
#if defined (ASL_ShuttleASLSMI_SUPPORT) && (ASL_ShuttleASLSMI_SUPPORT == 1) 
#if defined (ASL_Shuttle_Powerlimit_SMI_Support) && (ASL_Shuttle_Powerlimit_SMI_Support == 1) 
            UVAR(ASL_CPU_THROTTLE_LEVEL_VARIABLE_ADDRESS, 2, ASL_SetDataToVar)    
		    Store (ASL_Powerlimit_SMI, IOB2)
#endif            
#endif
*/
		}
//**************************************************************//
//  CPU Throttle level3                                         //
//**************************************************************//
        Method(_Q34)
        {
            P8XH(0, 0x34)       //-CHECKPOST-
/*
#if defined (ASL_ShuttleASLSMI_SUPPORT) && (ASL_ShuttleASLSMI_SUPPORT == 1) 
#if defined (ASL_Shuttle_Powerlimit_SMI_Support) && (ASL_Shuttle_Powerlimit_SMI_Support == 1) 
            UVAR(ASL_CPU_THROTTLE_LEVEL_VARIABLE_ADDRESS, 3, ASL_SetDataToVar)    
            Store (ASL_Powerlimit_SMI, IOB2)
#endif            
#endif
*/
        }
//**************************************************************//
//  GPU Throttle disable                                        //
//**************************************************************//
		Method(_Q40)
		{
			P8XH(0, 0x40)		//-CHECKPOST-
//			Notify(\_SB.PCI0.PEG0.PEGP, 0xD1)  //[Shuttle] - Set dGPU DNotify Limit to D1(Unlimited)
		}
//**************************************************************//
//  GPU Throttle level1                                         //
//**************************************************************//
		Method(_Q41)
		{
			P8XH(0, 0x41)		//-CHECKPOST-
//			Notify(\_SB.PCI0.PEG0.PEGP, 0xD2)  //[Shuttle] - Set dGPU DNotify Limit to D2(50watts)
		}
//**************************************************************//
//  GPU Throttle level2                                         //
//**************************************************************//
		Method(_Q42)
		{
			P8XH(0, 0x42)		//-CHECKPOST-
//			Notify(\_SB.PCI0.PEG0.PEGP, 0xD4)  //[Shuttle] - Set dGPU DNotify Limit to D4(40watts)
		}
//**************************************************************//
//  GPU Throttle level3                                         //
//**************************************************************//
		Method(_Q43)
		{
			P8XH(0, 0x43)	
//			Notify(\_SB.PCI0.PEG0.PEGP, 0xD5)  //[Shuttle] - Set dGPU DNotify Limit to D5(35watts)
		}
//**************************************************************//
//	Event (Q_44)						                        //
//**************************************************************//
		Method(_Q44)
		{
			//P8XH(0, 0x44)	
//			Notify(\_SB.PCI0.GFX0, 0x00)        //Bus check for Intel display ports
//			Notify(\_SB.PCI0.PEG0.PEGP, 0x00)   //Bus check for NV display ports  
		}
//**************************************************************//
//	Event (Q_45)						                        //
//**************************************************************//
		Method(_Q45)
		{
			P8XH(0, 0x45)	
		}
//**************************************************************//
//	Event (Q_46)						                        //
//**************************************************************//
		Method(_Q46)
		{
			P8XH(0, 0x46)	
		}
//**************************************************************//
//	Event (Q_47)						                        //
//**************************************************************//
		Method(_Q47)
		{
			P8XH(0, 0x47)	
		}
//;#if defined(ASL_OSD_SUPPORT) && (ASL_OSD_SUPPORT == 1)  
#if 0
//**************************************************************//
//	OSD Event						                            //
//**************************************************************//
		Name(OSDT, 0)				//temp data
		Method(_Q53)
		{    
			P8XH(0,0x53)
/*
			Sleep(20)
			If(\_SB.PCI0.LPCB.EC0.FGEC) 
			{         // EC Ready
							Store( \_SB.PCI0.LPCB.EC0.OSDF, OSDT)
							\_SB.AMW0.WMBC(0, 3,  OSDT) 
							Store( 0, OSDT )
							Sleep(20)
							Store( 0, \_SB.PCI0.LPCB.EC0.OSDF) 
			}
*/
		}
#endif
//#if defined(ASL_PTS_WAK_SUPPORT) && (ASL_PTS_WAK_SUPPORT == 1)  
#if 0
/*
		Method(SSTS,1)
		{
		//Shuttle EC PTS event setting		
		// 1. If the Flash flag is ture, save the device status in the Cmos or Nvram.		
			UVAR(ASL_DEVICES_STATUS_VARIABLE_ADDRESS, \_SB.PCI0.LPCB.EC0.DEVS, ASL_SetDataToVar)  	
		  	UVAR(ASL_DEVICES_PRESENT_VARIABLE_ADDRESS, \_SB.PCI0.LPCB.EC0.DEXS, ASL_SetDataToVar)
		//2. Notify LID	re-set LID Status
            If(LAnd(LEqual(AIOF,0x0),LEqual(ASL_LID_DEVICE_SUPPORT,0x1)))
            {
			 If (LEqual(\_SB.PCI0.LPCB.EC0.LIDS , 1))
			 {
				\_SB.PCI0.GFX0.GLID(3)
			 }Else{
				\_SB.PCI0.GFX0.GLID(0)
			 }
			 Store(\_SB.PCI0.LPCB.EC0.LIDS, LIDS)
			 Notify(\_SB.LID1, 0x80)
			}	
		//3. Save the EC Silent mode flag to Cmos.		
			UVAR(ASL_SILENT_MODE_VARIABLE_ADDRESS, \_SB.PCI0.LPCB.EC0.XSLT, ASL_SetDataToVar)
			UVAR(ASL_KEYBOARD_BRIGHTNESS_LEVEL_VARIABLE_ADDRESS, \_SB.PCI0.LPCB.EC0.KBBL, ASL_SetDataToVar)            // ECRAM 04E5 to OEMVAR
			UVAR(ASL_FAN_PERFORMANCE_LEVEL_VARIABLE_ADDRESS, \_SB.PCI0.LPCB.EC0.FNLV, ASL_SetDataToVar)                // ECRAM 04E6 to OEMVAR
		}//Method(SPTS)

		Method(SSAK,1)
		{	
		//Shuttle EC WAK event setting
			Store(UVAR(ASL_DEVICES_STATUS_VARIABLE_ADDRESS, 0x00, ASL_GetDataFromVar),\_SB.PCI0.LPCB.EC0.DEVS)
			Store(UVAR(ASL_DEVICES_PRESENT_VARIABLE_ADDRESS, 0x00, ASL_GetDataFromVar),\_SB.PCI0.LPCB.EC0.DEXS)
			Store(UVAR(ASL_KEYBOARD_BRIGHTNESS_LEVEL_VARIABLE_ADDRESS, 0x00, ASL_GetDataFromVar),\_SB.PCI0.LPCB.EC0.KBBL)
			Store(UVAR(ASL_FAN_PERFORMANCE_LEVEL_VARIABLE_ADDRESS, 0x00, ASL_GetDataFromVar),\_SB.PCI0.LPCB.EC0.FNLV)
		// 1. Set the OS type to EC 0460h
			If (\_SB.PCI0.LPCB.EC0.FGEC)
			{
				Store(OSEC, XSEC)
			}
		//2. Notify LID	re-set LID Status
            If(LAnd(LEqual(AIOF,0x0),LEqual(ASL_LID_DEVICE_SUPPORT,0x1)))
            {
			    \_SB.PCI0.GFX0.GLID(3)
			    Store(\_SB.PCI0.LPCB.EC0.LIDS, LIDS)
			    Notify(\_SB.LID1, 0x80)
			}	
		//3. Notify Power Button.
			Notify(\_SB.PWRB,0x02)	
		//4. Check the Silent mode flag.
            #if defined (ASL_ShuttleASLSMI_SUPPORT) && (ASL_ShuttleASLSMI_SUPPORT == 1)
			If(UVAR(ASL_SILENT_MODE_VARIABLE_ADDRESS, 0x00, ASL_GetDataFromVar))
			{
				Store(0x01, XSLT)
			}
            #endif
		//5. Clean PCI PME status.
			NPME()
		//6. Reset PState and PL1/PL2 setting.
          	If (LAnd(CondRefOf(\_SB.PR00._PSS), CondRefOf(\_SB.PR00._PPC)))
          	{
				Store(0, \_SB.CPPC)	
				PNOT()
			}
		}//Method(SWAK)		
*/
#endif
	}// End of Device(EC0)
}


//#if defined(ASL_ACPI_POWER_DEVICE_SUPPORT) && (ASL_ACPI_POWER_DEVICE_SUPPORT == 1)   
#if 0
/*
Scope(\_SB)
{
   Mutex(MUEX, 0)	//EIP139494  It will stop at shutting down screen when there is EC driver ACPI error.
   Device(AC0)
   {
	Name(_HID, "ACPI0003")
	Name(_PCL, Package(){\_SB})  //Returns list of pointer to devices

	Method(_PSR)
	{
	  Acquire(MUEX, 0xFFFF)	//EIP139494  It will stop at shutting down screen when there is EC driver ACPI error.
    	  If(LEqual(\_SB.PCI0.LPCB.EC0.FGEC,0x00))
	  {
	     Store(0x01, Local0)
	  }
          Else		                // EC RAM OK
	  {
	     Store(\_SB.PCI0.LPCB.EC0.XCIN, Local0)
	     Sleep(20)
	  }
	  Release(MUEX)	//EIP139494  It will stop at shutting down screen when there is EC driver ACPI error.
	  Return(Local0)
	}			// END of _PSR
   }				// END of AC0
   
   Device(BAT0)			// Battery Pack 0 Device
   {
	Name(_HID,EISAID("PNP0C0A"))
	Name(_UID,0)
	Name(_PCL, Package(){\_SB})  //Returns list of pointer to devices

	Name(PAK0, Package()	// Batt Pack 0 Info
	    {
	    	0x00000000,     // DWORD Power Unit (mAh)
		0x00000C56,     // DWORD Design Capacity (2700mAh)
		0x00000C56,     // DWORD Last Full Charge Capacity
		0x00000000,     // DWORD Battery Technology (Primary NonRechg)
		0x00002A30,     // DWORD Design Voltage (10.8V)
		0x0000013B,     // DWORD Design Capacity of Warning Full/10
		0x0000009D,     // DWORD Design Capacity of Low (81mAh) Warn/2
		0x00000010,     // DWORD Battery Capacity Granularity 1 (Warn-Low)/100
		0x00000008,     // DWORD Battery Capacity Granularity 2 (Full-Warn)/5
		"standard",     // Model Number (Default is Standard)
		"00001",	// Serial Number
		"LiON",	        // Battery Type
		"OEM",          // OEM Information
	    }
	)			// END of PAK0

	Method(_BIF)		// Battery IdentIfication
	{ 
		Acquire(MUEX, 0xFFFF)	//EIP139494  It will stop at shutting down screen when there is EC driver ACPI error.
	     	Store("BIF1",Debug)
        	If(\_SB.PCI0.LPCB.EC0.FGEC)
        	{
			     Store(0x01, Index(PAK0,0) )			// Power Unit
			     Store(\_SB.PCI0.LPCB.EC0.XIF1, Index(PAK0,1) )	// Designed Capacity
			     Store(\_SB.PCI0.LPCB.EC0.XIF2, Local0)	      	// Last Full Charge Capacity
			     Store(local0, Index(PAK0,2) )		      	// Last Full Charge Capacity
			     Store(\_SB.PCI0.LPCB.EC0.XIF3, Index(PAK0,3) )	// Battery Technology
			     Store(\_SB.PCI0.LPCB.EC0.XIF4, Index(PAK0,4) )	// Designed Voltage
                 Store(0, Index(PAK0,5) )			// Designed warning level 0%
			     Store(0, Index(PAK0,6) )			// Designed Low level 0%	
			     Store(\_SB.PCI0.LPCB.EC0.XIF7, Index(PAK0,7) )	// Capacity granularity 1 
		}
		Release(MUEX)	//EIP139494  It will stop at shutting down screen when there is EC driver ACPI error.       
        Return(PAK0)
	}			// END of _BIF

	Name(BFB0, Package()	//Buffer for _BST for Batt Pack 1
		{
		 0x00000000, //DWORD Battery State
			     // Bit 0 : Discharging
			     // Bit 1 : Charging
			     // Bit 2 : Critical Energy State
		 0xffffffff, // DWORD Battery Present Rate
		 0x00001034, // DWORD Battery Remaining Capacity
		 0x00002A30, // DWORD Battery Present Voltage
		}
	)			// END of BFB0

	Method(_BST)		// Return Present Battery Status
	{
		Acquire(MUEX, 0xFFFF)	//EIP139494  It will stop at shutting down screen when there is EC driver ACPI error.
		Store("BST1 Start",Debug)
		If(\_SB.PCI0.LPCB.EC0.FGEC)
		{
			Store(\_SB.PCI0.LPCB.EC0.XST0, Index(BFB0, 0))
        	Store(\_SB.PCI0.LPCB.EC0.XST1, Index(BFB0, 1))  //brad 0323-06 battery can not read
			Store(\_SB.PCI0.LPCB.EC0.XST2, Index(BFB0, 2))
			Store(\_SB.PCI0.LPCB.EC0.XST3, Index(BFB0, 3)) // Set Remaining Capacity
		}
		Store("BST1 End",Debug)
		Release(MUEX)	//EIP139494  It will stop at shutting down screen when there is EC driver ACPI error.
		Return(BFB0)
	}			// END of _BST

	Method(_STA)
	{
		Store("BAT0_STA Start",Debug)
//#if defined(ASL_DETECT_BAT_SUPPORT) && (ASL_DETECT_BAT_SUPPORT == 1)  
#if 0
//		If( LAnd(LEqual(BAEX,0x0), LEqual(AIOF,0x1)) )
      If(LEqual(BAEX,0x0))
        {
  	        Return(0x00) 
 	    }
//		ElseIf(LAnd(LEqual(BAEX,0x0), LEqual(AIOF,0x0)))
//		{
//			Return(0x0B)
//		}Else
        Else
		{
			Acquire(MUEX, 0xFFFF)	//EIP139494  It will stop at shutting down screen when there is EC driver ACPI error.
			If(LEqual(\_SB.PCI0.LPCB.EC0.FGEC,0x00))
			{
		    		Return(0x0F)
			}
			ELSE			  // EC RAM OK
			{
		    		//Sleep(100)  //Test for Cold boot hang up at B3 (vista bar scane)
		    		Store(\_SB.PCI0.LPCB.EC0.XTIN,Local0)
        	} 
			Release(MUEX)	//EIP139494  It will stop at shutting down screen when there is EC driver ACPI error.
			If(Local0)		  // Battery Present ?
			{
				Return(0x1F)  // Battery exists
			}
			ELSE
			{
                P8XH(0, 0x03)       //-CHECKPOST-               
				Return(0x0F)  // Battery slot's present/Battery's not exist
			}
		} // BAEX
#endif
//#if defined(ASL_DETECT_BAT_SUPPORT) && (ASL_DETECT_BAT_SUPPORT == 0)
#if 0
                Return(0x1F)  // Battery exists
#endif
		Store("BAT0_STA END",Debug)
	}	// END of _STA


   }// END of BAT0 Device

} //end of Scope(\_SB) 
*/
#endif //#if defined(ASL_ACPI_POWER_DEVICE_SUPPORT) && (ASL_ACPI_POWER_DEVICE_SUPPORT == 1)   

