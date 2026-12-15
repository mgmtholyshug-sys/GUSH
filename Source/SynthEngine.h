#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>
#include <cmath>
#include "Wavetables.h"
#include "GeneratedParams.h"

// Port of the prototype voice engine (prototype/index.html):
// oscs -> drive/waveshaper -> RBJ biquad filter -> amp env -> pan -> bus,
// sub osc feeds post-filter, noise feeds pre-filter through a bandpass.
// Envelopes are linear attack/decay (Web Audio linearRamp) with exponential
// release (setTargetAtTime, tc = r/3). Voices snapshot params at note-on;
// LFOs are global and live, exactly like the prototype.
namespace gush
{

// Indices into the raw parameter array (order = gushgen::kParamIds).
enum ParamIdx
{
    P_m_vol = 0, P_a_morph, P_a_oct, P_a_semi, P_a_fine, P_a_level, P_a_pan, P_a_unison, P_a_udet, P_a_ublend,
    P_b_morph, P_b_oct, P_b_semi, P_b_fine, P_b_level, P_b_pan, P_b_unison, P_b_udet, P_b_ublend,
    P_sub_oct, P_sub_level, P_nz_level,
    P_f_cut, P_f_res, P_f_drive, P_f_env, P_f_key,
    P_e_a, P_e_d, P_e_s, P_e_r, P_fe_a, P_fe_d, P_fe_s, P_fe_r, P_me_a, P_me_d, P_me_s, P_me_r, P_mod_pitch,
    P_l1_rate, P_l1_cut, P_l1_pitch, P_l1_pan, P_l2_rate, P_l2_cut, P_l2_pitch, P_l2_pan,
    P_v_glide, P_v_tune,
    P_d_drive, P_d_mix, P_c_amt, P_c_tone, P_ch_rate, P_ch_mix,
    P_dl_time, P_dl_fb, P_dl_mix, P_rv_size, P_rv_mix, P_sq_amt,
    P_arp_rate, P_arp_oct,
    P_a_on, P_a_table, P_b_on, P_b_table, P_sub_on, P_sub_wave, P_nz_on, P_nz_type, P_f_type,
    P_l1_shape, P_l2_shape, P_v_mode, P_arp_on, P_arp_pat,
    P_fx_dist, P_fx_crush, P_fx_chorus, P_fx_delay, P_fx_reverb, P_fx_squash,
    P_COUNT
};
static_assert (P_COUNT == gushgen::kNumParams, "param index drift");

struct ParamSnapshot
{
    float m_vol;
    float a_morph, a_oct, a_semi, a_fine, a_level, a_pan, a_udet, a_ublend; int a_unison;
    float b_morph, b_oct, b_semi, b_fine, b_level, b_pan, b_udet, b_ublend; int b_unison;
    int sub_oct; float sub_level, nz_level;
    float f_cut, f_res, f_drive, f_env, f_key;
    float e_a, e_d, e_s, e_r, fe_a, fe_d, fe_s, fe_r, me_a, me_d, me_s, me_r, mod_pitch;
    float l1_rate, l1_cut, l1_pitch, l1_pan, l2_rate, l2_cut, l2_pitch, l2_pan;
    float v_glide, v_tune;
    float d_drive, d_mix, c_amt, c_tone, ch_rate, ch_mix;
    float dl_time, dl_fb, dl_mix, rv_size, rv_mix, sq_amt;
    float arp_rate; int arp_oct;
    bool a_on; int a_table; bool b_on; int b_table;
    bool sub_on; int sub_wave; bool nz_on; int nz_type;
    int f_type, l1_shape, l2_shape, v_mode; bool arp_on; int arp_pat;
    bool fx_dist, fx_crush, fx_chorus, fx_delay, fx_reverb, fx_squash;

