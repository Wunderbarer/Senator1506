// Senator 1506 - CSSynth
// Text -> Woerter -> Silben (orthografisch, fuer Anzeige und Silbenzahl)
#pragma once
#include <string>
#include <vector>

namespace senator
{

struct WordToken
{
    std::string ttsText;               // was an Piper geht (UTF-8, ohne '|')
    std::vector<std::string> syllables; // Anzeige-Labels der Silben
    bool autoCount = false;            // Silbenzahl aus dem Audio ermitteln (Zahlen, Abkuerzungen)
};

struct ParsedText
{
    std::string phraseText;            // ganzer Text fuer den Phrase-Modus
    std::vector<WordToken> words;
};

// german = true: deutsche Regeln, sonst englische.
// '|' im Text erzwingt eine Silbentrennung (z. B. "Se|na|tor").
ParsedText parseText (const std::string& utf8Text, bool german);

std::vector<std::string> syllabifyWord (const std::string& utf8Word, bool german, bool& autoCount);

// UTF-8 Helfer
std::u32string utf8ToU32 (const std::string& s);
std::string u32ToUtf8 (const std::u32string& s);

} // namespace senator
