@echo off
rem Builds the game (BUILDING.md): build.bat [Release^|Debug] [more MSBuild options, e.g. /t:Rebuild]
rem Visual Studio 2026's MSBuild (found with vswhere) builds SART.slnx with the v145 toolset and the SDKs setup.bat put
rem in toolchains\. Output: build\PcDx9\<configuration>\.
setlocal
rem the configuration is the first argument when it is one; the rest go to MSBuild whole (%2 %3 ... would split
rem /p:Name=Value at the "=")
set "SART_CONFIG=Release"
set "SART_REST=%*"
if /i "%~1"=="Release" set "SART_CONFIG=Release" & call set "SART_REST=%%SART_REST:*%~1=%%"
if /i "%~1"=="Debug" set "SART_CONFIG=Debug" & call set "SART_REST=%%SART_REST:*%~1=%%"
set "SART_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "SART_MSBUILD="
if exist "%SART_VSWHERE%" for /f "usebackq delims=" %%i in (`"%SART_VSWHERE%" -latest -prerelease -products * -version [18.0^, -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find MSBuild\Current\Bin\MSBuild.exe`) do set "SART_MSBUILD=%%i"
if not defined SART_MSBUILD (
    echo error: Visual Studio 2026 with the Desktop development with C++ workload not found
    exit /b 1
)
if not exist "%~dp0toolchains\sdk\wwise_v2012.2_4419" if "%SART_TOOLCHAINS%"=="" (
    echo error: the SDKs are not set up: run setup.bat first
    exit /b 1
)
"%SART_MSBUILD%" "%~dp0SART.slnx" /nologo /v:minimal /m /p:Configuration=%SART_CONFIG% /p:Platform=x86 %SART_REST%
