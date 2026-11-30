// Senator 1506 - CSSynth
#include "SpeechSynth.h"
#include <algorithm>
#include <cmath>

namespace senator
{

namespace
{
    constexpr float twoPi = 6.28318530717958f;
    constexpr int maxGrainHalf = 3000;   // obere Grenze der Grain-Halbbreite (Ausgangs-Samples)
}

//==============================================================================
float Voice::hermite (const std::vector<float>& a, double pos)
{
    const int n = (int) a.size();
    const int i = (int) std::floor (pos);
    const float t = (float) (pos - i);
    auto at = [&] (int k) { return (k >= 0 && k < n) ? a[(size_t) k] : 0.0f; };
    const float xm1 = at (i - 1), x0 = at (i), x1 = at (i + 1), x2 = at (i + 2);
    const float c0 = x0;
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * t + c2) * t + c1) * t + c0;
}

float Voice::noise()
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (float) (rng & 0xFFFFFF) / 8388608.0f - 1.0f;
}

void Voice::start (const StartInfo& info, double rate)
{
    hostRate = rate;
    clip = info.clip;
    seg = info.seg;
    mode = info.mode;
    note = info.note;
    startClock = info.startClock;
    main = info.isMain;
    active = clip != nullptr && ! clip->audio.empty();
    held = true;

    pos = seg.start;
    dir = 1;
    srcDone = false;

    ring.fill (0.0f);
    outCount = 0;
    nextMark = (double) info.delaySamples;
    lastGrainEnd = 0;
    delayLeft = info.delaySamples;

    phase8k = 0.0;
    pitchPhase = 0.0f;
    std::fill (std::begin (bState), std::end (bState), 0.0f);
    deemph = heldSample = vintageLp = 0.0f;
    silentCount = 0;

    amp = 0.0f;
    fade = 1.0f;
    fadeStep = 0.0f;
    fading = false;

    targetNote = (float) info.note;
    curNote = info.startPitch;
    vib = driftVal = 0.0f;
    useScoop = info.useScoop;
    scoopVal = 0.0f;
    lastModTime = 0.0;
    detune = info.detuneCents / 100.0f;
    formantOffset = info.formantOffset;
    rng = info.seed * 2654435761u + 1u;
    if (rng == 0) rng = 1;
    vibPhase0 = (noise() * 0.5f + 0.5f) * twoPi;

    velocity = info.velocity;
    gain = info.gain;
    const float angle = (info.pan * 0.5f + 0.5f) * 1.5707963f;
    panL = std::cos (angle);
    panR = std::sin (angle);
    tiltLp = breathHp = breathHpIn = breathLp = envFollow = 0.0f;
}

void Voice::release()
{
    held = false;
    dir = 1;
}

void Voice::kill (float fadeMs)
{
    fading = true;
    const float samples = std::max (1.0f, fadeMs * 0.001f * (float) hostRate);
    fadeStep = std::max (fadeStep, 1.0f / samples);
}

void Voice::advance (double dSrc)
{
    if (srcDone) return;
    pos += dir > 0 ? dSrc : -dSrc;

    const bool canLoop = held && mode != PlayMode::Phrase && seg.loopEnd - seg.loopStart > 8;
    if (canLoop)
    {
        if (dir > 0 && pos >= seg.loopEnd)
        {
            pos = std::max ((double) seg.loopStart, seg.loopEnd - (pos - seg.loopEnd));
            dir = -1;
        }
        else if (dir < 0 && pos <= seg.loopStart)
        {
            pos = std::min ((double) seg.loopEnd, seg.loopStart + (seg.loopStart - pos));
            dir = 1;
        }
    }
    else
    {
        dir = 1;
    }

    if (pos >= seg.end) srcDone = true;
    if (pos < seg.start) pos = seg.start;
}

void Voice::updateModulators (double tSec, const EngineParams& p)
{
    const float dt = (float) std::max (0.0, tSec - lastModTime);
    lastModTime = tSec;

    // Glide / Portamento
    const float tau = std::max (0.001f, p.glideMs * 0.001f * 0.35f);
    curNote += (targetNote - curNote) * (1.0f - std::exp (-dt / tau));

    // Vibrato mit verzoegertem Einsatz
    const float ramp = std::clamp (((float) tSec - p.vibDelayMs * 0.001f) / 0.35f, 0.0f, 1.0f);
    vib = p.vibDepth * ramp * std::sin (twoPi * p.vibRate * (float) tSec + vibPhase0);

    // Drift: langsamer Zufallsweg (Ornstein-Uhlenbeck)
    driftVal += noise() * std::sqrt (dt) * 1.2f;
    driftVal *= std::exp (-dt / 0.6f);

    // Ansatz von unten
    scoopVal = useScoop ? -p.scoop * 1.6f * std::exp (-(float) tSec / 0.07f) : 0.0f;
}

