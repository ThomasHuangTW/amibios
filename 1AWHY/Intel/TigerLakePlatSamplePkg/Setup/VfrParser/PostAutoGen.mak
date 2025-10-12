
include AmiPkg/Configuration/utilities.mak
include Build/Token.mak

# Set target debug type based on SDL token DEBUG_MODE
ifeq ($(DEBUG_MODE), 1)
 TARGET	= DEBUG
else
 TARGET	= RELEASE
endif	#ifeq ($(DEBUG_MODE), 1)

SETUP_DEFINITIONS := $(foreach DIR, $(notdir $(filter %.vfi %.hfr, $(subst \,/,$(SETUP_DEFINITIONS)))), $(BUILD_DIR)/$(DIR)) $(filter-out %.vfi %.hfr,$(subst \,/,$(SETUP_DEFINITIONS)))
# Let Main.hfr to the latest for Setup Main menu.
SETUP_DEFINITIONS := $(filter-out %Main.hfr,$(SETUP_DEFINITIONS)) $(filter %Main.hfr,$(SETUP_DEFINITIONS))
ifeq ($(BUILD_OS), $(BUILD_OS_WINDOWS))
SETUP_DEFINITIONS_HEADER_FILE := $(patsubst %.h, /FI../../%.h,$(filter %.h, $(subst \,/,$(SETUP_DEFINITIONS))))
else
SETUP_DEFINITIONS_HEADER_FILE := $(patsubst %.h, -include %.h,$(filter %.h, $(subst \,/,$(SETUP_DEFINITIONS))))
endif
AMI_LIST_OF_VfI:=@Elink(PLATFORM_VFR_FILES_LIST, "$(BUILD_DIR)/@Child ", "", "")
AMI_LIST_OF_PreVfI:=@Elink(PLATFORM_VFR_FILES_LIST, "$(VFR_PREPARSER_RCSETUP)/@Child ", "", "")
AMI_LIST_OF_VfI2:=@Elink(PLATFORM_VFR_FILES_LIST, "$(RC_SETUP_DIR)/@Child ", "", "")

ifneq ($(DSC_SIPKG_FEATURE_BUILD_OPTIONS),"")
### Set SiPkg Build Option Arguments ###
export DSC_SIPKG_FEATURE_BUILD_OPTIONS
endif

ifeq ($(BUILD_OS), $(BUILD_OS_WINDOWS))
VFR_PARSER_TOOL_PATH=$(VFR_PARSER)
VFR_PRE_PARSER_TOOL=VfrPreprocessor.exe
VFR_OS_COMPILER="$(CCX64DIR)"\cl.exe /nologo /EP /TC /FIToken.h /FI..$(PATH_SLASH)VfrSetupStrPcdDefs.h $(SETUP_DEFINITIONS_HEADER_FILE)
VFR_PARSER_TOOL=VfrParser.exe
VFR_DIR_CP=$(CP)
VFR_WRITE_ACCESS=attrib -r
else
VFR_PARSER_TOOL_PATH=$(VFR_PARSER)
VFR_PRE_PARSER_TOOL=VfrPreprocessor
VFR_OS_COMPILER=-gcc -x c -E -P -include $(BUILD_DIR)$(PATH_SLASH)Token.h -include $(BUILD_DIR)$(PATH_SLASH)VfrSetupStrPcdDefs.h $(SETUP_DEFINITIONS_HEADER_FILE)
VFR_PARSER_TOOL=VfrParser
VFR_DIR_CP=$(CP) -r
VFR_WRITE_ACCESS=chmod ugo+w -R
endif

define PostAutoGenProcessVfrPreParser

	$(VFR_PARSER_TOOL_PATH)$(PATH_SLASH)$(VFR_PRE_PARSER_TOOL) $(VFR_RULE_FILE) $(1) -P
	$(VFR_OS_COMPILER) $(VFR_BUILD_OPTIONS) $(DSC_SIPKG_FEATURE_BUILD_OPTIONS) $(subst .hfr,.hfrtg,$(1)) > $(subst .hfr,.iii,$(1))
	$(VFR_PARSER_TOOL_PATH)$(PATH_SLASH)$(VFR_PRE_PARSER_TOOL) -D $(subst .hfr,.iii,$(1))
endef

define PostAutoGenProcessVfrParser

	$(VFR_PARSER_TOOL_PATH)$(PATH_SLASH)$(VFR_PARSER_TOOL) $(1) -o$(BUILD_DIR)$(PATH_SLASH) -i$(2) -c
endef

define VfrPostAutoGenLock

	$(ECHO) VfrPostAutoGenLockFileCreated
	$(ECHO) VfrPostAutoGenLock > $(BUILD_DIR)$(PATH_SLASH)VfrPostAutoGenLock.txt
endef

define VfrPostAutoGenUnLock

	$(ECHO) VfrPostAutoGenLockFileRemoved
	$(RM) $(BUILD_DIR)$(PATH_SLASH)VfrPostAutoGenLock.txt
endef

.PHONY : all
all: VfrPostAutoGenProcess


VfrPostAutoGenProcess: 
ifneq ($(BUILD_OS), $(BUILD_OS_WINDOWS))
	chmod +x $(VFR_PARSER_TOOL_PATH)$(PATH_SLASH)$(VFR_PRE_PARSER_TOOL)
	chmod +x $(VFR_PARSER_TOOL_PATH)$(PATH_SLASH)$(VFR_PARSER_TOOL)
endif

ifeq ("$(wildcard $(VFR_PREPARSER_RCSETUP)$(PATH_SLASH)VfrPostAutoGenDone.txt)","")

	$(call VfrPostAutoGenLock)
	$(ECHO) Start Vfr post autogen tasks
	$(ECHO) VfrPostAutoGenDone > $(VFR_PREPARSER_RCSETUP)$(PATH_SLASH)VfrPostAutoGenDone.txt
	$(GAWK) -f $(VFR_PARSER)$(PATH_SLASH)SearchPcd.txt $(BUILD_DIR)$(PATH_SLASH)$(PLATFORM_NAME)$(PATH_SLASH)$(TARGET)_$(TOOL_CHAIN_TAG)$(PATH_SLASH)X64$(PATH_SLASH)Build$(PATH_SLASH)Setup$(PATH_SLASH)DEBUG$(PATH_SLASH)SetupStrDefs.h > $(BUILD_DIR)$(PATH_SLASH)VfrSetupStrPcdDefs.h
	$(foreach DIR, $(notdir $(filter %.vfi %.hfr, $(subst \,/,$(SETUP_DEFINITIONS)))), $(call PostAutoGenProcessVfrPreParser, $(VFR_PREPARSER_RCSETUP)$(PATH_SLASH)$(DIR)))
	$(foreach DIR, $(notdir $(filter %.vfi %.hfr, $(subst \,/,$(SETUP_DEFINITIONS)))), $(call PostAutoGenProcessVfrParser,$(VFR_PREPARSER_RCSETUP)$(PATH_SLASH)$(DIR),$(BUILD_DIR)$(PATH_SLASH)FileMapping.txt))
	$(call VfrPostAutoGenUnLock)
endif