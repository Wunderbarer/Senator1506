# Senator 1506 - laedt Piper (Sprach-Engine) und die Stimmen herunter (Windows)
# Aufruf: powershell -ExecutionPolicy Bypass -File scripts\fetch_data.ps1 -Dest Senator1506-Data
param([string]$Dest = "Senator1506-Data")

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

New-Item -ItemType Directory -Force -Path $Dest | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $Dest "voices") | Out-Null

# --- Piper ---------------------------------------------------------------
$piperUrl = "https://github.com/rhasspy/piper/releases/download/2023.11.14-2/piper_windows_amd64.zip"
$zip = Join-Path ([System.IO.Path]::GetTempPath()) "piper_windows_amd64.zip"
Write-Host "Lade Piper ..."
Invoke-WebRequest -Uri $piperUrl -OutFile $zip
$tmpDir = Join-Path ([System.IO.Path]::GetTempPath()) ("piper_" + [guid]::NewGuid().ToString())
Expand-Archive -Path $zip -DestinationPath $tmpDir -Force

$exe = Get-ChildItem -Path $tmpDir -Recurse -Filter "piper.exe" | Select-Object -First 1
if (-not $exe) { throw "piper.exe nicht im Archiv gefunden" }
$target = Join-Path $Dest "piper"
if (Test-Path $target) { Remove-Item -Recurse -Force $target }
Copy-Item -Recurse -Path $exe.Directory.FullName -Destination $target
Write-Host "Piper -> $target"

# --- Stimmen (alle frei nutzbar: CC0 / Public Domain) ---------------------
$base = "https://huggingface.co/rhasspy/piper-voices/resolve/main"
$voices = @(
    "de/de_DE/thorsten/high/de_DE-thorsten-high",
    "de/de_DE/thorsten_emotional/medium/de_DE-thorsten_emotional-medium",
    "en/en_US/ljspeech/high/en_US-ljspeech-high",
    "en/en_GB/cori/high/en_GB-cori-high"
)
foreach ($v in $voices) {
    $name = Split-Path $v -Leaf
    try {
        Write-Host "Lade Stimme $name ..."
        Invoke-WebRequest -Uri "$base/$v.onnx" -OutFile (Join-Path $Dest "voices/$name.onnx")
        Invoke-WebRequest -Uri "$base/$v.onnx.json" -OutFile (Join-Path $Dest "voices/$name.onnx.json")
    } catch {
        Write-Warning "Stimme $name konnte nicht geladen werden: $_"
        Remove-Item -ErrorAction SilentlyContinue (Join-Path $Dest "voices/$name.onnx")
        Remove-Item -ErrorAction SilentlyContinue (Join-Path $Dest "voices/$name.onnx.json")
    }
}

$count = (Get-ChildItem -Path (Join-Path $Dest "voices") -Filter "*.onnx").Count
if ($count -eq 0) { throw "Keine Stimme geladen" }
Write-Host "Fertig: $count Stimmen in $Dest"
