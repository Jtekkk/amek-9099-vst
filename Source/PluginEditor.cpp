#include "PluginEditor.h"

#include "Parameters.h"

namespace amek
{

//==============================================================================
AmekLookAndFeel::AmekLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffd8d8d0));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, juce::Colour (0xffb8b8b0));

    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff202428));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xffd8d8d0));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff14171a));
    setColour (juce::ComboBox::arrowColourId, amber());

    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff202428));
    setColour (juce::PopupMenu::textColourId, juce::Colour (0xffd8d8d0));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, amber());
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xff14171a));
}

void AmekLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float pos, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre (size, size);

    const auto centre  = bounds.getCentre();
    const float radius = size * 0.5f;
    const float angle  = startAngle + pos * (endAngle - startAngle);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff14171a));
    g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    juce::Path active;
    active.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);
    g.setColour (amber());
    g.strokePath (active, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    const float knobR = radius * 0.74f;
    const auto knobArea = juce::Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (centre);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a4046), centre.x, centre.y - knobR,
                                             juce::Colour (0xff1a1d20), centre.x, centre.y + knobR, false));
    g.fillEllipse (knobArea);
    g.setColour (juce::Colour (0xff0e1012));
    g.drawEllipse (knobArea, 1.4f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -knobR + 2.5f, 3.6f, knobR * 0.5f, 1.8f);
    g.setColour (juce::Colour (0xfff2efe6));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
}

void AmekLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();

    juce::Colour base = on ? amber().withBrightness (0.85f) : panel();
    if (down || highlighted) base = base.brighter (0.12f);

    g.setColour (base);
    g.fillRoundedRectangle (r, 3.0f);

    if (on)
    {
        g.setColour (amber().withAlpha (0.5f));
        g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.6f);
    }
    g.setColour (juce::Colour (0xff0e1012));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}

juce::Font AmekLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return juce::Font (juce::jmin (13.0f, (float) buttonHeight * 0.5f), juce::Font::bold);
}

void AmekLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? juce::Colour (0xff14171a) : juce::Colour (0xffc8c8c0));
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, 1);
}

//==============================================================================
LabeledKnob::LabeledKnob (const juce::String& caption)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 14);
    addAndMakeVisible (slider);

    label.setText (caption, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::Font (11.5f, juce::Font::bold));
    addAndMakeVisible (label);
}

void LabeledKnob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    slider.setBounds (r);
}

//==============================================================================
LevelMeter::LevelMeter (std::function<float()> src, juce::String caption)
    : source (std::move (src)), captionText (std::move (caption))
{
    startTimerHz (30);
}

void LevelMeter::timerCallback()
{
    const float v = source ? source() : -100.0f;
    levelDb += (v > levelDb ? 0.6f : 0.18f) * (v - levelDb);
    if (v >= peakDb) { peakDb = v; hold = 30; }
    else if (--hold < 0) peakDb += 0.25f * (v - peakDb);
    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0c0e10));
    g.fillRoundedRectangle (r, 2.0f);

    auto bar = r.reduced (2.0f);
    auto norm = [] (float db) { return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f); };
    const float h = bar.getHeight();

    const float lv = norm (levelDb);
    juce::ColourGradient grad (juce::Colour (0xff3fb56b), bar.getX(), bar.getBottom(),
                               juce::Colour (0xffe23b3b), bar.getX(), bar.getY(), false);
    grad.addColour (0.75, juce::Colour (0xffe8a13a));
    g.setGradientFill (grad);
    g.fillRect (bar.withTop (bar.getBottom() - h * lv));

    g.setColour (AmekLookAndFeel::amber());
    const float py = bar.getBottom() - h * norm (peakDb);
    g.fillRect (juce::Rectangle<float> (bar.getX(), py - 1.0f, bar.getWidth(), 1.5f));

    g.setColour (juce::Colour (0xff8a8a82));
    g.setFont (9.0f);
    g.drawText (captionText, getLocalBounds().removeFromBottom (12), juce::Justification::centred);
}

