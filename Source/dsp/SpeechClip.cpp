// Senator 1506 - CSSynth
#include "SpeechClip.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace senator
{

namespace
{
    constexpr float pi = 3.14159265358979f;
    constexpr double piD = 3.14159265358979323846;

    float median (std::vector<float> v)
    {
        if (v.empty()) return 0.0f;
        const size_t m = v.size() / 2;
        std::nth_element (v.begin(), v.begin() + (long) m, v.end());
        return v[m];
    }

    // Glaettung eines Vektors (gleitender Mittelwert, ungerade Breite)
    std::vector<float> smooth (const std::vector<float>& x, int width)
    {
        const int n = (int) x.size();
        std::vector<float> y ((size_t) n, 0.0f);
        const int h = width / 2;
        for (int i = 0; i < n; ++i)
        {
            float s = 0; int c = 0;
            for (int j = std::max (0, i - h); j <= std::min (n - 1, i + h); ++j) { s += x[(size_t) j]; ++c; }
            y[(size_t) i] = c > 0 ? s / (float) c : 0.0f;
        }
        return y;
    }

    void computeEnergy (Clip& c)
    {
        const int n = (int) c.audio.size();
        const int frames = std::max (1, n / c.hop + 1);
        std::vector<double> prefix ((size_t) n + 1, 0.0);
        for (int i = 0; i < n; ++i) prefix[(size_t) i + 1] = prefix[(size_t) i] + (double) c.audio[(size_t) i] * c.audio[(size_t) i];
        const int half = (int) (0.010 * c.sampleRate);
        c.energy.assign ((size_t) frames, 0.0f);
        for (int f = 0; f < frames; ++f)
        {
            const int center = f * c.hop;
            const int a = std::clamp (center - half, 0, n);
            const int b = std::clamp (center + half, 0, n);
            if (b > a) c.energy[(size_t) f] = (float) std::sqrt ((prefix[(size_t) b] - prefix[(size_t) a]) / (double) (b - a));
        }
    }

    void computePitch (Clip& c)
    {
        const double sr = c.sampleRate;
        const int n = (int) c.audio.size();
        const int frames = (int) c.energy.size();
        const int W = (int) (sr * 0.023);             // Integrationsfenster ~23 ms
        const int tauMin = (int) (sr / 500.0);
        const int tauMax = (int) (sr / 60.0);
        const int pad = W + tauMax + 4;

        std::vector<float> x ((size_t) (n + 2 * pad), 0.0f);
        std::copy (c.audio.begin(), c.audio.end(), x.begin() + pad);

        const float maxE = c.energy.empty() ? 0.0f : *std::max_element (c.energy.begin(), c.energy.end());

        std::vector<float> f0 ((size_t) frames, 0.0f);
        std::vector<uint8_t> v ((size_t) frames, 0);
        std::vector<float> d ((size_t) tauMax + 2, 0.0f);

        for (int f = 0; f < frames; ++f)
        {
            if (c.energy[(size_t) f] < 0.025f * maxE) continue;

            const int start = pad + f * c.hop - (W + tauMax) / 2;
            const float* p = x.data() + start;

            for (int tau = 1; tau <= tauMax; ++tau)
            {
                float s = 0;
                for (int j = 0; j < W; ++j)
                {
                    const float diff = p[j] - p[j + tau];
                    s += diff * diff;
                }
                d[(size_t) tau] = s;
            }
            // kumulative mittlere Normierung
            float run = 0;
            d[0] = 1.0f;
            for (int tau = 1; tau <= tauMax; ++tau)
            {
                run += d[(size_t) tau];
                d[(size_t) tau] = run > 0 ? d[(size_t) tau] * (float) tau / run : 1.0f;
            }

            int best = -1;
            for (int tau = tauMin; tau < tauMax; ++tau)
            {
                if (d[(size_t) tau] < 0.15f)
                {
                    while (tau + 1 < tauMax && d[(size_t) tau + 1] < d[(size_t) tau]) ++tau;
                    best = tau;
                    break;
                }
            }
            if (best < 0)
            {
                best = tauMin;
                for (int tau = tauMin; tau < tauMax; ++tau)
                    if (d[(size_t) tau] < d[(size_t) best]) best = tau;
            }

            const float dmin = d[(size_t) best];
            if (dmin > 0.35f) continue;

            float tauF = (float) best;
            if (best > 1 && best < tauMax)
            {
                const float a = d[(size_t) best - 1], b = d[(size_t) best], cc = d[(size_t) best + 1];
                const float den = a - 2 * b + cc;
                if (std::abs (den) > 1e-9f) tauF += 0.5f * (a - cc) / den;
            }
            f0[(size_t) f] = hzToMidi ((float) sr / tauF);
            v[(size_t) f] = 1;
        }

        // Einzelne stimmhafte Frames entfernen
        for (int f = 0; f < frames; ++f)
        {
            if (! v[(size_t) f]) continue;
            const bool l = f > 0 && v[(size_t) f - 1];
            const bool r = f + 1 < frames && v[(size_t) f + 1];
            if (! l && ! r) v[(size_t) f] = 0;
        }

        // Median gegen Oktavspruenge
        std::vector<float> f0m = f0;
        for (int f = 0; f < frames; ++f)
        {
            if (! v[(size_t) f]) continue;
            std::vector<float> win;
            for (int j = std::max (0, f - 3); j <= std::min (frames - 1, f + 3); ++j)
                if (v[(size_t) j]) win.push_back (f0[(size_t) j]);
            const float med = median (win);
            float val = f0[(size_t) f];
            if (std::abs (val - med) > 7.0f)
            {
                // Oktavfehler korrigieren statt verwerfen
                while (val - med > 7.0f) val -= 12.0f;
                while (med - val > 7.0f) val += 12.0f;
                if (std::abs (val - med) > 4.0f) val = med;
            }
            f0m[(size_t) f] = val;
        }

        // Luecken interpolieren
        c.voiced = v;
        c.f0Filled.assign ((size_t) frames, 0.0f);
        std::vector<float> voicedVals;
        for (int f = 0; f < frames; ++f) if (v[(size_t) f]) voicedVals.push_back (f0m[(size_t) f]);
        c.refMidi = voicedVals.empty() ? 50.0f : median (voicedVals);

        int lastV = -1;
        for (int f = 0; f < frames; ++f)
        {
            if (v[(size_t) f])
            {
                c.f0Filled[(size_t) f] = f0m[(size_t) f];
                if (lastV >= 0 && f - lastV > 1)
                    for (int g = lastV + 1; g < f; ++g)
                    {
                        const float t = (float) (g - lastV) / (float) (f - lastV);
                        c.f0Filled[(size_t) g] = f0m[(size_t) lastV] * (1 - t) + f0m[(size_t) f] * t;
                    }
                else if (lastV < 0)
                    for (int g = 0; g < f; ++g) c.f0Filled[(size_t) g] = f0m[(size_t) f];
                lastV = f;
            }
        }
        if (lastV < 0) std::fill (c.f0Filled.begin(), c.f0Filled.end(), c.refMidi);
        else for (int g = lastV + 1; g < frames; ++g) c.f0Filled[(size_t) g] = f0m[(size_t) lastV];
    }

    void computeMarks (Clip& c)
    {
        const int n = (int) c.audio.size();
        const double sr = c.sampleRate;
        c.marks.clear();
        if (n == 0) return;

        // Nullphasige Tiefpass-Glaettung fuer stabile Periodenspitzen
        std::vector<float> s (c.audio);
        const float a = std::exp (-2.0f * pi * 900.0f / (float) sr);
        float z = 0;
        for (int i = 0; i < n; ++i) { z = (1 - a) * s[(size_t) i] + a * z; s[(size_t) i] = z; }
        z = 0;
        for (int i = n - 1; i >= 0; --i) { z = (1 - a) * s[(size_t) i] + a * z; s[(size_t) i] = z; }

        const int unv = std::max (16, (int) std::lround (0.005 * sr));
        const int frames = c.numFrames();
        auto frameOf = [&] (int pos) { return std::clamp (pos / c.hop, 0, std::max (0, frames - 1)); };

        int p = 0;
        bool prevVoiced = false;
        int last = -100000;
        while (p < n)
        {
            const int f = frameOf (p);
            if (frames > 0 && c.voiced[(size_t) f])
            {
                const float T = (float) sr / midiToHz (c.f0Filled[(size_t) f]);
                int lo, hi;
                if (prevVoiced) { lo = p - (int) (0.2f * T); hi = p + (int) (0.2f * T); }
                else            { lo = p; hi = p + (int) T; }
                lo = std::clamp (lo, 0, n - 1);
                hi = std::clamp (hi, 0, n - 1);
                int m = lo;
                for (int i = lo; i <= hi; ++i) if (s[(size_t) i] > s[(size_t) m]) m = i;
                if (m - last < (int) (0.5f * T)) m = std::max (p, last + (int) (0.5f * T));
                if (m >= n) break;
                c.marks.push_back ({ m, T, true });
                last = m;
                p = m + (int) std::lround (T);
                prevVoiced = true;
            }
            else
            {
                c.marks.push_back ({ p, (float) unv, false });
                last = p;
                p += unv;
                prevVoiced = false;
            }
        }
    }

    void computeLpc (Clip& c)
    {
        c.lpc.clear();
        const int n = (int) c.audio.size();
        if (n == 0) return;
        const double sr = c.sampleRate;

        // Tiefpass (gefensterter Sinc) vor dem Heruntertakten auf 8 kHz
        const int taps = 63;
        const double fc = 3700.0 / sr;
        std::vector<float> h ((size_t) taps);
        double hs = 0;
        for (int i = 0; i < taps; ++i)
        {
            const double m = i - (taps - 1) / 2.0;
            const double sinc = std::abs (m) < 1e-9 ? 2 * fc : std::sin (2 * piD * fc * m) / (piD * m);
            const double w = 0.42 - 0.5 * std::cos (2 * piD * i / (taps - 1)) + 0.08 * std::cos (4 * piD * i / (taps - 1));
            h[(size_t) i] = (float) (sinc * w);
            hs += sinc * w;
        }
        for (auto& v : h) v = (float) (v / hs);

        std::vector<float> lp ((size_t) n, 0.0f);
        for (int i = 0; i < n; ++i)
        {
            float acc = 0;
            for (int k = 0; k < taps; ++k)
            {
                const int idx = i + k - (taps - 1) / 2;
                if (idx >= 0 && idx < n) acc += h[(size_t) k] * c.audio[(size_t) idx];
            }
            lp[(size_t) i] = acc;
        }

        const double ratio = sr / Clip::lpcRate;
        const int n8 = (int) ((double) n / ratio);
        std::vector<float> x8 ((size_t) std::max (n8, Clip::lpcWin), 0.0f);
        for (int i = 0; i < n8; ++i)
        {
            const double pos = i * ratio;
            const int i0 = (int) pos;
            const float t = (float) (pos - i0);
            const float a = lp[(size_t) std::min (i0, n - 1)];
            const float b = lp[(size_t) std::min (i0 + 1, n - 1)];
            x8[(size_t) i] = a + (b - a) * t;
        }
        // Pre-Emphasis
        for (int i = (int) x8.size() - 1; i > 0; --i) x8[(size_t) i] -= 0.9f * x8[(size_t) i - 1];

        const int W = Clip::lpcWin;
        std::vector<float> win ((size_t) W);
        double wsum = 0;
        for (int i = 0; i < W; ++i)
        {
            win[(size_t) i] = (float) (0.54 - 0.46 * std::cos (2 * piD * i / (W - 1)));
            wsum += (double) win[(size_t) i] * win[(size_t) i];
        }

        const int frames = std::max (1, ((int) x8.size() - W) / Clip::lpcHop + 1);
        constexpr int P = LpcFrame::order;
        std::vector<float> seg ((size_t) W);
        for (int f = 0; f < frames; ++f)
        {
            const int st = f * Clip::lpcHop;
            for (int i = 0; i < W; ++i)
            {
                const int idx = st + i;
                seg[(size_t) i] = idx < (int) x8.size() ? x8[(size_t) idx] * win[(size_t) i] : 0.0f;
            }
            double r[P + 1];
            for (int k = 0; k <= P; ++k)
            {
                double s = 0;
                for (int i = 0; i + k < W; ++i) s += (double) seg[(size_t) i] * seg[(size_t) (i + k)];
                r[k] = s / wsum;
            }
            r[0] = r[0] * 1.0001 + 1e-12;

            double aCoef[P + 1] {};
            double tmp[P + 1] {};
            aCoef[0] = 1.0;
            double E = r[0];
            LpcFrame fr;
            for (int i = 1; i <= P; ++i)
            {
                double acc = r[i];
                for (int j = 1; j < i; ++j) acc += aCoef[j] * r[i - j];
                double k = E > 1e-15 ? -acc / E : 0.0;
                k = std::clamp (k, -0.995, 0.995);
                for (int j = 0; j <= P; ++j) tmp[j] = aCoef[j];
                for (int j = 1; j < i; ++j) aCoef[j] = tmp[j] + k * tmp[i - j];
                aCoef[i] = k;
                E *= (1.0 - k * k);
                fr.k[i - 1] = (float) k;
            }
            fr.gain = (float) std::sqrt (std::max (E, 0.0));
            c.lpc.push_back (fr);
        }
    }
} // namespace

float Clip::f0At (double srcPos) const
{
    if (f0Filled.empty()) return refMidi;
    const double fpos = srcPos / hop;
    const int i0 = std::clamp ((int) std::floor (fpos), 0, (int) f0Filled.size() - 1);
    const int i1 = std::min (i0 + 1, (int) f0Filled.size() - 1);
    const float t = (float) std::clamp (fpos - std::floor (fpos), 0.0, 1.0);
    return f0Filled[(size_t) i0] * (1 - t) + f0Filled[(size_t) i1] * t;
}

bool Clip::voicedAt (double srcPos) const
{
    if (voiced.empty()) return false;
    const int i = std::clamp ((int) std::lround (srcPos / hop), 0, (int) voiced.size() - 1);
    return voiced[(size_t) i] != 0;
}

int Clip::nearestMark (double srcPos) const
{
    if (marks.empty()) return -1;
    auto it = std::lower_bound (marks.begin(), marks.end(), srcPos,
                                [] (const PitchMark& m, double p) { return (double) m.pos < p; });
    if (it == marks.end()) return (int) marks.size() - 1;
    if (it == marks.begin()) return 0;
    auto prev = it - 1;
    return (srcPos - prev->pos) <= (it->pos - srcPos) ? (int) (prev - marks.begin()) : (int) (it - marks.begin());
}

void Clip::lpcAt (double srcPos, float* kOut, float& gainOut) const
{
    if (lpc.empty())
    {
        for (int i = 0; i < LpcFrame::order; ++i) kOut[i] = 0;
        gainOut = 0;
        return;
    }
    const double t = srcPos / sampleRate;
    const double fpos = (t * lpcRate - lpcWin * 0.5) / lpcHop;
    const int i0 = std::clamp ((int) std::floor (fpos), 0, (int) lpc.size() - 1);
    const int i1 = std::min (i0 + 1, (int) lpc.size() - 1);
    const float a = (float) std::clamp (fpos - std::floor (fpos), 0.0, 1.0);
    for (int i = 0; i < LpcFrame::order; ++i)
        kOut[i] = lpc[(size_t) i0].k[i] * (1 - a) + lpc[(size_t) i1].k[i] * a;
    gainOut = lpc[(size_t) i0].gain * (1 - a) + lpc[(size_t) i1].gain * a;
}

void trimSilence (std::vector<float>& audio, double sr)
{
    if (audio.empty()) return;
    float peak = 0;
    for (float s : audio) peak = std::max (peak, std::abs (s));
    if (peak <= 0) return;
    const float thr = peak * 0.02f;
    const int win = (int) (0.005 * sr);
    const int n = (int) audio.size();

    auto active = [&] (int i)
    {
        float m = 0;
        for (int j = i; j < std::min (n, i + win); ++j) m = std::max (m, std::abs (audio[(size_t) j]));
        return m > thr;
    };

    int a = 0;
    while (a < n && ! active (a)) a += win;
    int b = n;
    while (b > a && ! active (std::max (0, b - win))) b -= win;

    const int margin = (int) (0.015 * sr);
    a = std::max (0, a - margin);
    b = std::min (n, b + margin);
    if (b - a < (int) (0.03 * sr)) return;
    std::vector<float> out (audio.begin() + a, audio.begin() + b);
    // kurze Ein-/Ausblendung gegen Klicks
    const int fade = std::min ((int) out.size() / 4, (int) (0.004 * sr));
    for (int i = 0; i < fade; ++i)
    {
        const float g = (float) i / (float) fade;
        out[(size_t) i] *= g;
        out[out.size() - 1 - (size_t) i] *= g;
    }
    audio.swap (out);
}

void finishSegment (const Clip& clip, Segment& seg)
{
    const int frames = clip.numFrames();
    if (frames == 0) { seg.loopStart = seg.start; seg.loopEnd = seg.end; seg.refMidi = clip.refMidi; return; }

    const int fs = std::clamp (seg.start / clip.hop, 0, frames - 1);
    const int fe = std::clamp ((seg.end - 1) / clip.hop, fs, frames - 1);

    float maxE = 0;
    std::vector<float> vals;
    for (int f = fs; f <= fe; ++f)
        if (clip.voiced[(size_t) f]) { maxE = std::max (maxE, clip.energy[(size_t) f]); vals.push_back (clip.f0Filled[(size_t) f]); }

    seg.refMidi = vals.empty() ? clip.refMidi : median (vals);

    // laengster stimmhafter, lauter Bereich
    int bestA = -1, bestB = -1;
    int runA = -1;
    for (int f = fs; f <= fe + 1; ++f)
    {
        const bool ok = f <= fe && clip.voiced[(size_t) f] && clip.energy[(size_t) f] >= 0.45f * maxE && maxE > 0;
        if (ok && runA < 0) runA = f;
        if (! ok && runA >= 0)
        {
            if (bestA < 0 || (f - 1 - runA) > (bestB - bestA)) { bestA = runA; bestB = f - 1; }
            runA = -1;
        }
    }

    if (bestA >= 0 && bestB - bestA >= 1)
    {
        const int len = bestB - bestA;
        int la = bestA, lb = bestB;
        if (len >= 8) { la = bestA + (int) (0.2f * len); lb = bestB - (int) (0.2f * len); }
        seg.loopStart = std::clamp (la * clip.hop, seg.start, seg.end);
        seg.loopEnd = std::clamp (lb * clip.hop, seg.loopStart, seg.end);
    }
    else
    {
        const int len = seg.end - seg.start;
        seg.loopStart = seg.start + (int) (0.35f * len);
        seg.loopEnd = seg.start + (int) (0.65f * len);
    }
    // Mindestlaenge des Loops ~25 ms
    const int minLen = (int) (0.025 * clip.sampleRate);
    if (seg.loopEnd - seg.loopStart < minLen)
    {
        const int mid = (seg.loopStart + seg.loopEnd) / 2;
        seg.loopStart = std::max (seg.start, mid - minLen / 2);
        seg.loopEnd = std::min (seg.end, seg.loopStart + minLen);
    }
}

void analyseClip (Clip& c)
{
    c.hop = std::max (32, (int) std::lround (0.005 * c.sampleRate));
    computeEnergy (c);
    computePitch (c);
    computeMarks (c);
    computeLpc (c);
    c.whole = Segment();
    c.whole.start = 0;
    c.whole.end = (int) c.audio.size();
    finishSegment (c, c.whole);
}

void segmentSyllables (Clip& c, int count, const std::vector<std::string>& labels, int wordIndex)
{
    c.segments.clear();
    const int frames = c.numFrames();
    const int n = (int) c.audio.size();
    const std::string baseLabel = labels.empty() ? std::string() : labels.front();

    // Energie, stimmlose Frames abgeschwaecht (Silbenkerne sind stimmhaft)
    std::vector<float> ev (c.energy);
    for (int f = 0; f < frames; ++f) if (! c.voiced[(size_t) f]) ev[(size_t) f] *= 0.3f;
    std::vector<float> e = smooth (ev, 5);
    const float maxE = e.empty() ? 0.0f : *std::max_element (e.begin(), e.end());

    // Energiegipfel finden und zusammenfassen
    std::vector<int> peaks;
    for (int f = 1; f + 1 < frames; ++f)
        if (e[(size_t) f] >= e[(size_t) f - 1] && e[(size_t) f] > e[(size_t) f + 1] && e[(size_t) f] > 0.18f * maxE)
            peaks.push_back (f);

    std::vector<int> kept;
    for (int p : peaks)
    {
        if (kept.empty()) { kept.push_back (p); continue; }
        const int q = kept.back();
        float valley = e[(size_t) q];
        for (int f = q; f <= p; ++f) valley = std::min (valley, e[(size_t) f]);
        const float smaller = std::min (e[(size_t) q], e[(size_t) p]);
        if (valley > 0.72f * smaller || (p - q) < 12)
        {
            if (e[(size_t) p] > e[(size_t) q]) kept.back() = p;
        }
        else kept.push_back (p);
    }

    if (count <= 0) count = std::clamp ((int) kept.size(), 1, 12);
    count = std::clamp (count, 1, std::max (1, frames / 8)); // mind. 40 ms je Silbe

    std::vector<int> bounds; // in Frames
    if (count > 1)
    {
        if ((int) kept.size() >= count)
        {
            std::vector<int> chosen = kept;
            std::sort (chosen.begin(), chosen.end(), [&] (int a, int b) { return e[(size_t) a] > e[(size_t) b]; });
            chosen.resize ((size_t) count);
            std::sort (chosen.begin(), chosen.end());
            for (int k = 0; k + 1 < count; ++k)
            {
                int best = chosen[(size_t) k];
                for (int f = chosen[(size_t) k]; f <= chosen[(size_t) k + 1]; ++f)
                    if (e[(size_t) f] < e[(size_t) best]) best = f;
                bounds.push_back (best);
            }
        }
        else
        {
            // Gleichmaessig ueber den stimmhaften Bereich verteilen (Silbenkerne sind stimmhaft),
            // Grenze am Energieminimum, jede Silbe behaelt stimmhafte Frames.
            int v0 = 0, v1 = frames - 1;
            while (v0 < frames - 1 && ! c.voiced[(size_t) v0]) ++v0;
            while (v1 > v0 && ! c.voiced[(size_t) v1]) --v1;
            if (v1 - v0 < count * 4) { v0 = 0; v1 = frames - 1; }
            std::vector<int> voicedPrefix ((size_t) frames + 1, 0);
            for (int f = 0; f < frames; ++f) voicedPrefix[(size_t) f + 1] = voicedPrefix[(size_t) f] + (c.voiced[(size_t) f] ? 1 : 0);
            auto voicedIn = [&] (int a, int b) { return voicedPrefix[(size_t) std::clamp (b, 0, frames)] - voicedPrefix[(size_t) std::clamp (a, 0, frames)]; };

            const float segLen = (float) (v1 - v0 + 1) / (float) count;
            int prev = 0;
            for (int k = 1; k < count; ++k)
            {
                const int center = v0 + (int) (k * segLen);
                const int r = (int) (0.4f * segLen);
                int best = -1;
                for (int f = std::max (1, center - r); f <= std::min (frames - 2, center + r); ++f)
                {
                    if (voicedIn (prev, f) < 3 || voicedIn (f, v1 + 1) < 3 * (count - k)) continue;
                    if (best < 0 || e[(size_t) f] < e[(size_t) best]) best = f;
                }
                if (best < 0) best = std::max (prev + 6, center);
                bounds.push_back (best);
                prev = best;
            }
        }
        // Stimmlosen Anlaut (s, sch, t ...) der folgenden Silbe zuordnen
        std::sort (bounds.begin(), bounds.end());
        for (size_t k = 0; k < bounds.size(); ++k)
        {
            const int lower = k == 0 ? 8 : bounds[k - 1] + 8;
            int b = bounds[k];
            while (b - 1 > lower && ! c.voiced[(size_t) b - 1]) --b;
            bounds[k] = b;
        }
        // aufsteigend und mit Mindestabstand
        for (size_t k = 1; k < bounds.size(); ++k)
            bounds[k] = std::max (bounds[k], bounds[k - 1] + 6);
        bounds.erase (std::remove_if (bounds.begin(), bounds.end(), [&] (int b) { return b >= frames - 4; }), bounds.end());
    }

    std::vector<int> sampleBounds { 0 };
    for (int b : bounds) sampleBounds.push_back (std::clamp (b * c.hop, 0, n));
    sampleBounds.push_back (n);

    const int segCount = (int) sampleBounds.size() - 1;
    for (int i = 0; i < segCount; ++i)
    {
        Segment s;
        s.start = sampleBounds[(size_t) i];
        s.end = sampleBounds[(size_t) i + 1];
        s.word = wordIndex;
        if ((int) labels.size() == segCount) s.label = labels[(size_t) i];
        else if (segCount == 1) s.label = baseLabel;
        else s.label = baseLabel + " " + std::to_string (i + 1) + "/" + std::to_string (segCount);
        finishSegment (c, s);
        c.segments.push_back (s);
    }
}

} // namespace senator
