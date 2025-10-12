//***********************************************************************
//*                                                                     *
//*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
//*                                                                     *
//*      All rights reserved. Subject to AMI licensing agreement.       *
//*                                                                     *
//***********************************************************************

#include <Protocol/AMIPostMgr.h>

//{ 17ABBBCB-533A-4A4F-A99E-53CE10188E43 }
#define SPS_FW_RECOVERY_UPDATE_PROTOCOL_GUID \
    { 0x17ABBBCB, 0x533A, 0x4A4F, 0xA9, 0x9E, 0x53, 0xCE, 0x10, 0x18, 0x8E, 0x43 }
//{ 9F8B1DEF-B62B-45F3-8282-BFD7EA19801B }
#define ME_FW_CAPSULE_FIRMWARE_VOLUME_GUID \
    { 0x9F8B1DEF, 0xB62B, 0x45F3, 0x82, 0x82, 0xBF, 0xD7, 0xEA, 0x19, 0x80, 0x1B }

typedef struct _SPS_FW_RECOVERY_UPDATE_PROTOCOL  SPS_FW_RECOVERY_UPDATE_PROTOCOL;

typedef 
EFI_STATUS
(EFIAPI *SPS_FW_RECOVERY_FUNC) (
    IN  SPS_FW_RECOVERY_UPDATE_PROTOCOL *This,
    IN  VOID                            *ImageBuffer,
    IN  UINT32                          RegionMap
);

typedef struct _SPS_FW_RECOVERY_UPDATE_PROTOCOL {
    SPS_FW_RECOVERY_FUNC        SpsRecovery;
    AMI_POST_MANAGER_PROTOCOL   *AmiPostMgr;
};
