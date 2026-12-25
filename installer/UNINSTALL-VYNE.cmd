@echo off
setlocal DisableDelayedExpansion
title Uninstall VYNE

rem The folder of your emulator (the one with its .exe in it, for example vodka.exe).
rem Leave it empty and the installer finds your emulators and lets you pick.
rem Example: set "EMULATOR_FOLDER=D:\Games\VODKA"
set "EMULATOR_FOLDER="

if defined EMULATOR_FOLDER goto run
if "%~1"=="" goto run
set "EMULATOR_FOLDER=%~1"
:run
set "VYNE_FOLDER=%EMULATOR_FOLDER%"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install-vyne.ps1" -Uninstall
set "code=%errorlevel%"
echo.
if not defined VYNE_NOPAUSE pause
exit /b %code%