    void fill (const std::array<float, gushgen::kNumParams>& r)
    {
        m_vol = r[P_m_vol];
        a_morph = r[P_a_morph]; a_oct = r[P_a_oct]; a_semi = r[P_a_semi]; a_fine = r[P_a_fine];
        a_level = r[P_a_level]; a_pan = r[P_a_pan]; a_unison = (int) std::lround (r[P_a_unison]);
        a_udet = r[P_a_udet]; a_ublend = r[P_a_ublend];
        b_morph = r[P_b_morph]; b_oct = r[P_b_oct]; b_semi = r[P_b_semi]; b_fine = r[P_b_fine];
        b_level = r[P_b_level]; b_pan = r[P_b_pan]; b_unison = (int) std::lround (r[P_b_unison]);
        b_udet = r[P_b_udet]; b_ublend = r[P_b_ublend];
        sub_oct = (int) std::lround (r[P_sub_oct]); sub_level = r[P_sub_level]; nz_level = r[P_nz_level];
        f_cut = r[P_f_cut]; f_res = r[P_f_res]; f_drive = r[P_f_drive]; f_env = r[P_f_env]; f_key = r[P_f_key];
        e_a = r[P_e_a]; e_d = r[P_e_d]; e_s = r[P_e_s]; e_r = r[P_e_r];
        fe_a = r[P_fe_a]; fe_d = r[P_fe_d]; fe_s = r[P_fe_s]; fe_r = r[P_fe_r];
        me_a = r[P_me_a]; me_d = r[P_me_d]; me_s = r[P_me_s]; me_r = r[P_me_r]; mod_pitch = r[P_mod_pitch];
        l1_rate = r[P_l1_rate]; l1_cut = r[P_l1_cut]; l1_pitch = r[P_l1_pitch]; l1_pan = r[P_l1_pan];
        l2_rate = r[P_l2_rate]; l2_cut = r[P_l2_cut]; l2_pitch = r[P_l2_pitch]; l2_pan = r[P_l2_pan];
        v_glide = r[P_v_glide]; v_tune = r[P_v_tune];
        d_drive = r[P_d_drive]; d_mix = r[P_d_mix]; c_amt = r[P_c_amt]; c_tone = r[P_c_tone];
        ch_rate = r[P_ch_rate]; ch_mix = r[P_ch_mix];
        dl_time = r[P_dl_time]; dl_fb = r[P_dl_fb]; dl_mix = r[P_dl_mix];
        rv_size = r[P_rv_size]; rv_mix = r[P_rv_mix]; sq_amt = r[P_sq_amt];
        arp_rate = r[P_arp_rate]; arp_oct = (int) std::lround (r[P_arp_oct]);
        a_on = r[P_a_on] > 0.5f; a_table = (int) std::lround (r[P_a_table]);
        b_on = r[P_b_on] > 0.5f; b_table = (int) std::lround (r[P_b_table]);
        sub_on = r[P_sub_on] > 0.5f; sub_wave = (int) std::lround (r[P_sub_wave]);
        nz_on = r[P_nz_on] > 0.5f; nz_type = (int) std::lround (r[P_nz_type]);
        f_type = (int) std::lround (r[P_f_type]);
        l1_shape = (int) std::lround (r[P_l1_shape]); l2_shape = (int) std::lround (r[P_l2_shape]);
        v_mode = (int) std::lround (r[P_v_mode]);
        arp_on = r[P_arp_on] > 0.5f; arp_pat = (int) std::lround (r[P_arp_pat]);
        fx_dist = r[P_fx_dist] > 0.5f; fx_crush = r[P_fx_crush] > 0.5f; fx_chorus = r[P_fx_chorus] > 0.5f;
        fx_delay = r[P_fx_delay] > 0.5f; fx_reverb = r[P_fx_reverb] > 0.5f; fx_squash = r[P_fx_squash] > 0.5f;
    }
};

inline double midiHz (int note) { return 440.0 * std::pow (2.0, (note - 69) / 12.0); }
inline float distCurveFn (float x, float drive)
{
    const float k = 1.0f + drive * 90.0f;
    return (1.0f + k) * x / (1.0f + k * std::abs (x));
}

// Linear attack/decay + sustain, exponential release (tc = r/3) — Web Audio semantics.
struct ADSR
{
    enum Stage { idle, attack, decay, sustain, release } stage = idle;
    float value = 0.0f;
    float peak = 1.0f, susLevel = 0.0f;
    float a = 0.005f, d = 0.1f, r = 0.1f;

