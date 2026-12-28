@echo off
rem Starts two copies of the game on this PC, on the local network and without Steam.
rem Each one takes half of the screen. Host in one window, join in the other one.
rem Compile the project first.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0TestLocal.ps1"
if errorlevel 1 pause
