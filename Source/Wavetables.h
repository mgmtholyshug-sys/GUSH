#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>

// Faithful C++ port of the prototype's procedural wavetable banks
// (prototype/index.html: frameHarms). 9 banks x 16 frames x 2048 samples.
// Harmonic spectra are computed with the exact same formulas, then rendered
// as frame[theta] = sum_h amp[h] * cos(h*theta + ph[h]) and peak-normalised,
// matching Web Audio createPeriodicWave + the prototype's own preview math.
namespace gushwt
{
inline constexpr int kNumHarmonics = 96;
inline constexpr int kNumFrames    = 16;
inline constexpr int kFrameSize    = 2048;
inline constexpr int kNumTables    = 9;

inline const std::array<const char*, kNumTables> kTableNames = {
    "SAW", "SQUARE", "PULSE", "SUPERSAW", "FM METAL", "FORMANT", "CHIP", "PLASTIC", "TRI/SINE"
};

struct HarmonicFrame
{
    std::array<double, kNumHarmonics + 1> amp {};
    std::array<double, kNumHarmonics + 1> ph {};
};

inline HarmonicFrame frameHarms (int tableIndex, double t)
{
    HarmonicFrame f;
    auto& amp = f.amp;
    auto& ph  = f.ph;
    const double NH = kNumHarmonics;

    switch (tableIndex)
    {
        case 0: // SAW
            for (int h = 1; h <= NH; ++h)
                amp[h] = (1.0 / h) * std::exp (-h * 0.012 * (0.3 + t * 2.2));
            break;

        case 1: // SQUARE
            for (int h = 1; h <= NH; h += 2)
                amp[h] = (1.0 / h) * std::exp (-h * 0.012 * (0.3 + t * 2.2));
            break;

        case 2: // PULSE
        {
            const double pw = 0.5 - t * 0.42;
            for (int h = 1; h <= NH; ++h)
                amp[h] = (2.0 / (juce::MathConstants<double>::pi * h)) * std::sin (juce::MathConstants<double>::pi * h * pw) * std::exp (-h * 0.006);
            break;
        }

        case 3: // SUPERSAW (seeded LCG, same sequence as JS)
        {
            long long seed = 7 + (long long) std::floor (t * 15.0) * 131;
            auto rnd = [&seed]() {
                seed = (seed * 16807) % 2147483647;
                return (double) seed / 2147483647.0;
            };
            for (int h = 1; h <= NH; ++h)
            {
                amp[h] = (1.0 / std::pow ((double) h, 0.85)) * (0.75 + rnd() * 0.5) * std::exp (-h * 0.008 * (0.4 + t));
                ph[h]  = rnd() * juce::MathConstants<double>::twoPi * (0.3 + t);
            }
            break;
        }

        case 4: // FM METAL
        {
            const double idx = 1.0 + t * 9.0;
            for (int h = 1; h <= NH; ++h)
            {
                const double b = std::sin (h * idx * 0.9) * std::exp (-h * (0.10 - idx * 0.006));
                amp[h] = std::abs (b) * (h == 1 ? 1.0 : 0.9);
                if (h % 7 == 0)  amp[h] *= 1.6;
                if (h % 11 == 0) amp[h] *= 1.4;
                ph[h] = std::fmod (h * idx, juce::MathConstants<double>::pi);
            }
            amp[1] = std::max (amp[1], 0.55);
            break;
        }

        case 5: // FORMANT (vowel morph)
        {
            static const double V[5][3] = {
                { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 },
                { 570, 840, 2410 },  { 440, 1020, 2240 }
            };
            const double fi = t * 4.0;
            const int i0 = (int) std::floor (fi);
            const double fr = fi - i0;
            const int i1 = std::min (4, i0 + 1);
            double F[3];
            for (int j = 0; j < 3; ++j) F[j] = V[i0][j] * (1.0 - fr) + V[i1][j] * fr;
            for (int h = 1; h <= NH; ++h)
            {
                const double fq = h * 110.0;
                double a = 0.22 / h;
                for (int j = 0; j < 3; ++j)
                {
                    const double w = 180.0 + j * 90.0;
                    a += std::exp (-std::pow (fq - F[j], 2.0) / (2.0 * w * w)) * (1.1 - j * 0.28);
                }
                amp[h] = a * std::exp (-h * 0.004);
            }
            break;
        }

        case 6: // CHIP
        {
            const double stage = t * 3.0;
            for (int h = 1; h <= NH; ++h)
            {
                double a = 0.0;
                if (stage < 1.0)
                {
                    if (h % 2 == 1) a = (1.0 / h) * (1.0 - stage * 0.3);
                }
                else if (stage < 2.0)
                {
                    const double pw = 0.25;
                    a = std::abs ((2.0 / (juce::MathConstants<double>::pi * h)) * std::sin (juce::MathConstants<double>::pi * h * pw));
                }
                else
                {
                    const double pw = 0.125;
                    a = std::abs ((2.0 / (juce::MathConstants<double>::pi * h)) * std::sin (juce::MathConstants<double>::pi * h * pw));
                    if (h == 1) a = 1.0;
                }
                amp[h] = std::round (a * 5.0) / 5.0 * std::exp (-h * 0.01);
            }
            break;
        }

        case 7: // PLASTIC
        {
            amp[1] = 1.0; amp[2] = 0.32; amp[3] = 0.14;
            static const int spikes[6] = { 5, 9, 13, 18, 24, 31 };
            for (int i = 0; i < 6; ++i)
                amp[spikes[i]] = 0.30 * std::exp (-std::abs (i - t * 5.0) * 0.9) + 0.05;
            for (int h = 4; h <= NH; ++h)
                if (amp[h] == 0.0) amp[h] = 0.05 / std::pow ((double) h, 1.6);
            break;
        }

        default: // TRI/SINE
        {
            const double g = t;
            for (int h = 1; h <= NH; h += 2)
            {
                const int k = (h - 1) / 2;
                amp[h] = ((k % 2 == 0) ? 1.0 : -1.0) / ((double) h * h) * g;
            }
            amp[1] = 1.0;
            break;
        }
    }
    return f;
}

class WavetableSet
{
public:
    void build()
    {
        for (int tbl = 0; tbl < kNumTables; ++tbl)
        {
            for (int fr = 0; fr < kNumFrames; ++fr)
            {
                const auto hf = frameHarms (tbl, (double) fr / (kNumFrames - 1));
                auto& dest = data[tbl][fr];
                double peak = 0.0;
                for (int i = 0; i < kFrameSize; ++i)
                {
                    const double th = (double) i / kFrameSize * juce::MathConstants<double>::twoPi;
                    double v = 0.0;
                    for (int h = 1; h <= kNumHarmonics; ++h)
                    {
                        if (hf.amp[h] == 0.0) continue;
                        v += hf.amp[h] * std::cos (h * th + hf.ph[h]);
                    }
                    dest[(size_t) i] = (float) v;
                    peak = std::max (peak, std::abs (v));
                }
                if (peak > 0.0)
                    for (auto& s : dest) s = (float) (s / peak);
            }
        }
        built = true;
    }

    // phase in [0,1); morph in [0,15] crossfades adjacent frames (as prototype)
    float sample (int table, double phase, float morph) const
    {
        const int i0 = std::min (kNumFrames - 2, (int) std::floor (morph));
        const float fr = morph - (float) i0;
        const float a = frameSample (table, i0, phase);
        if (fr <= 0.001f) return a;
        const float b = frameSample (table, i0 + 1, phase);
        return a * (1.0f - fr) + b * fr;
    }

    bool isBuilt() const { return built; }

private:
    float frameSample (int table, int frame, double phase) const
    {
        double p = phase - std::floor (phase);
        const double pos = p * kFrameSize;
        const int i0 = (int) pos;
        const float frac = (float) (pos - i0);
        const auto& fr = data[(size_t) table][(size_t) frame];
        const float s0 = fr[(size_t) i0];
        const float s1 = fr[(size_t) ((i0 + 1) % kFrameSize)];
        return s0 + (s1 - s0) * frac;
    }

    std::array<std::array<std::array<float, kFrameSize>, kNumFrames>, kNumTables> data {};
    bool built = false;
};

} // namespace gushwt
