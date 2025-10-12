for /f "delims= " %%i in (%1) do Intel\TigerLakePlatSamplePkg\Setup\VfrParser\VfrParser.exe %%i -o%3 -i%2 -c
