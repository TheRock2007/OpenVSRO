@echo off
setlocal
cd /d "%~dp0.."
set "VSCMD_ARG_TGT_ARCH="
if not defined OPENVSRO_VSROOT (
    echo No Visual Studio installation with the C++ x64 tools was found.
    exit /b 2
)
call "%OPENVSRO_VSROOT%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b 2
set "JOBS=%~1"
shift
rem The PowerShell entry point validates every argument before this internal script.
set "TARGETS="
:args
if "%~1"=="" goto build
set "TARGETS=%TARGETS% %~1"
shift
goto args
:build
python -I project\gen_x64.py --build --jobs %JOBS% %TARGETS%
exit /b %ERRORLEVEL%
