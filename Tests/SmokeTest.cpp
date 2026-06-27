// Headless DSP smoke tests for the Tekk Engineering AMEK 9099.
//
// These run in CI on every platform and assert the engine-level contract: the
// EQ bands move level where they should, each dynamics stage engages, true
// bypass is bit-exact, TMT actually decorrelates the two sides, state round
// trips and the signal path stays finite under abuse.

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include <juce_events/juce_events.h>

#include "PluginProcessor.h"
#include "Parameters.h"

namespace
{
int failures = 0;

void expect (bool condition, const std::string& description)
{
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << description << std::endl;
    if (! condition) ++failures;
}

void setParam (Amek9099Processor& proc, const juce::String& id, float plain)
{
    if (auto* p = proc.apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
    else { std::cout << "[FAIL] missing parameter: " << id << std::endl; ++failures; }
}

bool allFinite (const juce::AudioBuffer<float>& b)
{
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (ch, i)))
                return false;
    return true;
}

struct RunResult
{
    double inRmsDb = -200.0, outRmsDb = -200.0;
    float  peak = 0.0f, chanDiff = 0.0f;
    bool   finite = true;
};

// Feed a stereo sine (optionally with a per-channel scale) and gather stats.
RunResult runSine (Amek9099Processor& proc, juce::AudioBuffer<float>& buffer,
                   float amp, double seconds, double freq, double fs, float rScale = 1.0f)
{
    juce::MidiBuffer midi;
    RunResult r;
    const int blockSize = buffer.getNumSamples();
    const int numBlocks = (int) std::ceil (seconds * fs / blockSize);
    const double inc = juce::MathConstants<double>::twoPi * freq / fs;

    double phase = 0.0, sumIn = 0.0, sumOut = 0.0;
    long count = 0;

    for (int blk = 0; blk < numBlocks; ++blk)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            const float s = amp * (float) std::sin (phase);
            phase += inc;
            buffer.setSample (0, i, s);
            buffer.setSample (1, i, s * rScale);
            sumIn += (double) s * s;
        }

        proc.processBlock (buffer, midi);
        r.finite = r.finite && allFinite (buffer);

        for (int i = 0; i < blockSize; ++i)
        {
            const float o = buffer.getSample (0, i);
            sumOut += (double) o * o;
            r.peak = std::max (r.peak, std::abs (o));
            r.chanDiff += std::abs (buffer.getSample (0, i) - buffer.getSample (1, i));
            ++count;
        }
    }

    r.inRmsDb  = 10.0 * std::log10 (sumIn / (double) count + 1.0e-20);
    r.outRmsDb = 10.0 * std::log10 (sumOut / (double) count + 1.0e-20);
    return r;
}

void resetAll (Amek9099Processor& proc)
{
    for (auto* p : proc.getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());
    proc.reset();
}
} // namespace

