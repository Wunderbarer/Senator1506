# CSSynth SENATOR 1506

**Neural Voice Synthesizer** – verwandelt deutschen und englischen Text in Sprache und macht sie auf dem MIDI-Keyboard spielbar.
Gleiche Familie wie *Diplomat*, *Admiral* und *Kapitän*: VST3 + Standalone (Windows), VST3 + AU + Standalone (macOS).

© by Christian Saak

---

## So funktioniert es

1. **Text eingeben → RENDERN** (oder Enter). Eine neuronale Stimme (Piper) spricht den Text im Hintergrund ein.
   Das dauert meist unter einer Sekunde.
2. Senator zerlegt die Aufnahme automatisch in **Wörter und Silben** und analysiert für jede Silbe Tonhöhe,
   Periodenmarken und den stabilen Vokalbereich.
3. Beim Spielen werden die Silben in Echtzeit **mit Formant-Erhalt** auf die Note gesetzt (TD-PSOLA).
   Die Stimme klingt deshalb auch zwei Oktaven höher nicht nach Micky Maus.

Die gerenderte Sprache wird **im DAW-Projekt mitgespeichert**: Beim Öffnen des Projekts klingt alles exakt gleich, ohne neu zu rendern.

## Spielweisen

| Modus | Was passiert |
|---|---|
| **SILBE** | Jede Taste singt/spricht die **nächste Silbe**. Akkorde (gleichzeitig gedrückt) singen dieselbe Silbe. Gehaltene Tasten halten den Vokal. Bei jedem *Play* im Host beginnt der Text wieder bei der ersten Silbe. |
| **PHRASE** | Jede Taste spricht den **ganzen Text**, transponiert auf die Taste. Loslassen blendet aus (außer *One-Shot*). |
| **WORT** | Die Wörter liegen nebeneinander auf den Tasten ab **C2** (MIDI 48) – ideal für Vocal-Chops. |

**Keyswitches im Silben-Modus** (Notennamen wie Cubase, C3 = MIDI 60):
C0 (MIDI 24) = zum Anfang · D0 (26) = Silbe zurück · E0 (28) = Silbe vor · F0 (29) = nächstes Wort.
*In FL Studio heißen diese Tasten C2/D2/E2/F2, weil FL Studio MIDI 60 als C5 anzeigt.*

Außerdem: **Modwheel** = Vibrato, **Pitchbend** = ±2 Halbtöne, **Sustain-Pedal** wird unterstützt.
Ein Klick auf eine Silbe in der Silbenleiste setzt die nächste Silbe.

## Der wichtigste Regler: SPRECHEN ◄► SINGEN

* **links (Sprechen):** Die originale Sprachmelodie bleibt erhalten, die Taste verschiebt sie nur → sehr natürlich, sprechend.
* **rechts (Singen):** Jede Silbe wird exakt auf die Note gezogen → Gesang / Vocoder-artig.
* **dazwischen** liegt der „menschliche Gesang“: Ton stimmt, aber die Silbe lebt noch.

Die Anzeige **„Natürliche Taste“** zeigt, wo die Stimme ohne Transposition klingt (männliche Stimmen um A1–C2, weibliche um A2–C3).

## Regler

**Text & Stimme:** Sprechtempo und Ausdruck (Variation) wirken beim nächsten *Rendern*. Bei *Thorsten Emotional* lässt sich der Sprecher wählen (z. B. *Whisper*, *Amused*, *Angry*, *Sleepy*, *Drunk* …).

**Stimme:** Formant (Stimmcharakter: tiefer/größer ↔ heller/kleiner), Transpose, Tempo (Abspielgeschwindigkeit), Glide (Portamento bei überlappenden Noten), Attack, Release (Phrase-Modus), Velocity (Lautstärke und Helligkeit).

**Ausdruck – Menschlichkeit:**
* *Vibrato / Vib Rate / Vib Delay* – Vibrato setzt verzögert ein wie bei Sängern
* *Drift* – langsame, zufällige Intonationsschwankung
* *Ansatz* – Ton wird leicht von unten angesungen
* *Hauch* – Atemgeräusch, folgt der Lautstärke der Stimme
* *Chor* – zwei zusätzliche, leicht verstimmte und verzögerte Stimmen links/rechts

