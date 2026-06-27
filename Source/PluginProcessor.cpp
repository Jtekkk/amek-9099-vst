#include "PluginProcessor.h"

#include "Parameters.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
// Log-skewed range so frequency / time knobs feel even across their span.
juce::NormalisableRange<float> logRange (float lo, float hi, float centre, float interval = 0.0f)
{
    juce::NormalisableRange<float> r (lo, hi, interval);
    r.setSkewForCentre (centre);
    return r;
}
} // namespace

//==============================================================================
Amek9099Processor::Amek9099Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    using namespace amek;

    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id); };

    pInput = raw (pid::input);  pOutput = raw (pid::output);
    pPhase = raw (pid::phaseInvert); pDrive = raw (pid::drive);
    pQuality = raw (pid::quality);
    pTmtChannel = raw (pid::tmtChannel); pTmtStereo = raw (pid::tmtStereo);
    pTmtAmount  = raw (pid::tmtAmount);

    pHpfFreq = raw (pid::hpfFreq); pHpfOn = raw (pid::hpfOn);
    pLpfFreq = raw (pid::lpfFreq); pLpfOn = raw (pid::lpfOn);

    pEqIn = raw (pid::eqIn);
    pLfGain = raw (pid::lfGain); pLfFreq = raw (pid::lfFreq);
    pLfGlow = raw (pid::lfGlow); pLfBell = raw (pid::lfBell);
    pLmfGain = raw (pid::lmfGain); pLmfFreq = raw (pid::lmfFreq); pLmfQ = raw (pid::lmfQ);
    pLmfNotch = raw (pid::lmfNotch);
    pHmfGain = raw (pid::hmfGain); pHmfFreq = raw (pid::hmfFreq); pHmfQ = raw (pid::hmfQ);
    pHmfNotch = raw (pid::hmfNotch);
    pHfGain = raw (pid::hfGain); pHfFreq = raw (pid::hfFreq);
    pHfSheen = raw (pid::hfSheen); pHfBell = raw (pid::hfBell);

    pDynIn = raw (pid::dynIn); pDynScEq = raw (pid::dynScFromEq);
    pGateOn = raw (pid::gateOn); pGateMode = raw (pid::gateMode);
    pGateThr = raw (pid::gateThreshold); pGateRange = raw (pid::gateRange);
    pGateAtk = raw (pid::gateAttack); pGateRel = raw (pid::gateRelease);
    pGateHpf = raw (pid::gateHpf); pGateListen = raw (pid::gateListen);
    pCompOn = raw (pid::compOn); pCompThr = raw (pid::compThreshold);
    pCompRatio = raw (pid::compRatio); pCompAtk = raw (pid::compAttack);
    pCompRel = raw (pid::compRelease); pCompMk = raw (pid::compMakeup);
    pCompKnee = raw (pid::compKnee); pCompAuto = raw (pid::compAuto);
    pCompAmb = raw (pid::compAmbience); pCompHpf = raw (pid::compHpf);
    pLimOn = raw (pid::limOn); pLimThr = raw (pid::limThreshold);
    pLimRel = raw (pid::limRelease); pLimClip = raw (pid::limClip);

    pMonoMaker = raw (pid::monoMaker); pWidth = raw (pid::stereoWidth);
    pAutoListen = raw (pid::autoListen);

    bypassParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (pid::bypass));
    jassert (bypassParam != nullptr);
}

