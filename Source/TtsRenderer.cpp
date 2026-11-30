// Senator 1506 - CSSynth
#include "TtsRenderer.h"
#include <algorithm>

namespace senator
{

namespace
{
    juce::String quoted (const juce::File& f) { return "\"" + f.getFullPathName() + "\""; }
    juce::String shellQuoted (const juce::String& s) { return "'" + s.replace ("'", "'\\''") + "'"; }
    juce::String num (float v) { return juce::String (v, 3); }
}

TtsRenderer::TtsRenderer() : juce::Thread ("Senator TTS")
{
    startThread (juce::Thread::Priority::low);
}

TtsRenderer::~TtsRenderer()
{
    signalThreadShouldExit();
    notify();
    stopThread (8000);
}

void TtsRenderer::setStatus (const juce::String& s)
{
    const juce::ScopedLock sl (lock);
    status = s;
}

juce::String TtsRenderer::getStatus() const
{
    const juce::ScopedLock sl (lock);
    return status;
}

void TtsRenderer::requestRender (const RenderRequest& r)
{
    {
        const juce::ScopedLock sl (lock);
        pendingRender = r;
        pendingRebuild.reset();
    }
    busy = true;
    notify();
}

void TtsRenderer::requestRebuild (RebuildRequest r)
{
    {
        const juce::ScopedLock sl (lock);
        pendingRebuild = std::move (r);
        pendingRender.reset();
    }
    busy = true;
    notify();
}

std::unique_ptr<RenderedSet> TtsRenderer::takeResult()
{
    const juce::ScopedLock sl (lock);
    return std::move (result);
}

void TtsRenderer::run()
{
    while (! threadShouldExit())
    {
        std::optional<RenderRequest> render;
        std::optional<RebuildRequest> rebuild;
        {
            const juce::ScopedLock sl (lock);
            render.swap (pendingRender);
            rebuild.swap (pendingRebuild);
        }

        if (! render && ! rebuild)
        {
            busy = false;
            wait (-1);
            continue;
        }

        busy = true;
        std::unique_ptr<RenderedSet> set;
        juce::String error;

        if (rebuild)
        {
            setStatus ("Lade gespeicherte Sprache ...");
            const auto parsed = parseText (rebuild->text.toStdString(), rebuild->german);
            set = buildSet (parsed, rebuild->text, rebuild->voiceId, rebuild->german, rebuild->sampleRate,
                            std::move (rebuild->phrase), std::move (rebuild->words));
        }
        else
        {
            set = doRender (*render, error);
        }

        if (threadShouldExit()) break;

        bool superseded;
        {
            const juce::ScopedLock sl (lock);
            superseded = pendingRender.has_value() || pendingRebuild.has_value();
            if (! superseded)
            {
                if (set != nullptr)
                {
                    juce::String s;
                    s << (int) set->syllables.size() << " Silben, " << (int) set->words.size() << juce::String::fromUTF8 (" Wörter");
                    status = juce::String::fromUTF8 ("Bereit – ") + s;
                    result = std::move (set);
                    failed = false;
                }
                else
                {
                    status = error.isNotEmpty() ? error : juce::String ("Fehler beim Rendern");
                    failed = true;
                }
            }
        }
        if (! superseded) sendChangeMessage();
    }
    busy = false;
}

bool TtsRenderer::loadWav (const juce::File& f, std::vector<float>& out, double& sampleRate)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (f));
    if (reader == nullptr || reader->lengthInSamples <= 0) return false;
    const int len = (int) std::min<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 120));
    juce::AudioBuffer<float> buf ((int) std::max (1u, reader->numChannels), len);
    reader->read (&buf, 0, len, 0, true, true);
    out.assign (buf.getReadPointer (0), buf.getReadPointer (0) + len);
    sampleRate = reader->sampleRate;
    return true;
}

