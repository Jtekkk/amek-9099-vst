// Offline characterisation harness for the Tekk Engineering AMEK 9099.
//
// Drives the real processor with test signals and writes CSV data plus simple
// SVG plots: the EQ frequency response, the compressor static curve and the
// line-amp THD vs input level. CI runs this and uploads the plots as artifacts.

#include <cmath>
#include <fstream>
#include <iostream>
#include <vector>

#include <juce_events/juce_events.h>
#include <juce_dsp/juce_dsp.h>

#include "PluginProcessor.h"
#include "Parameters.h"

namespace
{
constexpr double fs = 48000.0;
constexpr int    blockSize = 512;

void setParam (Amek9099Processor& proc, const juce::String& id, float plain)
{
    if (auto* p = proc.apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
}

void reset (Amek9099Processor& proc)
{
    for (auto* p : proc.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            r->setValueNotifyingHost (r->getDefaultValue());
    proc.reset();
}

// Steady-state output RMS (dB) for a sine of given amplitude / frequency.
double measureRmsDb (Amek9099Processor& proc, double freq, float amp)
{
    juce::AudioBuffer<float> buf (2, blockSize);
    juce::MidiBuffer midi;
    const double inc = juce::MathConstants<double>::twoPi * freq / fs;
    double phase = 0.0, sum = 0.0; long count = 0;
    const int blocks = (int) std::ceil (0.4 * fs / blockSize);

    for (int blk = 0; blk < blocks; ++blk)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            const float s = amp * (float) std::sin (phase); phase += inc;
            buf.setSample (0, i, s); buf.setSample (1, i, s);
        }
        proc.processBlock (buf, midi);
        if (blk > blocks / 2) // skip the settling half
            for (int i = 0; i < blockSize; ++i)
            { const float o = buf.getSample (0, i); sum += (double) o * o; ++count; }
    }
    return 10.0 * std::log10 (sum / std::max (1L, count) + 1.0e-20);
}

double thdPercent (Amek9099Processor& proc, double freq, float amp)
{
    constexpr int order = 14, N = 1 << order; // 16384
    juce::dsp::FFT fft (order);
    std::vector<float> fifo (N * 2, 0.0f);

    juce::AudioBuffer<float> buf (2, blockSize);
    juce::MidiBuffer midi;
    const double inc = juce::MathConstants<double>::twoPi * freq / fs;
    double phase = 0.0; int got = 0;

    // discard a settling second, then capture N samples
    const int settle = (int) (fs / blockSize);
    for (int blk = 0; blk < settle && got < N; ++blk)
    {
        for (int i = 0; i < blockSize; ++i)
        { const float s = amp * (float) std::sin (phase); phase += inc;
          buf.setSample (0, i, s); buf.setSample (1, i, s); }
        proc.processBlock (buf, midi);
    }
    while (got < N)
    {
        for (int i = 0; i < blockSize; ++i)
        { const float s = amp * (float) std::sin (phase); phase += inc;
          buf.setSample (0, i, s); buf.setSample (1, i, s); }
        proc.processBlock (buf, midi);
        for (int i = 0; i < blockSize && got < N; ++i) fifo[(size_t) got++] = buf.getSample (0, i);
    }

    for (int i = 0; i < N; ++i)
        fifo[(size_t) i] *= 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * i / (N - 1)); // Hann

    fft.performFrequencyOnlyForwardTransform (fifo.data());

    const int binOfFreq = (int) std::round (freq / (fs / N));
    auto mag = [&] (int bin) { return bin > 0 && bin < N / 2 ? (double) fifo[(size_t) bin] : 0.0; };
    double fund = 0.0, harm = 0.0;
    for (int k = 1; k <= 10; ++k)
    {
        const int bin = binOfFreq * k;
        double peak = 0.0;
        for (int b = bin - 2; b <= bin + 2; ++b) peak = std::max (peak, mag (b));
        if (k == 1) fund = peak; else harm += peak * peak;
    }
    return fund > 0.0 ? 100.0 * std::sqrt (harm) / fund : 0.0;
}

void writeSvg (const juce::File& file, const juce::String& title,
               const juce::String& xLabel, const juce::String& yLabel,
               const std::vector<std::pair<double, double>>& pts,
               double xMin, double xMax, double yMin, double yMax, bool logX)
{
    const int W = 720, H = 420, m = 56;
    auto sx = [&] (double x) {
        const double t = logX ? (std::log10 (x) - std::log10 (xMin)) / (std::log10 (xMax) - std::log10 (xMin))
                              : (x - xMin) / (xMax - xMin);
        return m + t * (W - 2 * m);
    };
    auto sy = [&] (double y) { return H - m - (y - yMin) / (yMax - yMin) * (H - 2 * m); };

    juce::String s;
    s << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << W << "\" height=\"" << H << "\">\n";
    s << "<rect width=\"" << W << "\" height=\"" << H << "\" fill=\"#15181b\"/>\n";
    s << "<text x=\"" << W / 2 << "\" y=\"24\" fill=\"#e8a13a\" font-family=\"sans-serif\" "
         "font-size=\"16\" text-anchor=\"middle\">" << title << "</text>\n";
    s << "<rect x=\"" << m << "\" y=\"" << m << "\" width=\"" << (W - 2 * m) << "\" height=\""
      << (H - 2 * m) << "\" fill=\"none\" stroke=\"#3a4046\"/>\n";
    s << "<text x=\"" << W / 2 << "\" y=\"" << H - 14 << "\" fill=\"#b8b8b0\" font-family=\"sans-serif\" "
         "font-size=\"12\" text-anchor=\"middle\">" << xLabel << "</text>\n";
    s << "<text x=\"16\" y=\"" << H / 2 << "\" fill=\"#b8b8b0\" font-family=\"sans-serif\" font-size=\"12\" "
         "text-anchor=\"middle\" transform=\"rotate(-90 16 " << H / 2 << ")\">" << yLabel << "</text>\n";

    s << "<polyline fill=\"none\" stroke=\"#e8a13a\" stroke-width=\"2\" points=\"";
    for (auto& p : pts) s << juce::String (sx (p.first), 1) << "," << juce::String (sy (p.second), 1) << " ";
    s << "\"/>\n</svg>\n";

    file.replaceWithText (s);
}