juce::AudioProcessorValueTreeState::ParameterLayout Amek9099Processor::createParameterLayout()
{
    using namespace amek;
    namespace j = juce;
    using FloatAttr = j::AudioParameterFloatAttributes;

    j::AudioProcessorValueTreeState::ParameterLayout layout;

    auto fparam = [&layout] (const char* id, const j::String& name,
                             j::NormalisableRange<float> range, float dflt,
                             const j::String& unit = {})
    {
        layout.add (std::make_unique<j::AudioParameterFloat> (
            j::ParameterID (id, 1), name, range, dflt, FloatAttr().withLabel (unit)));
    };
    auto bparam = [&layout] (const char* id, const j::String& name, bool dflt)
    {
        layout.add (std::make_unique<j::AudioParameterBool> (j::ParameterID (id, 1), name, dflt));
    };
    auto cparam = [&layout] (const char* id, const j::String& name,
                             const j::StringArray& choices, int dflt)
    {
        layout.add (std::make_unique<j::AudioParameterChoice> (
            j::ParameterID (id, 1), name, choices, dflt));
    };

    const j::NormalisableRange<float> gainR (-16.0f, 16.0f, 0.1f);

    // -- I/O & global --
    fparam (pid::input,  "Input",  { -24.0f, 24.0f, 0.1f }, 0.0f, "dB");
    fparam (pid::output, "Output", { -24.0f, 24.0f, 0.1f }, 0.0f, "dB");
    bparam (pid::phaseInvert, "Phase Invert", false);
    fparam (pid::drive, "Drive", { 0.0f, 100.0f, 0.1f }, 0.0f, "%");
    cparam (pid::quality, "Engine",
            { "Eco (No OS)", "Natural (4x IIR)", "Studio (4x Linear Phase)" }, 1);
    bparam (pid::bypass, "True Bypass", false);

    // -- TMT --
    layout.add (std::make_unique<j::AudioParameterInt> (
        j::ParameterID (pid::tmtChannel, 1), "TMT Channel", 1, AMEK_TMT_CHANNELS, 1));
    bparam (pid::tmtStereo, "TMT Stereo", true);
    fparam (pid::tmtAmount, "TMT Amount", { 0.0f, 100.0f, 1.0f }, 50.0f, "%");

    // -- Filters --
    fparam (pid::hpfFreq, "HP Filter", logRange (16.0f, 400.0f, 80.0f), 40.0f, "Hz");
    bparam (pid::hpfOn, "HP On", false);
    fparam (pid::lpfFreq, "LP Filter", logRange (3000.0f, 35000.0f, 12000.0f), 20000.0f, "Hz");
    bparam (pid::lpfOn, "LP On", false);

    // -- EQ --
    bparam (pid::eqIn, "EQ In", true);

    fparam (pid::lfGain, "LF Gain", gainR, 0.0f, "dB");
    fparam (pid::lfFreq, "LF Freq", logRange (20.0f, 600.0f, 120.0f), 80.0f, "Hz");
    bparam (pid::lfGlow, "LF Glow", false);
    bparam (pid::lfBell, "LF Bell", false);

    fparam (pid::lmfGain, "LMF Gain", gainR, 0.0f, "dB");
    fparam (pid::lmfFreq, "LMF Freq", logRange (60.0f, 2000.0f, 400.0f), 300.0f, "Hz");
    fparam (pid::lmfQ, "LMF Q", logRange (0.4f, 8.0f, 1.5f), 1.0f);
    bparam (pid::lmfNotch, "LMF Notch", false);

    fparam (pid::hmfGain, "HMF Gain", gainR, 0.0f, "dB");
    fparam (pid::hmfFreq, "HMF Freq", logRange (400.0f, 16000.0f, 3000.0f), 3000.0f, "Hz");
    fparam (pid::hmfQ, "HMF Q", logRange (0.4f, 8.0f, 1.5f), 1.0f);
    bparam (pid::hmfNotch, "HMF Notch", false);

    fparam (pid::hfGain, "HF Gain", gainR, 0.0f, "dB");
    fparam (pid::hfFreq, "HF Freq", logRange (1500.0f, 18000.0f, 8000.0f), 12000.0f, "Hz");
    bparam (pid::hfSheen, "HF Sheen", false);
    bparam (pid::hfBell, "HF Bell", false);

    // -- Dynamics --
    bparam (pid::dynIn, "Dynamics In", true);
    bparam (pid::dynScFromEq, "SC From EQ", false);

    bparam (pid::gateOn, "Gate On", false);
    cparam (pid::gateMode, "Gate Mode", { "Expander", "Gate" }, 0);
    fparam (pid::gateThreshold, "Gate Threshold", { -80.0f, 0.0f, 0.1f }, -40.0f, "dB");
    fparam (pid::gateRange, "Gate Range", { 0.0f, 80.0f, 0.1f }, 40.0f, "dB");
    fparam (pid::gateAttack, "Gate Attack", logRange (0.05f, 50.0f, 2.0f), 1.0f, "ms");
    fparam (pid::gateRelease, "Gate Release", logRange (5.0f, 2000.0f, 150.0f), 120.0f, "ms");
    fparam (pid::gateHpf, "Gate SC HPF", logRange (20.0f, 2000.0f, 200.0f), 20.0f, "Hz");
    bparam (pid::gateListen, "Gate Key Listen", false);

    bparam (pid::compOn, "Comp On", false);
    fparam (pid::compThreshold, "Comp Threshold", { -60.0f, 0.0f, 0.1f }, -20.0f, "dB");
    fparam (pid::compRatio, "Comp Ratio", logRange (1.0f, 20.0f, 4.0f), 3.0f, ":1");
    fparam (pid::compAttack, "Comp Attack", logRange (0.1f, 100.0f, 15.0f), 15.0f, "ms");
    fparam (pid::compRelease, "Comp Release", logRange (10.0f, 3000.0f, 200.0f), 150.0f, "ms");
    fparam (pid::compMakeup, "Comp Makeup", { 0.0f, 24.0f, 0.1f }, 0.0f, "dB");
    fparam (pid::compKnee, "Comp Knee", { 0.0f, 18.0f, 0.1f }, 6.0f, "dB");
    bparam (pid::compAuto, "Comp Auto Gain", false);
    bparam (pid::compAmbience, "Comp Ambience", false);
    fparam (pid::compHpf, "Comp SC HPF", logRange (20.0f, 2000.0f, 200.0f), 20.0f, "Hz");

    bparam (pid::limOn, "Limiter On", false);
    fparam (pid::limThreshold, "Limiter Ceiling", { -24.0f, 0.0f, 0.1f }, -0.3f, "dB");
    fparam (pid::limRelease, "Limiter Release", logRange (1.0f, 500.0f, 80.0f), 80.0f, "ms");
    bparam (pid::limClip, "Limiter Clip", false);

    // -- Output stage --
    fparam (pid::monoMaker, "Mono Maker", logRange (0.0f, 500.0f, 120.0f), 0.0f, "Hz");
    fparam (pid::stereoWidth, "Stereo Width", { 0.0f, 200.0f, 0.1f }, 100.0f, "%");
    bparam (pid::autoListen, "Auto Listen", false);

    return layout;
}

