//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

#ifndef _AMI_REDFISH_VLAN_LIB_H_
#define _AMI_REDFISH_VLAN_LIB_H_

#define REDFISH_VLAN_CONFIG_PROTOCOL_V1 1
#define ID_LENGTH 27

typedef struct _REDFISH_VLAN_CONFIG_DATA REDFISH_VLAN_CONFIG_DATA;
typedef struct _EFI_REDFISH_VLAN_CONFIG_PROTOCOL EFI_REDFISH_VLAN_CONFIG_PROTOCOL;

#pragma pack(1)

struct _REDFISH_VLAN_CONFIG_DATA {
    EFI_MAC_ADDRESS     MacAddress;
    UINT16              VLANID;
    UINT8               VLANEnable;
    CHAR8               ID[ID_LENGTH];
};

#pragma pack()

typedef struct {        
    EFI_MAC_ADDRESS     MacAddress;
    UINT16              VLANID;
    CHAR8               ID[ID_LENGTH];
}REDFISH_VLAN_MASTER_DATA;

typedef struct {
    UINT16              IDIndex;    // Holding the Last Assigned ID Address
    REDFISH_VLAN_MASTER_DATA IDArray;
}REDFISH_VLAN_CONFIG_MASTER;


/**
  Function to set the redfish vlan data to global variable.

  @param[in]    This            Redfish Vlan Protocol.
  @param[in]    VLANConfigData  Buffer which contains the array of redfish vlan config data.          
  @param[in]    DataSize		Size of the buffer which contains the array of redfish vlan config data.          

  @retval EFI_SUCCESS           Redfish Vlan Data set Successfully.
  @retval Others                Fail to set Redfish Vlan Data.

**/
typedef
EFI_STATUS        
(EFIAPI *EFI_REDFISH_VLAN_CONFIG_SET_DATA) (
 IN EFI_REDFISH_VLAN_CONFIG_PROTOCOL    *This,
 IN REDFISH_VLAN_CONFIG_DATA            *VLANConfigData,
 IN UINTN                               DataSize
);
 
/**
  Function to get the redfish vlan data available in the global variable.

  @param[in] 	 This  				Buffer which contains the array of redfish vlan config data.          
  @param[out]    VLANConfigData     Vlan Id to be checked.
  @param[out]    DataSize           Vlan Id to be checked.
  
  @retval EFI_SUCCESS           Redfish Vlan Data obtained Successfully.
  @retval Others                Failed to get Redfish Vlan Data.

**/

typedef
EFI_STATUS
(EFIAPI *EFI_REDFISH_VLAN_CONFIG_GET_DATA) (
        IN EFI_REDFISH_VLAN_CONFIG_PROTOCOL      *This,  
        OUT REDFISH_VLAN_CONFIG_DATA             **VLANConfigData,
        OUT UINTN                                *DataSize
     ) ;

struct _EFI_REDFISH_VLAN_CONFIG_PROTOCOL {
     UINTN                                      Version;
     EFI_REDFISH_VLAN_CONFIG_SET_DATA           SetData;
     EFI_REDFISH_VLAN_CONFIG_GET_DATA           GetData;
 };

/**
  Convert the mac address into a hexadecimal encoded "-" seperated string.

  @param[in]  Mac     The mac address.
  @param[in]  Len     Length in bytes of the mac address.
  @param[in]  VlanId  VLAN ID of the network device.
  @param[out] Str     The storage to return the mac string.

**/

VOID
MacAddrToStr (
  IN  EFI_MAC_ADDRESS  *Mac,
  IN  UINT32           Len,
  IN  UINT16           VlanId,
  OUT CHAR16           *Str
  );

#endif

