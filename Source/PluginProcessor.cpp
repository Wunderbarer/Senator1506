// Senator 1506 - CSSynth
// (c) by Christian Saak
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace senator;

namespace ids
{
    static const char* mode = "mode";
    static const char* engine = "engine";
    static const char* sing = "sing";
    static const char* formant = "formant";
    static const char* transpose = "transpose";
    static const char* tempo = "tempo";
    static const char* vibDepth = "vibDepth";
    static const char* vibRate = "vibRate";
    static const char* vibDelay = "vibDelay";
    static const char* drift = "drift";
    static const char* scoop = "scoop";
    static const char* breath = "breath";
    static const char* choir = "choir";
    static const char* glide = "glide";
    static const char* legato = "legato";
    static const char* attack = "attack";
    static const char* release = "release";
    static const char* velSens = "velSens";
    static const char* oneShot = "oneShot";
    static const char* glanz = "glanz";
    static const char* chorusMix = "chorusMix";
    static const char* chorusRate = "chorusRate";
    static const char* delayMix = "delayMix";
    static const char* delayTime = "delayTime";
    static const char* delayFb = "delayFb";
    static const char* delaySync = "delaySync";
    static const char* delayDiv = "delayDiv";
    static const char* reverbMix = "reverbMix";
    static const char* reverbSize = "reverbSize";
    static const char* volume = "volume";
    static const char* ttsSpeed = "ttsSpeed";
    static const char* ttsExpr = "ttsExpr";
}

static const char* defaultText = "Ich bin der Senator. Willkommen im Neon-Zeitalter.";

juce::AudioProcessorValueTreeState::ParameterLayout SenatorAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    // fmt: 0 = Prozent, sonst Anzahl Nachkommastellen + 1 (z. B. 1 = ganzzahlig)
    auto fl = [&] (const char* id, const char* name, float lo, float hi, float def, float skew, const char* suffix, int fmt)
    {
        const String suf = String::fromUTF8 (suffix);
        auto toText = [suf, fmt] (float v, int)
        {
            if (fmt == 0) return String (roundToInt (v * 100.0f)) + " %";
            return String (v, fmt - 1) + suf;
        };
        auto fromText = [fmt] (const String& t)
        {
            const float v = t.retainCharacters ("-0123456789.,").replaceCharacter (',', '.').getFloatValue();
            return fmt == 0 ? v / 100.0f : v;
        };
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, String::fromUTF8 (name),
                                                      NormalisableRange<float> (lo, hi, 0.0f, skew), def,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction (toText)
                                                                                     .withValueFromStringFunction (fromText)));
    };

    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::mode, 1 }, "Modus", StringArray { "Silbe", "Phrase", "Wort" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::engine, 1 }, "Engine", StringArray { "Natur", "Vintage" }, 0));
    fl (ids::sing, "Sprechen-Singen", 0.0f, 1.0f, 0.65f, 1.0f, "", 0);
    fl (ids::formant, "Formant", -7.0f, 7.0f, 0.0f, 1.0f, " st", 2);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { ids::transpose, 1 }, "Transpose", -24, 24, 0,
                                                AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return String (v) + " st"; })));
    fl (ids::tempo, "Tempo", 0.5f, 2.0f, 1.0f, 0.63f, "x", 3);
    fl (ids::vibDepth, "Vibrato Tiefe", 0.0f, 1.0f, 0.22f, 0.6f, " st", 3);
    fl (ids::vibRate, "Vibrato Rate", 3.0f, 8.0f, 5.4f, 1.0f, " Hz", 2);
    fl (ids::vibDelay, "Vibrato Delay", 0.0f, 1500.0f, 320.0f, 0.6f, " ms", 1);
    fl (ids::drift, "Drift", 0.0f, 1.0f, 0.35f, 1.0f, "", 0);
    fl (ids::scoop, "Ansatz", 0.0f, 1.0f, 0.3f, 1.0f, "", 0);
    fl (ids::breath, "Hauch", 0.0f, 1.0f, 0.08f, 1.0f, "", 0);
    fl (ids::choir, "Chor", 0.0f, 1.0f, 0.0f, 1.0f, "", 0);
    fl (ids::glide, "Glide", 0.0f, 500.0f, 60.0f, 0.5f, " ms", 1);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::legato, 1 }, "Legato", false));
    fl (ids::attack, "Attack", 0.0f, 200.0f, 4.0f, 0.5f, " ms", 1);
    fl (ids::release, "Release", 10.0f, 2000.0f, 180.0f, 0.4f, " ms", 1);
    fl (ids::velSens, "Velocity", 0.0f, 1.0f, 0.6f, 1.0f, "", 0);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::oneShot, 1 }, "One-Shot", false));
    fl (ids::glanz, "Glanz", 0.0f, 1.0f, 0.3f, 1.0f, "", 0);
    fl (ids::chorusMix, "Chorus Mix", 0.0f, 1.0f, 0.0f, 1.0f, "", 0);
    fl (ids::chorusRate, "Chorus Rate", 0.1f, 3.0f, 0.6f, 0.5f, " Hz", 3);
    fl (ids::delayMix, "Delay Mix", 0.0f, 1.0f, 0.0f, 1.0f, "", 0);
    fl (ids::delayTime, "Delay Zeit", 20.0f, 1500.0f, 350.0f, 0.5f, " ms", 1);
    fl (ids::delayFb, "Delay Feedback", 0.0f, 0.9f, 0.35f, 1.0f, "", 0);
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ids::delaySync, 1 }, "Delay Host", true));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::delayDiv, 1 }, "Delay Teilung",
                                                   StringArray { "1/4", "1/8", "1/8.", "1/16", "1/4.", "1/8T", "1/2" }, 2));
    fl (ids::reverbMix, "Reverb Mix", 0.0f, 1.0f, 0.18f, 1.0f, "", 0);
    fl (ids::reverbSize, "Reverb Größe", 0.0f, 1.0f, 0.6f, 1.0f, "", 0);
    fl (ids::volume, "Volume", -36.0f, 6.0f, -3.0f, 1.0f, " dB", 2);
    fl (ids::ttsSpeed, "Sprechtempo", 0.6f, 1.6f, 1.0f, 1.0f, "x", 3);
    fl (ids::ttsExpr, "Ausdruck", 0.0f, 1.0f, 0.667f, 1.0f, "", 0);
    return l;
}

