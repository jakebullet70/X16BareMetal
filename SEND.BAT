@echo off
rem Sends files to the Pi's SD card over the network: SEND 192.168.1.23 build\circle\kernel8-rpi4.img
rem Press R in the Pi's boot menu first; the Pi then shows its address. It restarts after the last file.
rem tools\send.py says the rest.
setlocal
if "%PYTHON%"=="" set PYTHON=%LOCALAPPDATA%\Programs\Python\Python313\python.exe
"%PYTHON%" "%~dp0tools\send.py" %*