//==============================================================================
void Amek9099Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    baseSampleRate = sampleRate;
    maxBlockSize   = samplesPerBlock;

    using OS = juce::dsp::Oversampling<float>;
    oversamplerIIR = std::make_unique<OS> (2, 2, OS::filterHalfBandPolyphaseIIR, false, false);
    oversamplerFIR = std::make_unique<OS> (2, 2, OS::filterHalfBandFIREquiripple, true, true);
    oversamplerIIR->initProcessing ((size_t) samplesPerBlock);
    oversamplerFIR->initProcessing ((size_t) samplesPerBlock);

    stereoBuf.setSize (2, samplesPerBlock);
    dryBuffer.setSize (2, samplesPerBlock);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    dryDelay.prepare (spec);
    dryDelay.setMaximumDelayInSamples (1 << 13);

    inputGainSm.reset (sampleRate, 0.02);
    outputGainSm.reset (sampleRate, 0.02);
    inputGainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pInput->load()));
    outputGainSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));

    for (auto& b : soloBp) b.setSampleRate (sampleRate);

    activeQuality = -1;
    applyQualityMode ((int) pQuality->load(), true);
}

void Amek9099Processor::releaseResources() {}

void Amek9099Processor::reset()
{
    strip.reset();
    if (oversamplerIIR != nullptr) oversamplerIIR->reset();
    if (oversamplerFIR != nullptr) oversamplerFIR->reset();
    dryDelay.reset();
    for (auto& b : soloBp) b.reset();

    inputGainSm.setCurrentAndTargetValue (inputGainSm.getTargetValue());
    outputGainSm.setCurrentAndTargetValue (outputGainSm.getTargetValue());

    for (int ch = 0; ch < 2; ++ch)
    {
        inMeterDb[ch].store (-100.0f);
        outMeterDb[ch].store (-100.0f);
    }
    gateGrDb.store (0.0f); compGrDb.store (0.0f); limGrDb.store (0.0f);
}