SenatorAudioProcessor::SenatorAudioProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SENATOR", createLayout())
{
    auto P = [&] (const char* id) { return apvts.getRawParameterValue (id); };
    p_mode = P (ids::mode); p_engine = P (ids::engine); p_sing = P (ids::sing); p_formant = P (ids::formant);
    p_transpose = P (ids::transpose); p_tempo = P (ids::tempo); p_vibDepth = P (ids::vibDepth); p_vibRate = P (ids::vibRate);
    p_vibDelay = P (ids::vibDelay); p_drift = P (ids::drift); p_scoop = P (ids::scoop); p_breath = P (ids::breath);
    p_choir = P (ids::choir); p_glide = P (ids::glide); p_legato = P (ids::legato); p_attack = P (ids::attack);
    p_release = P (ids::release); p_velSens = P (ids::velSens); p_oneShot = P (ids::oneShot); p_glanz = P (ids::glanz);
    p_chorusMix = P (ids::chorusMix); p_chorusRate = P (ids::chorusRate); p_delayMix = P (ids::delayMix); p_delayTime = P (ids::delayTime);
    p_delayFb = P (ids::delayFb); p_delaySync = P (ids::delaySync); p_delayDiv = P (ids::delayDiv); p_reverbMix = P (ids::reverbMix);
    p_reverbSize = P (ids::reverbSize); p_volume = P (ids::volume); p_ttsSpeed = P (ids::ttsSpeed); p_ttsExpr = P (ids::ttsExpr);

    apvts.state.setProperty ("text", defaultText, nullptr);
    voiceLibrary.scan();
    if (! voiceLibrary.getVoices().empty())
        apvts.state.setProperty ("voice", voiceLibrary.getVoices().front().id, nullptr);
    apvts.state.setProperty ("speaker", 0, nullptr);

    renderer.addChangeListener (this);
    startTimer (400);
}

SenatorAudioProcessor::~SenatorAudioProcessor()
{
    stopTimer();
    renderer.removeChangeListener (this);
}

//==============================================================================
juce::String SenatorAudioProcessor::getText() const { return apvts.state.getProperty ("text").toString(); }
void SenatorAudioProcessor::setText (const juce::String& t) { apvts.state.setProperty ("text", t, nullptr); }
juce::String SenatorAudioProcessor::getVoiceId() const { return apvts.state.getProperty ("voice").toString(); }
void SenatorAudioProcessor::setVoiceId (const juce::String& id) { apvts.state.setProperty ("voice", id, nullptr); }
int SenatorAudioProcessor::getSpeakerId() const { return (int) apvts.state.getProperty ("speaker", 0); }
void SenatorAudioProcessor::setSpeakerId (int id) { apvts.state.setProperty ("speaker", id, nullptr); }

