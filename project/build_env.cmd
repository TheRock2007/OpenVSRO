@echo off
setlocal
cd /d "%~dp0.."
if /i "%~1"=="x64" goto x64
call "toolchain\env.cmd"
if defined OPENVSRO_MT_DIR set "PATH=%OPENVSRO_MT_DIR%;%PATH%"
goto build
:x64
if not defined OPENVSRO_VSROOT exit /b 2
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
call "%OPENVSRO_VSROOT%\VC\Auxiliary\Build\vcvars64.bat" -vcvars_ver=%OPENVSRO_MSVC_VERSION% 2>&1
:build
if errorlevel 1 exit /b 2
if exist "toolchain\cargo\bin\cargo.exe" set "PATH=%CD%\toolchain\cargo\bin;%PATH%"
if exist "toolchain\cargo\bin\cargo.exe" set "RUSTUP_HOME=%CD%\toolchain\rustup"
if exist "toolchain\cargo\bin\cargo.exe" set "CARGO_HOME=%CD%\toolchain\cargo"
python -I -B project\build_driver.py "%~2" 2>&1
exit /b %ERRORLEVEL%
