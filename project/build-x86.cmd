@echo off
setlocal
cd /d "%~dp0.."
call "toolchain\env.cmd"
if defined OPENVSRO_MT_DIR set "PATH=%OPENVSRO_MT_DIR%;%PATH%"
set "JOBS=%~1"
set "MODE=%~2"
set "OPTIONS=FAST=1 OUT=build\x86\fast"
if "%MODE%"=="release" set "OPTIONS=OUT=build\x86\release"
shift
shift
set "TARGETS="
:args
if "%~1"=="" goto build
set "TARGETS=%TARGETS% %~1"
shift
goto args
:build
python -I tools\gen_ninja.py --build %OPTIONS% -j %JOBS% %TARGETS%
exit /b %ERRORLEVEL%