    void start (float newPeak, float newSus, float na, float nd, float nr)
    {
        peak = newPeak; susLevel = newSus; a = na; d = nd; r = nr;
        stage = attack;
    }
    void releaseStage() { if (stage != idle) stage = release; }
    bool isIdle() const { return stage == idle; }

    // advance one sample; returns current value
    float tick (double sr)
    {
        switch (stage)
        {
            case attack:
                value += (float) (peak / std::max (1.0, a * sr));
                if (value >= peak) { value = peak; stage = decay; }
                break;
            case decay:
                value -= (float) ((peak - susLevel) / std::max (1.0, d * sr));
                if (value <= susLevel) { value = susLevel; stage = sustain; }
                break;
            case sustain: break;
            case release:
            {
                const double tc = std::max (r, 0.02f) / 3.0;
                value *= (float) std::exp (-1.0 / (tc * sr));
                if (value < 0.0004f) { value = 0.0f; stage = idle; }
                break;
            }
            case idle: break;
        }
        return value;
    }
};

// RBJ cookbook biquad (same formulas as Web Audio BiquadFilter), DF2T.
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    void set (int type, double freq, double q, double sr) // type: 0 LP 1 HP 2 BP 3 notch
    {
        freq = juce::jlimit (10.0, sr * 0.49, freq);
        q = std::max (0.05, q);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * freq / sr;
        const double alpha = std::sin (w0) / (2.0 * q);
        const double cw = std::cos (w0);
        double nb0, nb1, nb2, na0;
        switch (type)
        {
            case 0: nb0 = (1 - cw) / 2; nb1 = 1 - cw;      nb2 = (1 - cw) / 2; break; // LP
            case 1: nb0 = (1 + cw) / 2; nb1 = -(1 + cw);   nb2 = (1 + cw) / 2; break; // HP
            case 2: nb0 = alpha;        nb1 = 0;           nb2 = -alpha;       break; // BP (0 dB peak)
            default: nb0 = 1;           nb1 = -2 * cw;     nb2 = 1;            break; // notch
        }
        na0 = 1 + alpha;
        b0 = (float) (nb0 / na0); b1 = (float) (nb1 / na0); b2 = (float) (nb2 / na0);
        a1 = (float) (-2 * cw / na0); a2 = (float) ((1 - alpha) / na0);
    }
    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
};

struct Voice
{
    static constexpr int kMaxUnison = 7;
    bool active = false, released = false, isMono = false;
    uint64_t id = 0, startOrder = 0;
    int note = 60;
    float velocity = 0.9f;
    ParamSnapshot snap;

    std::array<double, kMaxUnison> phaseA {}, phaseB {};
    double subPhase = 0.0;
    double curHz = 440.0, targetHz = 440.0; // note frequency (glide)
    float baseCutoff = 9000.0f;             // f_cut * keytrack, at note-on
    float panValue = 0.0f;

    ADSR ampEnv, filtEnv, modEnv;
    Biquad filter, noiseBP;
    float pinkB0 = 0, pinkB1 = 0, pinkB2 = 0;
    juce::Random rng;

    // per-sub-block precomputed phase increments (base, before global pitch mod)
    std::array<double, kMaxUnison> incA {}, incB {};
    std::array<float, kMaxUnison> gainA {}, gainB {};
    double subInc = 0.0;

