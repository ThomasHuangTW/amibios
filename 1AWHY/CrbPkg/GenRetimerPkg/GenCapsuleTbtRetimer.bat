@REM
@REM Usage:
@REM   GenCapsuleTbtRetimer.bat [I2c/Tbt retimer] [Retimer Version] [Output Path]
@REM   I2c/Tbt retimer : i2cretimer or tbtretimer
@REM   Retimer Version : Retimer FW version in DEC format
@REM   Output Path     : The path for output Capsule image.
@REM
@echo off
setlocal

@set RETIMER_VERSION_DEC=%2
@set RETIMER_VERSION_HEX=%2
@set FMP_CAPSULE_OUTPUT_DIR=%3
@set BUILD_TBTRETIMER_CAPSULE=FALSE
@set FMP_KEY_CRT=TestCert.pem
@set FMP_KEY_ROOT_PUBLIC=TestRoot.pub.pem
@set FMP_KEY_SUB_PUBLIC=TestSub.pub.pem

:CmdLineParse
@if /I "tbtretimer" == "%1" (
  set BUILD_TBTRETIMER_CAPSULE=TRUE
)else if /I "i2cretimer" == "%1" (
  set BUILD_I2CRETIMER_CAPSULE=FALSE
)else (
@echo.
@echo Invalid input arguments: %1
@echo.
  goto CapsuleFail
)

@REM
@REM Check Keys before building Capsules
@REM
if not exist %FMP_KEY_CRT% ( goto NoKeys )
if not exist %FMP_KEY_ROOT_PUBLIC% ( goto NoKeys )
if not exist %FMP_KEY_SUB_PUBLIC% ( goto NoKeys )

@REM
@REM Check binaries before building Capsules
@REM
:CheckRetimerImage
@REM Skip checking Retimer config image if it's not requested.
if "%BUILD_TBTRETIMER_CAPSULE%" == "FALSE"  (
  goto CheckI2cRetimerImage
)

@REM
@REM Setup enviroment variables
@REM
set FMP_CAPSULE_VENDOR=Intel
set FMP_CAPSULE_GUID=EED54281-1C11-4358-BF5A-F64995FBF11B
set FMP_CAPSULE_FILE=TglTbtRetimer_%RETIMER_VERSION_DEC%.cap
set FMP_CAPSULE_VERSION=0x%RETIMER_VERSION_HEX%
set FMP_CAPSULE_STRING=0.0.0.%RETIMER_VERSION_DEC%
set FMP_CAPSULE_NAME="Intel TBT Retimer %FMP_CAPSULE_STRING%"
set FMP_CAPSULE_LSV=0x00000000
set FMP_CAPSULE_PAYLOAD=RetimerPayload.bin

@REM
@REM Delete files if exist
@REM
del %FMP_CAPSULE_OUTPUT_DIR%\%FMP_CAPSULE_FILE% 1>NUL 2>&1
del %FMP_CAPSULE_PAYLOAD% 1>NUL 2>&1

@REM
@REM Create Retimer payload binary and check it
@REM
call python ./Tools/GenRetimerPayloadHeader.py RetimerPayloadConfig.ini
if not exist %FMP_CAPSULE_PAYLOAD% goto NoPayloadBinary

@REM
@REM Sign capsule using OpenSSL with EDK II Test Certificate
@REM
call python ./Tools/GenerateCapsule.py ^
  --encode ^
  -v ^
  --guid %FMP_CAPSULE_GUID% ^
  --fw-version %FMP_CAPSULE_VERSION% ^
  --lsv %FMP_CAPSULE_LSV% ^
  --capflag PersistAcrossReset ^
  --capflag InitiateReset ^
  --signing-tool-path=./Tools/OpenSSL ^
  --signer-private-cert=TestCert.pem ^
  --other-public-cert=TestSub.pub.pem ^
  --trusted-public-cert=TestRoot.pub.pem ^
  -o %FMP_CAPSULE_FILE% ^
  %FMP_CAPSULE_PAYLOAD%

MD %FMP_CAPSULE_OUTPUT_DIR%
copy %FMP_CAPSULE_FILE% %FMP_CAPSULE_OUTPUT_DIR%\%FMP_CAPSULE_FILE%

@echo.
@echo Capsule build is completed.
@echo.
goto CapsuleBuildDone

:CheckI2cRetimerImage
@REM
@REM Setup enviroment variables
@REM
set FMP_CAPSULE_VENDOR=Intel
set FMP_CAPSULE_GUID=9FE02F9C-5BDA-4971-A918-B79451B43E43
set FMP_CAPSULE_FILE=TglTcI2cRetimer_%RETIMER_VERSION_DEC%.cap
set FMP_CAPSULE_VERSION=0x%RETIMER_VERSION_HEX%
set FMP_CAPSULE_STRING=0.0.0.%RETIMER_VERSION_DEC%
set FMP_CAPSULE_NAME="Intel TcI2c Retimer %FMP_CAPSULE_STRING%"
set FMP_CAPSULE_LSV=0x00000000
set FMP_CAPSULE_PAYLOAD=RetimerPayload.bin

@REM
@REM Delete files if exist
@REM
@del %FMP_CAPSULE_OUTPUT_DIR%\%FMP_CAPSULE_FILE% 1>NUL 2>&1
@del %FMP_CAPSULE_PAYLOAD% 1>NUL 2>&1

@REM
@REM Create Retimer payload binary and check it
@REM
call python ./Tools/GenTcI2cRetimerPayloadHeader.py TcI2cRetimerPayloadConfig.ini
if not exist %FMP_CAPSULE_PAYLOAD% goto NoPayloadBinary

@REM
@REM Sign capsule using OpenSSL with EDK II Test Certificate
@REM
call python ./Tools/GenerateCapsule.py ^
  --encode ^
  -v ^
  --guid %FMP_CAPSULE_GUID% ^
  --fw-version %FMP_CAPSULE_VERSION% ^
  --lsv %FMP_CAPSULE_LSV% ^
  --capflag PersistAcrossReset ^
  --capflag InitiateReset ^
  --signing-tool-path=./Tools/OpenSSL ^
  --signer-private-cert=TestCert.pem ^
  --other-public-cert=TestSub.pub.pem ^
  --trusted-public-cert=TestRoot.pub.pem ^
  -o %FMP_CAPSULE_FILE% ^
  %FMP_CAPSULE_PAYLOAD%

MD %FMP_CAPSULE_OUTPUT_DIR%
copy %FMP_CAPSULE_FILE% %FMP_CAPSULE_OUTPUT_DIR%\%FMP_CAPSULE_FILE%

@echo.
@echo Capsule build is completed.
@echo.
goto CapsuleBuildDone


@REM
@REM ============ Error handle ============
@REM
:NoKeys
@echo.
@echo Please input three keys(TestCert.pem, TestSub.pub.pem and TestRoot.pub.pem) in this folder. Or you can call GenKey.bat in GenFmpCapsuleKey. 
@echo.
@echo Capsule build is failed.
@echo.
goto CapsuleBuildDone

:NoPayloadBinary
@echo.
@echo Please input retimer FW in this folder. And follow step 1 of ReadMe file to set it up.
@echo.
@echo Capsule build is failed.
@echo.
goto CapsuleBuildDone

:CapsuleFail
@echo.
@echo Usage:
@echo   GenCapsuleTbtRetimer.bat [I2c/Tbt retimer] [Retimer Version] [Output Path]
@echo   I2c/Tbt Retimer : i2cretimer or tbtretimer
@echo   Retimer Version : Retimer FW version in DEC format
@echo   Output Path     : The path for output Capsule image.
@echo.

:CapsuleBuildDone