bool TtsRenderer::runPiper (const juce::File& piper, const RenderRequest& r, const juce::File& input, bool json,
                            const juce::File& outputFile, const juce::File& outDir, juce::String& log)
{
    juce::String args;
    args << " --model " << quoted (r.voice.model)
         << " --config " << quoted (r.voice.config)
         << " --length_scale " << num (r.lengthScale)
         << " --noise_scale " << num (r.noiseScale)
         << " --noise_w " << num (r.noiseW)
         << " --sentence_silence 0.25";
    if (json) args << " --json-input --output_dir " << quoted (outDir);
    else
    {
        args << " --output_file " << quoted (outputFile);
        if (r.voice.speakers.size() > 1) args << " --speaker " << r.speakerId;
    }

    juce::ChildProcess proc;
    bool started = false;
   #if JUCE_WINDOWS
    const juce::String cmd = "cmd.exe /S /C \"" + quoted (piper) + args + " < " + quoted (input) + "\"";
    started = proc.start (cmd, juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr);
   #else
    piper.setExecutePermission (true);
    const auto dir = piper.getParentDirectory().getFullPathName();
    juce::String script;
    script << "cd " << shellQuoted (dir)
           << " && DYLD_LIBRARY_PATH=" << shellQuoted (dir + ":" + dir + "/lib")
           << " LD_LIBRARY_PATH=" << shellQuoted (dir + ":" + dir + "/lib")
           << " ./piper" << args << " < " << shellQuoted (input.getFullPathName());
    started = proc.start (juce::StringArray { "/bin/sh", "-c", script },
                          juce::ChildProcess::wantStdOut | juce::ChildProcess::wantStdErr);
   #endif
    if (! started) { log << "Piper konnte nicht gestartet werden.\n"; return false; }

    log << proc.readAllProcessOutput();
    proc.waitForProcessToFinish (120000);
    return proc.getExitCode() == 0;
}

std::unique_ptr<RenderedSet> TtsRenderer::doRender (const RenderRequest& r, juce::String& error)
{
    const auto piper = VoiceLibrary::findPiperExecutable();
    if (! piper.existsAsFile())
    {
        error = juce::String::fromUTF8 ("Piper nicht gefunden – bitte Installer ausführen (siehe README)");
        return {};
    }
    if (! r.voice.model.existsAsFile())
    {
        error = juce::String::fromUTF8 ("Keine Stimme gefunden – bitte Installer ausführen");
        return {};
    }

    const auto parsed = parseText (r.text.toStdString(), r.voice.german);
    if (parsed.words.empty())
    {
        error = "Bitte Text eingeben";
        return {};
    }

    setStatus ("Rendere Sprache ...");

    // Piper kommt mit Umlauten im Pfad nicht zurecht -> notfalls auf einen ASCII-Pfad ausweichen
    auto tmpBase = juce::File::getSpecialLocation (juce::File::tempDirectory);
    auto isAscii = [] (const juce::String& s) { for (auto c : s) if ((juce::uint32) c > 127) return false; return true; };
    if (! isAscii (tmpBase.getFullPathName()))
        tmpBase = juce::File::getSpecialLocation (juce::File::commonDocumentsDirectory).getChildFile ("Senator1506Temp");
    tmpBase.createDirectory();
    auto tmp = tmpBase.getChildFile ("Senator1506_" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
    tmp.createDirectory();

    const int nWords = std::min ((int) parsed.words.size(), maxWords);

    struct Job { juce::String text; juce::File wav; };
    std::vector<Job> jobs;
    jobs.push_back ({ juce::String::fromUTF8 (parsed.phraseText.c_str()), tmp.getChildFile ("phrase.wav") });
    for (int i = 0; i < nWords; ++i)
        jobs.push_back ({ juce::String::fromUTF8 (parsed.words[(size_t) i].ttsText.c_str()),
                          tmp.getChildFile ("w" + juce::String (i) + ".wav") });

    juce::String lines;
    for (auto& j : jobs)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("text", j.text);
        o->setProperty ("output_file", j.wav.getFullPathName());
        if (r.voice.speakers.size() > 1) o->setProperty ("speaker_id", r.speakerId);
        lines << juce::JSON::toString (juce::var (o), true) << "\n";
    }
    const auto input = tmp.getChildFile ("input.jsonl");
    input.replaceWithText (lines, false, false, "\n");

    juce::String log;
    runPiper (piper, r, input, true, {}, tmp, log);

    // Fallback: fehlende Dateien einzeln rendern
    for (size_t k = 0; k < jobs.size(); ++k)
    {
        if (threadShouldExit()) break;
        if (jobs[k].wav.getSize() > 100) continue;
        setStatus ("Rendere einzeln " + juce::String ((int) k + 1) + "/" + juce::String ((int) jobs.size()) + " ...");
        const auto txt = tmp.getChildFile ("line" + juce::String ((int) k) + ".txt");
        txt.replaceWithText (jobs[k].text + "\n", false, false, "\n");
        runPiper (piper, r, txt, false, jobs[k].wav, tmp, log);
    }

    std::vector<float> phrase;
    double sr = r.voice.sampleRate;
    if (! loadWav (jobs[0].wav, phrase, sr))
    {
        tmp.deleteRecursively();
        error = "Piper-Fehler: " + log.trim().fromLastOccurrenceOf ("\n", false, false).substring (0, 120);
        if (error.length() < 14) error = "Piper hat kein Audio erzeugt";
        return {};
    }

    std::vector<std::vector<float>> words ((size_t) nWords);
    for (int i = 0; i < nWords; ++i)
    {
        double wsr = sr;
        if (! loadWav (jobs[(size_t) i + 1].wav, words[(size_t) i], wsr))
            words[(size_t) i].clear();
    }

    tmp.deleteRecursively();
    setStatus ("Analysiere Silben ...");
    return buildSet (parsed, r.text, r.voice.id, r.voice.german, sr, std::move (phrase), std::move (words));
}

