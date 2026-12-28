@echo off
rem Creates the assets of the apparition in Content/Monster.
rem Compile the project and close Unreal first.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0ImportMonster.ps1"
pause
