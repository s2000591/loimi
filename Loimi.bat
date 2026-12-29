@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem SPDX-License-Identifier: GPL-3.0-or-later
title Loimi - paivitys ja kaannos
set "ROOT=C:\dev\loimi"
if /I "%~1"=="local" if exist "%~dp0.git" if exist "%~dp0Build.ps1" set "ROOT=%~dp0."
if /I "%~1"=="test" if exist "%~dp0.git" if exist "%~dp0Build.ps1" set "ROOT=%~dp0."
set "FLAGS=-Update"
if /I "%~1"=="local" set "FLAGS="
if /I "%~1"=="test" set "FLAGS=-QuickTest"
if /I "%~1"=="build" set "FLAGS=-Update -NoLaunch"
set "PS=powershell.exe"
where pwsh.exe >nul 2>nul && set "PS=pwsh.exe"

where git.exe >nul 2>nul
if errorlevel 1 (
    echo Git puuttuu. Asenna Git for Windows ja avaa tiedosto uudestaan.
    goto fail
)
if not exist "%ROOT%\.git" (
    if not exist "C:\dev\" (
        mkdir "C:\dev"
        if errorlevel 1 goto fail
    )
    echo Haetaan Loimi kansioon "%ROOT%"...
    git clone https://github.com/s2000591/loimi.git "%ROOT%"
    if errorlevel 1 goto fail
)
pushd "%ROOT%"
if errorlevel 1 goto fail
echo Loimi: "%CD%"
if not exist "Build.ps1" (
    echo Build.ps1 puuttuu. Varmista etta kansio on Loimin Git-kopio.
    popd
    goto fail
)
rem Older Build.ps1 checks PATH before pulling its own update.
if not exist "Find-CMake.ps1" if defined FLAGS if /I not "%~1"=="test" (
    "%PS%" -NoProfile -Command "if ((git branch --show-current) -ne 'main' -or (git status --porcelain) -or $LASTEXITCODE) { throw 'Update requires a clean main branch.' }; git pull --ff-only origin main; exit $LASTEXITCODE"
    if errorlevel 1 (
        popd
        goto fail
    )
    set "FLAGS="
    if /I "%~1"=="build" set "FLAGS=-NoLaunch"
)
echo Kaynnistetaan kaannos ja testit...
"%PS%" -NoLogo -NoProfile -ExecutionPolicy RemoteSigned -File ".\Build.ps1" %FLAGS%
set "RESULT=%ERRORLEVEL%"
popd
if not "%RESULT%"=="0" goto fail
echo Valmis.
exit /b 0

:fail
echo.
echo Loimin kaannos keskeytyi. Katso ylla oleva virhe.
echo Ohje: https://github.com/s2000591/loimi/blob/main/docs/12-windows.md
if not defined CI pause
exit /b 1
