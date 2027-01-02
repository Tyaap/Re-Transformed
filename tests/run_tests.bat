@echo off
rem Builds and runs the unit tests: the uncapped frame rate work (tests\uncapped) and the 64-bit build's data conversion
rem (tests\data_convert, as x86 and as x64) with Visual Studio 2026's x86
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
set "OUT=%SART_ROOT%\build\tests"
if not exist "%OUT%" mkdir "%OUT%"
setlocal
call "%SART_VCVARS:vcvars32=vcvars64%" >nul 2>&1 || exit /b 1
call :convert x64 || exit /b 1
endlocal
call "%SART_VCVARS%" >nul 2>&1 || exit /b 1
cl /nologo /W4 /WX /EHsc /O2 /arch:SSE2 /fp:precise /I "%SART_ROOT%\recon\ATG\SumoEngine\Sdk" /I "%SART_ROOT%\recon\ATG\SumoLibraries\Sdk" /I "%SART_ROOT%\recon" "%~dp0uncapped\test_uncapped.cpp" /Fo"%OUT%\\" /Fe"%OUT%\test_uncapped.exe" || exit /b 1
"%OUT%\test_uncapped.exe" || exit /b 1
call :convert x86
exit /b %errorlevel%

:convert
if not exist "%OUT%\data_convert_%1" mkdir "%OUT%\data_convert_%1"
cl /nologo /W3 /WX /wd4267 /wd4996 /wd4291 /wd4355 /Zc:sizedDealloc- /EHsc /O2 /MD /MP /I "%SART_ROOT%\recon" /I "%SART_ROOT%\recon\ATG\SumoEngine\Sdk" /I "%SART_ROOT%\recon\ATG\SumoLibraries\Sdk" "%~dp0data_convert\*.cpp" "%SART_ROOT%\recon\Libraries\DataConvert\Common\*.cpp" "%SART_ROOT%\recon\ATG\SumoLibraries\Sdk\SlRender\Common\SlDefaultMaterials.cpp" /Fo"%OUT%\data_convert_%1\\" /Fe"%OUT%\test_data_convert_%1.exe" || exit /b 1
"%OUT%\test_data_convert_%1.exe"
exit /b %errorlevel%
