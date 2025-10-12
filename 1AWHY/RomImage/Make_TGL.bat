pushd %~dp0
if exist ..\Build\AmiCrbMeRoms (
    RD /Q /S ..\Build\AmiCrbMeRoms\
)

::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
::          Please select SerialSku to GenBiosBinary          ::
::            SerialSku=0xFF for all of images (Default)      ::
::            SerialSku=0x10 for TGL UP3 images.              ::
::            SerialSku=0x20 for TGL UP4 images.              ::
::            SerialSku=0x40 for TGL H images.                ::
::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
set SerialSku=0xFF


::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
::     Automatic to check Debug mode / Release mode           ::
::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
if exist ..\Build\Token.mak (
  for /f "tokens=1,2,3" %%a in (..\Build\Token.mak) do (
    if %%a == DEBUG_MODE (
      set Debugmode=%%c
      goto :Findout
    )
  )
) else (
  set Debugmode=0
)

:Findout
echo %Debugmode%

set RunTglUP3=False
set RunTglUP4=False
set RunTglH=False

if %SerialSku% equ 0xFF (
  set RunTglUP3=True
  set RunTglUP4=True
  set RunTglH=True
) else if %SerialSku% equ 0x10 (
  set RunTglUP3=True
) else if %SerialSku% equ 0x20 (
  set RunTglUP4=True
) else if %SerialSku% equ 0x40 (
  set RunTglH=True
)

::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
::          Consumer/Corporate TGL Non TraceHub         ::
::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
if %RunTglUP3% equ True (
  call GenBiosBinary.bat TGL_UP3_Consumer_B\TGL_UP3_Cons_B_DDR4.xml
  call GenBiosBinary.bat TGL_UP3_Consumer_B\TGL_UP3_Cons_B_LP4x.xml
  call GenBiosBinary.bat TGL_UP3_Corporate_B\TGL_UP3_Corp_B_DDR4.xml
  call GenBiosBinary.bat TGL_UP3_Corporate_B\TGL_UP3_Corp_B_LP4x.xml
  call GenBiosBinary.bat TGL_UP3_Refresh_Consumer_C\TGL_UP3_Refresh_Cons_C_DDR4.xml
  call GenBiosBinary.bat TGL_UP3_Refresh_Consumer_C\TGL_UP3_Refresh_Cons_C_LP4x.xml
)
if %RunTglUP4% equ True (
  call GenBiosBinary.bat TGL_UP4_Consumer_B\TGL_UP4_Cons_B.xml
  call GenBiosBinary.bat TGL_UP4_Corporate_B\TGL_UP4_Corp_B.xml
)
if %RunTglH% equ True (
  call GenBiosBinary.bat TGL_H_Consumer\TGL_H_Cons_Cfg1.xml
  call GenBiosBinary.bat TGL_H_Consumer\TGL_H_Cons_Cfg4.xml
  call GenBiosBinary.bat TGL_H_Corporate\TGL_H_Corp_Cfg1.xml
  call GenBiosBinary.bat TGL_H_Corporate\TGL_H_Corp_Cfg4.xml
  call GenBiosBinary.bat TGL_H_Consumer_B\TGL_H_Cons_B_Cfg1.xml
  call GenBiosBinary.bat TGL_H_Consumer_B\TGL_H_Cons_B_Cfg4.xml
  call GenBiosBinary.bat TGL_H_Corporate_B\TGL_H_Corp_B_Cfg1.xml
  call GenBiosBinary.bat TGL_H_Corporate_B\TGL_H_Corp_B_Cfg4.xml
)

::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
::          Consumer/Corporate TGL TraceHub             ::
::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
if %Debugmode% == 1 (
  if %RunTglUP3% equ True (
    call GenBiosBinary.bat TGL_UP3_Consumer_B\TGL_UP3_Cons_B_DDR4_TraceHub.xml
    call GenBiosBinary.bat TGL_UP3_Consumer_B\TGL_UP3_Cons_B_LP4x_TraceHub.xml
    call GenBiosBinary.bat TGL_UP3_Corporate_B\TGL_UP3_Corp_B_DDR4_TraceHub.xml
    call GenBiosBinary.bat TGL_UP3_Corporate_B\TGL_UP3_Corp_B_LP4x_TraceHub.xml
    call GenBiosBinary.bat TGL_UP3_Refresh_Consumer_C\TGL_UP3_Refresh_Cons_C_DDR4_TraceHub.xml
    call GenBiosBinary.bat TGL_UP3_Refresh_Consumer_C\TGL_UP3_Refresh_Cons_C_LP4x_TraceHub.xml
  )
  if %RunTglUP4% equ True (
    call GenBiosBinary.bat TGL_UP4_Consumer_B\TGL_UP4_Cons_B_TraceHub.xml
    call GenBiosBinary.bat TGL_UP4_Corporate_B\TGL_UP4_Corp_B_TraceHub.xml
  )
  if %RunTglH% equ True (
    call GenBiosBinary.bat TGL_H_Consumer\TGL_H_Cons_Cfg1_TraceHub.xml
    call GenBiosBinary.bat TGL_H_Consumer\TGL_H_Cons_Cfg4_TraceHub.xml
    call GenBiosBinary.bat TGL_H_Corporate\TGL_H_Corp_Cfg1_TraceHub.xml
    call GenBiosBinary.bat TGL_H_Corporate\TGL_H_Corp_Cfg4_TraceHub.xml
    call GenBiosBinary.bat TGL_H_Consumer_B\TGL_H_Cons_B_Cfg1_TraceHub.xml
    call GenBiosBinary.bat TGL_H_Consumer_B\TGL_H_Cons_B_Cfg4_TraceHub.xml
    call GenBiosBinary.bat TGL_H_Corporate_B\TGL_H_Corp_B_Cfg1_TraceHub.xml
    call GenBiosBinary.bat TGL_H_Corporate_B\TGL_H_Corp_B_Cfg4_TraceHub.xml
  )
)

call CleanUp.bat
popd
