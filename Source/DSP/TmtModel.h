#pragma once

#include <cmath>
#include <cstdint>

namespace amek
{

/*
    Tolerance Modeling Technology.

    A real analog console is built from thousands of components, each within a
    manufacturing tolerance band (a "1 %" resistor is somewhere in +/-1 %, a
    "5 %" cap somewhere in +/-5 %). No two channel strips are therefore truly
    identical -- their corner frequencies, band gains, Q values and saturation
    points all drift by a fraction. Summed across a mix, those tiny differences
    are a large part of why a console sounds wide and three-dimensional rather
    than like one filter copied N times.

    We reproduce that by deriving a *deterministic* set of per-channel offsets
    from a channel number (1..N). Picking a different channel number, or letting
    the two stereo sides sit on neighbouring slots, recreates the analog spread.
    The offsets are stable for a given channel, so a session recalls bit-for-bit.

    `amount` (0..1) scales every tolerance, so the effect can be dialled from
    "perfectly matched digital" (0) up to a loose, lively desk (1).
*/
struct Tolerances
{
    // multiplicative on the nominal value (≈1.0), or additive where noted
    float lfFreq = 1.0f, lfGain = 0.0f;
    float lmfFreq = 1.0f, lmfGain = 0.0f, lmfQ = 1.0f;
    float hmfFreq = 1.0f, hmfGain = 0.0f, hmfQ = 1.0f;
    float hfFreq = 1.0f, hfGain = 0.0f;
    float hpfFreq = 1.0f, lpfFreq = 1.0f;
    float driveTrim = 1.0f;   // line-amp saturation point spread
    float gainTrim  = 1.0f;   // overall channel gain (calibration spread)
    float hfTilt    = 0.0f;   // tiny top-octave gain offset (component aging), dB
};

class TmtModel
{
public:
    // 32-bit integer hash (a SplitMix32 finaliser) -> uniform float in [-1, 1].
    static float bipolar (uint32_t channel, uint32_t component) noexcept
    {
        uint32_t x = channel * 0x9E3779B9u + component * 0x85EBCA6Bu + 0xC2B2AE35u;
        x ^= x >> 16; x *= 0x7FEB352Du;
        x ^= x >> 15; x *= 0x846CA68Bu;
        x ^= x >> 16;
        return (float) (int32_t) x * (1.0f / 2147483648.0f);
    }

    // Build the tolerance set for `channel` (1-based), scaled by `amount` (0..1).
    // Each line names the component-class tolerance it stands in for.
    static Tolerances compute (int channel, float amount) noexcept
    {
        const uint32_t c = (uint32_t) (channel < 1 ? 1 : channel);
        const float a = amount < 0.0f ? 0.0f : (amount > 1.0f ? 1.0f : amount);

        Tolerances t;
        // capacitor-set tolerances move corner frequencies (caps are the loose part)
        t.lfFreq  = 1.0f + a * 0.030f * bipolar (c, 1);
        t.lmfFreq = 1.0f + a * 0.030f * bipolar (c, 2);
        t.hmfFreq = 1.0f + a * 0.035f * bipolar (c, 3);
        t.hfFreq  = 1.0f + a * 0.035f * bipolar (c, 4);
        t.hpfFreq = 1.0f + a * 0.040f * bipolar (c, 5);
        t.lpfFreq = 1.0f + a * 0.040f * bipolar (c, 6);

        // gain-setting resistors move band gains a touch (tight 1 % parts)
        t.lfGain  = a * 0.45f * bipolar (c, 7);
        t.lmfGain = a * 0.45f * bipolar (c, 8);
        t.hmfGain = a * 0.50f * bipolar (c, 9);
        t.hfGain  = a * 0.50f * bipolar (c, 10);

        // Q-setting networks
        t.lmfQ = 1.0f + a * 0.06f * bipolar (c, 11);
        t.hmfQ = 1.0f + a * 0.06f * bipolar (c, 12);

        // line-amp operating point and channel calibration
        t.driveTrim = 1.0f + a * 0.08f * bipolar (c, 13);
        t.gainTrim  = 1.0f + a * 0.010f * bipolar (c, 14);
        t.hfTilt    = a * 0.20f * bipolar (c, 15);
        return t;
    }
};

} // namespace amek
