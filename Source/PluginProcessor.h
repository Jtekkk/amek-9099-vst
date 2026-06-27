#pragma once

#include <atomic>

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "Build.h"
#include "DSP/Biquad.h"
#include "DSP/ConsoleStrip.h"

class Amek9099Processor : public juce::AudioProcessor,
                          private juce::AsyncUpdater
{
public:
    Amek9099Processor();

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return AMEK_PLUGIN_NAME; }

    bool acceptsMidi() const override   { return false; }
    bool producesMidi() const override  { return false; }
    bool isMidiEffect() const override  { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    //==========================================================================
    // Editor meter feeds (lock-free, per-block).
    float getInputLevelDb  (int ch) const noexcept { return inMeterDb[ch & 1].load(); }
    float getOutputLevelDb (int ch) const noexcept { return outMeterDb[ch & 1].load(); }
    float getGateReductionDb() const noexcept  { return gateGrDb.load(); }
    float getCompReductionDb() const noexcept  { return compGrDb.load(); }
    float getLimReductionDb()  const noexcept  { return limGrDb.load(); }

    // Auto Listen: the editor sets the band being touched (-1 = none) so the
    // engine can solo it; the centre frequency comes from the live parameters.
    void setListenBand (int band) noexcept { listenBand.store (band); }

    double getActiveSampleRate() const noexcept { return baseSampleRate; }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void applyQualityMode (int qualityIndex, bool reportLatencyNow);
    void handleAsyncUpdate() override;
    amek::ConsoleStrip::Params gatherParams() const;

    //==========================================================================
    amek::ConsoleStrip strip;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversamplerIIR, oversamplerFIR;

    juce::AudioBuffer<float> stereoBuf; // 2-channel work buffer (mono is duplicated)
    juce::AudioBuffer<float> dryBuffer; // latency-aligned dry for true bypass
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay;

    juce::SmoothedValue<float> inputGainSm, outputGainSm;

    // Auto Listen solo bandpass (stereo)
    amek::Biquad soloBp[2];
    std::atomic<int> listenBand { -1 };

    static int clampCh (int ch) noexcept { return ch < 0 ? 0 : (ch > 1 ? 1 : ch); }

    std::atomic<float> inMeterDb[2]  { -100.0f, -100.0f };
    std::atomic<float> outMeterDb[2] { -100.0f, -100.0f };
    std::atomic<float> gateGrDb { 0.0f }, compGrDb { 0.0f }, limGrDb { 0.0f };

    int currentProgram = 0;

    double baseSampleRate = 44100.0;
    int    maxBlockSize   = 512;
    int    activeQuality  = -1;
    int    latencySamples = 0;
    std::atomic<int> pendingLatency { 0 };

    // cached raw parameter pointers
    std::atomic<float>* pInput {};
    std::atomic<float>* pOutput {};
    std::atomic<float>* pPhase {};
    std::atomic<float>* pDrive {};
    std::atomic<float>* pQuality {};
    std::atomic<float>* pTmtChannel {};
    std::atomic<float>* pTmtStereo {};
    std::atomic<float>* pTmtAmount {};

    std::atomic<float>* pHpfFreq {};
    std::atomic<float>* pHpfOn {};
    std::atomic<float>* pLpfFreq {};
    std::atomic<float>* pLpfOn {};

    std::atomic<float>* pEqIn {};
    std::atomic<float>* pLfGain {};  std::atomic<float>* pLfFreq {};
    std::atomic<float>* pLfGlow {};  std::atomic<float>* pLfBell {};
    std::atomic<float>* pLmfGain {}; std::atomic<float>* pLmfFreq {}; std::atomic<float>* pLmfQ {};
    std::atomic<float>* pLmfNotch {};
    std::atomic<float>* pHmfGain {}; std::atomic<float>* pHmfFreq {}; std::atomic<float>* pHmfQ {};
    std::atomic<float>* pHmfNotch {};
    std::atomic<float>* pHfGain {};  std::atomic<float>* pHfFreq {};
    std::atomic<float>* pHfSheen {}; std::atomic<float>* pHfBell {};

    std::atomic<float>* pDynIn {};
    std::atomic<float>* pDynScEq {};
    std::atomic<float>* pGateOn {};  std::atomic<float>* pGateMode {};
    std::atomic<float>* pGateThr {}; std::atomic<float>* pGateRange {};
    std::atomic<float>* pGateAtk {}; std::atomic<float>* pGateRel {};
    std::atomic<float>* pGateHpf {}; std::atomic<float>* pGateListen {};
    std::atomic<float>* pCompOn {};  std::atomic<float>* pCompThr {};
    std::atomic<float>* pCompRatio {}; std::atomic<float>* pCompAtk {};
    std::atomic<float>* pCompRel {}; std::atomic<float>* pCompMk {};
    std::atomic<float>* pCompKnee {}; std::atomic<float>* pCompAuto {};
    std::atomic<float>* pCompAmb {}; std::atomic<float>* pCompHpf {};
    std::atomic<float>* pLimOn {};   std::atomic<float>* pLimThr {};
    std::atomic<float>* pLimRel {};  std::atomic<float>* pLimClip {};

    std::atomic<float>* pMonoMaker {};
    std::atomic<float>* pWidth {};
    std::atomic<float>* pAutoListen {};

    juce::AudioParameterBool* bypassParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Amek9099Processor)
};
