@echo off
setlocal DisableDelayedExpansion
title Install VYNE

rem The folder of your emulator (the one with its .exe in it, for example vodka.exe).
rem Leave it empty and the installer finds your emulators and lets you pick.
rem Example: set "EMULATOR_FOLDER=D:\Games\VODKA"
set "EMULATOR_FOLDER="

if defined EMULATOR_FOLDER goto run
if "%~1"=="" goto run
set "EMULATOR_FOLDER=%~1"
:run
set "VYNE_FOLDER=%EMULATOR_FOLDER%"
set "HERE=%~dp0"
set "GOT="
if exist "%HERE%install-vyne.ps1" goto install

rem Downloaded on its own: get the rest of VYNE first, in a temporary folder.
set "GOT=%TEMP%\vyne-install-%RANDOM%%RANDOM%"
echo Downloading VYNE...
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; $ProgressPreference='SilentlyContinue'; try { [Net.ServicePointManager]::SecurityProtocol='Tls12'; $r=Invoke-RestMethod 'https://git.gtahub.st/api/v1/repos/Anh/VYNE/releases/latest'; $a=@($r.assets | Where-Object { $_.name -eq 'VYNE-Release.zip' })[0]; if (-not $a) { throw 'The newest release has no VYNE-Release.zip.' }; [void](New-Item -ItemType Directory $env:GOT); $z=Join-Path $env:GOT 'VYNE-Release.zip'; Invoke-WebRequest $a.browser_download_url -OutFile $z -UseBasicParsing; $x=Join-Path $env:GOT 'x'; Expand-Archive -LiteralPath $z -DestinationPath $x; $p=@(Get-ChildItem -LiteralPath $x -Recurse -Filter 'install-vyne.ps1')[0]; if (-not $p) { throw 'The download is not complete.' }; Move-Item -LiteralPath $p.DirectoryName -Destination (Join-Path $env:GOT 'vyne'); Write-Host ('VYNE ' + $r.tag_name) } catch { Write-Host ('The download failed: ' + $_.Exception.Message) -ForegroundColor Yellow; Write-Host 'Get VYNE-Release.zip from https://git.gtahub.st/Anh/VYNE/releases, unzip everything and run INSTALL-VYNE.cmd in it.'; exit 1 }"
set "code=%errorlevel%"
if not "%code%"=="0" goto done
set "HERE=%GOT%\vyne\"

:install
powershell -NoProfile -ExecutionPolicy Bypass -File "%HERE%install-vyne.ps1"
set "code=%errorlevel%"
:done
if defined GOT if exist "%GOT%" rd /s /q "%GOT%"
echo.
if not defined VYNE_NOPAUSE pause
exit /b %code%
