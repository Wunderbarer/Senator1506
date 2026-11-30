#!/bin/bash
# Senator 1506 - laedt Piper (Sprach-Engine) und die Stimmen herunter (macOS)
# Aufruf: ./scripts/fetch_data.sh Senator1506-Data
set -e
DEST="${1:-Senator1506-Data}"
mkdir -p "$DEST/voices"

# Piper fuer macOS (Intel-Binary, laeuft auf Apple Silicon ueber Rosetta 2)
PIPER_URL="https://github.com/rhasspy/piper/releases/download/2023.11.14-2/piper_macos_x64.tar.gz"
TMP="$(mktemp -d)"
echo "Lade Piper ..."
curl -fsSL "$PIPER_URL" -o "$TMP/piper.tar.gz"
tar -xzf "$TMP/piper.tar.gz" -C "$TMP"
EXE="$(find "$TMP" -type f -name piper -perm -u+x | head -n 1)"
if [ -z "$EXE" ]; then EXE="$(find "$TMP" -type f -name piper | head -n 1)"; fi
if [ -z "$EXE" ]; then echo "piper nicht im Archiv gefunden"; exit 1; fi
rm -rf "$DEST/piper"
cp -R "$(dirname "$EXE")" "$DEST/piper"
chmod +x "$DEST/piper/piper"
echo "Piper -> $DEST/piper"

BASE="https://huggingface.co/rhasspy/piper-voices/resolve/main"
for V in \
  "de/de_DE/thorsten/high/de_DE-thorsten-high" \
  "de/de_DE/thorsten_emotional/medium/de_DE-thorsten_emotional-medium" \
  "en/en_US/ljspeech/high/en_US-ljspeech-high" \
  "en/en_GB/cori/high/en_GB-cori-high"
do
  NAME="$(basename "$V")"
  echo "Lade Stimme $NAME ..."
  if ! curl -fsSL "$BASE/$V.onnx" -o "$DEST/voices/$NAME.onnx" || \
     ! curl -fsSL "$BASE/$V.onnx.json" -o "$DEST/voices/$NAME.onnx.json"; then
    echo "WARNUNG: $NAME konnte nicht geladen werden"
    rm -f "$DEST/voices/$NAME.onnx" "$DEST/voices/$NAME.onnx.json"
  fi
done

COUNT=$(ls "$DEST/voices"/*.onnx 2>/dev/null | wc -l | tr -d ' ')
if [ "$COUNT" = "0" ]; then echo "Keine Stimme geladen"; exit 1; fi
echo "Fertig: $COUNT Stimmen in $DEST"
