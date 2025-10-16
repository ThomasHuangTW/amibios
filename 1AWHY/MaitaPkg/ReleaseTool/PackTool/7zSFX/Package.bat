REM %1 = build root
REM %2 = Releas package Folder Name
REM %3 = In\Out FileName
echo on

SET SourcefilePath=%1\%2\%3
SET InOutFileName=%4
echo FilePath %SourcefilePath%
echo FileName %InOutFileName%
@if not exist "%SourcefilePath%\%InOutFileName%.7z" goto FILE_NOT_FOUND

REM ====== Go to the location of this batch ======
cd %~dp0

REM ====== Start to generating .exe  ======
@COPY /b 7zSD.sfx+config.txt+%SourcefilePath%\%InOutFileName%.7z %SourcefilePath%\%InOutFileName%.exe
@REM if errorlevel 0 goto SUCCESS else goto ERROR
@IF ERRORLEVEL 1 GOTO ERROR
@IF ERRORLEVEL 0 GOTO SUCCESS

:ERROR
@ECHO -----OUTPUT OCCUR ERROR!!-----
@goto END

:FILE_NOT_FOUND
@ECHO -----FILE NOT FOUND!!-----
@ECHO -----File name: %SourcefilePath%\%InOutFileName%.7z
@goto END

:SUCCESS
@REM ECHO -----OUTPUT SUCCESS!!-----
@REM ECHO -----File name: %CURRENT_DRIVE%%CURRENT_PATH%%OUTPUT_FILE%.exe
@goto END

:END
del /q %SourcefilePath%\%InOutFileName%.7z
cd %1