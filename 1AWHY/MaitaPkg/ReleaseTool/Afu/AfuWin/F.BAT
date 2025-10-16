@echo off
 Cls
 TTT.EXE /c
 If errorlevel 3 goto x64
 If errorlevel 2 goto x86
 Goto x86
:x86
AfuWin32.bat
 goto end
:x64
AfuWin64.bat
:end
