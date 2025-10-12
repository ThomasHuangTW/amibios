REM --------------------------------------------------
REM Resign the ISH bin with privkey.pem
REM --------------------------------------------------
copy ..\Components\ISHC.bin .

meu.exe -resign -f ISHC.bin -o SISHC.bin -key ami_crb_priv_key.pem

copy /y SISHC.bin ..\Components\ISHC.bin
del ISHC.bin
del SISHC.bin