    void noteOnInit (int newNote, float vel, const ParamSnapshot& s, double sr, bool legato)
    {
        note = newNote; velocity = vel; snap = s; released = false;
        curHz = targetHz = midiHz (newNote);
        const double keyMult = std::pow (2.0, (newNote - 60) / 12.0 * s.f_key);
        baseCutoff = (float) juce::jlimit (30.0, 19000.0, s.f_cut * keyMult);
        panValue = (s.a_pan * 0.5f + s.b_pan * 0.5f) * 0.6f;
        filter.reset(); noiseBP.reset();
        noiseBP.set (2, baseCutoff, 0.6, sr);
        pinkB0 = pinkB1 = pinkB2 = 0;
        for (auto& p : phaseA) p = 0.0;
        for (auto& p : phaseB) p = 0.0;
        subPhase = 0.0;
        if (! legato)
        {
            ampEnv.start (vel, s.e_s * vel, s.e_a, s.e_d, s.e_r);
            filtEnv.start (1.0f, s.fe_s, s.fe_a, s.fe_d, s.fe_r);
            modEnv.start (1.0f, s.me_s, s.me_a, s.me_d, s.me_r);
        }
        computeIncrements (sr);
    }

    // mono non-legato retrigger: amp + filter envs only (prototype quirk), and
    // the prototype reads the LIVE panel values for the retriggered envelopes.
    void retrigger (float vel, const ParamSnapshot& live, double sr)
    {
        velocity = vel;
        ampEnv.value = 0.0f;
        ampEnv.start (vel, live.e_s * vel, live.e_a, live.e_d, live.e_r);
        filtEnv.value = 0.0f;
        filtEnv.start (1.0f, live.fe_s, live.fe_a, live.fe_d, live.fe_r);
        const double keyMult = std::pow (2.0, (note - 60) / 12.0 * live.f_key);
        baseCutoff = (float) juce::jlimit (30.0, 19000.0, live.f_cut * keyMult);
        noiseBP.set (2, baseCutoff, 0.6, sr);
    }

    void computeIncrements (double sr)
    {
        auto bank = [this, sr] (bool isA, std::array<double, kMaxUnison>& inc, std::array<float, kMaxUnison>& gn)
        {
            const int uni = isA ? snap.a_unison : snap.b_unison;
            const float spread = isA ? snap.a_udet : snap.b_udet;
            const float blend = isA ? snap.a_ublend : snap.b_ublend;
            const float fine = isA ? snap.a_fine : snap.b_fine;
            const double baseHz = curHz * std::pow (2.0, (isA ? snap.a_oct : snap.b_oct) + (isA ? snap.a_semi : snap.b_semi) / 12.0);
            for (int u = 0; u < kMaxUnison; ++u)
            {
                if (u >= uni) { inc[(size_t) u] = 0.0; gn[(size_t) u] = 0.0f; continue; }
                const double frac = uni == 1 ? 0.0 : (u / (double) (uni - 1) * 2.0 - 1.0);
                const double det = frac * spread + fine + snap.v_tune;
                inc[(size_t) u] = baseHz * std::pow (2.0, det / 1200.0) / sr;
                const double gCenter = 1.0 - std::abs (frac);
                gn[(size_t) u] = (float) ((1.0 - blend) * (1.0 / uni) + blend * (0.25 + 0.75 * gCenter) / uni * 1.6);
            }
        };
        bank (true, incA, gainA);
        bank (false, incB, gainB);
        subInc = curHz * std::pow (2.0, snap.sub_oct) * std::pow (2.0, snap.v_tune / 1200.0) / sr;
    }
};

class SynthEngine
{
public:
    void prepare (double newSr)
    {
        sampleRate = newSr;
        if (! tables.isBuilt()) tables.build();
        voices.clear();
        monoStack.clear();
        monoVoiceId = 0;
        lfoPhase1 = lfoPhase2 = 0.0;
        randVal1 = randVal2 = 0.0f;
        randTimer1 = randTimer2 = 0;
    }

