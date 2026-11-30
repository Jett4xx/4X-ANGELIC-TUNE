#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

// Granular two-tap pitch shifter (one voice, mono).
struct PitchShifter
{
    static constexpr int size = 8192, mask = size - 1;
    static constexpr float grain = 2048.0f;

    std::vector<float> buf = std::vector<float> (size, 0.0f);
    int w = 0;
    float phase = 0.0f;

    void reset (float startPhase = 0.0f)
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        w = 0;
        phase = startPhase;
    }

    float tap (float p) const
    {
        const float delay = p * grain + 2.0f;
        float rp = (float) w - delay;
        while (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp;
        const float f = rp - (float) i0;
        const float a = buf[(size_t) (i0 & mask)];
        const float b = buf[(size_t) ((i0 + 1) & mask)];
        return a + f * (b - a);
    }

    float process (float in, float ratio)
    {
        buf[(size_t) w] = in;
        phase += (1.0f - ratio) / grain;
        phase -= std::floor (phase);
        float p2 = phase + 0.5f;
        p2 -= std::floor (p2);

        auto win = [] (float p) { const float s = std::sin (3.14159265f * p); return s * s; };
        const float out = tap (phase) * win (phase) + tap (p2) * win (p2);
        w = (w + 1) & mask;
        return out;
    }
};

// YIN pitch detector working on a mono ring buffer.
struct PitchDetector
{
    static constexpr int ringSize = 4096, ringMask = ringSize - 1, W = 1024;

    std::vector<float> ring = std::vector<float> (ringSize, 0.0f);
    std::vector<float> lin  = std::vector<float> (ringSize, 0.0f);
    std::vector<float> d    = std::vector<float> (ringSize, 0.0f);
    int wp = 0;
    double sr = 44100.0;

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        wp = 0;
    }

    void push (float x)
    {
        ring[(size_t) wp] = x;
        wp = (wp + 1) & ringMask;
    }

    // Returns frequency in Hz, or 0 when unvoiced / too quiet.
    float detect()
    {
        const int tauMax = std::min ((int) (sr / 70.0), ringSize - W - 2);
        const int tauMin = std::max (2, (int) (sr / 1000.0));
        const int L = W + tauMax;

        for (int j = 0; j < L; ++j)
            lin[(size_t) j] = ring[(size_t) ((wp - L + j) & ringMask)];

        double e = 0.0;
        for (int j = L - W; j < L; ++j)
            e += (double) lin[(size_t) j] * lin[(size_t) j];
        if (std::sqrt (e / W) < 0.004)
            return 0.0f;

        float running = 0.0f;
        d[0] = 1.0f;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            float s = 0.0f;
            for (int j = 0; j < W; ++j)
            {
                const float diff = lin[(size_t) (tauMax + j)] - lin[(size_t) (tauMax + j - tau)];
                s += diff * diff;
            }
            running += s;
            d[(size_t) tau] = running > 0.0f ? s * (float) tau / running : 1.0f;
        }

        int best = -1;
        for (int tau = tauMin; tau < tauMax; ++tau)
        {
            if (d[(size_t) tau] < 0.15f)
            {
                while (tau + 1 < tauMax && d[(size_t) (tau + 1)] < d[(size_t) tau])
                    ++tau;
                best = tau;
                break;
            }
        }
        if (best < 0)
            return 0.0f;

        float better = (float) best;
        if (best > 1 && best < tauMax - 1)
        {
            const float s0 = d[(size_t) (best - 1)], s1 = d[(size_t) best], s2 = d[(size_t) (best + 1)];
            const float den = s0 - 2.0f * s1 + s2;
            if (std::abs (den) > 1.0e-9f)
                better += 0.5f * (s0 - s2) / den;
        }
        return (float) (sr / better);
    }
};

// Pitch-synchronous overlap-add (PSOLA-style) voice with independent formant control (mono).
// Grains are one-to-two periods long and are re-spaced to change pitch; resampling each grain
// shifts the formants without touching the pitch.
struct PsolaVoice
{
    static constexpr int size = 16384, mask = size - 1;
    static constexpr int latency = 1024;

    std::vector<float> in  = std::vector<float> (size, 0.0f);
    std::vector<float> out = std::vector<float> (size, 0.0f);
    long long n = 0, rdNow = 0;
    double a = 0.0, s = 0.0;
    bool active = false;

    void reset()
    {
        std::fill (in.begin(), in.end(), 0.0f);
        std::fill (out.begin(), out.end(), 0.0f);
        n = rdNow = 0;
        a = s = 0.0;
        active = false;
    }

    float readIn (double pos) const
    {
        const long long i0 = (long long) std::floor (pos);
        const float f = (float) (pos - (double) i0);
        const float x0 = in[(size_t) (i0 & mask)];
        const float x1 = in[(size_t) ((i0 + 1) & mask)];
        return x0 + f * (x1 - x0);
    }

    void placeGrain (float period, float ratio, float formant, double half)
    {
        // keep the analysis point a safe distance behind the write head
        const double lag = (double) n - a;
        if (lag > 3.5 * period)       a += period;   // falling behind: skip a period
        else if (lag < 1.3 * period)  a -= period;   // running out of data: repeat a period

        const int len = std::max (8, (int) (2.0 * half));
        const long long ostart = (long long) std::floor (s - half);
        const double spacing = (double) period / (double) ratio;
        const float norm = (float) std::min (2.0, std::max (0.5, 2.0 * spacing / (double) len));

        for (int j = 0; j < len; ++j)
        {
            const long long oi = ostart + j;
            if (oi <= rdNow) continue;                // never write into the already-read past
            const double u = a - (double) period + (double) j * (double) formant;
            const float w = 0.5f - 0.5f * std::cos (6.2831853f * (float) j / (float) len);
            out[(size_t) (oi & mask)] += readIn (u) * w * norm;
        }
        a += period;
        s += spacing;
    }

    // period: samples per cycle (<= 20 means unvoiced), ratio: pitch ratio, formant: formant ratio
    float process (float x, float period, float ratio, float formant)
    {
        in[(size_t) (n & mask)] = x;
        rdNow = n - latency;

        if (period > 20.0f && ratio > 0.1f)
        {
            if (! active)
            {
                active = true;
                a = (double) n - 2.5 * (double) period;
                s = (double) rdNow + std::min ((double) period / (double) formant, 1000.0) + 1.0;
            }

            for (int guard = 0; guard < 8; ++guard)
            {
                const double half = std::min ((double) period / (double) formant, 1000.0);
                if (s - half > (double) (rdNow + 1)) break;
                placeGrain (period, ratio, formant, half);
            }
        }
        else
        {
            active = false;
        }

        const size_t idx = (size_t) (rdNow & mask);
        const float y = rdNow >= 0 ? out[idx] : 0.0f;
        out[idx] = 0.0f;
        ++n;
        return y;
    }
};