//==============================================================================
GrMeter::GrMeter (std::function<float()> src, juce::String caption, juce::Colour colour)
    : source (std::move (src)), captionText (std::move (caption)), barColour (colour)
{
    startTimerHz (30);
}

void GrMeter::timerCallback()
{
    const float v = source ? source() : 0.0f;
    grDb += (v > grDb ? 0.6f : 0.16f) * (v - grDb);
    repaint();
}

void GrMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0c0e10));
    g.fillRoundedRectangle (r, 2.0f);

    auto bar = r.reduced (2.0f);
    const float frac = juce::jlimit (0.0f, 1.0f, grDb / 24.0f); // full scale 24 dB GR
    g.setColour (barColour);
    g.fillRect (bar.withWidth (bar.getWidth() * frac));

    g.setColour (juce::Colour (0xffb8b8b0));
    g.setFont (9.0f);
    g.drawText (captionText, getLocalBounds(), juce::Justification::centredLeft);
    g.drawText (juce::String (grDb, 1) + " dB", getLocalBounds().reduced (3, 0),
                juce::Justification::centredRight);
}

//==============================================================================
EqCurve::EqCurve (Amek9099Processor& p) : processor (p)
{
    eq.prepare (processor.getActiveSampleRate() > 0 ? processor.getActiveSampleRate() : 48000.0);
    startTimerHz (24);
}

float EqCurve::freqToX (float hz, juce::Rectangle<float> r)
{
    const float lo = std::log10 (20.0f), hi = std::log10 (20000.0f);
    return r.getX() + r.getWidth() * (std::log10 (juce::jlimit (20.0f, 20000.0f, hz)) - lo) / (hi - lo);
}

float EqCurve::dbToY (float db, juce::Rectangle<float> r)
{
    return r.getCentreY() - (db / 18.0f) * (r.getHeight() * 0.5f);
}

void EqCurve::timerCallback()
{
    using namespace pid;
    auto& a = processor.apvts;
    auto get = [&a] (const char* id) { return a.getRawParameterValue (id)->load(); };

    ConsoleEq::Settings s;
    s.eqIn = get (eqIn) > 0.5f;
    s.hpfOn = get (hpfOn) > 0.5f; s.hpfFreq = get (hpfFreq);
    s.lpfOn = get (lpfOn) > 0.5f; s.lpfFreq = get (lpfFreq);
    s.lfGain = get (lfGain); s.lfFreq = get (lfFreq);
    s.lfGlow = get (lfGlow) > 0.5f; s.lfBell = get (lfBell) > 0.5f;
    s.lmfGain = get (lmfGain); s.lmfFreq = get (lmfFreq); s.lmfQ = get (lmfQ);
    s.lmfNotch = get (lmfNotch) > 0.5f;
    s.hmfGain = get (hmfGain); s.hmfFreq = get (hmfFreq); s.hmfQ = get (hmfQ);
    s.hmfNotch = get (hmfNotch) > 0.5f;
    s.hfGain = get (hfGain); s.hfFreq = get (hfFreq);
    s.hfSheen = get (hfSheen) > 0.5f; s.hfBell = get (hfBell) > 0.5f;

    eq.setSettings (s, Tolerances{});
    repaint();
}

void EqCurve::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (4.0f);
    g.setColour (juce::Colour (0xff0c0e10));
    g.fillRoundedRectangle (r, 4.0f);
    auto plot = r.reduced (6.0f);

    // grid
    g.setColour (juce::Colour (0xff23282c));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = freqToX (f, plot);
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
    }
    for (float db : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
    {
        const float y = dbToY (db, plot);
        g.setColour (db == 0.0f ? juce::Colour (0xff3a4046) : juce::Colour (0xff20252a));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
    }

    auto buildPath = [&] (unsigned mask)
    {
        juce::Path path;
        const int N = (int) plot.getWidth();
        for (int i = 0; i <= N; ++i)
        {
            const float t = (float) i / (float) juce::jmax (1, N);
            const float hz = std::pow (10.0f, std::log10 (20.0f) + t * (std::log10 (20000.0f) - std::log10 (20.0f)));
            const float db = eq.magnitudeDb (hz, mask);
            const float x = plot.getX() + t * plot.getWidth();
            const float y = juce::jlimit (plot.getY(), plot.getBottom(), dbToY (db, plot));
            if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
        }
        return path;
    };

    if (soloBand >= 0)
    {
        g.setColour (AmekLookAndFeel::amber().withAlpha (0.25f));
        g.strokePath (buildPath (~0u), juce::PathStrokeType (1.2f));
        g.setColour (AmekLookAndFeel::amber());
        g.strokePath (buildPath (1u << (unsigned) soloBand), juce::PathStrokeType (2.2f));
    }
    else
    {
        g.setColour (AmekLookAndFeel::amber());
        g.strokePath (buildPath (~0u), juce::PathStrokeType (2.0f));
    }

    g.setColour (juce::Colour (0xff14171a));
    g.drawRoundedRectangle (r, 4.0f, 1.2f);
}

} // namespace amek

