#pragma once

#include <algorithm>
#include <cmath>

namespace amek
{

// 2nd-order TPT (Zavalishin) state-variable high-pass for the detector
// sidechains -- keeps low frequencies from pumping the comp/gate without
// touching the audio path. Independent instance per stage and per channel.
class ScHighpass
{
public:
    void prepare (double fs) noexcept { sampleRate = fs; setCutoff (cutoff); reset(); }
    void reset() noexcept { s1 = s2 = 0.0f; }

    void setCutoff (float hz) noexcept
    {
        cutoff = hz;
        constexpr double kPi = 3.14159265358979323846;
        const double f = std::min ((double) std::max (10.0f, hz), 0.45 * sampleRate);
        g  = (float) std::tan (kPi * f / sampleRate);
        a1 = 1.0f / (1.0f + g * (g + kDamp));
        a2 = g * a1;
        a3 = g * a2;
    }

    float process (float x) noexcept
    {
        const float v3 = x - s2;
        const float v1 = a1 * s1 + a2 * v3;
        const float v2 = s2 + a2 * s1 + a3 * v3;
        s1 = 2.0f * v1 - s1;
        s2 = 2.0f * v2 - s2;
        return x - kDamp * v1 - v2;
    }

private:
    static constexpr float kDamp = 1.41421356f;
    double sampleRate = 44100.0;
    float cutoff = 80.0f, g = 0.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, s1 = 0.0f, s2 = 0.0f;
};

/*
    The console's dynamics section: a downward expander/gate, a soft-knee
    compressor and a brick-wall limiter with an optional fast soft-clip, all
    stereo-linked so the image never wanders.

    Each stage keys from the (optionally EQ'd, optionally HP-filtered) sidechain.
    "Ambience" inverts the compressor so you monitor exactly what it is
    removing, and gate "Key Listen" solos the gate sidechain -- both are the
    9098i's monitoring tricks for dialling dynamics in by ear.
*/
class Dynamics
{
public:
    struct Settings
    {
        bool dynIn = true;

        // expander / gate
        bool  gateOn = false; bool gateAsGate = false; // false = expander
        float gateThreshold = -40.0f, gateRange = 40.0f;
        float gateAttack = 1.0f, gateRelease = 120.0f, gateHpf = 0.0f;
        bool  gateListen = false;

        // compressor
        bool  compOn = false;
        float compThreshold = -20.0f, compRatio = 3.0f, compKnee = 6.0f;
        float compAttack = 15.0f, compRelease = 150.0f, compMakeup = 0.0f, compHpf = 0.0f;
        bool  compAuto = false, compAmbience = false;

        // limiter
        bool  limOn = false; bool limClip = false;
        float limThreshold = -0.3f, limRelease = 80.0f;
    };

    void prepare (double fs) noexcept
    {
        sampleRate = fs;
        for (int ch = 0; ch < 2; ++ch)
        {
            gateHp[ch].prepare (fs);
            compHp[ch].prepare (fs);
        }
        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch) { gateHp[ch].reset(); compHp[ch].reset(); }
        gateGainDb = 0.0f;
        compGrDb   = 0.0f;
        limGain    = 1.0f;
        gateGrMeter = compGrMeter = limGrMeter = 0.0f;
    }

    void setSettings (const Settings& s) noexcept
    {
        st = s;
        gateUseHp = s.gateHpf > 0.0f;
        compUseHp = s.compHpf > 0.0f;
        if (gateUseHp) for (auto& f : gateHp) f.setCutoff (s.gateHpf);
        if (compUseHp) for (auto& f : compHp) f.setCutoff (s.compHpf);

        gateAtkCoef = coef (s.gateAttack);
        gateRelCoef = coef (s.gateRelease);
        compAtkCoef = coef (s.compAttack);
        compRelCoef = coef (s.compRelease);
        limRelCoef  = coef (s.limRelease);

        const float autoMk = s.compAuto
            ? (-s.compThreshold) * (1.0f - 1.0f / std::max (1.0f, s.compRatio)) * 0.5f : 0.0f;
        compMakeupLin = std::pow (10.0f, (s.compMakeup + autoMk) * 0.05f);
        limThreshLin  = std::pow (10.0f, s.limThreshold * 0.05f);
    }