float Voice::targetMidi (double srcPos, const EngineParams& p) const
{
    const float src = clip->f0At (srcPos);
    const float ref = (mode == PlayMode::Phrase) ? clip->refMidi : seg.refMidi;
    const float base = (mode == PlayMode::Word) ? seg.refMidi : curNote;
    const float mods = vib + driftVal * p.drift * 0.3f + scoopVal + detune;
    const float t = base + p.transpose + p.bend + mods + (1.0f - p.sing) * (src - ref);
    return std::clamp (t, 18.0f, 104.0f);
}

void Voice::emitGrain (const EngineParams& p)
{
    if (clip->marks.empty()) { srcDone = true; return; }

    updateModulators (nextMark / hostRate, p);

    const double ratio = clip->sampleRate / hostRate;
    const int mi = clip->nearestMark (pos);
    const PitchMark& m = clip->marks[(size_t) mi];
    const float formantRatio = std::exp2 ((p.formantSemis + formantOffset) / 12.0f);
    const double step = ratio * formantRatio;

    double Ts, half;
    if (m.voiced)
    {
        const float hz = midiToHz (targetMidi (pos, p));
        Ts = hostRate / hz;
        half = m.period / step;
    }
    else
    {
        Ts = m.period / ratio;
        half = Ts;
    }
    half = std::clamp (half, 4.0, (double) maxGrainHalf);
    Ts = std::clamp (Ts, 4.0, (double) maxGrainHalf);

    const int64_t j0 = (int64_t) std::ceil (nextMark - half);
    const int64_t j1 = (int64_t) std::floor (nextMark + half);
    const auto& audio = clip->audio;
    for (int64_t j = std::max (j0, outCount); j <= j1; ++j)
    {
        const double t = (double) j - nextMark;
        const float w = 0.5f + 0.5f * std::cos ((float) (3.14159265358979 * t / half));
        const double sp = m.pos + t * step;
        ring[(size_t) (j & ringMask)] += w * hermite (audio, sp);
    }
    lastGrainEnd = std::max (lastGrainEnd, j1 + 1);

    advance (Ts * ratio * p.tempo);
    nextMark += Ts;
}

void Voice::renderNatural (float* out, int n, const EngineParams& p)
{
    const int64_t blockEnd = outCount + n;
    while (! srcDone && nextMark < (double) (blockEnd + maxGrainHalf))
        emitGrain (p);

    for (int i = 0; i < n; ++i)
    {
        const size_t idx = (size_t) ((outCount + i) & ringMask);
        out[i] = ring[idx];
        ring[idx] = 0.0f;
    }
    outCount += n;

    // Hauch: gefiltertes Rauschen, folgt der Lautstaerke der Stimme
    if (p.breath > 0.001f)
    {
        const float aHp = std::exp (-twoPi * 1300.0f / (float) hostRate);
        const float aLp = std::exp (-twoPi * 7000.0f / (float) hostRate);
        const float atk = 1.0f - std::exp (-1.0f / (0.004f * (float) hostRate));
        const float rel = 1.0f - std::exp (-1.0f / (0.060f * (float) hostRate));
        for (int i = 0; i < n; ++i)
        {
            const float a = std::abs (out[i]);
            envFollow += (a - envFollow) * (a > envFollow ? atk : rel);
            const float w = noise();
            breathHp = aHp * (breathHp + w - breathHpIn);
            breathHpIn = w;
            breathLp = (1.0f - aLp) * breathHp + aLp * breathLp;
            out[i] = out[i] * (1.0f - 0.35f * p.breath) + breathLp * envFollow * p.breath * 2.2f;
        }
    }

    if (srcDone && outCount >= lastGrainEnd) active = false;
}

