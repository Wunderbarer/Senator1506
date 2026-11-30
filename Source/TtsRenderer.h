// Senator 1506 - CSSynth
// Rendert Text mit Piper (neuronales TTS, Hilfsprozess) im Hintergrund
// und baut daraus das analysierte RenderedSet fuer die Echtzeit-Stimmen.
#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>
#include "VoiceLibrary.h"
#include "dsp/SpeechClip.h"
#include "dsp/Syllabifier.h"
#include <atomic>
#include <memory>
#include <optional>

namespace senator
{

struct RenderRequest
{
    juce::String text;
    VoiceInfo voice;
    int speakerId = 0;
    float lengthScale = 1.0f;   // > 1 = langsamer
    float noiseScale = 0.667f;  // Ausdruck/Variation
    float noiseW = 0.8f;        // Variation im Timing
};

struct RebuildRequest
{
    juce::String text;
    juce::String voiceId;
    bool german = true;
    double sampleRate = 22050.0;
    std::vector<float> phrase;
    std::vector<std::vector<float>> words;
};

class TtsRenderer : private juce::Thread,
                    public juce::ChangeBroadcaster
{
public:
    static constexpr int maxWords = 64;

    TtsRenderer();
    ~TtsRenderer() override;

    void requestRender (const RenderRequest& r);
    void requestRebuild (RebuildRequest r);

    std::unique_ptr<RenderedSet> takeResult();
    juce::String getStatus() const;
    bool isBusy() const { return busy.load(); }
    bool lastFailed() const { return failed.load(); }

    // Baut ein RenderedSet aus bereits vorhandenem Audio (Analyse + Silben)
    static std::unique_ptr<RenderedSet> buildSet (const ParsedText& parsed, const juce::String& text, const juce::String& voiceId,
                                                  bool german, double sampleRate, std::vector<float> phrase,
                                                  std::vector<std::vector<float>> words);

private:
    void run() override;
    std::unique_ptr<RenderedSet> doRender (const RenderRequest& r, juce::String& error);
    bool runPiper (const juce::File& piper, const RenderRequest& r, const juce::File& input, bool json,
                   const juce::File& outputFile, const juce::File& outDir, juce::String& log);
    static bool loadWav (const juce::File& f, std::vector<float>& out, double& sampleRate);
    void setStatus (const juce::String& s);

    mutable juce::CriticalSection lock;
    std::optional<RenderRequest> pendingRender;
    std::optional<RebuildRequest> pendingRebuild;
    std::unique_ptr<RenderedSet> result;
    juce::String status { "Bereit" };
    std::atomic<bool> busy { false }, failed { false };
};

} // namespace senator