bool Amek9099Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out)
        return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void Amek9099Processor::applyQualityMode (int qualityIndex, bool reportLatencyNow)
{
    activeQuality = qualityIndex;

    const bool oversampled   = qualityIndex > 0;
    const double effectiveFs = baseSampleRate * (oversampled ? 4.0 : 1.0);

    strip.prepare (effectiveFs);

    if (oversamplerIIR != nullptr) oversamplerIIR->reset();
    if (oversamplerFIR != nullptr) oversamplerFIR->reset();

    latencySamples = qualityIndex == 2 ? (int) oversamplerFIR->getLatencyInSamples()
                   : qualityIndex == 1 ? (int) std::round (oversamplerIIR->getLatencyInSamples())
                                       : 0;

    dryDelay.reset();
    dryDelay.setDelay ((float) latencySamples);

    if (reportLatencyNow)
        setLatencySamples (latencySamples);
    else
    {
        pendingLatency.store (latencySamples);
        triggerAsyncUpdate();
    }
}

void Amek9099Processor::handleAsyncUpdate()
{
    setLatencySamples (pendingLatency.load());
}

amek::ConsoleStrip::Params Amek9099Processor::gatherParams() const
{
    using namespace amek;
    ConsoleStrip::Params p;

    p.tmtChannel = (int) pTmtChannel->load();
    p.tmtStereo  = pTmtStereo->load() > 0.5f;
    p.tmtAmount  = pTmtAmount->load() * 0.01f;
    p.drive      = pDrive->load() * 0.01f;

    auto& e = p.eq;
    e.eqIn   = pEqIn->load() > 0.5f;
    e.hpfOn  = pHpfOn->load() > 0.5f; e.hpfFreq = pHpfFreq->load();
    e.lpfOn  = pLpfOn->load() > 0.5f; e.lpfFreq = pLpfFreq->load();
    e.lfGain = pLfGain->load(); e.lfFreq = pLfFreq->load();
    e.lfGlow = pLfGlow->load() > 0.5f; e.lfBell = pLfBell->load() > 0.5f;
    e.lmfGain = pLmfGain->load(); e.lmfFreq = pLmfFreq->load(); e.lmfQ = pLmfQ->load();
    e.lmfNotch = pLmfNotch->load() > 0.5f;
    e.hmfGain = pHmfGain->load(); e.hmfFreq = pHmfFreq->load(); e.hmfQ = pHmfQ->load();
    e.hmfNotch = pHmfNotch->load() > 0.5f;
    e.hfGain = pHfGain->load(); e.hfFreq = pHfFreq->load();
    e.hfSheen = pHfSheen->load() > 0.5f; e.hfBell = pHfBell->load() > 0.5f;

    auto& d = p.dyn;
    d.dynIn = pDynIn->load() > 0.5f;
    d.gateOn = pGateOn->load() > 0.5f;
    d.gateAsGate = pGateMode->load() > 0.5f;
    d.gateThreshold = pGateThr->load();
    d.gateRange = pGateRange->load();
    d.gateAttack = pGateAtk->load();
    d.gateRelease = pGateRel->load();
    d.gateHpf = pGateHpf->load() <= 20.5f ? 0.0f : pGateHpf->load();
    d.gateListen = pGateListen->load() > 0.5f;
    d.compOn = pCompOn->load() > 0.5f;
    d.compThreshold = pCompThr->load();
    d.compRatio = pCompRatio->load();
    d.compAttack = pCompAtk->load();
    d.compRelease = pCompRel->load();
    d.compMakeup = pCompMk->load();
    d.compKnee = pCompKnee->load();
    d.compAuto = pCompAuto->load() > 0.5f;
    d.compAmbience = pCompAmb->load() > 0.5f;
    d.compHpf = pCompHpf->load() <= 20.5f ? 0.0f : pCompHpf->load();
    d.limOn = pLimOn->load() > 0.5f;
    d.limClip = pLimClip->load() > 0.5f;
    d.limThreshold = pLimThr->load();
    d.limRelease = pLimRel->load();

    p.dynScFromEq = pDynScEq->load() > 0.5f;
    p.monoFreq = pMonoMaker->load() < 1.0f ? 0.0f : pMonoMaker->load();
    p.width    = pWidth->load();

    return p;
}

