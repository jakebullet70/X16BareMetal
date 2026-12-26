@echo off
rem Makes or updates the Pi's SD card: CARD M: for the Pi 4, CARD M: -pi3 for the Pi 3B.
rem -timing boots the kernel built with TIMING=1. A 6502DOS.IMG or x16bm.txt on the card is never written,
rem and config.txt keeps the card's own screen mode.
rem tools\mkcard.py says the rest.
setlocal
if "%PYTHON%"=="" set PYTHON=%LOCALAPPDATA%\Programs\Python\Python313\python.exe
"%PYTHON%" "%~dp0tools\mkcard.py" %*
