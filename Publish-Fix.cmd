@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0project\publish.ps1" %*
exit /b %ERRORLEVEL%
