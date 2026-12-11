@echo off
python -I -B "%~dp0project\runtime.py" %*
exit /b %ERRORLEVEL%
