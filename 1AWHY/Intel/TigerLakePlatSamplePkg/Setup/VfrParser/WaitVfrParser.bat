@ECHO OFF
SET LookForFile="%~1/Build/VfrPostAutoGenLock.txt"

:CheckForFile
IF EXIST %LookForFile% (
    ECHO "Waiting VfrParser..."
    TIMEOUT /T 5 >nul
    GOTO CheckForFile
)



