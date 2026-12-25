@echo off
setlocal
if "%~1"=="" (
    echo Usage: deploy-shim.cmd ^<path-to-application.exe^> [install-root]
    echo Example: deploy-shim.cmd "C:\Games\Example\game.exe"
    exit /b 2
)
if "%~2"=="" (
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0deploy-shim.ps1" -ExePath "%~1"
) else (
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0deploy-shim.ps1" -ExePath "%~1" -InstallRoot "%~2"
)
exit /b %errorlevel%
