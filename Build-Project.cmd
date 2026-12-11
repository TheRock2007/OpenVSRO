@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0project\build.ps1" %*
exit /b %ERRORLEVEL%
