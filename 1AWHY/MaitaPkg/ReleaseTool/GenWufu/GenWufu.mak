.PHONY : GenWufu
End: GenWufu
TARGET_FOLDER := ReleasePkg$(PATH_SLASH)$(PROJECT_TAG)$(PATH_SLASH)$(ST_RELEASE_PACKAGE_NAME)
GenWufu:
	@echo -------- [Shuttle Auto Generating WuFu Files] Start --------.
ifeq ($(GenWufuFile), 1)
     # Generating FirmwareUpdate.inf
	call $(GenWufu_DIR)$(PATH_SLASH)GenFirmwareUpdateInf.bat $(X64_SUPPORT) $(TODAY) $(WUFU_BIOS_VERSION_INF) $(WUFU_BIOS_GUID_INF) $(WUFU_DRIVER_VERSION) $(WUFU_Provider) $(WUFU_MfgName) $(WUFU_FirmwareDesc)

	@echo ----- Create Wufu Folder.
	if not exist ReleasePkg $(MKDIR) ReleasePkg
	if not exist ReleasePkg $(MKDIR) ReleasePkg$(PATH_SLASH)$(PROJECT_TAG)
	if not exist ReleasePkg$(PATH_SLASH)$(PROJECT_TAG)$(PATH_SLASH)$(ST_RELEASE_PACKAGE_NAME) $(MKDIR) $(TARGET_FOLDER)
	if not exist $(TARGET_FOLDER)$(PATH_SLASH)WUFU $(MKDIR) $(TARGET_FOLDER)$(PATH_SLASH)WUFU
	@echo ----- Copy FirmwareUpdate.inf.
	if exist $(TARGET_FOLDER)$(PATH_SLASH)WUFU $(CP) $(GenWufu_DIR)$(PATH_SLASH)FirmwareUpdate.inf   $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)FirmwareUpdate.inf
    # Copy Capsule Bin File  to ..\xxx\WUFU and rename to Firmware.bin.
	$(CP) /a /b $(wildcard $(PROJECT_TAG).bin) $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)Firmware.bin

    # Copy Batch File to ..\xxx\WUFU
	$(CP) /a /b $(GenWufu_DIR)$(PATH_SLASH)TestSign.bat $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)

    # Copy Essential Files to ..\xxx\WUFU
	$(CP) $(GenWufu_DIR)$(PATH_SLASH)fwu.cer $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)
	$(CP) $(GenWufu_DIR)$(PATH_SLASH)fwu.pfx $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)
	$(CP) $(GenWufu_DIR)$(PATH_SLASH)fwu.pvk $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)
	$(CP) $(GenWufu_DIR)$(PATH_SLASH)SignTool.exe $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)

    # Start to mak test sign procedure
	call  $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)TestSign.bat $(X64_SUPPORT)

    # Delete temp files
	$(RM) $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)TestSign.bat
	$(RM) $(TARGET_FOLDER)$(PATH_SLASH)WUFU$(PATH_SLASH)SignTool.exe
	if exist $(GenWufu_DIR)$(PATH_SLASH)FirmwareUpdate.inf $(RM) $(GenWufu_DIR)$(PATH_SLASH)FirmwareUpdate.inf
endif
	@echo -------- [Shuttle Auto Generating WuFu Files] End --------.
