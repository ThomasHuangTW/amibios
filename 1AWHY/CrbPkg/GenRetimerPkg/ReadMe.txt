How to generate retimer FMP binary

1. Input your retimer FW in this folder and modify the ini file for generating retimerpayload binary 
a. If you use tbtretimer to flash retimer FW, please open RetimerPayloadConfig.ini.
If you use i2cretimer to flash retimer FW, please open TcI2cRetimerPayloadConfig.ini.
How to check the commands(tbtretimer/i2cretimer) that you use?
* TGL H,U,Y sku only support tbtretimer update, please use the command 'tbtretimer'. 

b. Chagne FileName for your Retimer Firmware and change FunNumber/PortNumber for your design
In RetimerPayloadConfig.ini,
* FunNumber    = 2  ; 2 or 3 on TGL. 2: For Retimer-1_BBR_TGL_CDR_A1_REV2_10.bin, 3: For Retimer-2_BBR_TGL_CDR_A1_REV2_10.bin
* PortNumber   = 0  ; 0 or 1 on TGL.
* FileName     = Retimer-1_BBR_TGL_CDR_A1_REV2_10.bin ; Indicates the filename of Retimer FW image under the same directory

In TcI2cRetimerPayloadConfig.ini,
* I2CAddr      = 85 ; 0x55, 0x58 for ICL
* FileName     = BBR_CDR_A1_ICL_PORTS_0_1_rev31_NOSEC_sign_REV2.bin ; Indicates the filename of Retimer FW image under the same directory

===================
===================
2. Open Cmd

===================
===================
3. Input your keys(TestCert.pem, TestRoot.pub.pem and TestSub.pub.pem) in this folder. If you don't have three keys, please go to GenFmpCapsuleKey folder and call GenKey.bat.
That will output those keys and one INC file. 
* Please use Python 3.8.1 or newer version for BinToPcd.pyc.
* Please install Visual C++ 2013 Redistributable Package (x86) for openssl
* Please update the Pcd value to the PCD PcdFmpDevicePkcs7CertBufferXdr in your project code according to the INC file.
If you make three keys by yourself, you need to call the command below to generate the INC file.
Command is
python "./Tools/BinToPcd.py" -i TestRoot.cer -p gFmpDevicePkgTokenSpaceGuid.PcdFmpDevicePkcs7CertBufferXdr -x -o TestRoot.cer.gFmpDevicePkgTokenSpaceGuid.PcdFmpDevicePkcs7CertBufferXdr.inc

===================
===================
4. Call GenCapsuleTbtRetimer.bat to generate retimer FMP binary. The different output binary depends on the different command.
If you use tbtretimer, it will output TglTbtRetimer_%RETIMER_VERSION_number%.cap.
If you use i2cretimer, it will output TglTcI2cRetimer_%RETIMER_VERSION_number%.cap.
Command is
GenCapsuleTbtRetimer.bat [tbtretimer/i2cretimer] [Version] [outputpath]

For example: GenCapsuleTbtRetimer.bat tbtretimer 1 ./

