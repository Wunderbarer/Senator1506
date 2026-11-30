@echo off
setlocal EnableExtensions
title Senator 1506 - Installation

cd /d "%~dp0"

REM --- Wurde die ZIP entpackt? -------------------------------------------
if not exist "%~dp0Senator 1506.vst3\Contents" (
    echo.
    echo  FEHLER: "Senator 1506.vst3" wurde neben diesem Skript nicht gefunden.
    echo.
    echo  Bitte die heruntergeladene ZIP-Datei zuerst ENTPACKEN
    echo  ^(Rechtsklick auf die ZIP ^> "Alle extrahieren"^) und dann
    echo  "Installieren.bat" im entpackten Ordner starten.
    echo.
    echo  Aktueller Ordner: %~dp0
    echo.
    pause
    exit /b 1
)

REM --- Adminrechte anfordern (fuer Common Files\VST3 und ProgramData) ----
net session >nul 2>&1
if %errorLevel% neq 0 (
    echo Fordere Administratorrechte an ...
    powershell -NoProfile -Command "Start-Process -FilePath \"%~f0\" -Verb RunAs"
    exit /b
)

echo.
echo  ===============================================
echo    CSSynth  SENATOR 1506  -  Installation
echo  ===============================================
echo.

set "VST3DIR=%CommonProgramFiles%\VST3"
set "DATADIR=%ProgramData%\CSSynth\Senator1506"
set "APPDIR=%ProgramFiles%\CSSynth\Senator 1506"
set "ERR=0"

echo [1/4] VST3-Plugin  -^>  %VST3DIR%\Senator 1506.vst3
if not exist "%VST3DIR%" mkdir "%VST3DIR%"
if exist "%VST3DIR%\Senator 1506.vst3" rmdir /s /q "%VST3DIR%\Senator 1506.vst3"
xcopy "Senator 1506.vst3" "%VST3DIR%\Senator 1506.vst3\" /E /I /Y /Q >nul
if not exist "%VST3DIR%\Senator 1506.vst3\Contents\x86_64-win\Senator 1506.vst3" (
    echo       FEHLER: Plugin konnte nicht kopiert werden.
    set "ERR=1"
) else (
    echo       OK
)

echo [2/4] Sprach-Engine und Stimmen  -^>  %DATADIR%
if not exist "%DATADIR%" mkdir "%DATADIR%"
robocopy "Senator1506-Data" "%DATADIR%" /E /NFL /NDL /NJH /NJS /NP >nul
if not exist "%DATADIR%\piper\piper.exe" (
    echo       FEHLER: piper.exe fehlt.
    set "ERR=1"
) else (
    echo       OK
)

echo [3/4] Standalone-App  -^>  %APPDIR%
if not exist "%APPDIR%" mkdir "%APPDIR%"
copy /Y "Senator 1506.exe" "%APPDIR%\" >nul
if not exist "%APPDIR%\Senator 1506.exe" (
    echo       FEHLER: Standalone konnte nicht kopiert werden.
    set "ERR=1"
) else (
    echo       OK
)

echo [4/4] Verknuepfungen im Startmenue und auf dem Desktop
powershell -NoProfile -Command ^
  "$w = New-Object -ComObject WScript.Shell;" ^
  "foreach ($d in @([Environment]::GetFolderPath('CommonPrograms'), [Environment]::GetFolderPath('CommonDesktopDirectory'))) {" ^
  "  $s = $w.CreateShortcut((Join-Path $d 'Senator 1506.lnk'));" ^
  "  $s.TargetPath = '%APPDIR%\Senator 1506.exe';" ^
  "  $s.WorkingDirectory = '%APPDIR%';" ^
  "  $s.Save() }"
echo       OK

echo.
if "%ERR%"=="1" (
    echo  Es gab Fehler - bitte Screenshot dieses Fensters schicken.
) else (
    echo  Fertig!
    echo.
    echo  Standalone: Startmenue oder Desktop "Senator 1506".
    echo.
    echo  FL Studio:  Optionen ^> Manage plugins ^> "Find installed plugins" klicken.
    echo              Danach "Senator 1506" in der Liste suchen und den STERN
    echo              davor anklicken - erst dann erscheint es unter
    echo              Channel Rack ^> "+" ^(Add^) bei den Generatoren.
    echo.
    echo  Cubase:     Studio ^> VST-PlugIn-Manager ^> Aktualisieren.
)
echo.
pause