std::unique_ptr<RenderedSet> TtsRenderer::buildSet (const ParsedText& parsed, const juce::String& text, const juce::String& voiceId,
                                                    bool german, double sampleRate, std::vector<float> phrase,
                                                    std::vector<std::vector<float>> words)
{
    auto set = std::make_unique<RenderedSet>();
    set->text = text.toStdString();
    set->voiceId = voiceId.toStdString();
    set->german = german;

    set->phrase.sampleRate = sampleRate;
    set->phrase.audio = std::move (phrase);
    trimSilence (set->phrase.audio, sampleRate);
    analyseClip (set->phrase);
    set->phrase.segments = { set->phrase.whole };
    set->phrase.segments[0].label = "Phrase";

    const int nWords = std::min ((int) parsed.words.size(), (int) words.size());
    std::vector<float> refs;
    for (int i = 0; i < nWords; ++i)
    {
        const auto& tok = parsed.words[(size_t) i];
        Clip c;
        c.sampleRate = sampleRate;
        c.audio = std::move (words[(size_t) i]);
        if (c.audio.size() < 64)
        {
            // kein Audio: kurze Stille, damit Indizes stimmen
            c.audio.assign ((size_t) (sampleRate * 0.05), 0.0f);
        }
        trimSilence (c.audio, sampleRate);
        analyseClip (c);
        const int count = tok.autoCount ? 0 : (int) tok.syllables.size();
        std::vector<std::string> labels = tok.syllables;
        if (tok.autoCount) labels = { tok.ttsText };
        segmentSyllables (c, count, labels, i);
        c.whole.label = tok.ttsText;
        c.whole.word = i;
        refs.push_back (c.refMidi);

        for (int s = 0; s < (int) c.segments.size(); ++s)
            set->syllables.push_back ({ i, s });
        set->wordLabels.push_back (tok.ttsText);
        set->words.push_back (std::move (c));
    }

    if (! refs.empty())
    {
        std::nth_element (refs.begin(), refs.begin() + (long) (refs.size() / 2), refs.end());
        set->naturalMidi = refs[refs.size() / 2];
    }
    else set->naturalMidi = set->phrase.refMidi;

    return set;
}

} // namespace senator