juce::String SenatorAudioProcessor::midiNoteName (int note)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    if (note < 0) return "-";
    return juce::String (names[note % 12]) + juce::String (note / 12 - 2);
}

void SenatorAudioProcessor::rescanVoices()
{
    voiceLibrary.scan();
    if (voiceLibrary.findById (getVoiceId()) == nullptr && ! voiceLibrary.getVoices().empty())
        setVoiceId (voiceLibrary.getVoices().front().id);
}

void SenatorAudioProcessor::startRender()
{
    if (voiceLibrary.getVoices().empty()) voiceLibrary.scan();
    const VoiceInfo* v = voiceLibrary.findById (getVoiceId());
    if (v == nullptr && ! voiceLibrary.getVoices().empty())
    {
        v = &voiceLibrary.getVoices().front();
        setVoiceId (v->id);
    }

    RenderRequest r;
    r.text = getText();
    if (v != nullptr) r.voice = *v;
    r.speakerId = juce::jlimit (0, juce::jmax (0, r.voice.speakers.size() - 1), getSpeakerId());
    const float speed = p_ttsSpeed->load();
    const float expr = p_ttsExpr->load();
    r.lengthScale = 1.0f / juce::jmax (0.3f, speed);
    r.noiseScale = 0.25f + 0.65f * expr;
    r.noiseW = 0.3f + 0.7f * expr;
    renderer.requestRender (r);
    autoRenderDone = true;
}

const RenderedSet* SenatorAudioProcessor::getNewestSet() const
{
    const juce::ScopedLock sl (setsLock);
    return sets.empty() ? nullptr : sets.back().get();
}

void SenatorAudioProcessor::installSet (std::unique_ptr<RenderedSet> set)
{
    const juce::ScopedLock sl (setsLock);
    sets.push_back (std::move (set));
    pendingSet.store (sets.back().get());
    ++setGeneration;
}

void SenatorAudioProcessor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (auto r = renderer.takeResult())
        installSet (std::move (r));
}

void SenatorAudioProcessor::timerCallback()
{
    // Erster Start ohne gespeicherten Zustand: Standardtext rendern
    if (! autoRenderDone && ! stateWasLoaded.load() && ! renderer.isBusy())
    {
        autoRenderDone = true;
        if (! voiceLibrary.getVoices().empty()) startRender();
    }

    // Alte Sets freigeben, sobald der Audio-Thread das neueste uebernommen hat
    const juce::ScopedLock sl (setsLock);
    if (sets.size() > 1 && audioSet.load() == sets.back().get() && pendingSet.load() == nullptr)
        while (sets.size() > 1) sets.pop_front();
}

//==============================================================================
bool SenatorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SenatorAudioProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;
    synth.prepare (sr);

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
    chorus.prepare (spec);
    chorus.setCentreDelay (8.0f);
    chorus.setDepth (0.25f);
    chorus.setFeedback (0.0f);
    reverb.prepare (spec);
    reverb.reset();

    delayBuffer.setSize (2, (int) (sr * 3.2) + 8);
    delayBuffer.clear();
    delayWrite = 0;
    delaySmoothed = 0.0f;
    exciterLp[0] = exciterLp[1] = 0.0f;
    volumeSmoothed.reset (sr, 0.05);
    volumeSmoothed.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p_volume->load()));
    sustained.fill (false);
    sustain = false;
}

EngineParams SenatorAudioProcessor::readParams() const
{
    EngineParams p;
    p.mode = (PlayMode) juce::jlimit (0, 2, (int) p_mode->load());
    p.engine = (EngineType) juce::jlimit (0, 1, (int) p_engine->load());
    p.sing = p_sing->load();
    p.formantSemis = p_formant->load();
    p.transpose = p_transpose->load();
    p.bend = pitchBend;
    p.tempo = p_tempo->load();
    p.vibDepth = juce::jmin (1.5f, p_vibDepth->load() + modWheel * 0.8f);
    p.vibRate = p_vibRate->load();
    p.vibDelayMs = modWheel > 0.05f ? 0.0f : p_vibDelay->load();
    p.drift = p_drift->load();
    p.scoop = p_scoop->load();
    p.breath = p_breath->load();
    p.choir = p_choir->load();
    p.glideMs = p_glide->load();
    p.legato = p_legato->load() > 0.5f;
    p.attackMs = p_attack->load();
    p.releaseMs = p_release->load();
    p.velSens = p_velSens->load();
    p.oneShot = p_oneShot->load() > 0.5f;
    p.wordBaseNote = 48;
    return p;
}