//==============================================================================
void Amek9099Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    const int n     = buffer.getNumSamples();

    for (int ch = numCh; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);

    if (n == 0 || numCh == 0)
        return;

    if (bypassParam->get())
    {
        if (latencySamples > 0)
            for (int ch = 0; ch < numCh; ++ch)
            {
                auto* x = buffer.getWritePointer (ch);
                for (int i = 0; i < n; ++i)
                {
                    dryDelay.pushSample (ch, x[i]);
                    x[i] = dryDelay.popSample (ch);
                }
            }

        for (int ch = 0; ch < 2; ++ch)
        {
            const float lvl = juce::Decibels::gainToDecibels (
                buffer.getMagnitude (juce::jmin (ch, numCh - 1), 0, n), -100.0f);
            inMeterDb[ch].store (lvl);
            outMeterDb[ch].store (lvl);
        }
        gateGrDb.store (0.0f); compGrDb.store (0.0f); limGrDb.store (0.0f);
        return;
    }

    const int quality = juce::jlimit (0, 2, (int) pQuality->load());
    if (quality != activeQuality)
        applyQualityMode (quality, false);

    strip.setParams (gatherParams());

    // -- copy main input into the 2-channel work buffer (mono is duplicated) --
    stereoBuf.copyFrom (0, 0, buffer, 0, 0, n);
    stereoBuf.copyFrom (1, 0, buffer, numCh > 1 ? 1 : 0, 0, n);

    // -- input trim (+ phase invert folded into the smoothed gain sign) --
    const float sign = pPhase->load() > 0.5f ? -1.0f : 1.0f;
    inputGainSm.setTargetValue (sign * juce::Decibels::decibelsToGain (pInput->load()));
    outputGainSm.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));

    {
        auto* l = stereoBuf.getWritePointer (0);
        auto* r = stereoBuf.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            const float g = inputGainSm.getNextValue();
            l[i] *= g; r[i] *= g;
        }
    }

    for (int ch = 0; ch < 2; ++ch)
        inMeterDb[ch].store (juce::Decibels::gainToDecibels (stereoBuf.getMagnitude (ch, 0, n), -100.0f));

    // -- the colour / dynamics core, run oversampled in the upper engine modes --
    auto* oversampler = quality == 1 ? oversamplerIIR.get()
                      : quality == 2 ? oversamplerFIR.get()
                                     : nullptr;

    juce::dsp::AudioBlock<float> baseBlock (stereoBuf.getArrayOfWritePointers(), (size_t) 2, (size_t) n);
    auto osBlock = oversampler != nullptr ? oversampler->processSamplesUp (baseBlock) : baseBlock;

    strip.process (osBlock.getChannelPointer (0), osBlock.getChannelPointer (1),
                   (int) osBlock.getNumSamples());

    if (oversampler != nullptr)
        oversampler->processSamplesDown (baseBlock);

    // dynamics meters (peak-hold since last block)
    {
        float gGr, cGr, lGr;
        strip.readDynamicsMeters (gGr, cGr, lGr);
        gateGrDb.store (gGr); compGrDb.store (cGr); limGrDb.store (lGr);
    }

    // -- Auto Listen: solo a single EQ band's region so edits are easy to hear --
    if (pAutoListen->load() > 0.5f)
    {
        const int band = listenBand.load();
        if (band >= 0)
        {
            const float freq = band == 0 ? pLfFreq->load()
                             : band == 1 ? pLmfFreq->load()
                             : band == 2 ? pHmfFreq->load()
                                         : pHfFreq->load();
            // band-limit the output around the touched band so its effect is
            // easy to hear in isolation (the soloed monitor signal only).
            for (auto& b : soloBp) b.setBandpass (freq, 1.2);
            for (int ch = 0; ch < 2; ++ch)
            {
                auto* w = stereoBuf.getWritePointer (ch);
                for (int i = 0; i < n; ++i)
                    w[i] = soloBp[ch].process (w[i]);
            }
        }
    }

    // -- output trim --
    {
        auto* l = stereoBuf.getWritePointer (0);
        auto* r = stereoBuf.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            const float g = outputGainSm.getNextValue();
            l[i] *= g; r[i] *= g;
        }
    }

    // -- write back to the host buffer --
    buffer.copyFrom (0, 0, stereoBuf, 0, 0, n);
    if (numCh > 1)
        buffer.copyFrom (1, 0, stereoBuf, 1, 0, n);

    for (int ch = 0; ch < 2; ++ch)
        outMeterDb[ch].store (juce::Decibels::gainToDecibels (
            stereoBuf.getMagnitude (ch, 0, n), -100.0f));
}

