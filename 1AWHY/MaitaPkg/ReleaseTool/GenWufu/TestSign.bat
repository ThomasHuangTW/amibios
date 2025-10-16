REM %1 X64_SUPPORT
:: Make Test Sign
set Path=d:\Tools\Windows Kits\10\bin\x86;C:\Program Files (x86)\Windows Kits\8.1\bin\x86;C:\Program Files (x86)\Windows Kits\8.0

:CheckWDK8
if exist "d:\Tools\Program Files (x86)\Windows Kits\8.0\bin\x86" goto MakeTestSign

:CheckWDK8_1
if exist "d:\Tools\Program Files (x86)\Windows Kits\8.1\bin\x86" goto MakeTestSign
goto MakeTestSign

:CheckWDK10
if not exist "d:\Tools\Program Files (x86)\Windows Kits\10\bin\x86" goto MakeTestSign

:ERROR
echo Please install WDK10 or WDK8.1 or WDK 8
goto End

:MakeTestSign
echo on
set BatchPath=%~dp0
cd %BatchPath%
Set X64_SUPPORT=%1

IF "%X64_SUPPORT%" == "1" (
 Inf2Cat.exe /driver:"%CD%" /os:8_x64
) ELSE (
 Inf2Cat.exe /driver:"%CD%" /os:8_x86
)

signtool.exe sign /fd sha256 /f fwu.pfx /p 123 "%CD%\firmware.cat"

:End