    // Process one stereo frame in place. keyL/keyR is the detector source for
    // the gate and compressor (already EQ'd if the strip is keyed that way);
    // pass the audio itself when no separate key is wanted.
    void processFrame (float& l, float& r, float keyL, float keyR) noexcept
    {
        if (! st.dynIn)
            return;

        // -------- expander / gate (stereo-linked) --------
        if (st.gateOn)
        {
            const float gk = std::max (std::abs (gateUseHp ? gateHp[0].process (keyL) : keyL),
                                       std::abs (gateUseHp ? gateHp[1].process (keyR) : keyR));
            const float lvl = lin2db (gk);

            // downward: below threshold the gain falls; ratio sets the slope,
            // range caps how far it can close.
            const float ratio = st.gateAsGate ? 12.0f : 2.0f;
            float targetDb = 0.0f;
            if (lvl < st.gateThreshold)
                targetDb = std::max (-st.gateRange, (lvl - st.gateThreshold) * (ratio - 1.0f));

            // opening (gain rising) uses attack, closing uses release
            const float c = targetDb > gateGainDb ? gateAtkCoef : gateRelCoef;
            gateGainDb += c * (targetDb - gateGainDb);

            if (st.gateListen) { l = r = gk; return; } // solo the (filtered) key

            const float g = db2lin (gateGainDb);
            l *= g; r *= g;
            gateGrMeter = std::max (gateGrMeter, -gateGainDb);
        }
        else gateGainDb = 0.0f;

        // -------- compressor (stereo-linked, soft knee) --------
        if (st.compOn)
        {
            const float ck = std::max (std::abs (compUseHp ? compHp[0].process (keyL) : keyL),
                                       std::abs (compUseHp ? compHp[1].process (keyR) : keyR));
            const float lvl = lin2db (ck);
            const float over = lvl - st.compThreshold;

            float targetGr = 0.0f; // >= 0 dB of reduction
            const float k = std::max (0.01f, st.compKnee);
            if (over >= k * 0.5f)
                targetGr = over * (1.0f - 1.0f / st.compRatio);
            else if (over > -k * 0.5f)
            {
                const float x = over + k * 0.5f;          // 0..k
                targetGr = (1.0f - 1.0f / st.compRatio) * (x * x) / (2.0f * k);
            }

            const float c = targetGr > compGrDb ? compAtkCoef : compRelCoef;
            compGrDb += c * (targetGr - compGrDb);
            compGrMeter = std::max (compGrMeter, compGrDb);

            const float g = db2lin (-compGrDb);
            if (st.compAmbience)
            {
                // monitor what the compressor removes: the difference signal
                l = (l - l * g) * compMakeupLin;
                r = (r - r * g) * compMakeupLin;
                return;
            }
            l *= g * compMakeupLin;
            r *= g * compMakeupLin;
        }
        else compGrDb = 0.0f;

        // -------- limiter (brick wall, instant attack) + optional clip --------
        if (st.limOn)
        {
            const float peak = std::max (std::abs (l), std::abs (r));
            const float desired = peak > limThreshLin ? limThreshLin / peak : 1.0f;
            if (desired < limGain) limGain = desired;                 // instant attack
            else                   limGain += limRelCoef * (desired - limGain);
            l *= limGain; r *= limGain;
            limGrMeter = std::max (limGrMeter, -lin2db (limGain));

            if (st.limClip)
            {
                l = softClip (l / limThreshLin) * limThreshLin;
                r = softClip (r / limThreshLin) * limThreshLin;
            }
        }
        else limGain = 1.0f;
    }

    // meters: peak-hold values since the last readMeters(), in dB (>= 0)
    void readMeters (float& gateGr, float& compGr, float& limGr) noexcept
    {
        gateGr = gateGrMeter; compGr = compGrMeter; limGr = limGrMeter;
        gateGrMeter = compGrMeter = limGrMeter = 0.0f;
    }

private:
    float coef (float ms) const noexcept
    {
        const float t = std::max (0.05f, ms) * 0.001f;
        return 1.0f - std::exp (-1.0f / (t * (float) sampleRate));
    }
    static float lin2db (float x) noexcept { return 20.0f * std::log10 (std::abs (x) + 1.0e-9f); }
    static float db2lin (float db) noexcept { return std::pow (10.0f, db * 0.05f); }
    static float softClip (float x) noexcept { return std::tanh (x); }

    double sampleRate = 44100.0;
    Settings st;

    ScHighpass gateHp[2], compHp[2];
    bool gateUseHp = false, compUseHp = false;

    float gateGainDb = 0.0f, compGrDb = 0.0f, limGain = 1.0f;
    float gateAtkCoef = 0.0f, gateRelCoef = 0.0f;
    float compAtkCoef = 0.0f, compRelCoef = 0.0f, limRelCoef = 0.0f;
    float compMakeupLin = 1.0f, limThreshLin = 1.0f;

    float gateGrMeter = 0.0f, compGrMeter = 0.0f, limGrMeter = 0.0f;
};

} // namespace amek