//==============================================================================
using amek::AmekLookAndFeel;

Amek9099Editor::Amek9099Editor (Amek9099Processor& p)
    : juce::AudioProcessorEditor (p), processor (p), eqCurve (p)
{
    setLookAndFeel (&lnf);

    namespace pid = amek::pid;

    // -- header --
    titleLabel.setText ("AMEK 9099  ·  TEKK ENGINEERING", juce::dontSendNotification);
    titleLabel.setFont (juce::Font (17.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, AmekLookAndFeel::amber());
    addAndMakeVisible (titleLabel);

    presetLabel.setText ("PRESET", juce::dontSendNotification);
    presetLabel.setFont (juce::Font (10.0f, juce::Font::bold));
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);

    refreshPresetBox();
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id > 0) processor.setCurrentProgram (id - 1);
    };
    addAndMakeVisible (presetBox);

    prevPreset.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        processor.setCurrentProgram ((processor.getCurrentProgram() - 1 + n) % n);
    };
    nextPreset.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        processor.setCurrentProgram ((processor.getCurrentProgram() + 1) % n);
    };
    addAndMakeVisible (prevPreset);
    addAndMakeVisible (nextPreset);

    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter (pid::quality)))
        qualityBox.addItemList (c->choices, 1);
    qualityAt = std::make_unique<ComboBoxAttachment> (processor.apvts, pid::quality, qualityBox);
    addAndMakeVisible (qualityBox);

    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter (pid::gateMode)))
        gateModeBox.addItemList (c->choices, 1);
    gateModeAt = std::make_unique<ComboBoxAttachment> (processor.apvts, pid::gateMode, gateModeBox);
    addAndMakeVisible (gateModeBox);

    // -- knobs --
    kInput  = &addKnob (pid::input,  "INPUT");
    kOutput = &addKnob (pid::output, "OUTPUT");
    kDrive  = &addKnob (pid::drive,  "DRIVE");
    addKnob (pid::tmtChannel, "TMT CH");
    kTmtAmt = &addKnob (pid::tmtAmount, "TMT AMT");

    kHpf = &addKnob (pid::hpfFreq, "HPF");
    kLpf = &addKnob (pid::lpfFreq, "LPF");

    kLfG = &addKnob (pid::lfGain, "LF",   0); kLfF = &addKnob (pid::lfFreq, "FREQ", 0);
    kLmfG = &addKnob (pid::lmfGain, "LMF", 1); kLmfF = &addKnob (pid::lmfFreq, "FREQ", 1); kLmfQ = &addKnob (pid::lmfQ, "Q", 1);
    kHmfG = &addKnob (pid::hmfGain, "HMF", 2); kHmfF = &addKnob (pid::hmfFreq, "FREQ", 2); kHmfQ = &addKnob (pid::hmfQ, "Q", 2);
    kHfG = &addKnob (pid::hfGain, "HF",   3); kHfF = &addKnob (pid::hfFreq, "FREQ", 3);

    kGateThr = &addKnob (pid::gateThreshold, "THRESH"); kGateRange = &addKnob (pid::gateRange, "RANGE");
    kGateAtk = &addKnob (pid::gateAttack, "ATTACK");    kGateRel = &addKnob (pid::gateRelease, "RELEASE");
    kGateHpf = &addKnob (pid::gateHpf, "SC HPF");

    kCompThr = &addKnob (pid::compThreshold, "THRESH"); kCompRatio = &addKnob (pid::compRatio, "RATIO");
    kCompAtk = &addKnob (pid::compAttack, "ATTACK");    kCompRel = &addKnob (pid::compRelease, "RELEASE");
    kCompMk = &addKnob (pid::compMakeup, "MAKEUP");     kCompKnee = &addKnob (pid::compKnee, "KNEE");
    kCompHpf = &addKnob (pid::compHpf, "SC HPF");

    kLimThr = &addKnob (pid::limThreshold, "CEILING");  kLimRel = &addKnob (pid::limRelease, "RELEASE");

    kMono = &addKnob (pid::monoMaker, "MONO <"); kWidth = &addKnob (pid::stereoWidth, "WIDTH");

    // -- buttons --
    bBypass    = &addButton (pid::bypass, "BYPASS");
    bPhase     = &addButton (pid::phaseInvert, "ø");
    bTmtStereo = &addButton (pid::tmtStereo, "TMT ST");
    bHpfOn     = &addButton (pid::hpfOn, "HPF");
    bLpfOn     = &addButton (pid::lpfOn, "LPF");
    bEqIn      = &addButton (pid::eqIn, "EQ IN");
    bLfGlow    = &addButton (pid::lfGlow, "GLOW");
    bLfBell    = &addButton (pid::lfBell, "BELL");
    bLmfNotch  = &addButton (pid::lmfNotch, "NOTCH");
    bHmfNotch  = &addButton (pid::hmfNotch, "NOTCH");
    bHfSheen   = &addButton (pid::hfSheen, "SHEEN");
    bHfBell    = &addButton (pid::hfBell, "BELL");
    bDynIn     = &addButton (pid::dynIn, "DYN IN");
    bScEq      = &addButton (pid::dynScFromEq, "SC=EQ");
    bGateOn    = &addButton (pid::gateOn, "GATE");
    bGateListen = &addButton (pid::gateListen, "KEY LSN");
    bCompOn    = &addButton (pid::compOn, "COMP");
    bCompAuto  = &addButton (pid::compAuto, "AUTO");
    bCompAmb   = &addButton (pid::compAmbience, "AMBNCE");
    bLimOn     = &addButton (pid::limOn, "LIMIT");
    bLimClip   = &addButton (pid::limClip, "CLIP");
    bAutoListen = &addButton (pid::autoListen, "A.LISTEN");

    // -- meters --
    inMeterL  = std::make_unique<amek::LevelMeter> ([this] { return processor.getInputLevelDb (0); }, "IN L");
    inMeterR  = std::make_unique<amek::LevelMeter> ([this] { return processor.getInputLevelDb (1); }, "IN R");
    outMeterL = std::make_unique<amek::LevelMeter> ([this] { return processor.getOutputLevelDb (0); }, "OUT L");
    outMeterR = std::make_unique<amek::LevelMeter> ([this] { return processor.getOutputLevelDb (1); }, "OUT R");
    for (auto* m : { inMeterL.get(), inMeterR.get(), outMeterL.get(), outMeterR.get() })
        addAndMakeVisible (m);

    gateMeter = std::make_unique<amek::GrMeter> ([this] { return processor.getGateReductionDb(); }, "GATE", juce::Colour (0xff6fa8dc));
    compMeter = std::make_unique<amek::GrMeter> ([this] { return processor.getCompReductionDb(); }, "COMP", AmekLookAndFeel::amber());
    limMeter  = std::make_unique<amek::GrMeter> ([this] { return processor.getLimReductionDb(); }, "LIMIT", juce::Colour (0xffe23b3b));
    for (auto* m : { gateMeter.get(), compMeter.get(), limMeter.get() })
        addAndMakeVisible (m);

    addAndMakeVisible (eqCurve);

    startTimerHz (8);
    setResizable (false, false);
    setSize (1180, 700);
}

