// Lokaler Test des DSP-Kerns (ohne JUCE)
#include "../Source/dsp/Syllabifier.h"
#include "../Source/dsp/SpeechClip.h"
#include "../Source/dsp/SpeechSynth.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <fstream>

using namespace senator;

static std::vector<float> makeSpeechLike (double sr)
{
    // zwei Silben: "ba" (130 Hz -> 110 Hz) Pause/Konsonant "sa" (120 Hz)
    std::vector<float> out;
    double phase = 0;
    uint32_t r = 7;
    auto noise = [&] { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (float) (r & 0xFFFF) / 32768.0f - 1.0f; };
    const int total = (int) (0.75 * sr);
    // Formantfilter (2 Resonatoren)
    auto reson = [&] (double f, double bw) {
        double R = std::exp (-M_PI * bw / sr);
        double a1 = -2 * R * std::cos (2 * M_PI * f / sr), a2 = R * R;
        return std::make_pair (a1, a2);
    };
    auto [a1, a2] = reson (700, 90);
    auto [b1, b2] = reson (1200, 110);
    double y1 = 0, y2 = 0, z1 = 0, z2 = 0;
    for (int i = 0; i < total; ++i)
    {
        double t = i / sr;
        double f0;
        double env;
        bool voiced = true;
        if (t < 0.30) { f0 = 130 - 60 * t; env = std::sin (M_PI * t / 0.30); }
        else if (t < 0.40) { f0 = 120; env = 0.35; voiced = false; }
        else { f0 = 120 + 10 * std::sin (t * 8); env = std::sin (M_PI * (t - 0.40) / 0.35); }
        double e;
        if (voiced)
        {
            phase += f0 / sr;
            e = 0;
            if (phase >= 1) { phase -= 1; e = 1.0; }
        }
        else e = noise() * 0.3;
        double y = e - a1 * y1 - a2 * y2; y2 = y1; y1 = y;
        double z = y - b1 * z1 - b2 * z2; z2 = z1; z1 = z;
        out.push_back ((float) (z * env * 0.02));
    }
    float peak = 0; for (float s : out) peak = std::max (peak, std::abs (s));
    for (auto& s : out) s *= 0.8f / peak;
    return out;
}

int main()
{
    // Silbentrennung
    for (auto w : { "Senator", "Sprache", "Feier", "Theater", "Synthesizer", "Hallo", "Welt", "Zucker", "1506", "Se|na|tor", "Kühlschrank" })
    {
        bool a; auto s = syllabifyWord (w, true, a);
        std::printf ("DE %-12s ->", w); for (auto& x : s) std::printf (" [%s]", x.c_str()); std::printf (a ? " (auto)\n" : "\n");
    }
    for (auto w : { "make", "table", "every", "jumped", "boxes", "hello", "world", "queen", "yesterday", "beautiful", "people" })
    {
        bool a; auto s = syllabifyWord (w, false, a);
        std::printf ("EN %-12s ->", w); for (auto& x : s) std::printf (" [%s]", x.c_str()); std::printf ("\n");
    }
    auto pt = parseText ("Hallo, Welt! Ich bin der Senator 1506.", true);
    std::printf ("phrase: '%s', words=%zu\n", pt.phraseText.c_str(), pt.words.size());

    // Analyse
    Clip c;
    c.sampleRate = 22050;
    c.audio = makeSpeechLike (c.sampleRate);
    trimSilence (c.audio, c.sampleRate);
    analyseClip (c);
    int voicedFrames = 0; for (auto v : c.voiced) voicedFrames += v;
    std::printf ("frames=%d voiced=%d refMidi=%.2f (130Hz=%.2f 110Hz=%.2f) marks=%zu lpc=%zu\n",
                 c.numFrames(), voicedFrames, c.refMidi, hzToMidi (130), hzToMidi (110), c.marks.size(), c.lpc.size());
    segmentSyllables (c, 2, { "ba", "sa" }, 0);
    for (auto& s : c.segments)
        std::printf ("seg %s: %.3f-%.3f s loop %.3f-%.3f ref %.2f\n", s.label.c_str(), s.start / 22050.0, s.end / 22050.0,
                     s.loopStart / 22050.0, s.loopEnd / 22050.0, s.refMidi);
    Clip c2 = c;
    segmentSyllables (c2, 0, { "auto" }, 0);
    std::printf ("auto count -> %zu segments\n", c2.segments.size());

    // Synth
    RenderedSet set;
    set.words.push_back (c);
    set.syllables = { { 0, 0 }, { 0, 1 } };
    set.phrase = c;
    set.phrase.segments = { c.whole };

    const double sr = 48000;
    for (int engine = 0; engine < 2; ++engine)
    {
        SpeechSynth synth;
        synth.prepare (sr);
        synth.setSet (&set);
        EngineParams p;
        p.engine = (EngineType) engine;
        p.sing = 1.0f;
        p.vibDepth = 0; p.drift = 0; p.scoop = 0; p.breath = engine == 0 ? 0.0f : 0.0f;
        std::vector<float> L ((size_t) sr * 2, 0.0f), R ((size_t) sr * 2, 0.0f);
        synth.noteOn (69, 1.0f, p);  // A4 = 440 Hz
        const int block = 512;
        for (int i = 0; i + block <= (int) L.size(); i += block)
        {
            if (i == (int) (sr * 0.8)) synth.noteOff (69, p);
            synth.render (L.data() + i, R.data() + i, block, p);
        }
        std::ofstream f (engine == 0 ? "/tmp/out_nat.raw" : "/tmp/out_vin.raw", std::ios::binary);
        f.write ((const char*) L.data(), (std::streamsize) (L.size() * sizeof (float)));
        float peak = 0; for (float s : L) peak = std::max (peak, std::abs (s));
        std::printf ("engine %d peak %.3f activeVoices %d\n", engine, peak, synth.activeVoices.load());
    }
    std::ofstream f ("/tmp/in.raw", std::ios::binary);
    f.write ((const char*) c.audio.data(), (std::streamsize) (c.audio.size() * sizeof (float)));
    return 0;
}
