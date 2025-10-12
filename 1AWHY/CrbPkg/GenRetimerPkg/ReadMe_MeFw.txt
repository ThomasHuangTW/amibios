How to generate Me FW FMP binary

1. Build the BIOS and copy the FWupdate.bin into CrbPkg\GenRetimerPkg
2. Run CrbPkg\GenRetimerPkg\GenFmpCapsuleKey\GenKey.bat to generate the keys. (This step can be skipped if the keys have been generated)
3. Run the GenCapsuleSysFwMe.bat to generate Me FW FMP binary, usage: GenCapsuleSysFwMe.bat [Fwupdate.bin] [ME Build Version] [Output Path]
4. Update the PcdFmpDevicePkcs7CertBufferXdr according to the TestRoot.cer.gFmpDevicePkgTokenSpaceGuid.PcdFmpDevicePkcs7CertBufferXdr.inc (this file will be generated in the step2)
   in the CRB.sdl. (This step can be skipped if the keys have been generated)
5. Rebuild the BIOS. (This step can be skipped if PcdFmpDevicePkcs7CertBufferXdr has no change)