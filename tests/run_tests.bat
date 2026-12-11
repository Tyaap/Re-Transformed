@echo off
rem Builds and runs the unit tests of the uncapped frame rate work (tests\uncapped) with the Visual C++ 2010
rem toolset setup.bat put in toolchains\ (or SART_TOOLCHAINS). Output: build\tests\. Exit code 0 when all pass.
setlocal
set "SART_ROOT=%~dp0.."
set "SART_TC=%SART_TOOLCHAINS%"
if "%SART_TC%"=="" set "SART_TC=%SART_ROOT%\toolchains"
if not exist "%SART_TC%\vc10\vc10env.bat" (
    echo error: the toolchain is not set up: run setup.bat first
    exit /b 1
)
call "%SART_TC%\vc10\vc10env.bat"
set "OUT=%SART_ROOT%\build\tests"
if not exist "%OUT%" mkdir "%OUT%"
cl /nologo /W4 /WX /EHsc /O2 /arch:SSE2 /fp:precise /I "%SART_ROOT%\recon\ATG\SumoEngine\Sdk" "%~dp0uncapped\test_uncapped.cpp" /Fo"%OUT%\\" /Fe"%OUT%\test_uncapped.exe" || exit /b 1
"%OUT%\test_uncapped.exe"