//==============================================================================
int Amek9099Processor::getNumPrograms()            { return (int) amek::factoryPresets().size(); }
int Amek9099Processor::getCurrentProgram()         { return currentProgram; }

const juce::String Amek9099Processor::getProgramName (int index)
{
    const auto& presets = amek::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) presets.size())
               ? presets[(size_t) index].name : juce::String();
}

void Amek9099Processor::setCurrentProgram (int index)
{
    const auto& presets = amek::factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    currentProgram = index;
    const auto& preset = presets[(size_t) index];

    // Reset every parameter to default (bypass left alone), then apply overrides,
    // so a preset deterministically defines the patch regardless of prior state.
    for (auto* p : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (ranged->getParameterID() != amek::pid::bypass)
                ranged->setValueNotifyingHost (ranged->getDefaultValue());

    for (const auto& entry : preset.values)
        if (auto* p = apvts.getParameter (entry.first))
            p->setValueNotifyingHost (p->convertTo0to1 (entry.second));
}

//==============================================================================
juce::AudioProcessorEditor* Amek9099Processor::createEditor()
{
    return new Amek9099Editor (*this);
}

void Amek9099Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void Amek9099Processor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    auto tree = juce::ValueTree::fromXml (*xml);
    currentProgram = (int) tree.getProperty ("currentProgram", 0);
    apvts.replaceState (tree);

    // Re-apply every stored value so discrete params land on the exact bin
    // (replaceState only re-syncs params whose snapped value changed).
    std::function<void (const juce::ValueTree&)> reapply = [&] (const juce::ValueTree& node)
    {
        if (node.hasProperty ("id"))
            if (auto* p = apvts.getParameter (node["id"].toString()))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) node["value"]));
        for (auto child : node)
            reapply (child);
    };
    reapply (tree);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Amek9099Processor();
}
