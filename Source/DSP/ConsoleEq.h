#pragma once

#include <cmath>

#include "Biquad.h"
#include "TmtModel.h"

namespace amek
{

/*
    The AMEK 9098i-style 4-band EQ plus its wide-range high-/low-pass filters.

    Bands (matching the hardware's layout and unique modes):
      LF   shelf, with "Glow" (gentler resonant shelf) and a bell option
      LMF  parametric, with "Notch" (narrow surgical) mode
      HMF  parametric, with "Notch" mode
      HF   shelf, with "Sheen" (airy smooth shelf) and a bell option

    The HPF and LPF are 4th-order Butterworth (two cascaded biquads each), as
    the desk's filters are noticeably steeper than a single pole.

    Every corner frequency, gain and Q is nudged by the channel's TMT
    tolerances before the coefficients are computed, so two instances on
    different channel numbers are subtly -- and musically -- different.

    The class is self-contained and side-effect free, so the editor builds one
    to draw the exact magnitude response without touching the audio engine.
*/
class ConsoleEq
{
public:
    struct Settings
    {
        bool eqIn = true;

        bool  hpfOn = false; float hpfFreq = 40.0f;
        bool  lpfOn = false; float lpfFreq = 20000.0f;

        float lfGain = 0.0f, lfFreq = 80.0f;  bool lfGlow = false, lfBell = false;
        float lmfGain = 0.0f, lmfFreq = 300.0f, lmfQ = 1.0f; bool lmfNotch = false;
        float hmfGain = 0.0f, hmfFreq = 3000.0f, hmfQ = 1.0f; bool hmfNotch = false;
        float hfGain = 0.0f, hfFreq = 12000.0f; bool hfSheen = false, hfBell = false;
    };

    void prepare (double sr) noexcept
    {
        sampleRate = sr;
        for (auto* b : { &hpf[0], &hpf[1], &lpf[0], &lpf[1], &lf, &lmf, &hmf, &hf })
            b->setSampleRate (sr);
        reset();
    }

    void reset() noexcept
    {
        for (auto* b : { &hpf[0], &hpf[1], &lpf[0], &lpf[1], &lf, &lmf, &hmf, &hf })
            b->reset();
    }

    void setSettings (const Settings& s, const Tolerances& t) noexcept
    {
        current = s;

        // 4th-order Butterworth section Qs
        constexpr double q1 = 0.54119610, q2 = 1.30656296;

        if (s.hpfOn)
        {
            const double f = s.hpfFreq * t.hpfFreq;
            hpf[0].setHighpass (f, q1);
            hpf[1].setHighpass (f, q2);
        }
        else { hpf[0].setBypass(); hpf[1].setBypass(); }

        if (s.lpfOn)
        {
            const double f = s.lpfFreq * t.lpfFreq;
            lpf[0].setLowpass (f, q1);
            lpf[1].setLowpass (f, q2);
        }
        else { lpf[0].setBypass(); lpf[1].setBypass(); }

        // LF band
        {
            const double f = s.lfFreq * t.lfFreq;
            const double g = s.lfGain + t.lfGain;
            if (s.lfBell) lf.setPeak (f, 0.9, g);
            else          lf.setLowShelf (f, g, s.lfGlow ? 0.35 : 0.75);
        }
        // LMF band
        {
            const double f = s.lmfFreq * t.lmfFreq;
            const double g = s.lmfGain + t.lmfGain;
            const double q = s.lmfQ * t.lmfQ * (s.lmfNotch ? 3.0 : 1.0);
            lmf.setPeak (f, q, g);
        }
        // HMF band
        {
            const double f = s.hmfFreq * t.hmfFreq;
            const double g = s.hmfGain + t.hmfGain;
            const double q = s.hmfQ * t.hmfQ * (s.hmfNotch ? 3.0 : 1.0);
            hmf.setPeak (f, q, g);
        }
        // HF band
        {
            const double f = s.hfFreq * t.hfFreq;
            const double g = s.hfGain + t.hfGain + t.hfTilt;
            if (s.hfBell) hf.setPeak (f, 0.9, g);
            else          hf.setHighShelf (f, g, s.hfSheen ? 0.35 : 0.75);
        }
    }

    float process (float x) noexcept
    {
        x = hpf[0].process (x);
        x = hpf[1].process (x);
        x = lpf[0].process (x);
        x = lpf[1].process (x);

        if (current.eqIn)
        {
            x = lf.process (x);
            x = lmf.process (x);
            x = hmf.process (x);
            x = hf.process (x);
        }
        return x;
    }

    // Magnitude (dB) of the whole chain at hz -- used by the editor's curve.
    // bandMask selects which sections to include (bit 0 LF, 1 LMF, 2 HMF, 3 HF,
    // 4 HPF, 5 LPF); ~0 = all. Lets "Auto Listen" draw a single soloed band.
    float magnitudeDb (double hz, unsigned bandMask = ~0u) const noexcept
    {
        float m = 1.0f;
        if (bandMask & (1u << 4)) m *= hpf[0].magnitudeAt (hz) * hpf[1].magnitudeAt (hz);
        if (bandMask & (1u << 5)) m *= lpf[0].magnitudeAt (hz) * lpf[1].magnitudeAt (hz);
        if (current.eqIn)
        {
            if (bandMask & (1u << 0)) m *= lf.magnitudeAt (hz);
            if (bandMask & (1u << 1)) m *= lmf.magnitudeAt (hz);
            if (bandMask & (1u << 2)) m *= hmf.magnitudeAt (hz);
            if (bandMask & (1u << 3)) m *= hf.magnitudeAt (hz);
        }
        return 20.0f * std::log10 (std::max (1.0e-6f, m));
    }

private:
    double sampleRate = 44100.0;
    Settings current;
    Biquad hpf[2], lpf[2], lf, lmf, hmf, hf;
};

} // namespace amek