    // Poly-style direct voice creation (also used by the arpeggiator, as in the prototype).
    uint64_t noteOnDirect (int note, float vel, const ParamSnapshot& snap)
    {
        if ((int) voices.size() >= kMaxVoices)
        {
            // steal oldest
            size_t oldest = 0;
            for (size_t i = 1; i < voices.size(); ++i)
                if (voices[i].startOrder < voices[oldest].startOrder) oldest = i;
            voices.erase (voices.begin() + (long) oldest);
        }
        Voice v;
        v.id = ++idSeq; v.startOrder = ++orderSeq; v.active = true;
        v.rng.setSeedRandomly();
        v.noteOnInit (note, vel, snap, sampleRate, false);
        voices.push_back (std::move (v));
        return idSeq;
    }

    void releaseById (uint64_t id)
    {
        for (auto& v : voices)
            if (v.id == id && ! v.released)
            {
                v.released = true;
                v.ampEnv.releaseStage(); v.filtEnv.releaseStage(); v.modEnv.releaseStage();
            }
    }

    void noteOn (int note, float vel, const ParamSnapshot& snap)
    {
        if (snap.v_mode == 0) { noteOnDirect (note, vel, snap); return; }
        // mono / legato
        if (std::find (monoStack.begin(), monoStack.end(), note) == monoStack.end())
            monoStack.push_back (note);
        auto* mv = monoVoiceId != 0 ? findVoice (monoVoiceId) : nullptr;
        if (mv == nullptr)
        {
            monoVoiceId = noteOnDirect (note, vel, snap);
            mv = findVoice (monoVoiceId);
            if (mv != nullptr) mv->isMono = true;
            return;
        }
        mv->note = note;
        mv->targetHz = midiHz (note);
        if (snap.v_mode == 1) // mono: retrigger envs
            mv->retrigger (vel, snap, sampleRate);
    }

    void noteOff (int note, const ParamSnapshot& snap)
    {
        auto* mv = monoVoiceId != 0 ? findVoice (monoVoiceId) : nullptr;
        if (snap.v_mode == 0 || mv == nullptr)
        {
            for (auto& v : voices)
                if (v.note == note && ! v.released)
                {
                    v.released = true;
                    v.ampEnv.releaseStage(); v.filtEnv.releaseStage(); v.modEnv.releaseStage();
                    if (v.id == monoVoiceId) monoVoiceId = 0;
                    break; // prototype releases the first matching voice
                }
            if (snap.v_mode != 0) // stale stack cleanup
                monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
            return;
        }
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        if (mv->note == note)
        {
            if (! monoStack.empty())
            {
                const int prev = monoStack.back();
                mv->note = prev;
                mv->targetHz = midiHz (prev);
            }
            else
            {
                mv->released = true;
                mv->ampEnv.releaseStage(); mv->filtEnv.releaseStage(); mv->modEnv.releaseStage();
            }
        }
    }

    void panic()
    {
        for (auto& v : voices)
        {
            v.released = true;
            v.ampEnv.releaseStage(); v.filtEnv.releaseStage(); v.modEnv.releaseStage();
        }
        monoStack.clear();
    }