void writeCsv (const juce::File& file, const juce::String& header,
               const std::vector<std::pair<double, double>>& pts)
{
    juce::String s; s << header << "\n";
    for (auto& p : pts) s << juce::String (p.first, 4) << "," << juce::String (p.second, 4) << "\n";
    file.replaceWithText (s);
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    const juce::File outDir (argc > 1 ? juce::String (argv[1])
                                      : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();

    Amek9099Processor proc;
    proc.setPlayConfigDetails (2, 2, fs, blockSize);
    proc.prepareToPlay (fs, blockSize);

    std::cout << "AMEK 9099 characterisation -> " << outDir.getFullPathName() << std::endl;

    // -- 1. EQ frequency response (LF +6 / HMF -6 / HF +6, "smile + dip") -----
    {
        reset (proc);
        setParam (proc, amek::pid::quality, 0.0f);
        setParam (proc, amek::pid::tmtAmount, 0.0f);
        setParam (proc, amek::pid::eqIn, 1.0f);
        setParam (proc, amek::pid::lfGain, 6.0f);  setParam (proc, amek::pid::lfFreq, 80.0f);
        setParam (proc, amek::pid::hmfGain, -6.0f); setParam (proc, amek::pid::hmfFreq, 1200.0f);
        setParam (proc, amek::pid::hmfQ, 1.2f);
        setParam (proc, amek::pid::hfGain, 6.0f);  setParam (proc, amek::pid::hfFreq, 10000.0f);

        const double refDb = measureRmsDb (proc, 1000.0, 0.02f); // not used as 0; absolute curve
        juce::ignoreUnused (refDb);

        std::vector<std::pair<double, double>> pts;
        for (double f = 20.0; f <= 20000.0; f *= 1.07)
        {
            proc.reset();
            const double in = 10.0 * std::log10 (0.02 * 0.02 * 0.5);
            const double out = measureRmsDb (proc, f, 0.02f);
            pts.emplace_back (f, out - in);
        }
        writeCsv (outDir.getChildFile ("frequency_response.csv"), "freq_hz,gain_db", pts);
        writeSvg (outDir.getChildFile ("frequency_response.svg"), "EQ Frequency Response",
                  "Frequency (Hz)", "Gain (dB)", pts, 20.0, 20000.0, -18.0, 18.0, true);
    }

    // -- 2. Compressor static curve -------------------------------------------
    {
        reset (proc);
        setParam (proc, amek::pid::quality, 0.0f);
        setParam (proc, amek::pid::dynIn, 1.0f);
        setParam (proc, amek::pid::compOn, 1.0f);
        setParam (proc, amek::pid::compThreshold, -30.0f);
        setParam (proc, amek::pid::compRatio, 4.0f);
        setParam (proc, amek::pid::compKnee, 6.0f);
        setParam (proc, amek::pid::compAttack, 1.0f);

        std::vector<std::pair<double, double>> pts;
        for (double inDb = -60.0; inDb <= 0.0; inDb += 1.0)
        {
            proc.reset();
            const float amp = (float) std::pow (10.0, inDb / 20.0);
            const double out = measureRmsDb (proc, 220.0, amp);
            const double inRms = 10.0 * std::log10 (amp * amp * 0.5);
            pts.emplace_back (inRms, out);
        }
        writeCsv (outDir.getChildFile ("static_curve.csv"), "in_db,out_db", pts);
        writeSvg (outDir.getChildFile ("static_curve.svg"), "Compressor Static Curve (4:1 @ -30 dB)",
                  "Input (dB RMS)", "Output (dB RMS)", pts, -60.0, 0.0, -60.0, 0.0, false);
    }

    // -- 3. THD vs input level (line-amp drive at 100%) -----------------------
    {
        reset (proc);
        setParam (proc, amek::pid::quality, 2.0f); // oversample so harmonics are real, not aliased
        setParam (proc, amek::pid::drive, 100.0f);

        std::vector<std::pair<double, double>> pts;
        for (double inDb = -40.0; inDb <= 6.0; inDb += 2.0)
        {
            proc.reset();
            const float amp = (float) std::pow (10.0, inDb / 20.0);
            pts.emplace_back (inDb, thdPercent (proc, 200.0, amp));
        }
        writeCsv (outDir.getChildFile ("thd_vs_level.csv"), "in_db,thd_percent", pts);
        writeSvg (outDir.getChildFile ("thd_vs_level.svg"), "Line-Amp THD vs Level (Drive 100%)",
                  "Input (dBFS)", "THD (%)", pts, -40.0, 6.0, 0.0, 10.0, false);
    }

    std::cout << "done." << std::endl;
    return 0;
}
