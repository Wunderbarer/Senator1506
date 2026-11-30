// Senator 1506 - CSSynth
// Echtzeit-Stimmen: TD-PSOLA (Natur) und LPC-Resynthese (Vintage, 8 kHz)
#pragma once
#include "SpeechClip.h"
#include <array>
#include <atomic>
#include <cstdint>

namespace senator
{

enum class PlayMode { Syllable = 0, Phrase = 1, Word = 2 };
enum class EngineType { Natural = 0, Vintage = 1 };

struct EngineParams
{
    PlayMode mode = PlayMode::Syllable;
    EngineType engine = EngineType::Natural;
    float sing = 0.6f;          // 0 = Sprechen (Original-Intonation), 1 = Singen (exakt auf der Note)
    float formantSemis = 0.0f;  // Formantverschiebung (Stimmcharakter)
    float transpose = 0.0f;
    float bend = 0.0f;
    float tempo = 1.0f;         // Sprechtempo beim Abspielen
    float vibDepth = 0.25f;     // Halbtoene
    float vibRate = 5.5f;       // Hz
    float vibDelayMs = 300.0f;
    float drift = 0.35f;        // 0..1
    float scoop = 0.3f;         // 0..1 (Ansatz von unten)
    float breath = 0.1f;        // 0..1 (Hauch)
    float choir = 0.0f;         // 0..1 (Doppelung)
    float attackMs = 4.0f;
    float releaseMs = 150.0f;
    float glideMs = 60.0f;
    bool legato = false;
    float velSens = 0.6f;
    bool oneShot = false;       // Phrase-Modus: bis zum Ende sprechen
    int wordBaseNote = 48;      // Wort-Modus: erstes Wort auf dieser Taste
};

class Voice
{
public:
    struct StartInfo
    {
        const Clip* clip = nullptr;
        Segment seg;
        PlayMode mode = PlayMode::Syllable;
        int note = 60;
        float velocity = 1.0f;
        float startPitch = 60.0f;
        bool useScoop = true;
        float pan = 0.0f;           // -1..1
        float detuneCents = 0.0f;
        float formantOffset = 0.0f; // Halbtoene
        int delaySamples = 0;
        float gain = 1.0f;
        uint32_t seed = 1;
        int64_t startClock = 0;
        bool isMain = true;
    };

    void start (const StartInfo& info, double hostRate);
    void release();                  // Taste losgelassen
    void kill (float fadeMs);        // schnelles Ausblenden
    void reset() { active = false; held = false; }
    void render (float* L, float* R, int n, const EngineParams& p);

    bool isActive() const { return active; }
    bool isHeld() const { return held; }
    int getNote() const { return note; }
    bool isMain() const { return main; }
    int64_t getStartClock() const { return startClock; }
    float getCurrentPitch() const { return curNote; }

private:
    void renderNatural (float* out, int n, const EngineParams& p);
    void renderVintage (float* out, int n, const EngineParams& p);
    void emitGrain (const EngineParams& p);
    void advance (double dSrc);
    float targetMidi (double srcPos, const EngineParams& p) const;
    void updateModulators (double tSec, const EngineParams& p);
    float noise();
    static float hermite (const std::vector<float>& a, double pos);

    bool active = false, held = false, main = true;
    int note = 60;
    int64_t startClock = 0;
    const Clip* clip = nullptr;
    Segment seg;
    PlayMode mode = PlayMode::Syllable;
    double hostRate = 44100.0;

    // Transport in der Quelle
    double pos = 0.0;
    int dir = 1;
    bool srcDone = false;

    // PSOLA
    static constexpr int ringSize = 16384;
    static constexpr int ringMask = ringSize - 1;
    std::array<float, ringSize> ring {};
    int64_t outCount = 0;
    double nextMark = 0.0;
    int64_t lastGrainEnd = 0;

    // Vintage
    double phase8k = 0.0;
    float pitchPhase = 0.0f;
    float bState[LpcFrame::order + 1] {};
    float deemph = 0.0f, heldSample = 0.0f, vintageLp = 0.0f;
    int silentCount = 0;
    int delayLeft = 0;

    // Huellkurve
    float amp = 0.0f, attackStep = 1.0f;
    float fade = 1.0f, fadeStep = 0.0f;
    bool fading = false;

    // Modulation
    float curNote = 60.0f, targetNote = 60.0f;
    float vib = 0.0f, driftVal = 0.0f, scoopVal = 0.0f, scoopStart = 0.0f;
    double lastModTime = 0.0;
    float vibPhase0 = 0.0f;
    float detune = 0.0f, formantOffset = 0.0f;
    bool useScoop = true;

    // Klang
    float velGain = 1.0f, velocity = 1.0f, gain = 1.0f;
    float panL = 0.707f, panR = 0.707f;
    float tiltLp = 0.0f;
    float breathHp = 0.0f, breathHpIn = 0.0f, breathLp = 0.0f, envFollow = 0.0f;
    uint32_t rng = 1;
};

class SpeechSynth
{
public:
    static constexpr int maxVoices = 24;

    void prepare (double sampleRate);
    void setSet (const RenderedSet* s);
    const RenderedSet* getSet() const { return set; }

    void noteOn (int note, float velocity, const EngineParams& p);
    void noteOff (int note, const EngineParams& p);
    void allNotesOff();
    void resetCursor() { cursor.store (0); }
    void render (float* L, float* R, int n, const EngineParams& p);

    std::atomic<int> cursor { 0 };       // naechste Silbe
    std::atomic<int> lastPlayed { -1 };  // zuletzt gespielte Silbe / Wort
    std::atomic<int> activeVoices { 0 };

private:
    Voice* findFreeVoice();
    const RenderedSet* set = nullptr;
    std::array<Voice, maxVoices> voices;
    double sr = 44100.0;
    int64_t clock = 0;
    int64_t lastNoteOnClock = -1000000;
    int lastChordSyl = -1;
    float lastPitch = -1.0f;
    uint32_t seedCounter = 12345;
};

} // namespace senator
