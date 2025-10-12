@echo off

setlocal enabledelayedexpansion

SET ORIGINAL_PATH=%cd%
SET ROMIMAGE_PATH=%cd%

if not "%1" == "" (
    SET ROMIMAGE_PATH=%ROMIMAGE_PATH%\%1
)

pushd %ORIGINAL_PATH%

cd %ROMIMAGE_PATH%

attrib /S /D -r

if exist AmiCrbKeys (
    echo AmiCrbKeys
) else (
    mkdir AmiCrbKeys
)

if not exist ..\AmiChipsetModulePkg\FIT\BootGuardKeys\KmPEM.key (
    if not exist AmiCrbKeys\ami_crb_priv_key.pem (
        openssl\openssl.exe genrsa -passout pass:P@ssw0rd -out AmiCrbKeys\ami_crb_priv_key.pem 3072
    ) else (
        call openssl\openssl.exe rsa -in AmiCrbKeys\ami_crb_priv_key.pem -check
        if !ERRORLEVEL! NEQ 0 (
            echo Transfor key format from DER to PEM.
            openssl\openssl.exe rsa -inform der -in AmiCrbKeys\ami_crb_priv_key.pem -outform pem -out AmiCrbKeys\ami_crb_priv_key.pem
        ) 
    )
) else (
    copy ..\AmiChipsetModulePkg\FIT\BootGuardKeys\KmPEM.key AmiCrbKeys\ami_crb_priv_key.pem
    call openssl\openssl.exe rsa -in AmiCrbKeys\ami_crb_priv_key.pem -check
    echo !ERRORLEVEL!
    if !ERRORLEVEL! NEQ 0 (
        echo Transfor key format from DER to PEM.
        openssl\openssl.exe rsa -inform der -in AmiCrbKeys\ami_crb_priv_key.pem -outform pem -out AmiCrbKeys\ami_crb_priv_key.pem
    )        
)
openssl\openssl.exe rsa -in AmiCrbKeys\ami_crb_priv_key.pem -pubout -out AmiCrbKeys\ami_crb_pub_key.pem

popd
