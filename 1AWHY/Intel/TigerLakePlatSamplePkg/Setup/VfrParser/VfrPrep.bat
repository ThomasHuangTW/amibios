@echo off
set VFRPP=%2
set COMMON_PP_FLAGS_NO_LINE_DIRECTIVE=/nologo /EP /TC
set SETUP_DEFINITIONS_HEADER_FILE=%~5
set VFR_RULEFILE=%1
set VFR_DIR=%4
set VFR_PREPROCESSOR_PATH=Intel\TigerLakePlatSamplePkg\Setup\VfrParser\

if not exist (%VFR_DIR%) mkdir %VFR_DIR%
copy Intel\TigerLakePlatSamplePkg\Setup\* %VFR_DIR%\
copy Build\Token.h %VFR_DIR%\
attrib -r %VFR_DIR%

for /f "delims= " %%i in (%3) do (
  for %%A in ("%%i") do (
    %VFR_PREPROCESSOR_PATH%VfrPreprocessor.exe %VFR_RULEFILE% %WORKSPACE%\%VFR_DIR%\%%~nxA
    %VFRPP% %COMMON_PP_FLAGS_NO_LINE_DIRECTIVE% /FIToken.h %SETUP_DEFINITIONS_HEADER_FILE% %VFR_BUILD_OPTIONS% %DSC_SIPKG_FEATURE_BUILD_OPTIONS% %WORKSPACE%\%VFR_DIR%\%%~nA.hfrtg > %WORKSPACE%\%VFR_DIR%\%%~nA.iii
    if errorlevel 1 (
      echo --- %%~nxA Preprocess failed!! ---
      set exitCode=1
      exit /b %exitCode%
    )
    %VFR_PREPROCESSOR_PATH%VfrPreprocessor.exe -D %WORKSPACE%\%VFR_DIR%\%%~nA.iii
    echo %WORKSPACE%\%VFR_DIR%\%%~nxA >> Build\listOfVfi_Prep.txt
  )
)

