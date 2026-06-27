#pragma once

#include <functional>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "DSP/ConsoleEq.h"

namespace amek
{

//==============================================================================
// Brushed-graphite console look: dark knurled knobs with an amber pointer and a
// value arc, square illuminated section buttons, recessed panels.
class AmekLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AmekLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float pos, float startAngle, float endAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;

    static juce::Colour amber()    { return juce::Colour (0xffe8a13a); }
    static juce::Colour panel()    { return juce::Colour (0xff262a2e); }
    static juce::Colour panelLit() { return juce::Colour (0xff3a4046); }
};

//==============================================================================
// A rotary knob with a caption above and a value box below.
class LabeledKnob : public juce::Component
{
public:
    LabeledKnob (const juce::String& caption);
    void resized() override;

    juce::Slider slider;
    juce::Label  label;
};

// A momentary/toggle section button that lights up when engaged.
class ConsoleButton : public juce::TextButton
{
public:
    explicit ConsoleButton (const juce::String& t) : juce::TextButton (t)
    {
        setClickingTogglesState (true);
    }
};

//==============================================================================
// Vertical peak meter (dBFS) with peak hold; used for input and output.
class LevelMeter : public juce::Component, private juce::Timer
{
public:
    LevelMeter (std::function<float()> src, juce::String caption);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    std::function<float()> source;
    juce::String captionText;
    float levelDb = -100.0f, peakDb = -100.0f;
    int   hold = 0;
};

// Horizontal gain-reduction meter (grows left from 0); for gate/comp/limiter.
class GrMeter : public juce::Component, private juce::Timer
{
public:
    GrMeter (std::function<float()> src, juce::String caption, juce::Colour colour);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override;
    std::function<float()> source;
    juce::String captionText;
    juce::Colour barColour;
    float grDb = 0.0f;
};

//==============================================================================
// Live EQ response plot built from the live parameters (no audio coupling).
class EqCurve : public juce::Component, private juce::Timer
{
public:
    explicit EqCurve (Amek9099Processor&);
    void paint (juce::Graphics&) override;

    // band 0..3 to solo on the plot (Auto Listen), -1 = full curve
    void setSoloBand (int b) { soloBand = b; }

private:
    void timerCallback() override;
    static float freqToX (float hz, juce::Rectangle<float>);
    static float dbToY (float db, juce::Rectangle<float>);

    Amek9099Processor& processor;
    ConsoleEq eq;
    int soloBand = -1;
};

} // namespace amek

//==============================================================================
class Amek9099Editor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit Amek9099Editor (Amek9099Processor&);
    ~Amek9099Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void timerCallback() override;
    void refreshPresetBox();

    // factory helpers: build + attach a control and return it
    amek::LabeledKnob&   addKnob (const char* paramId, const juce::String& caption, int autoListenBand = -1);
    amek::ConsoleButton& addButton (const char* paramId, const juce::String& text);

    Amek9099Processor& processor;
    amek::AmekLookAndFeel lnf;

    // header
    juce::Label    titleLabel, presetLabel;
    juce::ComboBox presetBox, qualityBox, gateModeBox;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    std::unique_ptr<ComboBoxAttachment> qualityAt, gateModeAt;

    // knobs / buttons (owned)
    std::vector<std::unique_ptr<amek::LabeledKnob>>   knobs;
    std::vector<std::unique_ptr<amek::ConsoleButton>> buttons;
    std::vector<std::unique_ptr<SliderAttachment>>    knobAtts;
    std::vector<std::unique_ptr<ButtonAttachment>>    buttonAtts;

    // named references for layout (point into the vectors above)
    amek::LabeledKnob *kInput {}, *kOutput {}, *kDrive {}, *kTmtAmt {};
    amek::LabeledKnob *kHpf {}, *kLpf {};
    amek::LabeledKnob *kLfG {}, *kLfF {}, *kLmfG {}, *kLmfF {}, *kLmfQ {},
                      *kHmfG {}, *kHmfF {}, *kHmfQ {}, *kHfG {}, *kHfF {};
    amek::LabeledKnob *kGateThr {}, *kGateRange {}, *kGateAtk {}, *kGateRel {}, *kGateHpf {};
    amek::LabeledKnob *kCompThr {}, *kCompRatio {}, *kCompAtk {}, *kCompRel {}, *kCompMk {}, *kCompKnee {}, *kCompHpf {};
    amek::LabeledKnob *kLimThr {}, *kLimRel {};
    amek::LabeledKnob *kMono {}, *kWidth {};

    amek::ConsoleButton *bBypass {}, *bPhase {}, *bTmtStereo {};
    amek::ConsoleButton *bHpfOn {}, *bLpfOn {}, *bEqIn {};
    amek::ConsoleButton *bLfGlow {}, *bLfBell {}, *bLmfNotch {}, *bHmfNotch {}, *bHfSheen {}, *bHfBell {};
    amek::ConsoleButton *bDynIn {}, *bScEq {}, *bGateOn {}, *bGateListen {},
                        *bCompOn {}, *bCompAuto {}, *bCompAmb {}, *bLimOn {}, *bLimClip {}, *bAutoListen {};

    // meters / displays
    std::unique_ptr<amek::LevelMeter> inMeterL, inMeterR, outMeterL, outMeterR;
    std::unique_ptr<amek::GrMeter>    gateMeter, compMeter, limMeter;
    amek::EqCurve eqCurve;

    // section rectangles, computed in resized() and framed in paint()
    juce::Rectangle<int> rGlobal, rFilters, rEq, rGate, rComp, rLim, rOut, rMeters;

    juce::TooltipWindow tooltips { this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Amek9099Editor)
};