int main()
{
    using namespace amek;
    juce::ScopedJuceInitialiser_GUI juceInit;

    constexpr double fs = 48000.0;
    constexpr int blockSize = 512;

    Amek9099Processor proc;
    proc.setPlayConfigDetails (2, 2, fs, blockSize);
    proc.prepareToPlay (fs, blockSize);

    juce::AudioBuffer<float> buffer (2, blockSize);
    auto pump = [] { juce::MessageManager::getInstance()->runDispatchLoopUntil (40); };

    std::cout << "Tekk Engineering AMEK 9099 -- DSP smoke tests\n" << std::endl;

    // -- baseline: clean pass is finite and roughly unity ----------------------
    {
        resetAll (proc); pump();
        const auto r = runSine (proc, buffer, 0.25f, 0.3, 1000.0, fs);
        expect (r.finite, "clean path is finite");
        expect (std::abs (r.outRmsDb - r.inRmsDb) < 2.0, "clean path is ~unity gain");
    }

    // -- EQ: LF shelf boost lifts a low tone ----------------------------------
    {
        resetAll (proc);
        setParam (proc, pid::quality, 0.0f);
        setParam (proc, pid::tmtAmount, 0.0f);
        setParam (proc, pid::eqIn, 1.0f);
        setParam (proc, pid::lfGain, 12.0f);
        setParam (proc, pid::lfFreq, 100.0f);
        const auto r = runSine (proc, buffer, 0.1f, 0.4, 60.0, fs);
        expect (r.finite, "EQ output is finite");
        expect (r.outRmsDb > r.inRmsDb + 6.0,
                "LF +12 dB shelf lifts a 60 Hz tone (in " + std::to_string (r.inRmsDb)
                    + " -> out " + std::to_string (r.outRmsDb) + ")");
    }

    // -- EQ: HMF notch cuts at its centre -------------------------------------
    {
        resetAll (proc);
        setParam (proc, pid::quality, 0.0f);
        setParam (proc, pid::tmtAmount, 0.0f);
        setParam (proc, pid::eqIn, 1.0f);
        setParam (proc, pid::hmfGain, -16.0f);
        setParam (proc, pid::hmfFreq, 3000.0f);
        setParam (proc, pid::hmfNotch, 1.0f);
        const auto r = runSine (proc, buffer, 0.1f, 0.4, 3000.0, fs);
        expect (r.outRmsDb < r.inRmsDb - 6.0,
                "HMF notch cuts a 3 kHz tone (" + std::to_string (r.outRmsDb) + " dB)");
    }

    // -- HPF removes sub content ----------------------------------------------
    {
        resetAll (proc);
        setParam (proc, pid::quality, 0.0f);
        setParam (proc, pid::hpfOn, 1.0f);
        setParam (proc, pid::hpfFreq, 300.0f);
        const auto r = runSine (proc, buffer, 0.2f, 0.4, 40.0, fs);
        expect (r.outRmsDb < r.inRmsDb - 18.0,
                "300 Hz HPF strongly attenuates a 40 Hz tone (" + std::to_string (r.outRmsDb) + " dB)");
    }

    // -- compressor reduces level + reports GR --------------------------------
    {
        resetAll (proc);
        setParam (proc, pid::quality, 0.0f);
        setParam (proc, pid::dynIn, 1.0f);
        setParam (proc, pid::compOn, 1.0f);
        setParam (proc, pid::compThreshold, -32.0f);
        setParam (proc, pid::compRatio, 8.0f);
        setParam (proc, pid::compAttack, 1.0f);
        const auto r = runSine (proc, buffer, 0.5f, 0.6, 220.0, fs);
        const float gr = proc.getCompReductionDb();
        expect (r.finite, "compressor output is finite");
        expect (gr > 6.0f, "compressor engages (GR = " + std::to_string (gr) + " dB)");
        expect (r.outRmsDb < r.inRmsDb - 4.0, "compressor reduces output level");
    }

    // -- gate attenuates a quiet tone -----------------------------------------
    {
        resetAll (proc);
        setParam (proc, pid::quality, 0.0f);
        setParam (proc, pid::dynIn, 1.0f);
        const auto open = runSine (proc, buffer, 0.01f, 0.3, 220.0, fs);

        setParam (proc, pid::gateOn, 1.0f);
        setParam (proc, pid::gateMode, 1.0f);     // Gate
        setParam (proc, pid::gateThreshold, -20.0f);
        setParam (proc, pid::gateRange, 60.0f);
        setParam (proc, pid::gateRelease, 40.0f);
        proc.reset();
        const auto gated = runSine (proc, buffer, 0.01f, 0.3, 220.0, fs);

        expect (gated.outRmsDb < open.outRmsDb - 15.0,
                "gate closes on a -40 dBFS tone (" + std::to_string (open.outRmsDb)
                    + " -> " + std::to_string (gated.outRmsDb) + ")");
    }

    // -- limiter holds the ceiling --------------------------------------------
    {
        resetAll (proc);
        setParam (proc, pid::quality, 0.0f);
        setParam (proc, pid::dynIn, 1.0f);
        setParam (proc, pid::limOn, 1.0f);
        setParam (proc, pid::limThreshold, -6.0f); // ~0.5 linear
        const auto r = runSine (proc, buffer, 0.9f, 0.4, 220.0, fs);
        expect (r.finite, "limiter output is finite");
        expect (r.peak < 0.6f, "limiter holds peak near the -6 dB ceiling (peak "
                                   + std::to_string (r.peak) + ")");
        expect (proc.getLimReductionDb() > 3.0f, "limiter reports gain reduction");
    }

    // -- TMT decorrelates the two sides ---------------------------------------
    {
        resetAll (proc);
        setParam (proc, pid::quality, 0.0f);
        setParam (proc, pid::eqIn, 1.0f);
        setParam (proc, pid::hfGain, 10.0f);
        setParam (proc, pid::hmfGain, -8.0f);

        setParam (proc, pid::tmtAmount, 0.0f);
        setParam (proc, pid::tmtStereo, 0.0f);
        proc.reset();
        const auto matched = runSine (proc, buffer, 0.2f, 0.3, 4000.0, fs);

        setParam (proc, pid::tmtAmount, 100.0f);
        setParam (proc, pid::tmtStereo, 1.0f);
        proc.reset();
        const auto spread = runSine (proc, buffer, 0.2f, 0.3, 4000.0, fs);

        expect (matched.chanDiff < 1.0e-3f, "TMT off keeps the two sides identical");
        expect (spread.chanDiff > matched.chanDiff + 1.0e-2f,
                "TMT on + stereo decorrelates L and R (diff " + std::to_string (spread.chanDiff) + ")");
    }

    // -- true bypass is bit-exact in the zero-latency Eco engine --------------
    {
        resetAll (proc);
        setParam (proc, pid::quality, 0.0f);
        // run one normal block so the Eco (0-latency) engine is active
        runSine (proc, buffer, 0.1f, 0.05, 1000.0, fs);
        setParam (proc, pid::bypass, 1.0f);

        juce::MidiBuffer midi;
        bool exact = true;
        const double inc = juce::MathConstants<double>::twoPi * 440.0 / fs;
        double phase = 0.0;
        for (int blk = 0; blk < 8; ++blk)
        {
            std::vector<float> ref (blockSize);
            for (int i = 0; i < blockSize; ++i)
            {
                const float s = 0.3f * (float) std::sin (phase); phase += inc;
                ref[i] = s;
                buffer.setSample (0, i, s);
                buffer.setSample (1, i, s);
            }
            proc.processBlock (buffer, midi);
            for (int i = 0; i < blockSize; ++i)
                exact = exact && buffer.getSample (0, i) == ref[i];
        }
        expect (exact, "true bypass is bit-exact (Eco engine)");
    }

    // -- state round-trips ----------------------------------------------------
    {
        resetAll (proc);
        setParam (proc, pid::compThreshold, -27.0f);
        setParam (proc, pid::hfGain, 5.5f);
        setParam (proc, pid::tmtChannel, 23.0f);
        setParam (proc, pid::limOn, 1.0f);

        juce::MemoryBlock state;
        proc.getStateInformation (state);

        setParam (proc, pid::compThreshold, -3.0f);
        setParam (proc, pid::hfGain, -10.0f);
        setParam (proc, pid::limOn, 0.0f);

        proc.setStateInformation (state.getData(), (int) state.getSize());

        expect (std::abs (proc.apvts.getRawParameterValue (pid::compThreshold)->load() + 27.0f) < 0.1f,
                "comp threshold restored from state");
        expect (std::abs (proc.apvts.getRawParameterValue (pid::hfGain)->load() - 5.5f) < 0.1f,
                "HF gain restored from state");
        expect (proc.apvts.getRawParameterValue (pid::limOn)->load() > 0.5f,
                "limiter on/off restored from state");
        expect ((int) proc.apvts.getRawParameterValue (pid::tmtChannel)->load() == 23,
                "TMT channel restored from state");
    }

    // -- abuse: sweep everything hot, oversampled, stay finite ----------------
    {
        resetAll (proc);
        setParam (proc, pid::quality, 2.0f);   // Studio (linear-phase OS)
        setParam (proc, pid::drive, 100.0f);
        setParam (proc, pid::eqIn, 1.0f);
        setParam (proc, pid::lfGain, 16.0f); setParam (proc, pid::hfGain, 16.0f);
        setParam (proc, pid::compOn, 1.0f); setParam (proc, pid::compThreshold, -40.0f);
        setParam (proc, pid::limOn, 1.0f); setParam (proc, pid::limClip, 1.0f);
        setParam (proc, pid::stereoWidth, 200.0f);
        pump();
        const auto r = runSine (proc, buffer, 1.5f, 0.5, 180.0, fs);
        expect (r.finite, "everything-on, overdriven, oversampled path stays finite");
        expect (r.peak < 2.0f, "overdriven output stays bounded");
    }

    std::cout << "\n" << (failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
