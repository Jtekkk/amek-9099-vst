#pragma once

#include <vector>

#include <juce_core/juce_core.h>

#include "Parameters.h"

namespace amek
{

/*
    Factory presets.

    Loading a preset first resets every parameter to its default and then
    applies the listed overrides, so a patch is fully deterministic regardless
    of the current state. Values are plain (the parameter's own units / index).

    Reminder of the discrete encodings:
        quality:  0 Eco   1 Natural   2 Studio
        gateMode: 0 Expander          1 Gate
        booleans: 0 off                1 on
*/
struct Preset
{
    juce::String name;
    std::vector<std::pair<juce::String, float>> values; // full id -> plain value
};

inline const std::vector<Preset>& factoryPresets()
{
    using namespace pid;
    static const std::vector<Preset> presets = {

        { "Init", {} },

        { "Vocal Channel",
          { { input, 0.0f }, { hpfOn, 1.0f }, { hpfFreq, 90.0f },
            { eqIn, 1.0f }, { lmfGain, -2.5f }, { lmfFreq, 420.0f }, { lmfQ, 1.6f },
            { hfGain, 3.5f }, { hfFreq, 11000.0f }, { hfSheen, 1.0f },
            { dynIn, 1.0f }, { compOn, 1.0f }, { compThreshold, -22.0f }, { compRatio, 3.0f },
            { compAttack, 8.0f }, { compRelease, 120.0f }, { compMakeup, 4.0f },
            { tmtAmount, 60.0f } } },

        { "Vocal De-Esser (SC from EQ)",
          { { eqIn, 1.0f }, { hmfGain, 8.0f }, { hmfFreq, 7000.0f }, { hmfQ, 3.0f },
            { dynIn, 1.0f }, { dynScFromEq, 1.0f }, { compOn, 1.0f },
            { compThreshold, -28.0f }, { compRatio, 6.0f }, { compAttack, 0.5f },
            { compRelease, 60.0f } } },

        { "Drum Bus Glue",
          { { eqIn, 1.0f }, { lfGain, 2.0f }, { lfFreq, 70.0f }, { lfGlow, 1.0f },
            { compOn, 1.0f }, { compThreshold, -18.0f }, { compRatio, 2.5f },
            { compAttack, 20.0f }, { compRelease, 180.0f }, { compMakeup, 3.0f },
            { drive, 35.0f }, { tmtAmount, 70.0f } } },

        { "Drum Bus Smash",
          { { eqIn, 1.0f }, { hmfGain, 3.0f }, { hmfFreq, 4500.0f },
            { compOn, 1.0f }, { compThreshold, -26.0f }, { compRatio, 8.0f },
            { compAttack, 2.0f }, { compRelease, 90.0f }, { compMakeup, 6.0f },
            { drive, 55.0f }, { limOn, 1.0f }, { limThreshold, -1.0f } } },

        { "Bass DI",
          { { hpfOn, 1.0f }, { hpfFreq, 35.0f }, { eqIn, 1.0f },
            { lfGain, 2.5f }, { lfFreq, 90.0f }, { lmfGain, 2.0f }, { lmfFreq, 700.0f },
            { compOn, 1.0f }, { compThreshold, -20.0f }, { compRatio, 4.0f },
            { compAttack, 12.0f }, { compRelease, 120.0f }, { compMakeup, 4.0f },
            { monoMaker, 120.0f } } },

        { "Acoustic Sheen",
          { { hpfOn, 1.0f }, { hpfFreq, 70.0f }, { eqIn, 1.0f },
            { lmfGain, -2.0f }, { lmfFreq, 300.0f }, { lmfNotch, 1.0f },
            { hfGain, 4.0f }, { hfFreq, 12000.0f }, { hfSheen, 1.0f },
            { compOn, 1.0f }, { compThreshold, -24.0f }, { compRatio, 2.5f } } },

        { "Master Glue",
          { { eqIn, 1.0f }, { lfGain, 1.0f }, { lfFreq, 60.0f }, { lfGlow, 1.0f },
            { hfGain, 1.5f }, { hfFreq, 14000.0f }, { hfSheen, 1.0f },
            { compOn, 1.0f }, { compThreshold, -14.0f }, { compRatio, 1.8f },
            { compAttack, 30.0f }, { compRelease, 300.0f }, { compAuto, 1.0f },
            { quality, 2.0f }, { drive, 20.0f }, { tmtAmount, 40.0f }, { monoMaker, 80.0f } } },

        { "Mastering Limiter",
          { { limOn, 1.0f }, { limThreshold, -0.3f }, { limRelease, 60.0f },
            { limClip, 1.0f }, { quality, 2.0f } } },

        { "Tight Gate",
          { { dynIn, 1.0f }, { gateOn, 1.0f }, { gateMode, 1.0f },
            { gateThreshold, -38.0f }, { gateRange, 60.0f },
            { gateAttack, 0.3f }, { gateRelease, 80.0f }, { gateHpf, 120.0f } } },

        { "Wide Synth",
          { { eqIn, 1.0f }, { hfGain, 2.5f }, { hfFreq, 10000.0f }, { hfSheen, 1.0f },
            { stereoWidth, 150.0f }, { monoMaker, 100.0f }, { tmtAmount, 80.0f } } },

        { "Surgical Notch",
          { { eqIn, 1.0f }, { lmfGain, -12.0f }, { lmfFreq, 250.0f }, { lmfQ, 6.0f },
            { lmfNotch, 1.0f }, { autoListen, 0.0f } } },

        { "Lo-Fi Drive",
          { { eqIn, 1.0f }, { hpfOn, 1.0f }, { hpfFreq, 120.0f },
            { lpfOn, 1.0f }, { lpfFreq, 8000.0f }, { drive, 80.0f },
            { tmtAmount, 100.0f }, { compOn, 1.0f }, { compThreshold, -22.0f },
            { compRatio, 5.0f } } },
    };

    return presets;
}

} // namespace amek
