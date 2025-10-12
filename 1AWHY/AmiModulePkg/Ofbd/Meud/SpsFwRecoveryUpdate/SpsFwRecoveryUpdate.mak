#***********************************************************************
#*                                                                     *
#*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
#*                                                                     *
#*      All rights reserved. Subject to AMI licensing agreement.       *
#*                                                                     *
#***********************************************************************

Prepare : $(BUILD_DIR)$(PATH_SLASH)SpsFwRecoveryUpdate.inf

$(BUILD_DIR)$(PATH_SLASH)SpsFwRecoveryUpdate.inf : $(BUILD_DIR)$(PATH_SLASH)Token.h $(SPS_FW_RECOVERY_UPDATE_DIR)$(PATH_SLASH)SpsFwRecoveryUpdate.mak 
	$(ECHO)  \
"$(EOL)\
$(EOL)\
[Defines]$(EOL)\
  INF_VERSION                    = 0x00010005$(EOL)\
  BASE_NAME                      = SpsFwRecoveryUpdate$(EOL)\
  FILE_GUID                      = DF5F39EC-79F3-446A-B109-E35337CBE9F4$(EOL)\
  MODULE_TYPE                    = DXE_DRIVER$(EOL)\
  VERSION_STRING                 = 1.0$(EOL)\
  PI_SPECIFICATION_VERSION       = 0x0001000A$(EOL)\
  ENTRY_POINT                    = SpsFwRecoveryUpdateEntry$(EOL)\
$(EOL)\
#$(EOL)\
# The following information is for reference only and not required by the build tools.$(EOL)\
#$(EOL)\
#  VALID_ARCHITECTURES           = IA32 X64 IPF EBC$(EOL)\
#$(EOL)\
$(EOL)\
[Sources]$(EOL)\
  ../$(SPS_FW_RECOVERY_UPDATE_DIR)/SpsFwRecoveryUpdate.c$(EOL)\
$(EOL)\
[Packages] $(EOL)\
  MdePkg/MdePkg.dec$(EOL)\
  AmiCompatibilityPkg/AmiCompatibilityPkg.dec$(EOL)\
  AmiModulePkg/AmiModulePkg.dec$(EOL)\
  $(subst $(SPACE),$(EOL)$(SPACE),$(SpsFwRecoveryUpdatePackages))$(EOL)\
  $(EOL)\
[LibraryClasses]$(EOL)\
  AmiDxeLib$(EOL)\
  UefiDriverEntryPoint$(EOL)\
  MemoryAllocationLib$(EOL)\
  UefiLib$(EOL)\
  $(EOL)\
[Depex]$(EOL)\
	$(subst $(SPACE),$(EOL)$(SPACE),$(SpsFwRecoveryUpdateDepex))$(EOL)\
$(EOL)"\
> $(BUILD_DIR)$(PATH_SLASH)SpsFwRecoveryUpdate.inf