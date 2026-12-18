@echo off
rem Builds and runs the unit tests of the uncapped frame rate work (tests\uncapped) with Visual Studio 2026's x86
rem compiler (found with vswhere), the game's toolset. Output: build\tests\. Exit code 0 when all pass.
setlocal
set "SART_ROOT=%~dp0.."
set "SART_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "SART_VCVARS="
if exist "%SART_VSWHERE%" for /f "usebackq delims=" %%i in (`"%SART_VSWHERE%" -latest -prerelease -products * -version [18.0^, -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find VC\Auxiliary\Build\vcvars32.bat`) do set "SART_VCVARS=%%i"
if not defined SART_VCVARS (
    echo error: Visual Studio 2026 with the Desktop development with C++ workload not found
    exit /b 1
)
rem vcvars32.bat runs vswhere from PATH and reports folders it looks for and does not need (stderr)
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
call "%SART_VCVARS%" >nul 2>&1 || exit /b 1
set "OUT=%SART_ROOT%\build\tests"
if not exist "%OUT%" mkdir "%OUT%"
cl /nologo /W4 /WX /EHsc /O2 /arch:SSE2 /fp:precise /I "%SART_ROOT%\recon\ATG\SumoEngine\Sdk" /I "%SART_ROOT%\recon" "%~dp0uncapped\test_uncapped.cpp" /Fo"%OUT%\\" /Fe"%OUT%\test_uncapped.exe" || exit /b 1
"%OUT%\test_uncapped.exe"