    void render (juce::AudioBuffer<float>& buffer, const ParamSnapshot& live)
    {
        const int numSamples = buffer.getNumSamples();
        auto* outL = buffer.getWritePointer (0);
        auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

        constexpr int kSub = 16;
        for (int base = 0; base < numSamples; base += kSub)
        {
            const int chunk = std::min (kSub, numSamples - base);
            // global LFO values at sub-block start (live params, like prototype)
            float lfoCut = 0.0f, lfoPitch = 0.0f, lfoPan = 0.0f;
            const float v1 = lfoValue (1, live, chunk);
            const float v2 = lfoValue (2, live, chunk);
            lfoCut   = v1 * live.l1_cut * 4500.0f + v2 * live.l2_cut * 4500.0f;
            lfoPitch = v1 * live.l1_pitch + v2 * live.l2_pitch;
            lfoPan   = v1 * live.l1_pan + v2 * live.l2_pan;

            for (auto& v : voices)
            {
                if (! v.active) continue;
                // filter coefficients for this sub-block
                const float envF = v.filtEnv.value;
                double cutoff = v.baseCutoff * std::pow (2.0, v.snap.f_env * 5.0 * envF) + lfoCut;
                cutoff = juce::jlimit (20.0, 19500.0, cutoff);
                v.filter.set (v.snap.f_type, cutoff, v.snap.f_res, sampleRate);

                const float driveGain = 1.0f + v.snap.f_drive * 14.0f;
                const float shaperDrive = v.snap.f_drive * 0.55f;
                const float pan = juce::jlimit (-1.0f, 1.0f, v.panValue + lfoPan);
                const float panL = std::cos ((pan + 1.0f) * juce::MathConstants<float>::pi / 4.0f);
                const float panR = std::sin ((pan + 1.0f) * juce::MathConstants<float>::pi / 4.0f);

                // glide (mono/legato only — poly voices have curHz == targetHz)
                if (v.isMono && v.curHz != v.targetHz)
                {
                    const double tc = std::max ((double) live.v_glide, 0.005) / 3.0;
                    const double coeff = 1.0 - std::exp (-chunk / (tc * sampleRate));
                    v.curHz += (v.targetHz - v.curHz) * coeff;
                    if (std::abs (v.curHz - v.targetHz) < 0.01) v.curHz = v.targetHz;
                    v.computeIncrements (sampleRate);
                }

                for (int i = 0; i < chunk; ++i)
                {
                    const float ampV = v.ampEnv.tick (sampleRate);
                    v.filtEnv.tick (sampleRate);
                    const float modV = v.modEnv.tick (sampleRate);
                    const double pitchMult = std::pow (2.0, (modV * v.snap.mod_pitch + lfoPitch) / 1200.0);

                    float sig = 0.0f;
                    // OSC A
                    if (v.snap.a_on && v.snap.a_level > 0.0f)
                    {
                        float s = 0.0f;
                        const int uni = v.snap.a_unison;
                        for (int u = 0; u < uni; ++u)
                        {
                            v.phaseA[(size_t) u] += v.incA[(size_t) u] * pitchMult;
                            if (v.phaseA[(size_t) u] >= 1.0) v.phaseA[(size_t) u] -= std::floor (v.phaseA[(size_t) u]);
                            s += tables.sample (v.snap.a_table, v.phaseA[(size_t) u], v.snap.a_morph) * v.gainA[(size_t) u];
                        }
                        sig += s * v.snap.a_level;
                    }
                    // OSC B
                    if (v.snap.b_on && v.snap.b_level > 0.0f)
                    {
                        float s = 0.0f;
                        const int uni = v.snap.b_unison;
                        for (int u = 0; u < uni; ++u)
                        {
                            v.phaseB[(size_t) u] += v.incB[(size_t) u] * pitchMult;
                            if (v.phaseB[(size_t) u] >= 1.0) v.phaseB[(size_t) u] -= std::floor (v.phaseB[(size_t) u]);
                            s += tables.sample (v.snap.b_table, v.phaseB[(size_t) u], v.snap.b_morph) * v.gainB[(size_t) u];
                        }
                        sig += s * v.snap.b_level;
                    }
                    // NOISE -> bandpass -> pre-filter
                    if (v.snap.nz_on && v.snap.nz_level > 0.0f)
                    {
                        float n;
                        if (v.snap.nz_type == 0) // white
                        {
                            n = v.rng.nextFloat() * 2.0f - 1.0f;
                        }
                        else // pink (prototype's 3-pole approximation)
                        {
                            const float x = v.rng.nextFloat() * 2.0f - 1.0f;
                            v.pinkB0 = 0.997f * v.pinkB0 + 0.029f * x;
                            v.pinkB1 = 0.985f * v.pinkB1 + 0.032f * x;
                            v.pinkB2 = 0.95f * v.pinkB2 + 0.048f * x;
                            n = (v.pinkB0 + v.pinkB1 + v.pinkB2 + x * 0.05f) * 2.4f;
                        }
                        sig += v.noiseBP.process (n) * v.snap.nz_level * 0.5f;
                    }
                    // drive + shaper + filter
                    float filtered = v.filter.process (distCurveFn (sig * driveGain, shaperDrive));
                    // SUB -> post-filter, into amp
                    float sub = 0.0f;
                    if (v.snap.sub_on && v.snap.sub_level > 0.0f)
                    {
                        v.subPhase += v.subInc * pitchMult;
                        if (v.subPhase >= 1.0) v.subPhase -= 1.0;
                        const double ph = v.subPhase;
                        float sv = 0.0f;
                        switch (v.snap.sub_wave)
                        {
                            case 0: sv = (float) std::sin (ph * juce::MathConstants<double>::twoPi); break;
                            case 1: sv = (float) (2.0 * std::abs (2.0 * (ph - std::floor (ph + 0.5))) - 1.0); break;
                            default: sv = ph < 0.5 ? 1.0f : -1.0f; break;
                        }
                        sub = sv * v.snap.sub_level * 0.9f;
                    }
                    const float out = (filtered + sub) * ampV;
                    outL[base + i] += out * panL;
                    outR[base + i] += out * panR;
                }
            }
            // reap finished voices
            voices.erase (std::remove_if (voices.begin(), voices.end(),
                [this] (const Voice& v) {
                    if (v.ampEnv.isIdle() && v.released)
                    {
                        if (monoVoiceId == v.id) monoVoiceId = 0;
                        return true;
                    }
                    return false;
                }), voices.end());
        }
    }

private:
    Voice* findVoice (uint64_t id)
    {
        for (auto& v : voices) if (v.id == id) return &v;
        return nullptr;
    }

