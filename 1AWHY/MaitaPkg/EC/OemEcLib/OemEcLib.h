
#ifndef _EC_LIB_H_
#define _EC_LIB_H_

//
// Timeout if EC command/data fails
//
#define OEMEC_TIME_OUT      0x20000

//
// The Keyboard and System management Controller (EC) implements a standard 8042 keyboard
// controller interface at ports 0x60/0x64 and a ACPI compliant system management controller
// at ports 0x62/0x66. Port 0x66 is the command and status port, port 0x62 is the data port.
// 
#define D_60_PORT           0x60
#define C_64_PORT           0x64
#define D_62_PORT           0x62
#define C_66_PORT           0x66

#define SYSTEM_PLATFORM_COMMAND               0x90        // Form Factor command
typedef enum
{
    SYSTEM_PLATFORM_NOTEBOOK = 0,                           // Notebook < 18"
    SYSTEM_PLATFORM_AIO_1819,                               // AIO - 18", 19"
    SYSTEM_PLATFORM_AIO_23,                                 // AIO - 23"
    SYSTEM_PLATFORM_SFF,                                    // Small form factor
    SYSTEM_PLATFORM_UNKNOWN,                                // Unknown
} SYSTEM_PLATFORM_TYPE;

//
// Status Port 0x62
//
//#define OEMEC_OVR_TMP       0x80    // Current CPU temperature exceeds the threshold
#define OEMEC_SMI_EVT       0x40    // SMI event is pending
#define OEMEC_SCI_EVT       0x20    // SCI event is pending
#define OEMEC_BURST         0x10    // EC is in burst mode or normal mode
#define OEMEC_CMD           0x08    // Byte in data register is command/data
#define OEMEC_IGN           0x04    // Ignored
#define OEMEC_IBF           0x02    // Input buffer is full/empty
#define OEMEC_OBF           0x01    // Output buffer is full/empty

//
//ECRAM 0x047B Device status
//
#define EC_P4_DEVICES_STATUS              0x7B
#define   EC_P4_WLAN_STS                  BIT7        // 1: ON  0:Off
#define   EC_P4_3G4G_STS                  BIT6        // 1: ON  0:Off
#define   EC_P4_BLUETOOTH_STS             BIT5        // 1: ON  0:Off
#define   EC_P4_WEBCAM_STS                BIT4        // 1: ON  0:Off
#define   EC_P4_TV_TUNER                  BIT3        // 1: ON  0:Off
#define   EC_P4_TOUCH_PAD_STS             BIT1        // 0: ON  1:Off
#define   EC_P4_BIOS_WRITE_DONE           BIT0

//ECRAM 0x0490 System Power Source
#define EC_P4_SYSTEM_PWR_SOURCE           0x90
#define   EC_P4_AC_PRESENT                BIT0
#define   EC_P4_BATTERY_PRESENT           BIT1

//
//ECRAM 0x04AB Battery Percentage
//
#define EC_P4_BATTERY_PERCENTAGE          0xAB

// [20140211 DH01+] Implement new EC command for MB and docking EC version shown in setup main page. >>>
//
// Command 0x66
//
#define MB_EC_VER			0xA8
#define DOCKING_EC_VER		0xA9
// [20140211 DH01+] <<<


#define Read_EC		     	0x80
#define Write_EC			0x81


#define  PCI_CFG_IO_INDEX 0xCF8
#define  PCI_CFG_IO_DATA  0xCFC

#define  V_ACPI_TIMER_MAX_VALUE  0x01000000

#define  PCI_CFG_IO_BUS             16
#define  PCI_CFG_IO_DEVICE          11
#define  PCI_CFG_IO_FUNCTION        8

#define  PCI_BUS_NUMBER_ICH             0x00
#define  PCI_DEVICE_NUMBER_ICH_LPC      0x1F
#define  R_ICH_LPC_ACPI_BASE            0x40

#define R_ACPI_PM1_TMR  0x08

#define S3TYPE                             0x5a
#define FASTBOOT                           0x04

#define Enable_Fastboot_Interface        0x50
#define Disable_Fastboot_Interface       0x51
#define Enable_Normalboot_Interface      0x52
#define Remove_Fastboot                  0x53


//
// Common Define of ITE's Design
//
#define ITE_SET_INDEX_OFFSET	0xA2
#define ITE_SET_INDEX_PAGE		0xA3
#define ITE_READ_DATA_CMD	0xA4
#define ITE_WRITE_DATA_CMD	0xA5

//
// Port 64 Commonad
//
#define KBC_Version         0xA2    // Bit[7:6]= V , V=0~3
                                    // Bit[5:0]= WX, WX=0~63 [0~3Fh]
#define KBC_SubVersion      0xC5    // 0-FFh 
#define KBC_BacklightOn     0x85    // Backlight Enable
#define KBC_BacklightOff    0x86

//
// Common Define of Maita's Design
//

#define ECNAME_SPACE		0x04

#define SetEcINDEX		    0xA2
#define SetEcPAGE	    	0xA3
#define ReadEcPAGE	 	    0xA4
#define WriteEcPAGE		    0xA5

EFI_STATUS
OemSendEcCommand (
  UINT8   PORT,
  UINT8   Command
  );

EFI_STATUS
OemSendEcData (
  UINT8   PORT,
  UINT8   Data
  );

EFI_STATUS
OemReceiveEcData (
  UINT8   PORT,
  UINT8   *Data
 );

EFI_STATUS
OemWait4EcObe (
  UINT8   PORT
 );

EFI_STATUS
OemWait4EcIbe (
        UINT8   PORT
 );

EFI_STATUS
OemSetECRAM(
  UINT8   PORT,
  UINT8   Address,
  UINT8   Data
);

EFI_STATUS
OemGetECRAM(
  UINT8   PORT,
  UINT8   Address,
  UINT8   *Data
);

EFI_STATUS
OemEcCommandData(
    UINT8   PORT,
    UINT8   Command,
    UINT8   Data
);

EFI_STATUS
OemSetECRAMPage(
  UINT8   PORT,
  UINT8   Page,
  UINT8   Address,
  UINT8   Data
);

EFI_STATUS
OemGetECRAMPage(
  UINT8   PORT,
  UINT8   Page,
  UINT8   Address,
  UINT8   *Data
);

BOOLEAN
IsAIO();

#endif
