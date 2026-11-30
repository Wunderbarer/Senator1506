// Senator 1506 - CSSynth
// Text-zu-Sprache-Instrument: neuronale Stimme, auf dem Keyboard spielbar
// (c) by Christian Saak
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "TtsRenderer.h"
#include "VoiceLibrary.h"
#include "dsp/SpeechSynth.h"
#include <array>
#include <atomic>
#include <deque>

class SenatorAudioProcessor : public juce::AudioProcessor,
                              private juce::ChangeListener,
                              private juce::Timer
{
public:
    SenatorAudioProcessor();
    ~SenatorAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Senator 1506"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Fuer die Oberflaeche (Message-Thread)
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    senator::VoiceLibrary voiceLibrary;

    juce::String getText() const;
    void setText (const juce::String& t);
    juce::String getVoiceId() const;
    void setVoiceId (const juce::String& id);
    int getSpeakerId() const;
    void setSpeakerId (int id);

    void startRender();
    void rescanVoices();
    juce::String getRenderStatus() const { return renderer.getStatus(); }
    bool isRendering() const { return renderer.isBusy(); }
    bool renderFailed() const { return renderer.lastFailed(); }

    const senator::RenderedSet* getNewestSet() const;   // nur Message-Thread
    int getSetGeneration() const { return setGeneration; }
    int getCursor() const { return synth.cursor.load(); }
    void setCursor (int c) { synth.cursor.store (c); }
    int getLastPlayed() const { return synth.lastPlayed.load(); }
    int getActiveVoices() const { return synth.activeVoices.load(); }

    static juce::String midiNoteName (int note);

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void installSet (std::unique_ptr<senator::RenderedSet> set);
    senator::EngineParams readParams() const;
    void handleMidi (const juce::MidiMessage& m, senator::EngineParams& p);
    void applyEffects (juce::AudioBuffer<float>& buffer, int numSamples);

    senator::TtsRenderer renderer;
    senator::SpeechSynth synth;

    // Sets: Besitz auf dem Message-Thread, Audio-Thread bekommt Zeiger
    mutable juce::CriticalSection setsLock;
    std::deque<std::unique_ptr<senator::RenderedSet>> sets;
    std::atomic<senator::RenderedSet*> pendingSet { nullptr };
    std::atomic<senator::RenderedSet*> audioSet { nullptr };
    int setGeneration = 0;
    bool autoRenderDone = false;
    std::atomic<bool> stateWasLoaded { false };

    // MIDI-Zustand
    bool sustain = false;
    std::array<bool, 128> sustained {};
    float pitchBend = 0.0f;
    float modWheel = 0.0f;
    bool wasPlaying = false;
    double bpm = 120.0;

    // Effekte
    double sampleRate = 44100.0;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::AudioBuffer<float> delayBuffer;
    int delayWrite = 0;
    float delaySmoothed = 0.0f;
    float exciterLp[2] {};
    juce::SmoothedValue<float> volumeSmoothed;

    std::atomic<float>* p_mode; std::atomic<float>* p_engine; std::atomic<float>* p_sing; std::atomic<float>* p_formant;
    std::atomic<float>* p_transpose; std::atomic<float>* p_tempo; std::atomic<float>* p_vibDepth; std::atomic<float>* p_vibRate;
    std::atomic<float>* p_vibDelay; std::atomic<float>* p_drift; std::atomic<float>* p_scoop; std::atomic<float>* p_breath;
    std::atomic<float>* p_choir; std::atomic<float>* p_glide; std::atomic<float>* p_legato; std::atomic<float>* p_attack;
    std::atomic<float>* p_release; std::atomic<float>* p_velSens; std::atomic<float>* p_oneShot; std::atomic<float>* p_glanz;
    std::atomic<float>* p_chorusMix; std::atomic<float>* p_chorusRate; std::atomic<float>* p_delayMix; std::atomic<float>* p_delayTime;
    std::atomic<float>* p_delayFb; std::atomic<float>* p_delaySync; std::atomic<float>* p_delayDiv; std::atomic<float>* p_reverbMix;
    std::atomic<float>* p_reverbSize; std::atomic<float>* p_volume; std::atomic<float>* p_ttsSpeed; std::atomic<float>* p_ttsExpr;

    JUCE_DECLARE_WEAK_REFERENCEABLE (SenatorAudioProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SenatorAudioProcessor)
};
