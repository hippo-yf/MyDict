@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Batch-Lookup.ps1" %*
exit /b %errorlevel%
