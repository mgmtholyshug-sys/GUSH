#pragma once
#include <JuceHeader.h>
#include <cmath>
#include "SynthEngine.h" // ParamSnapshot + distCurveFn + Biquad

// Port of the prototype FX rack: series inserts
// DISTORTION -> CRUSH -> CHORUS -> DELAY -> REVERB -> SQUASH,
// each with the prototype's dry/wet law: on -> dry = 1 - mix*0.55, wet = mix
// (crush and squash have fixed mix = 1). Gains are smoothed per-sample.
namespace gush
{

struct SimpleCompressor
{
    float env = 0.0f;
    void process (juce::AudioBuffer<float>& buffer, double sr,
                  float thresholdDb, float ratio, float attackSec, float releaseSec, float makeup)
    {
        const float atk = (float) (1.0 - std::exp (-1.0 / (attackSec * sr)));
        const float rel = (float) (1.0 - std::exp (-1.0 / (releaseSec * sr)));
        const int n = buffer.getNumSamples();
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
        for (int i = 0; i < n; ++i)
        {
            const float in = std::max (std::abs (L[i]), std::abs (R[i]));
            env += (in - env) * (in > env ? atk : rel);
            const float envDb = juce::Decibels::gainToDecibels (env, -60.0f);
            float gain = 1.0f;
            if (envDb > thresholdDb)
            {
                const float outDb = thresholdDb + (envDb - thresholdDb) / ratio;
                gain = juce::Decibels::decibelsToGain (outDb - envDb);
            }
            L[i] *= gain * makeup;
            R[i] *= gain * makeup;
        }
    }
};

class FxChain
{
public:
    void prepare (double sr, int maxBlock)
    {
        sampleRate = sr;
        scratch.setSize (2, maxBlock);
        wetBuf.setSize (2, maxBlock);

        juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, 2 };
        reverb.prepare (spec);
        reverb.reset();

        juce::dsp::ProcessSpec monoSpec { sr, (juce::uint32) maxBlock, 1 };
        const int chorusMax = (int) (0.06 * sr) + 4;
        for (auto* d : { &chorusD1L, &chorusD1R, &chorusD2L, &chorusD2R })
        {
            d->prepare (monoSpec);
            d->setMaximumDelayInSamples (chorusMax);
            d->reset();
        }
        const int delayMax = (int) (1.3 * sr) + 4;
        for (auto* d : { &delayL, &delayR })
        {
            d->prepare (monoSpec);
            d->setMaximumDelayInSamples (delayMax);
            d->reset();
        }

        crushToneL.reset(); crushToneR.reset();
        chorusPhase = 0.0;
    }