void SenatorAudioProcessor::handleMidi (const juce::MidiMessage& m, EngineParams& p)
{
    if (m.isNoteOn())
    {
        sustained[(size_t) m.getNoteNumber()] = false;
        synth.noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
    }
    else if (m.isNoteOff())
    {
        if (sustain) sustained[(size_t) m.getNoteNumber()] = true;
        else synth.noteOff (m.getNoteNumber(), p);
    }
    else if (m.isSustainPedalOn()) sustain = true;
    else if (m.isSustainPedalOff())
    {
        sustain = false;
        for (int n = 0; n < 128; ++n)
            if (sustained[(size_t) n]) { synth.noteOff (n, p); sustained[(size_t) n] = false; }
    }
    else if (m.isPitchWheel())
    {
        pitchBend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
        p.bend = pitchBend;
    }
    else if (m.isControllerOfType (1))
    {
        modWheel = (float) m.getControllerValue() / 127.0f;
        p.vibDepth = juce::jmin (1.5f, p_vibDepth->load() + modWheel * 0.8f);
        p.vibDelayMs = modWheel > 0.05f ? 0.0f : p_vibDelay->load();
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        synth.allNotesOff();
    }
}

void SenatorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    if (auto* s = pendingSet.exchange (nullptr))
    {
        synth.setSet (s);
        audioSet.store (s);
    }

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            const bool playing = pos->getIsPlaying();
            if (playing && ! wasPlaying) synth.resetCursor(); // Silben starten bei jedem Play von vorn
            wasPlaying = playing;
        }
    }

    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    EngineParams p = readParams();
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    juce::HeapBlock<float> dummy;
    if (R == nullptr) { dummy.calloc ((size_t) n); R = dummy.get(); }

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (0, n, meta.samplePosition);
        if (t > pos) { synth.render (L + pos, R + pos, t - pos, p); pos = t; }
        handleMidi (meta.getMessage(), p);
    }
    if (pos < n) synth.render (L + pos, R + pos, n - pos, p);

    applyEffects (buffer, n);
}

void SenatorAudioProcessor::applyEffects (juce::AudioBuffer<float>& buffer, int n)
{
    if (buffer.getNumChannels() < 2) return;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const float sr = (float) sampleRate;

    // Glanz: erzeugt Obertoene oberhalb von ~4 kHz (die Stimmen haben nur 11 kHz Bandbreite)
    const float glanz = p_glanz->load();
    if (glanz > 0.001f)
    {
        const float a = std::exp (-juce::MathConstants<float>::twoPi * 3500.0f / sr);
        float* ch[2] = { L, R };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const float x = ch[c][i];
                exciterLp[c] = (1.0f - a) * x + a * exciterLp[c];
                const float hp = x - exciterLp[c];
                ch[c][i] = x + glanz * 0.7f * std::tanh (hp * 4.0f) * 0.5f;
            }
    }

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), 2, (size_t) n);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    const float chorusMix = p_chorusMix->load();
    if (chorusMix > 0.001f)
    {
        chorus.setMix (chorusMix);
        chorus.setRate (p_chorusRate->load());
        chorus.process (ctx);
    }

    // Delay mit Host-Sync
    const float dMix = p_delayMix->load();
    if (dMix > 0.001f)
    {
        float timeMs = p_delayTime->load();
        if (p_delaySync->load() > 0.5f)
        {
            static const float beats[] = { 1.0f, 0.5f, 0.75f, 0.25f, 1.5f, 1.0f / 3.0f, 2.0f };
            const int div = juce::jlimit (0, 6, (int) p_delayDiv->load());
            timeMs = (float) (60000.0 / juce::jmax (30.0, bpm)) * beats[div];
        }
        const float target = juce::jlimit (1.0f, (float) delayBuffer.getNumSamples() - 4.0f, timeMs * 0.001f * sr);
        if (delaySmoothed <= 0.0f) delaySmoothed = target;
        const float fb = p_delayFb->load();
        const int size = delayBuffer.getNumSamples();
        float* d0 = delayBuffer.getWritePointer (0);
        float* d1 = delayBuffer.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            delaySmoothed += (target - delaySmoothed) * 0.0008f;
            float rp = (float) delayWrite - delaySmoothed;
            while (rp < 0) rp += (float) size;
            const int i0 = (int) rp;
            const int i1 = (i0 + 1) % size;
            const float fr = rp - (float) i0;
            const float dl = d0[i0] + (d0[i1] - d0[i0]) * fr;
            const float dr = d1[i0] + (d1[i1] - d1[i0]) * fr;
            d0[delayWrite] = L[i] + fb * (0.75f * dl + 0.25f * dr);
            d1[delayWrite] = R[i] + fb * (0.75f * dr + 0.25f * dl);
            L[i] += dMix * dl;
            R[i] += dMix * dr;
            delayWrite = (delayWrite + 1) % size;
        }
    }

    const float rMix = p_reverbMix->load();
    if (rMix > 0.001f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.3f + 0.68f * p_reverbSize->load();
        rp.damping = 0.45f;
        rp.wetLevel = rMix * 0.8f;
        rp.dryLevel = 1.0f - rMix * 0.45f;
        rp.width = 1.0f;
        reverb.setParameters (rp);
        reverb.process (ctx);
    }

    volumeSmoothed.setTargetValue (juce::Decibels::decibelsToGain (p_volume->load()));
    for (int i = 0; i < n; ++i)
    {
        const float g = volumeSmoothed.getNextValue();
        for (float* ch : { L, R })
        {
            float x = ch[i] * g;
            const float ax = std::abs (x);
            if (ax > 0.8f) x = std::copysign (0.8f + 0.2f * std::tanh ((ax - 0.8f) / 0.2f), x);
            ch[i] = x;
        }
    }
}