void Voice::renderVintage (float* out, int n, const EngineParams& p)
{
    constexpr int P = LpcFrame::order;
    const double inc = Clip::lpcRate / hostRate;
    const double dSrc = clip->sampleRate / Clip::lpcRate;
    const float lpA = std::exp (-twoPi * 3400.0f / (float) hostRate);

    for (int i = 0; i < n; ++i)
    {
        if (delayLeft > 0) { --delayLeft; out[i] = 0.0f; ++outCount; continue; }

        phase8k += inc;
        while (phase8k >= 1.0)
        {
            phase8k -= 1.0;
            float e = 0.0f;
            float k[P];
            float g = 0.0f;
            if (! srcDone)
            {
                updateModulators ((double) outCount / hostRate, p);
                clip->lpcAt (pos, k, g);
                if (clip->voicedAt (pos))
                {
                    const float hz = midiToHz (targetMidi (pos, p));
                    pitchPhase += hz / (float) Clip::lpcRate;
                    if (pitchPhase >= 1.0f)
                    {
                        pitchPhase -= 1.0f;
                        e = g * std::sqrt ((float) Clip::lpcRate / hz);
                    }
                }
                else
                {
                    e = g * noise() * 1.732f;
                }
                advance (dSrc * p.tempo);
            }
            else
            {
                for (int q = 0; q < P; ++q) k[q] = 0.0f;
            }

            // Lattice-Synthesefilter
            float f = e;
            float bNew[P + 1];
            for (int q = P; q >= 1; --q)
            {
                f = f - k[q - 1] * bState[q - 1];
                bNew[q] = k[q - 1] * f + bState[q - 1];
            }
            bNew[0] = f;
            for (int q = 0; q <= P; ++q) bState[q] = std::clamp (bNew[q], -8.0f, 8.0f);

            deemph = f + 0.9f * deemph;
            deemph = std::clamp (deemph, -4.0f, 4.0f);
            // 10-Bit-DAC wie bei Sprachchips der 80er
            heldSample = std::round (deemph * 0.5f * 512.0f) / 512.0f;
        }
        vintageLp = (1.0f - lpA) * heldSample + lpA * vintageLp;
        out[i] = vintageLp * 2.0f;
        ++outCount;

        if (srcDone)
        {
            if (std::abs (out[i]) < 1e-4f) ++silentCount; else silentCount = 0;
            if (silentCount > (int) (0.02 * hostRate)) { active = false; for (int r = i + 1; r < n; ++r) out[r] = 0.0f; return; }
        }
    }
}

void Voice::render (float* L, float* R, int n, const EngineParams& p)
{
    if (! active) return;

    float buf[256];
    int done = 0;
    while (done < n && active)
    {
        const int chunk = std::min (256, n - done);
        std::fill (buf, buf + chunk, 0.0f);
        if (p.engine == EngineType::Vintage) renderVintage (buf, chunk, p);
        else renderNatural (buf, chunk, p);

        velGain = 1.0f - p.velSens * (1.0f - velocity);
        const float tilt = (velocity - 0.7f) * p.velSens * 1.4f;
        const float tiltA = std::exp (-twoPi * 2500.0f / (float) hostRate);
        attackStep = 1.0f / std::max (1.0f, p.attackMs * 0.001f * (float) hostRate);

        // Phrase-Modus: Loslassen blendet aus (ausser One-Shot)
        if (mode == PlayMode::Phrase && ! held && ! p.oneShot && ! fading)
        {
            fading = true;
            fadeStep = 1.0f / std::max (1.0f, p.releaseMs * 0.001f * (float) hostRate);
        }

        for (int i = 0; i < chunk; ++i)
        {
            amp = std::min (1.0f, amp + attackStep);
            if (fading)
            {
                fade -= fadeStep;
                if (fade <= 0.0f) { fade = 0.0f; active = false; }
            }
            float s = buf[i];
            tiltLp = (1.0f - tiltA) * s + tiltA * tiltLp;
            s += tilt * (s - tiltLp);
            s *= amp * fade * velGain * gain * 0.6f;
            L[done + i] += s * panL;
            R[done + i] += s * panR;
        }
        done += chunk;
    }
}

//==============================================================================
void SpeechSynth::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto& v : voices) v.reset();
}

void SpeechSynth::setSet (const RenderedSet* s)
{
    set = s;
    for (auto& v : voices) v.reset();
    lastChordSyl = -1;
    if (set != nullptr && cursor.load() >= (int) set->syllables.size()) cursor.store (0);
}

Voice* SpeechSynth::findFreeVoice()
{
    for (auto& v : voices) if (! v.isActive()) return &v;
    Voice* oldest = &voices[0];
    for (auto& v : voices) if (v.getStartClock() < oldest->getStartClock()) oldest = &v;
    return oldest;
}

