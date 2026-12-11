@echo off
rem Runs the game's automated self-test (tests\run_game_tests.ps1); arguments pass through, e.g. -Modes uncapped -Seconds 60
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0run_game_tests.ps1" %*
exit /b %ERRORLEVEL%
