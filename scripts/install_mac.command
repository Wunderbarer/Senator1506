#!/bin/bash
# CSSynth Senator 1506 - Installation macOS (Doppelklick im Finder)
cd "$(dirname "$0")"
echo "=== CSSynth SENATOR 1506 - Installation ==="

VST3="$HOME/Library/Audio/Plug-Ins/VST3"
AU="$HOME/Library/Audio/Plug-Ins/Components"
DATA="$HOME/Library/Application Support/CSSynth/Senator1506"
mkdir -p "$VST3" "$AU" "$DATA"

rm -rf "$VST3/Senator 1506.vst3" "$AU/Senator 1506.component"
cp -R "Senator 1506.vst3" "$VST3/"
[ -d "Senator 1506.component" ] && cp -R "Senator 1506.component" "$AU/"
[ -d "Senator 1506.app" ] && cp -R "Senator 1506.app" "/Applications/" 2>/dev/null
cp -R Senator1506-Data/. "$DATA/"
chmod +x "$DATA/piper/piper"

# Quarantaene entfernen und ad-hoc signieren (sonst blockiert Gatekeeper)
for P in "$VST3/Senator 1506.vst3" "$AU/Senator 1506.component" "/Applications/Senator 1506.app" "$DATA"; do
  [ -e "$P" ] && xattr -dr com.apple.quarantine "$P" 2>/dev/null
done
codesign --force --deep -s - "$VST3/Senator 1506.vst3" 2>/dev/null
[ -d "$AU/Senator 1506.component" ] && codesign --force --deep -s - "$AU/Senator 1506.component" 2>/dev/null
find "$DATA/piper" -type f \( -name "piper" -o -name "*.dylib" \) -exec codesign --force -s - {} \; 2>/dev/null

# Piper ist ein Intel-Programm: auf Apple Silicon wird Rosetta 2 benoetigt
if [ "$(uname -m)" = "arm64" ] && ! /usr/bin/pgrep -q oahd; then
  echo "Installiere Rosetta 2 (einmalig) ..."
  softwareupdate --install-rosetta --agree-to-license
fi

killall -9 AudioComponentRegistrar 2>/dev/null
echo "Fertig. DAW neu starten bzw. Plugins neu scannen."
read -p "Enter zum Schliessen ..."