Amek9099Editor::~Amek9099Editor()
{
    setLookAndFeel (nullptr);
}

amek::LabeledKnob& Amek9099Editor::addKnob (const char* paramId, const juce::String& caption, int autoListenBand)
{
    auto knob = std::make_unique<amek::LabeledKnob> (caption);
    knobAtts.push_back (std::make_unique<SliderAttachment> (processor.apvts, paramId, knob->slider));

    if (autoListenBand >= 0)
    {
        auto* kp = knob.get();
        kp->slider.onDragStart = [this, autoListenBand]
        {
            processor.setListenBand (autoListenBand);
            eqCurve.setSoloBand (autoListenBand);
        };
        kp->slider.onDragEnd = [this]
        {
            processor.setListenBand (-1);
            eqCurve.setSoloBand (-1);
        };
    }

    addAndMakeVisible (knob.get());
    auto& ref = *knob;
    knobs.push_back (std::move (knob));
    return ref;
}

amek::ConsoleButton& Amek9099Editor::addButton (const char* paramId, const juce::String& text)
{
    auto btn = std::make_unique<amek::ConsoleButton> (text);
    buttonAtts.push_back (std::make_unique<ButtonAttachment> (processor.apvts, paramId, *btn));
    addAndMakeVisible (btn.get());
    auto& ref = *btn;
    buttons.push_back (std::move (btn));
    return ref;
}

