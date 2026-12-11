@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0project\upstream.ps1" %*
exit /b %ERRORLEVEL%
