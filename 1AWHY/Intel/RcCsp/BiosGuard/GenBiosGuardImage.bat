echo off
cls

REM Don't change below items
Set BiosGuardBatchConfig=BiosGuardBatchConfig.txt

REM Variable initial
Set BiosImageName=1AWHY.BIN
Set CRB_BOARD=0x11
Set BIOS_SVN=356352
Set BiosGuardMaxSectionSize=0x100000
Set BIOS_GUARD_SL2BIN=BIOSGuardSL2BIN.exe
Set BIOS_GUARD_PB=BIOSGuardPB.exe
Set BiosGuardPriKey=AmiModulePkg\BiosGuard\BiosGuardKeys\BiosGuardPrivate.key
Set PlatformID=TIGERLAKE
Set RecoveryImageSize=0x2020000
Set MeudBiosSize=0xC20000
Set MeAlignmentSize=0x620000
Set EcFwBinAlignmentSize=0x50000
Set EcFwBinPath=AmiModulePkg\BiosGuard\BiosGuardEcFwUpdate\DummyEcFw.bin
Set UseFTU=true
Set WorkPath=Build\AmiCrbMeRoms
Set FITC_ME_MAP=Build\AmiCrbMeRoms\BiosGuardMe.map
Set BUILD_BIOS_MAP=Build\BiosMap.map
Set MEFW_CAPSULE=Build\AmiCrbMeRoms\AutoMeud\MEFWSIGN.CAP

echo.
echo ##### AMI build BiosGuard image #####
echo.

REM Change directory to project root
cd ..\..\..\

REM Check necessary files
if not exist %BiosImageName% (
	echo Error:%BiosImageName% doesn't exist.
	goto END
)

if not exist %BiosGuardPriKey% (
	echo Error:%BiosGuardPriKey% doesn't exist.
	goto END
)

if exist %BiosGuardBatchConfig% (
	echo %BiosGuardBatchConfig% exist. Override default setting.

	FOR /F "usebackq tokens=1,2" %%G IN (%BiosGuardBatchConfig%) DO (
		if "%%G" EQU "BiosImageName" (
			Set BiosImageName=%%H
		) else if "%%G" EQU "CRB_BOARD" (
			Set /a CRB_BOARD=%%H
		) else if "%%G" EQU "BIOS_SVN" (
			Set /a BIOS_SVN=%%H
		) else if "%%G" EQU "BiosGuardMaxSectionSize" (
			Set /a BiosGuardMaxSectionSize=%%H
		) else if "%%G" EQU "BIOS_GUARD_SL2BIN" (
			Set BIOS_GUARD_SL2BIN=%%H
		) else if "%%G" EQU "BIOS_GUARD_PB" (
			Set BIOS_GUARD_PB=%%H
		) else if "%%G" EQU "BiosGuardPriKey" (
			Set BiosGuardPriKey=%%H
		) else if "%%G" EQU "PlatformID" (
			Set PlatformID=%%H
		) else if "%%G" EQU "RecoveryImageSize" (
			Set /a RecoveryImageSize=%%H
		) else if "%%G" EQU "MeudBiosSize" (
			Set /a MeudBiosSize=%%H
		) else if "%%G" EQU "MeAlignmentSize" (
			Set /a MeAlignmentSize=%%H
		) else if "%%G" EQU "EcFwBinAlignmentSize" (
			Set /a EcFwBinAlignmentSize=%%H
		) else if "%%G" EQU "EcFwBinPath" (
			Set EcFwBinPath=%%H
		) else if "%%G" EQU "UseFTU" (
            Set UseFtu=%%H
		) else if "%%G" EQU "MEFW_CAPSULE" (
            Set MEFW_CAPSULE=%%H
		)
	)
) else if not exist %BiosGuardBatchConfig% (
	echo %BiosGuardBatchConfig% doesn't exist. Use default settings.
	echo If you want to override default settings, please copy Intel\RcCsp\BiosGuard\%BiosGuardBatchConfig% to project root and modify it for your project.
)

REM Print variable value
echo.
echo ##### Variable settings begin #####
echo.
echo BiosImageName           = %BiosImageName%
echo CRB_BOARD               = %CRB_BOARD%
echo BIOS_SVN                = %BIOS_SVN%
echo BiosGuardMaxSectionSize = %BiosGuardMaxSectionSize%
echo BIOS_GUARD_SL2BIN       = %BIOS_GUARD_SL2BIN%
echo BIOS_GUARD_PB           = %BIOS_GUARD_PB%
echo BiosGuardPriKey         = %BiosGuardPriKey%
echo PlatformID              = %PlatformID%
echo RecoveryImageSize       = %RecoveryImageSize%
echo MeudBiosSize            = %MeudBiosSize%
echo MeAlignmentSize         = %MeAlignmentSize%
echo EcFwBinAlignmentSize    = %EcFwBinAlignmentSize%
echo EcFwBinPath             = %EcFwBinPath%
echo UseFtu                  = %UseFTU%
echo MEFW_CAPSULE            = %MEFW_CAPSULE%
echo.
echo ##### Variable settings end #####
echo.

