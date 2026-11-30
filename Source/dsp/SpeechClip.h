// Senator 1506 - CSSynth
// Analyse von gerenderter Sprache: Tonhoehe (YIN), Pitch-Marks fuer PSOLA,
// Silben-Segmentierung, Loop-Bereiche und LPC-Frames fuer den Vintage-Modus.
#pragma once
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace senator
{

inline float hzToMidi (float hz) { return 69.0f + 12.0f * std::log2 (hz / 440.0f); }
inline float midiToHz (float m)  { return 440.0f * std::exp2 ((m - 69.0f) / 12.0f); }

struct PitchMark
{
    int pos = 0;        // Position in der Quelle (Samples)
    float period = 0;   // Grain-Halbbreite in Quell-Samples
    bool voiced = false;
};

struct LpcFrame
{
    static constexpr int order = 10;
    float k[order] {};  // Reflexionskoeffizienten
    float gain = 0;     // Wurzel der Rest-Leistung
};

struct Segment
{
    int start = 0, end = 0;            // [start, end) in Quell-Samples
    int loopStart = 0, loopEnd = 0;    // stabiler Vokalbereich zum Halten
    float refMidi = 50.0f;             // mittlere Tonhoehe des Segments
    std::string label;
    int word = 0;
};

struct Clip
{
    double sampleRate = 22050.0;
    std::vector<float> audio;

    int hop = 110;                     // Analyse-Raster (5 ms bei 22,05 kHz)
    std::vector<float> f0Filled;       // MIDI-Tonhoehe je Frame, Luecken interpoliert
    std::vector<uint8_t> voiced;
    std::vector<float> energy;         // RMS je Frame

    std::vector<PitchMark> marks;

    static constexpr double lpcRate = 8000.0;
    static constexpr int lpcHop = 80;     // 10 ms
    static constexpr int lpcWin = 200;    // 25 ms
    std::vector<LpcFrame> lpc;

    std::vector<Segment> segments;     // Silben (Woerter) bzw. 1 Segment (Phrase)
    Segment whole;                     // ganzer Clip als ein Segment
    float refMidi = 50.0f;

    int numFrames() const { return (int) f0Filled.size(); }
    float f0At (double srcPos) const;
    bool voicedAt (double srcPos) const;
    int nearestMark (double srcPos) const;
    void lpcAt (double srcPos, float* kOut, float& gainOut) const;
};

// Stille am Anfang/Ende entfernen (mit kleinem Rand)
void trimSilence (std::vector<float>& audio, double sr);

// Fuellt f0, voiced, energy, marks, lpc, refMidi und 'whole'
void analyseClip (Clip& clip);

// Teilt den Clip in 'count' Silben. count <= 0: Anzahl automatisch aus Energie-Gipfeln.
void segmentSyllables (Clip& clip, int count, const std::vector<std::string>& labels, int wordIndex);

// Loop-Bereich und Referenz-Tonhoehe fuer ein Segment bestimmen
void finishSegment (const Clip& clip, Segment& seg);

// Ergebnis eines Render-Vorgangs
struct SylRef { int word = 0; int seg = 0; };

struct RenderedSet
{
    std::string text;
    std::string voiceId;
    bool german = true;
    Clip phrase;
    std::vector<Clip> words;
    std::vector<std::string> wordLabels;
    std::vector<SylRef> syllables;
    float naturalMidi = 50.0f;         // Taste, auf der die Stimme natuerlich klingt
};

} // namespace senator
