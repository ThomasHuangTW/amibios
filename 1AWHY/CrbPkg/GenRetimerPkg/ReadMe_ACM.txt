How to generate ACM FMP binary

1. Build the BIOS and copy the file into CrbPkg\GenRetimerPkg.
   - While BIOS Guard is disabled, please copy Build\ACM.BIN to CrbPkg\GenRetimerPkg.
   - While BIOS Guard is enabled, please copy Build\AmiCrbMeRoms\BiosGuard\AmiBiosGuard_0_ACM.BIN to CrbPkg\GenRetimerPkg.
2. Run CrbPkg\GenRetimerPkg\GenFmpCapsuleKey\GenKey.bat to generate the keys. (This step can be skipped if the keys have been generated)
3. Run the GenCapsuleAcm.bat to generate ACM FMP binary, usage: GenCapsuleAcm.bat [FMP Payload] [ACM Build Version] [Output Path]
   [Example]
       GenCapsuleAcm.bat ACM.BIN 3 ACM
4. Update the PcdFmpDevicePkcs7CertBufferXdr according to the TestRoot.cer.gFmpDevicePkgTokenSpaceGuid.PcdFmpDevicePkcs7CertBufferXdr.inc (this file will be generated in the step2)
   in the CRB.sdl. (This step can be skipped if the keys have been generated)
5. Rebuild the BIOS. (This step can be skipped if PcdFmpDevicePkcs7CertBufferXdr has no change)