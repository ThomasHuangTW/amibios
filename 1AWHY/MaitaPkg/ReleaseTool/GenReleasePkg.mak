.PHONY : STGenReleasePkg

End : STGenReleasePkg
TestStr := Test
STGenReleasePkg:
	@echo ----- Generate release Package.
ifeq ($(AutoGenReleasePkg),1)
#  ifeq ($(BuildTestBios),1)
#	call $(GenReleasePkg_DIR)$(PATH_SLASH)GenReleasePkg.bat $(RELEASE_PACKAGE_NAME) $(PROJECT_TAG) $(BIOS_BIN_NAME) $(X64_SUPPORT) $(OFFICIAL_RELEASE) $(TestStr) $(TEST_VERSION) 
#  endif

  ifeq ($(BuildReleaseBios),1)
	call $(GenReleasePkg_DIR)$(PATH_SLASH)GenReleasePkg.bat $(RELEASE_PACKAGE_NAME) $(PROJECT_TAG) $(BIOS_BIN_NAME) $(X64_SUPPORT) $(OUTPUT_ROMIMAGE_NAME)
  endif
endif
#**********************************************************************
#**                                                                  **
#**        (C)Copyright 1985-2013, American Megatrends, Inc.         **
#**                                                                  **
#**                       All Rights Reserved.                       **
#**                                                                  **
#**             6145-F Northbelt Pkwy, Norcross, GA 30071            **
#**                                                                  **
#**                       Phone: (770)-246-8600                      **
#**                                                                  **
#**********************************************************************
#**********************************************************************