//==============================================================================
namespace
{
    juce::String encodeAudio (const std::vector<float>& a)
    {
        juce::MemoryBlock mb (a.size() * sizeof (juce::int16));
        auto* d = static_cast<juce::int16*> (mb.getData());
        for (size_t i = 0; i < a.size(); ++i)
            d[i] = (juce::int16) juce::jlimit (-32767, 32767, juce::roundToInt (a[i] * 32767.0f));
        return mb.toBase64Encoding();
    }

    std::vector<float> decodeAudio (const juce::String& s)
    {
        juce::MemoryBlock mb;
        if (! mb.fromBase64Encoding (s)) return {};
        const size_t n = mb.getSize() / sizeof (juce::int16);
        const auto* d = static_cast<const juce::int16*> (mb.getData());
        std::vector<float> out (n);
        for (size_t i = 0; i < n; ++i) out[i] = (float) d[i] / 32767.0f;
        return out;
    }
}

void SenatorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr) return;

    {
        const juce::ScopedLock sl (setsLock);
        if (! sets.empty())
        {
            const auto& s = *sets.back();
            auto* r = xml->createNewChildElement ("Render");
            r->setAttribute ("text", juce::String::fromUTF8 (s.text.c_str()));
            r->setAttribute ("voice", juce::String::fromUTF8 (s.voiceId.c_str()));
            r->setAttribute ("german", s.german);
            r->setAttribute ("sr", s.phrase.sampleRate);
            r->setAttribute ("phrase", encodeAudio (s.phrase.audio));
            for (auto& w : s.words)
                r->createNewChildElement ("W")->setAttribute ("d", encodeAudio (w.audio));
        }
    }
    copyXmlToBinary (*xml, destData);
}

void SenatorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr) return;

    std::unique_ptr<juce::XmlElement> render;
    if (auto* r = xml->getChildByName ("Render"))
    {
        render = std::make_unique<juce::XmlElement> (*r);
        xml->removeChildElement (r, true);
    }

    if (xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));

    stateWasLoaded = true;

    if (render != nullptr)
    {
        RebuildRequest rb;
        rb.text = render->getStringAttribute ("text");
        rb.voiceId = render->getStringAttribute ("voice");
        rb.german = render->getBoolAttribute ("german", true);
        rb.sampleRate = render->getDoubleAttribute ("sr", 22050.0);
        rb.phrase = decodeAudio (render->getStringAttribute ("phrase"));
        for (auto* w : render->getChildWithTagNameIterator ("W"))
            rb.words.push_back (decodeAudio (w->getStringAttribute ("d")));
        if (! rb.phrase.empty())
        {
            renderer.requestRebuild (std::move (rb));
            return;
        }
    }

    // Kein gespeichertes Audio: neu rendern (auf dem Message-Thread)
    juce::MessageManager::callAsync ([safe = juce::WeakReference<SenatorAudioProcessor> (this)]
    {
        if (safe != nullptr) safe->startRender();
    });
}

juce::AudioProcessorEditor* SenatorAudioProcessor::createEditor()
{
    return new SenatorAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SenatorAudioProcessor();
}