if exist BiosMap.map (
	echo BiosMap.map exist. Override Build\BiosMap.map.
	echo If you don't want to override BiosMap.map, please remove BiosMap.map from project root folder.
	if not exist Build (
		mkdir Build
	)
	copy /y BiosMap.map Build\BiosMap.map
)


echo.
pause

REM 
copy /y %BiosImageName% Build\FITc_BIOS.rom

REM Prepare Build\BiosGuardVariable.txt
echo PlatformID %PlatformID% > Build\BiosGuardVariable.txt
echo RecoveryImageSize %RecoveryImageSize% >> Build\BiosGuardVariable.txt
echo BiosGuardPriKey %BiosGuardPriKey% >> Build\BiosGuardVariable.txt
echo MeudBiosSize %MeudBiosSize% >> Build\BiosGuardVariable.txt
echo MeAlignmentSize %MeAlignmentSize% >> Build\BiosGuardVariable.txt
echo EcFwBinAlignmentSize %EcFwBinAlignmentSize% >> Build\BiosGuardVariable.txt
REM TODO: remove REM of below line if BiosGuard module update to 14
REM echo EcFwBinPath %EcFwBinPath% >> Build\BiosGuardVariable.txt
echo UseFTU %UseFtu% >> Build\BiosGuardVariable.txt
echo MEFW_CAPSULE %MEFW_CAPSULE% >> Build\BiosGuardVariable.txt

REM ============================================================================
REM If need to Re-General IFWI bin please modify in here.

if %CRB_BOARD% equ 0x11 (
    REM call RomImage\TGL_UP3_Consumer_A\GenBiosBinary.bat
    REM call RomImage\TGL_UP3_Consumer_A_ES2\GenBiosBinary.bat
    REM call RomImage\TGL_UP3_Corporate_A_ES2\GenBiosBinary.bat
    call RomImage\TGL_UP3_Consumer_B_DDR4\GenBiosBinary.bat
    call RomImage\TGL_UP3_Corporate_B_DDR4\GenBiosBinary.bat
)
if %CRB_BOARD% equ 0x12 ( 
    REM call RomImage\TGL_UP3_Consumer_A\GenBiosBinary.bat
    REM call RomImage\TGL_UP3_Consumer_A_ES2\GenBiosBinary.bat
    REM call RomImage\TGL_UP3_Corporate_A_ES2\GenBiosBinary.bat
    call RomImage\TGL_UP3_Consumer_B_LP4x\GenBiosBinary.bat
    call RomImage\TGL_UP3_Corporate_B_LP4x\GenBiosBinary.bat
)
if %CRB_BOARD% equ 0x21 ( 
    REM call RomImage\TGL_UP4_Consumer_A\GenBiosBinary.bat
    call RomImage\TGL_UP4_Consumer_B\GenBiosBinary.bat
    call RomImage\TGL_UP4_Corporate_B\GenBiosBinary.bat
)
if %CRB_BOARD% equ 0x41 ( 
    call RomImage\TGL_H_Consumer\GenBiosBinary.bat
    call RomImage\TGL_H_Corporate\GenBiosBinary.bat
)

REM ============================================================================
REM Here for Re-General BIOS.bin to BiosGuard image.
if not exist Build\BiosMap.map (
	echo Error:Build\BiosMap.map doesn't exist.
	echo Re-General BiosMap.map
	call AmiModulePkg\BiosGuard\Tools\AutoCreateBiosGuard.exe --BiosMap -p Build\Platform.fdf -b Build\BuildBiosGuardmapElink.h -o %BUILD_BIOS_MAP%
)
    call Build\BuildBiosAreaPSL.bat

REM ============================================================================
REM Here for Re-General IFWI bins to BiosGuard images.
REM Will search %WorkPath%\*.map then use this map and bin to create BiosGuardImage.
 For %%j in (%WorkPath%\*.map) do (
    copy /y %%j %WorkPath%\BiosGuardMe.map
    echo %WorkPath%\%%~nj.bin %%~nj.bin > Build\BiosGuardName.txt
	call AmiModulePkg\BiosGuard\Tools\AutoCreateBiosGuard.exe --MeBiosMap -b %BUILD_BIOS_MAP% -f %FITC_ME_MAP% -m Build\BuildBiosGuardMemapElink.h -o Build\MeBiosMap.map
	call Build\BuildBiosGuardPSL.bat
	del Build\BiosGuardName.txt
	del %WorkPath%\BiosGuardMe.map
 )

 :END
cd Intel\RcCsp\BiosGuard