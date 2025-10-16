@echo off

Set ReleaseFolderName=%1
Set PROJECT_TAG=%2
Set BinfileName=%3
Set X64_SUPPORT=%4
Set OutputRomImageName=%5
REM Set RecoveryBiosName=%6
REM Set BuildTestBios=%?
REM Set MeType=%?
REM Set TestVersion=%?

echo ==============================================================
echo ===================Creating Release Package ==================
echo ==============================================================
REM ====== Go to the location of this batch ======
cd %~dp0

REM ====== OemMDGPkg\ReleaseTool =======
Set ReleaseTool=%CD%
echo %ReleaseTool%

REM ====== OemMDGPkg\ReleaseTool\PackTool\7-Zip =======
Set Go7zipPath=%CD%\PackTool\7-Zip
echo %Go7zipPath%

REM ====== OemMDGPkg\ReleaseTool\PackTool\7zSFX =======
Set Go7zSFXPath=%CD%\PackTool\7zSFX
echo %Go7zSFXPath%

REM ====== OemMDGPkg\ReleaseTool\PackTool\7zSFX =======
Set CheckSumToolPath=%CD%\PackTool\Checksum
echo %CheckSumToolPath%
cd ..\..\
Set ProjectRoot=%CD%
REM ====Check & Create "ReleasePkg" Folder====
cd %ProjectRoot%
if Not exist  ReleasePkg mkdir ReleasePkg
if Not exist  ReleasePkg\%PROJECT_TAG% mkdir ReleasePkg\%PROJECT_TAG%
Set ReleasePackageRootFolder=ReleasePkg\%PROJECT_TAG%
cd  %ReleasePackageRootFolder%

REM ====Save PkgRootPath====
SET PkgRootPath=%CD%
echo %PkgRootPath%

cd %PkgRootPath%


echo ===============Creating Release Package Start================

if exist %PkgRootPath%\%ReleaseFolderName% rmdir %PkgRootPath%\%ReleaseFolderName% /S /Q
REM if Not exist %PkgRootPath%\%ReleaseFolderName% mkdir %PkgRootPath%\%ReleaseFolderName%
mkdir %PkgRootPath%\%ReleaseFolderName%
cd  %PkgRootPath%\%ReleaseFolderName%


if Not exist %PkgRootPath%\%ReleaseFolderName% (
    echo ===============Creating Release Package Fail============
    goto end
)

echo === Copy BIOS Bin File to Release Folder ===

Set TargetBin=%BinfileName%

REM copy /a /b $(OUTPUT_IMAGE_DIR)$(PATH_SLASH)AMI_GLK_SPI_8mb.bin   %PkgRootPath%\%ReleaseFolderName%\%TargetBin%
copy /a /b %ProjectRoot%\%OutputRomImageName%   %PkgRootPath%\%ReleaseFolderName%\%TargetBin%


echo ==== Do the checksum 32 ======
    copy %CheckSumToolPath%\checksum.EXE %PkgRootPath%\%ReleaseFolderName%
    if exist %PkgRootPath%\%ReleaseFolderName%\checksum.txt del /Q %PkgRootPath%\%ReleaseFolderName%\checksum.txt
    call checksum.EXE %BinfileName% >> checksum.txt
    del /Q checksum.EXE

echo ==== Create ROM Directory ====
    if Not exist %PkgRootPath%\%ReleaseFolderName%\BIOS_ROM mkdir %PkgRootPath%\%ReleaseFolderName%\BIOS_ROM
    copy /a /b %PkgRootPath%\%ReleaseFolderName%\%TargetBin% %PkgRootPath%\%ReleaseFolderName%\BIOS_ROM
    copy /a /b %PkgRootPath%\%ReleaseFolderName%\checksum.txt %PkgRootPath%\%ReleaseFolderName%\BIOS_ROM
    del /Q checksum.txt
    
