@echo off
rem Starts two copies of the game on this PC, on the local network and without Steam.
rem Host in one window, join in the other one. Compile the project first.
set "EDITOR=M:\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe"
set "PROJECT=%~dp0..\FourFacingFear.uproject"

if not exist "%EDITOR%" (
	echo Unreal was not found: %EDITOR%
	pause
	exit /b 1
)

start "" "%EDITOR%" "%PROJECT%" -game -nosteam -windowed -ResX=900 -ResY=600 -WinX=20 -WinY=60
timeout /t 5 /nobreak >nul
start "" "%EDITOR%" "%PROJECT%" -game -nosteam -windowed -ResX=900 -ResY=600 -WinX=950 -WinY=60
