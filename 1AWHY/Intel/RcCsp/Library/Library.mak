#***********************************************************************
#*                                                                     *
#*   Copyright (c) 1985-2020, American Megatrends International LLC.   *
#*                                                                     *
#*      All rights reserved. Subject to AMI licensing agreement.       *
#*                                                                     *
#***********************************************************************

#/** @file RcCsp.mak
#    Make file for RcCsp.
#*/

Prepare :   CopySetupHeaderFiles

CopySetupHeaderFiles:
ifneq ($(wildcard $(BUILD_DIR)$(PATH_SLASH)Register),$(BUILD_DIR)$(PATH_SLASH)Register)
	$(MKDIR) $(BUILD_DIR)$(PATH_SLASH)Register
endif
ifneq ($(wildcard $(BUILD_DIR)$(PATH_SLASH)Library),$(BUILD_DIR)$(PATH_SLASH)Library)
	$(MKDIR) $(BUILD_DIR)$(PATH_SLASH)Library
endif
ifneq ($(wildcard $(BUILD_DIR)$(PATH_SLASH)Ppi),$(BUILD_DIR)$(PATH_SLASH)Ppi)
	$(MKDIR) $(BUILD_DIR)$(PATH_SLASH)Ppi
endif
ifneq ($(wildcard $(BUILD_DIR)$(PATH_SLASH)Protocol),$(BUILD_DIR)$(PATH_SLASH)Protocol)
	$(MKDIR) $(BUILD_DIR)$(PATH_SLASH)Protocol
endif
ifneq ($(wildcard $(BUILD_DIR)$(PATH_SLASH)Pch$(PATH_SLASH)IncludePrivate),$(BUILD_DIR)$(PATH_SLASH)Pch$(PATH_SLASH)IncludePrivate)
	$(MKDIR) $(BUILD_DIR)$(PATH_SLASH)Pch$(PATH_SLASH)IncludePrivate
endif
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Cpu$(PATH_SLASH)Include$(PATH_SLASH)Register$(PATH_SLASH)CommonMsr.h $(BUILD_DIR)$(PATH_SLASH)Register$(PATH_SLASH)CommonMsr.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Cpu$(PATH_SLASH)IncludePrivate$(PATH_SLASH)Library$(PATH_SLASH)MsrFruLib.h $(BUILD_DIR)$(PATH_SLASH)Library$(PATH_SLASH)MsrFruLib.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Fru$(PATH_SLASH)TglCpu$(PATH_SLASH)IncludePrivate$(PATH_SLASH)Register$(PATH_SLASH)CpuPcieRegs.h $(BUILD_DIR)$(PATH_SLASH)Register$(PATH_SLASH)CpuPcieRegs.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Fru$(PATH_SLASH)TglCpu$(PATH_SLASH)IncludePrivate$(PATH_SLASH)Register$(PATH_SLASH)ItbtPcieRegs.h $(BUILD_DIR)$(PATH_SLASH)Register$(PATH_SLASH)ItbtPcieRegs.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Include$(PATH_SLASH)Hda.h $(BUILD_DIR)$(PATH_SLASH)Hda.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)SystemAgent$(PATH_SLASH)IncludePrivate$(PATH_SLASH)SaNvsAreaDef.h $(BUILD_DIR)$(PATH_SLASH)SaNvsAreaDef.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Include$(PATH_SLASH)Library$(PATH_SLASH)SerialIoAccessLib.h $(BUILD_DIR)$(PATH_SLASH)Library$(PATH_SLASH)SerialIoAccessLib.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Include$(PATH_SLASH)Library$(PATH_SLASH)GpioConfig.h $(BUILD_DIR)$(PATH_SLASH)Library$(PATH_SLASH)GpioConfig.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Include$(PATH_SLASH)Library$(PATH_SLASH)PchPcrLib.h $(BUILD_DIR)$(PATH_SLASH)Library$(PATH_SLASH)PchPcrLib.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Include$(PATH_SLASH)Ppi$(PATH_SLASH)Wdt.h $(BUILD_DIR)$(PATH_SLASH)Ppi$(PATH_SLASH)Wdt.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Include$(PATH_SLASH)Protocol$(PATH_SLASH)Wdt.h $(BUILD_DIR)$(PATH_SLASH)Protocol$(PATH_SLASH)Wdt.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Include$(PATH_SLASH)Library$(PATH_SLASH)MeChipsetLib.h $(BUILD_DIR)$(PATH_SLASH)Library$(PATH_SLASH)MeChipsetLib.h
	$(CP) Intel$(PATH_SLASH)ClientOneSiliconPkg$(PATH_SLASH)Pch$(PATH_SLASH)IncludePrivate$(PATH_SLASH)PchNvsAreaDef.h $(BUILD_DIR)$(PATH_SLASH)Pch$(PATH_SLASH)IncludePrivate$(PATH_SLASH)PchNvsAreaDef.h

