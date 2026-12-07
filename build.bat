@echo off
rem Builds the game (BUILDING.md): build.bat [Release^|Debug] [more MSBuild options, e.g. /t:Rebuild]
rem MSBuild 4.0 of the .NET Framework 4 runs recon\Game\Build\ASN_App_PcDx9_10.vcxproj with the
rem Visual C++ 2010 SP1 toolset that setup.bat put in toolchains\. Output: build\PcDx9\<configuration>\.
setlocal
rem the configuration is the first argument when it is one; the rest go to MSBuild whole (%2 %3 ... would split
rem /p:Name=Value at the "=")
set "SART_CONFIG=Release"
set "SART_REST=%*"
if /i "%~1"=="Release" set "SART_CONFIG=Release" & call set "SART_REST=%%SART_REST:*%~1=%%"
if /i "%~1"=="Debug" set "SART_CONFIG=Debug" & call set "SART_REST=%%SART_REST:*%~1=%%"
set "SART_MSBUILD=%WINDIR%\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe"
if not exist "%SART_MSBUILD%" (
    echo error: MSBuild 4.0 not found: install the .NET Framework 4.x
    exit /b 1
)
if not exist "%~dp0toolchains\vc10\MSBuild\vc10.props" if "%SART_TOOLCHAINS%"=="" (
    echo error: the toolchain is not set up: run setup.bat first
    exit /b 1
)
"%SART_MSBUILD%" "%~dp0recon\Game\Build\ASN_App_PcDx9_10.vcxproj" /nologo /v:minimal /p:Configuration=%SART_CONFIG% /p:Platform=Win32 %SART_REST%
