@echo off
rem Runs the payload in the x16emu built from upstream\x16-emulator, to match against REF.BAT.
rem It runs a copy of the card, so payload\6502DOS.IMG stays as shipped. Arguments pass to x16emu.
rem The build needs SDL2.dll, SDL3.dll, libz-1.dll and libwinpthread-1.dll from MSYS2 MINGW64.
setlocal
if "%EMU%"=="" set EMU=%~dp0upstream\x16-emulator\build\x16emu.exe
set PATH=C:\8bitProgramming\msys64\mingw64\bin;%PATH%
if not exist "%~dp0build" mkdir "%~dp0build"
copy /y "%~dp0payload\6502DOS.IMG" "%~dp0build\NEW.IMG" >nul
start "" "%EMU%" -rom "%~dp0payload\6502DOS.ROM" -sdcard "%~dp0build\NEW.IMG" -rtc -nohostfs -scale 2 %*
