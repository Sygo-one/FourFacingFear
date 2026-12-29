@echo off
rem Creates the monster, the den of the boar and the levels. Existing levels are never changed.
rem Compile the project and close Unreal first.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0SetupProject.ps1"
pause
