## @ RebaseFspBinBaseAddress.py
#
# Copyright (c) 2019, Intel Corporation. All rights reserved.<BR>
# SPDX-License-Identifier: BSD-2-Clause-Patent
#

import os
import sys
import re
import subprocess

if len(sys.argv) not in [5,6]:
  print ("RebaseFspBinBaseAddress.py - Error in number of arguments received")
  print ("Usage - RebaseFspBinBaseAddress.py <FlashMap file path> <FspBinPkg Folder> <Fsp.fd file name>\
  <pad_offset for Fsp-S Base Address> <OPTIONAL SplitFspBin.py tool path>")
# APTIOV_OVERRIDE_RC_START: For py2exe
#  exit(1)
  sys.exit(1)
# APTIOV_OVERRIDE_RC_END

flashMapName      = sys.argv[1]
fspBinPath        = sys.argv[2]
fspBinFile        = sys.argv[3]
fvOffset          = int(sys.argv[4], 16)
fspBinFileRebased = "Fsp_Rebased.fd"
# APTIOV_OVERRIDE_RC_START: Change for py2exe and add IntelRoyalParkPkg path
#splitFspBinPath   = os.path.join("edk2","IntelFsp2Pkg","Tools","SplitFspBin.py")
splitFspBinPath   = os.path.join("IntelRoyalParkPkg", "Edk2","IntelFsp2Pkg","Tools","SplitFspBin.exe")
# APTIOV_OVERRIDE_RC_END
if len(sys.argv) == 6:
  splitFspBinPath   = sys.argv[5]
# APTIOV_OVERRIDE_RC_START: Output Build folder
fspRebasedBinPath = "Build"
# APTIOV_OVERRIDE_RC_END

#
# Make sure argument passed or valid
#
if not os.path.exists(flashMapName):
  print ("WARNING!  " + str(flashMapName) + " is not found.")
# APTIOV_OVERRIDE_RC_START: For py2exe
#  exit(1)
  sys.exit(1)
# APTIOV_OVERRIDE_RC_END
fspBinFilePath = fspBinPath + os.sep + fspBinFile
if not os.path.exists(fspBinFilePath):
  print ("WARNING!  " + str(fspBinFilePath) + " is not found.")
# APTIOV_OVERRIDE_RC_START: For py2exe
#  exit(1)
  sys.exit(1)
# APTIOV_OVERRIDE_RC_END
if not os.path.exists(splitFspBinPath):
  print ("WARNING!  " + str(splitFspBinPath) + " is not found.")
# APTIOV_OVERRIDE_RC_START: For py2exe
#  exit(1)
  sys.exit(1)
# APTIOV_OVERRIDE_RC_END

#
# Get the FSP-S / FSP-M-T FV Base Address from Flash Map
#
file = open (flashMapName, "r")
data = file.read ()

# Get the Flash Base Address
# APTIOV_OVERRIDE_RC_START: For AMI platform.fdf
#flashBase = int(data.split("FLASH_BASE")[1].split("=")[1].split()[0], 16)
flashBase = int(data.split("BaseAddress")[1].split("=")[1].split()[0], 16)
# APTIOV_OVERRIDE_RC_END

# Based on Build Target, select the section in the FlashMap file
flashmap = data

# Get FSP-S & FSP-M & FSP-T offset & calculate the base
for line in flashmap.split("\n"):
  if "PcdFlashFvFspSOffset" in line:
    fspSBaseOffset = int(line.split("=")[1].split()[0], 16)
  if "PcdFlashFvFspMOffset" in line:
    fspMBaseOffset = int(line.split("=")[1].split()[0], 16)
  if "PcdFlashFvFspTOffset" in line:
    fspTBaseOffset = int(line.split("=")[1].split()[0], 16)
file.close()

#
# Get FSP-M Size, in order to calculate the FSP-T Base. Used SplitFspBin.py script
# to dump the header, and get the ImageSize in FSP-M section
#
pythontool = 'python'
if 'PYTHON_HOME' in os.environ:
    pythontool = os.environ['PYTHON_HOME'] + os.sep + 'python'
else:
    pythontool = sys.executable
# APTIOV_OVERRIDE_RC_START: Change for py2exe
#Process = subprocess.Popen([pythontool, splitFspBinPath, "info","-f",fspBinFilePath], stdout=subprocess.PIPE)
#Add shell=True for GCC build.
Process = subprocess.Popen("IntelRoyalParkPkg\Edk2\IntelFsp2Pkg\Tools\SplitFspBin.exe info -f" + fspBinFilePath, shell=True, stdout=subprocess.PIPE)
# APTIOV_OVERRIDE_RC_END
Output = Process.communicate()[0]
FsptInfo = Output.rsplit(b"FSP_M", 1);
for line in FsptInfo[1].split(b"\n"):
  if b"ImageSize" in line:
    fspMSize = int(line.split(b"=")[1], 16)
    break

# Calculate FSP-S/M/T base address, to which re-base has to be done
fspSBaseAddress = flashBase + fspSBaseOffset + fvOffset
fspMBaseAddress = flashBase + fspMBaseOffset
fspTBaseAddress = flashBase + fspTBaseOffset

#
# Re-base FSP bin file to new address and save it as fspBinFileRebased using SplitFspBin.py
#
# APTIOV_OVERRIDE_RC_START: Change for py2exe and output build folder
#rebaseArguments = fspBinFilePath + " -c s m t -b " + str(hex(fspSBaseAddress).rstrip("L")) + " " + str(hex(fspMBaseAddress).rstrip("L")) + " " + str(hex(fspTBaseAddress).rstrip("L")) + " -o" + fspBinPath + " -n " + fspBinFileRebased
rebaseArguments = fspBinFilePath + " -c s m t -b " + str(hex(fspSBaseAddress).rstrip("L")) + " " + str(hex(fspMBaseAddress).rstrip("L")) + " " + str(hex(fspTBaseAddress).rstrip("L")) + " -o" + fspRebasedBinPath + " -n " + fspBinFileRebased
#os.system(pythontool + " " + splitFspBinPath + " rebase -f" + rebaseArguments)
os.system("IntelRoyalParkPkg\Edk2\IntelFsp2Pkg\Tools\SplitFspBin.exe rebase -f" + rebaseArguments)
# APTIOV_OVERRIDE_RC_END

#
# Split FSP bin to FSP-S/M/T segments
#
# APTIOV_OVERRIDE_RC_START: Change for py2exe and output build folder
#splitArguments = fspBinPath + os.sep + fspBinFileRebased + " -o " + fspBinPath + " -n Fsp_Rebased.fd"
splitArguments = fspRebasedBinPath +"\\" + fspBinFileRebased + " -o " + fspRebasedBinPath + " -n Fsp_Rebased.fd"
#os.system(pythontool + " " + splitFspBinPath + " split -f" + splitArguments)
os.system("IntelRoyalParkPkg\Edk2\IntelFsp2Pkg\Tools\SplitFspBin.exe split -f" + splitArguments)
# APTIOV_OVERRIDE_RC_END

# APTIOV_OVERRIDE_RC_START: For py2exe
#exit(0)
sys.exit(0)
# APTIOV_OVERRIDE_RC_END