    void process (juce::AudioBuffer<float>& buffer, const ParamSnapshot& p)
    {
        const int n = buffer.getNumSamples();
        // ---- DISTORTION ----
        runModule (buffer, p.fx_dist, p.d_mix, distDry, distWet, [this, &p] (juce::AudioBuffer<float>& wet, int num)
        {
            for (int ch = 0; ch < wet.getNumChannels(); ++ch)
            {
                auto* d = wet.getWritePointer (ch);
                for (int i = 0; i < num; ++i) d[i] = distCurveFn (d[i], p.d_drive);
            }
        });
        // ---- CRUSH (fixed full mix) ----
        runModule (buffer, p.fx_crush, 1.0f, crushDry, crushWet, [this, &p] (juce::AudioBuffer<float>& wet, int num)
        {
            const int steps = 1 << std::max (2, (int) std::lround (16.0f - p.c_amt * 13.0f));
            crushToneL.set (0, p.c_tone, 1.0, sampleRate);
            crushToneR.set (0, p.c_tone, 1.0, sampleRate);
            auto* L = wet.getWritePointer (0);
            auto* R = wet.getNumChannels() > 1 ? wet.getWritePointer (1) : L;
            for (int i = 0; i < num; ++i)
            {
                L[i] = crushToneL.process (std::round (L[i] * steps) / steps);
                R[i] = crushToneR.process (std::round (R[i] * steps) / steps);
            }
        });
        // ---- CHORUS ----
        runModule (buffer, p.fx_chorus, p.ch_mix, chorusDry, chorusWet, [this, &p] (juce::AudioBuffer<float>& wet, int num)
        {
            auto* L = wet.getWritePointer (0);
            auto* R = wet.getNumChannels() > 1 ? wet.getWritePointer (1) : L;
            for (int i = 0; i < num; ++i)
            {
                const double lfo = std::sin (chorusPhase * juce::MathConstants<double>::twoPi);
                const float d1 = (float) ((0.016 + 0.004 * lfo) * sampleRate);
                const float d2 = (float) ((0.023 + 0.004 * lfo) * sampleRate);
                chorusD1L.pushSample (0, L[i]); chorusD1R.pushSample (0, R[i]);
                chorusD2L.pushSample (0, L[i]); chorusD2R.pushSample (0, R[i]);
                L[i] = chorusD1L.popSample (0, d1) + chorusD2L.popSample (0, d2);
                R[i] = chorusD1R.popSample (0, d1) + chorusD2R.popSample (0, d2);
                chorusPhase += p.ch_rate / sampleRate;
                if (chorusPhase >= 1.0) chorusPhase -= 1.0;
            }
        });
        // ---- DELAY ----
        runModule (buffer, p.fx_delay, p.dl_mix, delayDry, delayWet, [this, &p] (juce::AudioBuffer<float>& wet, int num)
        {
            auto* L = wet.getWritePointer (0);
            auto* R = wet.getNumChannels() > 1 ? wet.getWritePointer (1) : L;
            const float dSamp = (float) (p.dl_time * sampleRate);
            for (int i = 0; i < num; ++i)
            {
                const float outL = delayL.popSample (0, dSamp);
                const float outR = delayR.popSample (0, dSamp);
                delayL.pushSample (0, L[i] + outL * p.dl_fb);
                delayR.pushSample (0, R[i] + outR * p.dl_fb);
                L[i] = outL; R[i] = outR;
            }
        });
        // ---- REVERB ----
        {
            juce::dsp::Reverb::Parameters rp;
            rp.roomSize = p.rv_size; rp.damping = 0.5f; rp.wetLevel = 1.0f; rp.dryLevel = 0.0f;
            rp.width = 1.0f; rp.freezeMode = 0.0f;
            reverb.setParameters (rp);
        }
        runModule (buffer, p.fx_reverb, p.rv_mix, reverbDry, reverbWet, [this] (juce::AudioBuffer<float>& wet, int num)
        {
            juce::dsp::AudioBlock<float> block (wet);
            auto subBlock = block.getSubBlock (0, (size_t) num);
            auto ctx = juce::dsp::ProcessContextReplacing<float> (subBlock);
            reverb.process (ctx);
        });
        // ---- SQUASH (fixed full mix; comp + makeup on wet path) ----
        runModule (buffer, p.fx_squash, 1.0f, squashDry, squashWet, [this, &p] (juce::AudioBuffer<float>& wet, int num)
        {
            const float a = p.sq_amt;
            juce::AudioBuffer<float> sub (wet.getArrayOfWritePointers(), wet.getNumChannels(), 0, num);
            squashComp.process (sub, sampleRate, -6.0f - a * 30.0f, 2.0f + a * 16.0f, 0.002f, 0.09f, 1.0f + a * 1.6f);
        });
    }

private:
    template <typename WetFn>
    void runModule (juce::AudioBuffer<float>& buffer, bool on, float mix,
                    float& dryState, float& wetState, WetFn&& wetFn)
    {
        const int n = buffer.getNumSamples();
        const float dryTarget = on ? 1.0f - mix * 0.55f : 1.0f;
        const float wetTarget = on ? mix : 0.0f;
        if (! on && wetState < 0.0005f && dryState > 0.9995f)
        {
            dryState = 1.0f; wetState = 0.0f;
            return; // fully bypassed, save CPU
        }
        wetBuf.makeCopyOf (buffer);
        wetFn (wetBuf, n);
        const float coeff = (float) (1.0 - std::exp (-1.0 / (0.02 * sampleRate))); // setTargetAtTime tc .02
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
        const auto* wL = wetBuf.getReadPointer (0);
        const auto* wR = wetBuf.getNumChannels() > 1 ? wetBuf.getReadPointer (1) : wL;
        for (int i = 0; i < n; ++i)
        {
            dryState += (dryTarget - dryState) * coeff;
            wetState += (wetTarget - wetState) * coeff;
            L[i] = L[i] * dryState + wL[i] * wetState;
            R[i] = R[i] * dryState + wR[i] * wetState;
        }
    }

    double sampleRate = 48000.0;
    juce::AudioBuffer<float> scratch, wetBuf;
    float distDry = 1, distWet = 0, crushDry = 1, crushWet = 0, chorusDry = 1, chorusWet = 0,
          delayDry = 1, delayWet = 0, reverbDry = 1, reverbWet = 0, squashDry = 1, squashWet = 0;

    Biquad crushToneL, crushToneR;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> chorusD1L, chorusD1R, chorusD2L, chorusD2R;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayL, delayR;
    double chorusPhase = 0.0;
    juce::dsp::Reverb reverb;
    SimpleCompressor squashComp;
};

} // namespace gush