void Amek9099Editor::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
}

void Amek9099Editor::timerCallback()
{
    const int id = processor.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != id)
        presetBox.setSelectedId (id, juce::dontSendNotification);
}

//==============================================================================
namespace
{
void sectionFrame (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
{
    auto rf = r.toFloat();
    g.setColour (AmekLookAndFeel::panel());
    g.fillRoundedRectangle (rf, 5.0f);
    g.setColour (juce::Colour (0xff14171a));
    g.drawRoundedRectangle (rf.reduced (0.5f), 5.0f, 1.2f);

    g.setColour (AmekLookAndFeel::amber());
    g.setFont (juce::Font (10.5f, juce::Font::bold));
    g.drawText (title, r.removeFromTop (16).reduced (8, 2), juce::Justification::centredLeft);
}

// lay knobs left-to-right across a strip
void layoutRow (juce::Rectangle<int> r, std::initializer_list<juce::Component*> comps)
{
    if (comps.size() == 0) return;
    const int w = r.getWidth() / (int) comps.size();
    for (auto* c : comps) { c->setBounds (r.removeFromLeft (w).reduced (2)); }
}
} // namespace

void Amek9099Editor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a1d20));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff202428), 0, 0,
                                             juce::Colour (0xff15181b), 0, (float) getHeight(), false));
    g.fillRect (getLocalBounds());

    // section frames are drawn against the rectangles computed in resized()
    sectionFrame (g, rGlobal, "INPUT / TMT");
    sectionFrame (g, rFilters, "FILTERS");
    sectionFrame (g, rEq, "EQUALISER");
    sectionFrame (g, rGate, "EXPANDER / GATE");
    sectionFrame (g, rComp, "COMPRESSOR");
    sectionFrame (g, rLim, "LIMITER");
    sectionFrame (g, rOut, "OUTPUT");
    sectionFrame (g, rMeters, "METERS");
}

