#pragma once

#include <algorithm>
#include <cmath>
#include <complex>

namespace amek
{

/*
    A single biquad section (RBJ "Audio EQ Cookbook" coefficients), stored as
    normalised b0..a2 and run in transposed direct-form II so coefficient
    updates per block stay click-free and the state is well conditioned at low
    frequencies. Coefficients are computed in double then cached as float.

    The same section serves every EQ shape (peak / shelf / notch) and the
    HPF/LPF, and exposes magnitudeAt() so the editor can draw the exact curve
    the audio path produces.
*/
class Biquad
{
public:
    void reset() noexcept { z1 = z2 = 0.0f; }

    void setSampleRate (double fs) noexcept { sampleRate = fs; }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    // |H(f)| of the cached coefficients, for the editor's response plot.
    float magnitudeAt (double hz) const noexcept
    {
        const double w = 2.0 * juce_pi() * hz / sampleRate;
        const std::complex<double> z = std::polar (1.0, -w);
        const std::complex<double> num = (double) b0 + (double) b1 * z + (double) b2 * z * z;
        const std::complex<double> den = 1.0 + (double) a1 * z + (double) a2 * z * z;
        return (float) std::abs (num / den);
    }

    //==========================================================================
    void setPeak (double freq, double q, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = omega (freq);
        const double alpha = std::sin (w0) / (2.0 * std::max (1.0e-4, q));
        const double cw = std::cos (w0);

        const double a0 = 1.0 + alpha / A;
        set (1.0 + alpha * A, -2.0 * cw, 1.0 - alpha * A,
             a0, -2.0 * cw, 1.0 - alpha / A);
    }

    void setNotch (double freq, double q) noexcept
    {
        const double w0 = omega (freq);
        const double alpha = std::sin (w0) / (2.0 * std::max (1.0e-4, q));
        const double cw = std::cos (w0);

        const double a0 = 1.0 + alpha;
        set (1.0, -2.0 * cw, 1.0, a0, -2.0 * cw, 1.0 - alpha);
    }

    // shelfS: shelf slope (1 = max steepness; smaller = gentler "Sheen"/"Glow")
    void setLowShelf (double freq, double gainDb, double shelfS) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = omega (freq);
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = (sw / 2.0) * std::sqrt ((A + 1.0 / A) * (1.0 / clampS (shelfS) - 1.0) + 2.0);
        const double tsa = 2.0 * std::sqrt (A) * alpha;

        const double a0 = (A + 1.0) + (A - 1.0) * cw + tsa;
        set (A * ((A + 1.0) - (A - 1.0) * cw + tsa),
             2.0 * A * ((A - 1.0) - (A + 1.0) * cw),
             A * ((A + 1.0) - (A - 1.0) * cw - tsa),
             a0,
             -2.0 * ((A - 1.0) + (A + 1.0) * cw),
             (A + 1.0) + (A - 1.0) * cw - tsa);
    }

    void setHighShelf (double freq, double gainDb, double shelfS) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = omega (freq);
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = (sw / 2.0) * std::sqrt ((A + 1.0 / A) * (1.0 / clampS (shelfS) - 1.0) + 2.0);
        const double tsa = 2.0 * std::sqrt (A) * alpha;

        const double a0 = (A + 1.0) - (A - 1.0) * cw + tsa;
        set (A * ((A + 1.0) + (A - 1.0) * cw + tsa),
             -2.0 * A * ((A - 1.0) + (A + 1.0) * cw),
             A * ((A + 1.0) + (A - 1.0) * cw - tsa),
             a0,
             2.0 * ((A - 1.0) - (A + 1.0) * cw),
             (A + 1.0) - (A - 1.0) * cw - tsa);
    }

    void setHighpass (double freq, double q) noexcept
    {
        const double w0 = omega (freq);
        const double cw = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * std::max (1.0e-4, q));

        const double a0 = 1.0 + alpha;
        set ((1.0 + cw) / 2.0, -(1.0 + cw), (1.0 + cw) / 2.0,
             a0, -2.0 * cw, 1.0 - alpha);
    }

    // constant 0 dB peak-gain bandpass, used for the Auto Listen band solo
    void setBandpass (double freq, double q) noexcept
    {
        const double w0 = omega (freq);
        const double cw = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * std::max (1.0e-4, q));

        const double a0 = 1.0 + alpha;
        set (alpha, 0.0, -alpha, a0, -2.0 * cw, 1.0 - alpha);
    }

    void setLowpass (double freq, double q) noexcept
    {
        const double w0 = omega (freq);
        const double cw = std::cos (w0);
        const double alpha = std::sin (w0) / (2.0 * std::max (1.0e-4, q));

        const double a0 = 1.0 + alpha;
        set ((1.0 - cw) / 2.0, 1.0 - cw, (1.0 - cw) / 2.0,
             a0, -2.0 * cw, 1.0 - alpha);
    }

    void setBypass() noexcept { set (1.0, 0.0, 0.0, 1.0, 0.0, 0.0); }

private:
    static constexpr double juce_pi() noexcept { return 3.14159265358979323846; }
    static double clampS (double s) noexcept { return std::clamp (s, 0.05, 1.0); }

    double omega (double freq) const noexcept
    {
        const double f = std::clamp (freq, 10.0, 0.49 * sampleRate);
        return 2.0 * juce_pi() * f / sampleRate;
    }

    void set (double b0n, double b1n, double b2n, double a0n, double a1n, double a2n) noexcept
    {
        const double inv = 1.0 / a0n;
        b0 = (float) (b0n * inv); b1 = (float) (b1n * inv); b2 = (float) (b2n * inv);
        a1 = (float) (a1n * inv); a2 = (float) (a2n * inv);
    }

    double sampleRate = 44100.0;
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;
};

} // namespace amek
