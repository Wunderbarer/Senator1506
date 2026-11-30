@echo off
chcp 65001 >nul
setlocal
title Senator 1506 - Installation

REM Adminrechte anfordern (fuer Common Files\VST3 und ProgramData)
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo Fordere Administratorrechte an ...
    powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

cd /d "%~dp0"
echo.
echo  ===============================================
echo    CSSynth  SENATOR 1506  -  Installation
echo  ===============================================
echo.

if not exist "Senator 1506.vst3" (
    echo FEHLER: "Senator 1506.vst3" nicht gefunden. Bitte das Skript im entpackten Ordner starten.
    pause
    exit /b 1
)

set "VST3DIR=%CommonProgramFiles%\VST3"
set "DATADIR=%ProgramData%\CSSynth\Senator1506"
set "APPDIR=%ProgramFiles%\CSSynth\Senator 1506"

echo [1/3] VST3-Plugin nach "%VST3DIR%" ...
if not exist "%VST3DIR%" mkdir "%VST3DIR%"
if exist "%VST3DIR%\Senator 1506.vst3" rmdir /s /q "%VST3DIR%\Senator 1506.vst3"
xcopy "Senator 1506.vst3" "%VST3DIR%\Senator 1506.vst3\" /E /I /Y /Q >nul

echo [2/3] Sprach-Engine und Stimmen nach "%DATADIR%" ...
if not exist "%DATADIR%" mkdir "%DATADIR%"
robocopy "Senator1506-Data" "%DATADIR%" /E /NFL /NDL /NJH /NJS /NP >nul

echo [3/3] Standalone-App nach "%APPDIR%" ...
if not exist "%APPDIR%" mkdir "%APPDIR%"
if exist "Senator 1506.exe" copy /Y "Senator 1506.exe" "%APPDIR%\" >nul

echo.
echo Fertig! In FL Studio: Optionen ^> Plugin-Manager ^> "Find more plugins" (Scan).
echo In Cubase: Studio ^> VST-PlugIn-Manager ^> Aktualisieren.
echo.
pause
