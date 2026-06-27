#pragma once

#include "ConsoleEq.h"
#include "Dynamics.h"
#include "LineAmp.h"
#include "StereoTools.h"
#include "TmtModel.h"

namespace amek
{

/*
    One full console channel strip, processed as a stereo pair.

    Signal flow:

        Filters + 4-band EQ  ->  line-amp drive  ->  dynamics  ->  stereo tools

    The two sides (L/R) each get their own EQ and line amp seeded with the TMT
    tolerances of a chosen channel slot -- and, when TMT Stereo is on, the right
    side sits on a neighbouring slot, so a single instance already has the
    natural width of two adjacent desk channels. The dynamics and stereo stages
    are shared and stereo-linked so the centre image stays put.

    Everything lives behind setParams()/process() so the processor stays thin
    and the whole strip is trivially testable offline.
*/
class ConsoleStrip
{
public:
    struct Params
    {
        int   tmtChannel = 1;
        bool  tmtStereo  = true;
        float tmtAmount  = 0.5f;   // 0..1
        float drive      = 0.0f;   // 0..1 line-amp drive

        ConsoleEq::Settings eq;
        Dynamics::Settings  dyn;
        bool  dynScFromEq = false;

        float monoFreq = 0.0f;     // Hz, 0 = off
        float width    = 100.0f;   // %
    };

    void prepare (double fs) noexcept
    {
        sampleRate = fs;
        for (int ch = 0; ch < 2; ++ch) { eq[ch].prepare (fs); lineAmp[ch].prepare (fs); }
        dynamics.prepare (fs);
        stereo.prepare (fs);
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch) { eq[ch].reset(); lineAmp[ch].reset(); }
        dynamics.reset();
        stereo.reset();
    }

    void setParams (const Params& p) noexcept
    {
        dynScFromEq = p.dynScFromEq;

        const auto tolL = TmtModel::compute (p.tmtChannel, p.tmtAmount);
        const auto tolR = TmtModel::compute (p.tmtStereo ? p.tmtChannel + 1 : p.tmtChannel,
                                             p.tmtAmount);
        eq[0].setSettings (p.eq, tolL);
        eq[1].setSettings (p.eq, tolR);

        lineAmp[0].setDrive (p.drive, tolL.driveTrim);
        lineAmp[1].setDrive (p.drive, tolR.driveTrim);
        gainTrim[0] = tolL.gainTrim;
        gainTrim[1] = tolR.gainTrim;

        dynamics.setSettings (p.dyn);
        stereo.setMonoFreq (p.monoFreq);
        stereo.setWidth (p.width);
    }

    void process (float* L, float* R, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            const float el = eq[0].process (L[i]);
            const float er = eq[1].process (R[i]);

            float al = lineAmp[0].process (el) * gainTrim[0];
            float ar = lineAmp[1].process (er) * gainTrim[1];

            const float kl = dynScFromEq ? el : al;
            const float kr = dynScFromEq ? er : ar;
            dynamics.processFrame (al, ar, kl, kr);

            stereo.processFrame (al, ar);
            L[i] = al; R[i] = ar;
        }
    }

    void readDynamicsMeters (float& gateGr, float& compGr, float& limGr) noexcept
    {
        dynamics.readMeters (gateGr, compGr, limGr);
    }

private:
    double sampleRate = 44100.0;
    ConsoleEq  eq[2];
    LineAmp    lineAmp[2];
    Dynamics   dynamics;
    StereoTools stereo;
    bool  dynScFromEq = false;
    float gainTrim[2] { 1.0f, 1.0f };
};

} // namespace amek
