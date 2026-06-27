#pragma once

#include <algorithm>
#include <cmath>

namespace amek
{

/*
    The channel line amplifier + input/output transformer colour.

    The 9098i is a famously clean desk, so this is deliberately subtle: a gentle
    asymmetric saturation that adds mostly 2nd/3rd harmonics as level rises,
    with a touch of low-frequency-weighted iron warmth. The Drive control pushes
    it harder; the TMT "driveTrim" tolerance offsets the operating point per
    channel so each strip clips a hair differently.
*/
class LineAmp
{
public:
    void prepare (double fs) noexcept
    {
        constexpr double kPi = 3.14159265358979323846;
        dcCoeff = (float) (1.0 - std::exp (-2.0 * kPi * 5.0 / fs));
        lfCoeff = (float) (1.0 - std::exp (-2.0 * kPi * 180.0 / fs));
        reset();
    }

    void reset() noexcept { dcState = lfState = 0.0f; }

    // drive01: 0..1 from the Drive knob; trim: TMT per-channel operating point.
    void setDrive (float drive01, float trim) noexcept
    {
        // map 0..1 to a gentle 0.6..3.0 input gain into the shaper
        gain = (0.6f + 2.4f * std::clamp (drive01, 0.0f, 1.0f)) * std::max (0.2f, trim);
        invGain = 1.0f / gain;
    }

    float process (float x) noexcept
    {
        const float xg = gain * x;

        // track the low band, which a transformer core saturates first; the
        // asymmetry is weighted by it so the 2nd harmonic is LF-leaning
        lfState += lfCoeff * (xg - lfState);
        const float lo = lfState;

        // tanh main shaper -- unity for small signals (tanh u ~ u), curving into
        // soft saturation as level rises; the asym term adds gentle 2nd harmonic
        constexpr float asym = 0.05f;
        const float shaped = std::tanh (xg + asym * lo * std::abs (lo));

        const float y = shaped * invGain;

        // block the DC the asymmetry introduces
        dcState += dcCoeff * (y - dcState);
        return y - dcState;
    }

private:
    float gain = 1.0f, invGain = 1.0f;
    float dcCoeff = 0.0f, lfCoeff = 0.0f, dcState = 0.0f, lfState = 0.0f;
};

} // namespace amek
