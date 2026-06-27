#pragma once

#include <algorithm>
#include <cmath>

namespace amek
{

/*
    Output-stage stereo tools.

    Mono Maker high-passes the *side* signal so everything below a chosen
    frequency collapses to the centre -- the classic trick for a tight, stable
    low end that still translates on mono systems. Stereo Width then scales the
    remaining side energy (0 % = mono, 100 % = unchanged, 200 % = double-wide).

    Working on mid/side keeps the centre image rock-solid while only the sides
    move, and the side high-pass is a clean 2nd-order TPT filter so it adds no
    low-end phase smear to the mid.
*/
class StereoTools
{
public:
    void prepare (double fs) noexcept { sampleRate = fs; setMonoFreq (monoHz); reset(); }
    void reset() noexcept { s1 = s2 = 0.0f; }

    // 0 disables the mono maker (full-range side passes through)
    void setMonoFreq (float hz) noexcept
    {
        monoHz = hz;
        monoOn = hz > 0.0f;
        if (! monoOn) return;
        constexpr double kPi = 3.14159265358979323846;
        const double f = std::min ((double) hz, 0.45 * sampleRate);
        g  = (float) std::tan (kPi * f / sampleRate);
        a1 = 1.0f / (1.0f + g * (g + kDamp));
        a2 = g * a1;
        a3 = g * a2;
    }

    void setWidth (float percent) noexcept { widthGain = std::clamp (percent, 0.0f, 200.0f) * 0.01f; }

    void processFrame (float& l, float& r) noexcept
    {
        const float mid  = 0.5f * (l + r);
        float side = 0.5f * (l - r);

        if (monoOn)
        {
            const float v3 = side - s2;
            const float v1 = a1 * s1 + a2 * v3;
            const float v2 = s2 + a2 * s1 + a3 * v3;
            s1 = 2.0f * v1 - s1;
            s2 = 2.0f * v2 - s2;
            side = side - kDamp * v1 - v2; // high-passed side
        }

        side *= widthGain;
        l = mid + side;
        r = mid - side;
    }

private:
    static constexpr float kDamp = 1.41421356f;
    double sampleRate = 44100.0;
    float monoHz = 0.0f; bool monoOn = false;
    float widthGain = 1.0f;
    float g = 0.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, s1 = 0.0f, s2 = 0.0f;
};

} // namespace amek