void Amek9099Editor::resized()
{
    auto area = getLocalBounds().reduced (8);

    // -- header --
    auto header = area.removeFromTop (40);
    titleLabel.setBounds (header.removeFromLeft (320));
    qualityBox.setBounds (header.removeFromRight (190).reduced (2, 6));
    nextPreset.setBounds (header.removeFromRight (28).reduced (2, 6));
    presetBox.setBounds (header.removeFromRight (200).reduced (2, 6));
    prevPreset.setBounds (header.removeFromRight (28).reduced (2, 6));
    presetLabel.setBounds (header.removeFromRight (70).reduced (2, 6));

    area.removeFromTop (6);

    // -- right meter rail --
    rMeters = area.removeFromRight (118);
    {
        auto m = rMeters.reduced (8); m.removeFromTop (12);
        auto top = m.removeFromTop (m.getHeight() / 2).reduced (0, 4);
        inMeterL->setBounds (top.removeFromLeft (top.getWidth() / 2).reduced (4));
        inMeterR->setBounds (top.reduced (4));
        auto bot = m.reduced (0, 4);
        outMeterL->setBounds (bot.removeFromLeft (bot.getWidth() / 2).reduced (4));
        outMeterR->setBounds (bot.reduced (4));
    }

    area.removeFromRight (6);

    // -- left rail: INPUT/TMT then FILTERS --
    auto left = area.removeFromLeft (210);
    rGlobal = left.removeFromTop (250);
    {
        auto c = rGlobal.reduced (8); c.removeFromTop (12);
        auto row1 = c.removeFromTop (84);
        layoutRow (row1, { kInput, kOutput });
        auto row2 = c.removeFromTop (84);
        layoutRow (row2, { kDrive, kTmtAmt });
        auto row3 = c.removeFromTop (28);
        layoutRow (row3, { bBypass, bPhase, bTmtStereo });
        // TMT channel knob sits in remaining space (find it: it's the 4th knob added)
        if (knobs.size() > 3) knobs[3]->setBounds (c.removeFromTop (60).reduced (2));
    }

    left.removeFromTop (6);
    rFilters = left;
    {
        auto c = rFilters.reduced (8); c.removeFromTop (12);
        layoutRow (c.removeFromTop (88), { kHpf, kLpf });
        layoutRow (c.removeFromTop (26), { bHpfOn, bLpfOn });
    }

    area.removeFromLeft (6);

    // -- centre column: EQ on top, dynamics + output below --
    rEq = area.removeFromTop (262);
    {
        auto c = rEq.reduced (8); c.removeFromTop (12);
        eqCurve.setBounds (c.removeFromTop (118));
        c.removeFromTop (4);
        auto btnRow = c.removeFromTop (24);
        layoutRow (btnRow, { bEqIn, bLfGlow, bLfBell, bLmfNotch, bHmfNotch, bHfSheen, bHfBell });
        auto knobRow = c;
        layoutRow (knobRow, { kLfG, kLfF, kLmfG, kLmfF, kLmfQ, kHmfG, kHmfF, kHmfQ, kHfG, kHfF });
    }

    area.removeFromTop (6);

    // -- dynamics row: gate | comp | limiter | output --
    auto dyn = area;
    rGate = dyn.removeFromLeft (300);
    {
        auto c = rGate.reduced (8); c.removeFromTop (12);
        auto btnRow = c.removeFromTop (24);
        gateModeBox.setBounds (btnRow.removeFromLeft (110).reduced (2));
        layoutRow (btnRow, { bGateOn, bGateListen });
        gateMeter->setBounds (c.removeFromTop (16).reduced (2, 0));
        c.removeFromTop (4);
        layoutRow (c, { kGateThr, kGateRange, kGateAtk, kGateRel, kGateHpf });
    }
    dyn.removeFromLeft (6);

    rComp = dyn.removeFromLeft (430);
    {
        auto c = rComp.reduced (8); c.removeFromTop (12);
        auto btnRow = c.removeFromTop (24);
        layoutRow (btnRow, { bCompOn, bCompAuto, bCompAmb, bScEq, bDynIn });
        compMeter->setBounds (c.removeFromTop (16).reduced (2, 0));
        c.removeFromTop (4);
        layoutRow (c, { kCompThr, kCompRatio, kCompAtk, kCompRel, kCompMk, kCompKnee, kCompHpf });
    }
    dyn.removeFromLeft (6);

    rLim = dyn.removeFromLeft (190);
    {
        auto c = rLim.reduced (8); c.removeFromTop (12);
        auto btnRow = c.removeFromTop (24);
        layoutRow (btnRow, { bLimOn, bLimClip });
        limMeter->setBounds (c.removeFromTop (16).reduced (2, 0));
        c.removeFromTop (4);
        layoutRow (c, { kLimThr, kLimRel });
    }
    dyn.removeFromLeft (6);

    rOut = dyn;
    {
        auto c = rOut.reduced (8); c.removeFromTop (12);
        auto btnRow = c.removeFromTop (24);
        layoutRow (btnRow, { bAutoListen });
        layoutRow (c, { kMono, kWidth });
    }
}
