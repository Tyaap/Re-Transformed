@echo off
rem Sets up the toolchain and SDKs the build needs (BUILDING.md): tools\setup.ps1 with Windows PowerShell.
rem Options are passed on, e.g. setup.bat -Toolchains D:\SartToolchains
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\setup.ps1" %*