**Engine:** *NATUR* (neuronale Stimme) oder *VINTAGE* – LPC-Resynthese mit 8 kHz und 10-Bit-DAC im Stil der Sprachchips der 80er.

**Effekte:** Glanz (Exciter, ergänzt die Höhen der 22-kHz-Stimmen), Chorus, Delay (mit **Host**-Sync und Notenteilung), Reverb, Volume.

**Tipp:** Wird ein Wort falsch in Silben zerlegt, trennen Sie es selbst mit `|`, z. B. `Se|na|tor` oder `peo|ple`.

## Installation

### Bauen über GitHub
1. Den Ordner als Repository auf GitHub hochladen (alles inkl. `.github`).
2. Unter **Actions** läuft „Build Senator 1506“ automatisch (oder manuell über *Run workflow*).
3. Nach ca. 10–15 Minuten unten bei **Artifacts** `Senator1506-Windows` bzw. `Senator1506-macOS` herunterladen.

Der Build lädt automatisch die Sprach-Engine **Piper** und vier freie Stimmen herunter:
Deutsch *Thorsten (high)*, Deutsch *Thorsten Emotional*, Englisch *LJSpeech (US)*, Englisch *Cori (UK)*.

### Windows
ZIP entpacken → **`Installieren.bat`** doppelklicken (fragt nach Administratorrechten). Installiert wird:
* `C:\Program Files\Common Files\VST3\Senator 1506.vst3` (FL Studio und Cubase finden es dort)
* Sprach-Engine und Stimmen nach `C:\ProgramData\CSSynth\Senator1506`
* Standalone nach `C:\Program Files\CSSynth\Senator 1506`

Die Standalone-App läuft auch ohne Installation direkt aus dem entpackten Ordner.

### macOS
`Senator1506-macOS.tar.gz` entpacken → **`Installieren.command`** doppelklicken (ggf. Rechtsklick → Öffnen).
Piper ist ein Intel-Programm; auf Apple-Silicon-Macs installiert das Skript bei Bedarf Rosetta 2.

## Eigene Stimmen

Weitere Piper-Stimmen (`.onnx` + `.onnx.json`) einfach in diesen Ordner legen und **„Stimmen neu laden“** klicken:
* Windows: `%APPDATA%\CSSynth\Senator1506\voices`
* macOS: `~/Library/Application Support/CSSynth/Senator1506/voices`

Auf Deutsch gekennzeichnete Stimmen (`de_…`) verwenden die deutschen Silbenregeln, alle anderen die englischen.
Mit Piper lässt sich auch eine Stimme aus eigenen Aufnahmen trainieren. Bitte die Lizenz jeder Stimme beachten (MODEL_CARD).

## Technik

* JUCE 8, C++17, CMake
* TTS: Piper (VITS, ONNX) als eigener Hilfsprozess – stürzt die Sprach-Engine ab, bleibt die DAW stabil
* Analyse: YIN-Tonhöhenerkennung, Pitch-Marks, Silbensegmentierung über Energie-/Stimmhaftigkeits-Verlauf, LPC (Ordnung 10)
* Echtzeit: TD-PSOLA mit Formantverschiebung, Ping-Pong-Loop im Vokal, 24 Stimmen
* `tests/dsp_test.cpp`: Test des DSP-Kerns ohne JUCE (`g++ -std=c++17 -O2 tests/dsp_test.cpp Source/dsp/*.cpp`)

## Lizenzen

* Piper (Release 2023.11.14-2): MIT-Lizenz; enthält espeak-ng (GPL-3.0) als separates Programm
* Stimmen: Thorsten / Thorsten Emotional CC0, LJSpeech und Cori Public Domain
* JUCE 8: AGPLv3 oder kommerzielle JUCE-Lizenz (für ein geschlossenes, verkauftes Produkt ist eine JUCE-Lizenz nötig)
