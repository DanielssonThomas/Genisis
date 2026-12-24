@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Tools\Play.ps1" %*
if errorlevel 1 (
    if /i not "%~1"=="-CheckOnly" pause
    exit /b 1
)