echo ==== Create Recovery file ====
 REM Set Recovery_file=CRISIS.BIN
    REM if exist %ProjectRoot%\%Recovery_file% (
 REM if Not exist %PkgRootPath%\%ReleaseFolderName%\RECOVERY mkdir %PkgRootPath%\%ReleaseFolderName%\RECOVERY
    REM  copy %PkgRootPath%\%ReleaseFolderName%\%TargetBin% %PkgRootPath%\%ReleaseFolderName%\RECOVERY\%Recovery_file%
 REM copy %ProjectRoot%\%TargetBin% %PkgRootPath%\%ReleaseFolderName%\RECOVERY\%Recovery_file%
 REM copy %ReleaseTool%\PackTool\Readme.txt %PkgRootPath%\%ReleaseFolderName%\RECOVERY /a /b
    REM )
        
IF "%X64_SUPPORT%" == "1" (

    echo ======== Create AfuEfi Directory ==============
    if Not exist %PkgRootPath%\%ReleaseFolderName%\AfuEfi mkdir %PkgRootPath%\%ReleaseFolderName%\AfuEfi
    REM Copy afu tools to \AfuEfi
    copy %ReleaseTool%\Afu\AfuEfi\64 %PkgRootPath%\%ReleaseFolderName%\AfuEfi /a /b
    
    REM  Copy BIOS Bin Files to \AfuEfi
    copy /a /b %PkgRootPath%\%ReleaseFolderName%\%TargetBin% %PkgRootPath%\%ReleaseFolderName%\AfuEfi
    
    REM  Create and Copy Afu64.nsh file to \AfuEfi
    REM ECHO afuefix64.efi %TargetBin% /p /n /r /capsule /reboot>>%PkgRootPath%\%ReleaseFolderName%\AfuEfi\Afu64.nsh
    ECHO afuefix64.efi %TargetBin% /p /n /r /capsule>>%PkgRootPath%\%ReleaseFolderName%\AfuEfi\Afu64.nsh
    
    echo ======== Create FptEfi Directory =============
    if Not exist %PkgRootPath%\%ReleaseFolderName%\FptEfi mkdir %PkgRootPath%\%ReleaseFolderName%\FptEfi
    REM Copy fpt tools to \FptEfi
    copy  %ReleaseTool%\FPT\EFI64 %PkgRootPath%\%ReleaseFolderName%\FptEfi /a /b
    
    REM  Copy BIOS Bin Files to \FptEfi
    copy /a /b %PkgRootPath%\%ReleaseFolderName%\%TargetBin% %PkgRootPath%\%ReleaseFolderName%\FptEfi

    REM  Create and Copy Fpt64.nsh file to \FptEfi
    ECHO fpt.efi -f %TargetBin% >>%PkgRootPath%\%ReleaseFolderName%\FptEfi\Fpt64.nsh
    ECHO fpt.efi -greset >>%PkgRootPath%\%ReleaseFolderName%\FptEfi\Fpt64.nsh
    
REM )

    echo ======== Create AfuWin Directory =============
    if Not exist %PkgRootPath%\%ReleaseFolderName%\temp mkdir %PkgRootPath%\%ReleaseFolderName%\temp
    if Not exist %PkgRootPath%\%ReleaseFolderName%\AfuWin mkdir %PkgRootPath%\%ReleaseFolderName%\AfuWin
    copy %ReleaseTool%\Afu\AfuWin %PkgRootPath%\%ReleaseFolderName%\temp /a /b
    copy %PkgRootPath%\%ReleaseFolderName%\%TargetBin% %PkgRootPath%\%ReleaseFolderName%\temp /a /b
    REM ECHO afuwinx64.exe  %TargetBin% /p /n /r /x /capsule /reboot>>%PkgRootPath%\%ReleaseFolderName%\temp\temp.txt
    ECHO afuwinx64.exe  %TargetBin% /p /n /b /r >>%PkgRootPath%\%ReleaseFolderName%\temp\temp.txt
    ECHO FPTW64.exe /f %TargetBin% -ec >>%PkgRootPath%\%ReleaseFolderName%\temp\temp2.txt

    echo === Create .exe file ===

    cd %PkgRootPath%\%ReleaseFolderName%\temp
    
    copy /b /a Start.txt + temp.txt  Start.txt 
    copy /b /a Start.txt + Middle.txt  Start.txt 
    copy /b /a Start.txt + temp2.txt  Start.txt 
    copy /b /a Start.txt + End.txt  Start.txt 
    copy Start.txt AfuWin64.bat /a /b
    del /Q  Start.txt
    del /Q  End.txt
    del /Q  temp.txt
    del /Q  temp2.txt
    del /Q  Middle.txt
    
    %Go7zipPath%\7z.exe a -t7z %BinfileName%.7z
    copy %PkgRootPath%\%ReleaseFolderName%\temp\%BinfileName%.7z  %PkgRootPath%\%ReleaseFolderName%\AfuWin\%BinfileName%.7z
    cd %PkgRootPath%\%ReleaseFolderName%
    REM del /S /Q %PkgRootPath%\%ReleaseFolderName%\temp
    rmdir %PkgRootPath%\%ReleaseFolderName%\temp /S /Q
    
    cd  %PkgRootPath%\%ReleaseFolderName%\AfuWin
    echo on
    call %Go7zSFXPath%\Package.bat %PkgRootPath% %ReleaseFolderName% AfuWin %BinfileName%


    echo ======== Create FptWin Directory =============
    if Not exist %PkgRootPath%\%ReleaseFolderName%\temp mkdir %PkgRootPath%\%ReleaseFolderName%\temp
    if Not exist %PkgRootPath%\%ReleaseFolderName%\FptWin mkdir %PkgRootPath%\%ReleaseFolderName%\FptWin
    copy %ReleaseTool%\FPT\WINDOWS64 %PkgRootPath%\%ReleaseFolderName%\temp /a /b
    copy %PkgRootPath%\%ReleaseFolderName%\%TargetBin% %PkgRootPath%\%ReleaseFolderName%\temp /a /b
    
    ECHO AFUWINx64.exe %TargetBin% /D >>%PkgRootPath%\%ReleaseFolderName%\temp\temp1.txt
    ECHO FPTW64.exe /f %TargetBin% >>%PkgRootPath%\%ReleaseFolderName%\temp\temp2.txt
    
    echo === Create .exe file ===

    cd %PkgRootPath%\%ReleaseFolderName%\temp
    copy /b /a Start.txt + temp1.txt  Start.txt 
    copy /b /a Start.txt + Middle.txt  Start.txt 
    copy /b /a Start.txt + temp2.txt  Start.txt 
    copy /b /a Start.txt + End.txt  Start.txt 
    copy Start.txt FptWin64.bat /a /b
    del /Q  Start.txt
    del /Q  Middle.txt
    del /Q  End.txt
    del /Q  temp1.txt
    del /Q  temp2.txt
    
    REM copy Start.txt+temp.txt temp.bat /a /b
    REM copy temp.bat+End.bat FptWin64.bat /a /b
    
    %Go7zipPath%\7z.exe a -t7z %BinfileName%.7z
    REM copy %PkgRootPath%\%ReleaseFolderName%\temp\%BinfileName%_%MeType%.7z %PkgRootPath%\%ReleaseFolderName% /a /b
    copy %PkgRootPath%\%ReleaseFolderName%\temp\%BinfileName%.7z  %PkgRootPath%\%ReleaseFolderName%\FptWin\%BinfileName%.7z
    cd   %PkgRootPath%\%ReleaseFolderName%
    REM del /S /Q %PkgRootPath%\%ReleaseFolderName%\temp
    rmdir %PkgRootPath%\%ReleaseFolderName%\temp /S /Q
    
    cd  %PkgRootPath%\%ReleaseFolderName%\FptWin
    echo on
    call %Go7zSFXPath%\Package.bat %PkgRootPath% %ReleaseFolderName% FptWin %BinfileName%
)
    
echo ======== Delete unuse file ===========
if exist %PkgRootPath%\%ReleaseFolderName%\%TargetBin% del %PkgRootPath%\%ReleaseFolderName%\%TargetBin%
if exist %ProjectRoot%\%Recovery_file% del %ProjectRoot%\%Recovery_file%


echo =================Creating Release Package End========================
    
 cd %~dp0
:end