    float lfoValue (int which, const ParamSnapshot& live, int chunkSamples)
    {
        const int shape = which == 1 ? live.l1_shape : live.l2_shape;
        const float rate = which == 1 ? live.l1_rate : live.l2_rate;
        double& phase = which == 1 ? lfoPhase1 : lfoPhase2;
        float& randVal = which == 1 ? randVal1 : randVal2;
        int& randTimer = which == 1 ? randTimer1 : randTimer2;

        float val;
        if (shape == 4) // random: stepped value every 90 ms (prototype)
        {
            randTimer -= chunkSamples;
            if (randTimer <= 0)
            {
                randVal = lfoRng.nextFloat() * 2.0f - 1.0f;
                randTimer = (int) (0.09 * sampleRate);
            }
            val = randVal;
        }
        else
        {
            const double ph = phase;
            switch (shape)
            {
                case 0: val = (float) std::sin (ph * juce::MathConstants<double>::twoPi); break;      // sine
                case 1: val = (float) (2.0 * std::abs (2.0 * (ph - std::floor (ph + 0.5))) - 1.0); break; // triangle
                case 2: val = ph < 0.5 ? 1.0f : -1.0f; break;                                          // square
                default: val = (float) (2.0 * ph - 1.0); break;                                        // sawtooth
            }
        }
        phase += rate * chunkSamples / sampleRate;
        if (phase >= 1.0) phase -= std::floor (phase);
        return val;
    }

    static constexpr int kMaxVoices = 24;
    double sampleRate = 48000.0;
    gushwt::WavetableSet tables;
    std::vector<Voice> voices;
    std::vector<int> monoStack;
    uint64_t monoVoiceId = 0, idSeq = 0, orderSeq = 0;
    double lfoPhase1 = 0.0, lfoPhase2 = 0.0;
    float randVal1 = 0.0f, randVal2 = 0.0f;
    int randTimer1 = 0, randTimer2 = 0;
    juce::Random lfoRng { 12345 };
};

} // namespace gush
