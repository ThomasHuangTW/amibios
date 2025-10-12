How to generate MCU FMP binary

1. Build the BIOS and copy the file into CrbPkg\GenRetimerPkg.
   - While BIOS Guard is disabled, please copy M80806CX_000000XX.pdb to CrbPkg\GenRetimerPkg.
   - While BIOS Guard is enabled, please copy Build\AmiCrbMeRoms\BiosGuard\AmiBiosGuard_1_MICROCODE.BIN to CrbPkg\GenRetimerPkg.
2. Run CrbPkg\GenRetimerPkg\GenFmpCapsuleKey\GenKey.bat to generate the keys. (This step can be skipped if the keys have been generated)
3. Run the GenCapsuleMcu.bat to generate MCU FMP binary, usage: GenCapsuleMcu.bat [FMP Payload] [MCU Build Version] [Output Path]
   [Example]
       GenCapsuleMcu.bat M80806C0_00000068.pdb 68 MCU
4. Update the PcdFmpDevicePkcs7CertBufferXdr according to the TestRoot.cer.gFmpDevicePkgTokenSpaceGuid.PcdFmpDevicePkcs7CertBufferXdr.inc (this file will be generated in the step2)
   in the CRB.sdl. (This step can be skipped if the keys have been generated)
5. Rebuild the BIOS. (This step can be skipped if PcdFmpDevicePkcs7CertBufferXdr has no change)