void SpeechSynth::noteOn (int note, float velocity, const EngineParams& p)
{
    if (set == nullptr) return;

    const Clip* clip = nullptr;
    Segment seg;

    if (p.mode == PlayMode::Syllable)
    {
        const int nSyl = (int) set->syllables.size();
        if (nSyl == 0) return;

        // Keyswitches unterhalb von MIDI 36: 24 Anfang, 26 zurueck, 28 vor, 29 naechstes Wort
        if (note < 36)
        {
            const int c = cursor.load();
            if (note == 24) cursor.store (0);
            else if (note == 26) cursor.store ((c - 1 + nSyl) % nSyl);
            else if (note == 28) cursor.store ((c + 1) % nSyl);
            else if (note == 29) // naechstes Wort
            {
                const int w = set->syllables[(size_t) (c % nSyl)].word;
                int k = c;
                while (k < nSyl && set->syllables[(size_t) k].word == w) ++k;
                cursor.store (k % nSyl);
            }
            return;
        }

        int idx;
        if (clock - lastNoteOnClock < (int64_t) (0.03 * sr) && lastChordSyl >= 0) idx = lastChordSyl;
        else
        {
            idx = cursor.load() % nSyl;
            cursor.store ((idx + 1) % nSyl);
        }
        lastChordSyl = idx;
        lastPlayed.store (idx);
        const SylRef r = set->syllables[(size_t) idx];
        clip = &set->words[(size_t) r.word];
        seg = clip->segments[(size_t) r.seg];
    }
    else if (p.mode == PlayMode::Phrase)
    {
        clip = &set->phrase;
        seg = clip->whole;
        lastPlayed.store (0);
    }
    else
    {
        const int wi = note - p.wordBaseNote;
        if (wi < 0 || wi >= (int) set->words.size()) return;
        clip = &set->words[(size_t) wi];
        seg = clip->whole;
        lastPlayed.store (wi);
    }

    if (clip == nullptr || clip->audio.empty()) return;

    // Glide nur, wenn noch eine Taste gehalten wird (Portamento)
    bool anyHeld = false;
    for (auto& v : voices) if (v.isActive() && v.isHeld() && v.isMain()) anyHeld = true;

    float startPitch = (float) note;
    bool scoop = true;
    if (anyHeld && lastPitch > 0.0f && p.glideMs > 1.0f)
    {
        startPitch = lastPitch;
        scoop = false;
    }
    if (p.legato && anyHeld)
    {
        for (auto& v : voices) if (v.isActive() && v.isHeld()) v.kill (35.0f);
        startPitch = lastPitch > 0.0f ? lastPitch : (float) note;
        scoop = false;
    }

    Voice::StartInfo info;
    info.clip = clip;
    info.seg = seg;
    info.mode = p.mode;
    info.note = note;
    info.velocity = velocity;
    info.startPitch = startPitch;
    info.useScoop = scoop;
    info.startClock = clock;

    const float c = std::clamp (p.choir, 0.0f, 1.0f);

    info.seed = ++seedCounter;
    info.gain = c > 0.01f ? 1.0f - 0.25f * c : 1.0f;
    findFreeVoice()->start (info, sr);

    if (c > 0.01f)
    {
        for (int k = 0; k < 2; ++k)
        {
            Voice::StartInfo x = info;
            const float sign = k == 0 ? -1.0f : 1.0f;
            x.isMain = false;
            x.pan = sign * (0.35f + 0.55f * c);
            x.detuneCents = sign * (5.0f + 14.0f * c);
            x.formantOffset = sign * 0.35f * c;
            x.delaySamples = (int) ((k == 0 ? 0.011 : 0.019) * sr);
            x.gain = 0.75f * c;
            x.seed = ++seedCounter;
            findFreeVoice()->start (x, sr);
        }
    }

    lastPitch = (float) note;
    lastNoteOnClock = clock;
}

void SpeechSynth::noteOff (int note, const EngineParams&)
{
    for (auto& v : voices)
        if (v.isActive() && v.isHeld() && v.getNote() == note)
            v.release();
}

void SpeechSynth::allNotesOff()
{
    for (auto& v : voices) if (v.isActive()) v.kill (20.0f);
}

void SpeechSynth::render (float* L, float* R, int n, const EngineParams& p)
{
    int count = 0;
    for (auto& v : voices)
    {
        if (! v.isActive()) continue;
        v.render (L, R, n, p);
        ++count;
    }
    activeVoices.store (count);
    clock += n;
}

} // namespace senator
