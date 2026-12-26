@echo off
rem Runs the payload in build\x16bm.exe, the PC build of this project, to match against NEW.BAT.
rem It runs a copy of the card, so payload\6502DOS.IMG stays as shipped. Arguments pass to x16bm.
rem The build needs SDL2.dll, SDL3.dll, libz-1.dll and libwinpthread-1.dll from MSYS2 MINGW64.
setlocal
if "%EMU%"=="" set EMU=%~dp0build\x16bm.exe
set PATH=C:\8bitProgramming\msys64\mingw64\bin;%PATH%
if not exist "%~dp0build" mkdir "%~dp0build"
copy /y "%~dp0payload\6502DOS.IMG" "%~dp0build\BM.IMG" >nul
start "" "%EMU%" -rom "%~dp0payload\6502DOS.ROM" -sdcard "%~dp0build\BM.IMG" -rtc -nohostfs -scale 2 %*
