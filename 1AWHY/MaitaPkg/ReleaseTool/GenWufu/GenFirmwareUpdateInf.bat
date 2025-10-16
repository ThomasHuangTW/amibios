echo on
::  %1  X64_SUPPORT
::  %2  WUFU_DATE
::  %3  WUFU_BIOS_VERSION_INF
::  %4  WUFU_BIOS_GUID_INF
::  %5  WUFU_DRIVER_VERSION
::  %6  WUFU_Provider
::  %7  WUFU_MfgName
::  %8  WUFU_FirmwareDesc
echo =======================  Generatiing FirmwareUpdate.inf  ======================
Set X64_SUPPORT=%1
Set WUFU_DATE=%2
Set WUFU_BIOS_VERSION_INF=%3
Set WUFU_BIOS_GUID_INF=%4
Set WUFU_DRIVER_VERSION=%5
Set WUFU_Provider=%6
Set WUFU_MfgName=%7
Set WUFU_FirmwareDesc=%8
echo on

IF "%X64_SUPPORT%" == "1" (
 Set TemplateName=TemplateX64.inf
) ELSE (
 Set TemplateName=Template.inf
)
Set LocalPath=%~dp0
cd  %LocalPath%

if exist FirmwareUpdate.inf del /Q FirmwareUpdate.inf

echo on
call SearchReplace.bat BIOSVERION %WUFU_BIOS_VERSION_INF% %TemplateName% >Temp.inf
call SearchReplace.bat WUFUDATE %WUFU_DATE% Temp.inf >Temp2.inf
call SearchReplace.bat WUFUGUID %WUFU_BIOS_GUID_INF% Temp2.inf >Temp3.inf
call SearchReplace.bat WUFUDRIVERVERSION %WUFU_DRIVER_VERSION% Temp3.inf >Temp4.inf
call SearchReplace.bat WUFU_Provider %WUFU_Provider% Temp4.inf >Temp5.inf
call SearchReplace.bat WUFU_MfgName %WUFU_MfgName% Temp5.inf >Temp6.inf
call SearchReplace.bat WUFU_FirmwareDesc %WUFU_FirmwareDesc% Temp6.inf >FirmwareUpdate.inf
del /Q Temp.inf
del /Q Temp2.inf
del /Q Temp3.inf
del /Q Temp4.inf
del /Q Temp5.inf
del /Q Temp6.inf

echo ========Generating FirmwareUpdate.inf  is Completed !============
REM ====Check & Create ReleasePkg ====
echo off
:End
