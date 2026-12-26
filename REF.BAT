@echo off
rem Runs the payload in x16emu on the PC, the reference for how the Pi build must look and sound.
rem It runs a copy of the card, so payload\6502DOS.IMG stays as shipped. Arguments pass to x16emu.
if "%EMU%"=="" set EMU=C:\8bitProgramming\x16emu\x16emu.exe
if not exist "%~dp0build" mkdir "%~dp0build"
copy /y "%~dp0payload\6502DOS.IMG" "%~dp0build\REF.IMG" >nul
start "" "%EMU%" -rom "%~dp0payload\6502DOS.ROM" -sdcard "%~dp0build\REF.IMG" -rtc -nohostfs -scale 2 %*
