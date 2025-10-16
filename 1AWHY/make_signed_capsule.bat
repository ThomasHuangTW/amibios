@echo ---- FwCapsule: build extended rom map 'RomLayoutEx.bin':
FWBuild Build\TigerLake\RELEASE_VS2015\FV\AMIROM.fd /s /m Build\RomLayoutEx.bin

@echo ----MOD_FWCAPSULE_HDR_FFS: update 'AMIROM.fd' with extended rom map 'RomLayoutEx.bin':
AmiCryptoPkg\Utils\CryptoCon -m -r Build\RomLayoutEx.bin -c Keys\FW\priKey -k Keys\FW\priKey -f Build\TigerLake\RELEASE_VS2015\FV\AMIROM.fd -o Build\TigerLake\RELEASE_VS2015\FV\AMIROM.fd

@echo ---- Create signed BIOS image '1AWHY.BIN':
AmiCryptoPkg\Utils\CryptoCon -c Keys\FW\priKey -k Keys\FW\priKey -y -n -f Build\TigerLake\RELEASE_VS2015\FV\AMIROM.fd -o 1AWHY.BIN

@echo ---- Verify BIOS signature:
AmiCryptoPkg\Utils\CryptoCon -v2 -n -f 1AWHY.BIN

