#include "PluginEditor.h"

namespace
{
juce::String noteName (int midi)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int pc = ((midi % 12) + 12) % 12;
    return juce::String (names[pc]) + juce::String (midi / 12 - 1);
}

constexpr int kEditorWidth = 540;
constexpr int kEditorHeight = 360;
}

//==============================================================================
// PurpleLookAndFeel
//==============================================================================
PurpleLookAndFeel::PurpleLookAndFeel()
{
    using namespace theme;

    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1d0d35));
    setColour (juce::ComboBox::outlineColourId, violet.withAlpha (0.55f));
    setColour (juce::ComboBox::arrowColourId, violetHi);

    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1a0b30));
    setColour (juce::PopupMenu::textColourId, juce::Colours::white.withAlpha (0.9f));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, violet);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);

    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.92f));
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, violet.withAlpha (0.5f));

    setColour (juce::TextEditor::textColourId, juce::Colours::white);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff1d0d35));
    setColour (juce::CaretComponent::caretColourId, violetHi);
}

void PurpleLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                          float startAngle, float endAngle, juce::Slider&)
{
    using namespace theme;

    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    const float radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float arcR = radius - 3.0f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    juce::Path track;
    track.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff2d1b4e));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, angle, true);

    for (int i = 4; i >= 1; --i)
    {
        g.setColour (violet.withAlpha (0.07f * (float) (5 - i)));
        g.strokePath (value, juce::PathStrokeType (4.0f + (float) i * 3.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }
    g.setColour (violetHi);
    g.strokePath (value, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kr = radius * 0.62f;
    juce::ColourGradient body (juce::Colour (0xff4a2a7a), cx, cy - kr, juce::Colour (0xff1a0b30), cx, cy + kr, false);
    g.setGradientFill (body);
    g.fillEllipse (cx - kr, cy - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (violet.withAlpha (0.6f));
    g.drawEllipse (cx - kr, cy - kr, kr * 2.0f, kr * 2.0f, 1.2f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -kr + 3.0f, 3.6f, kr * 0.5f, 1.8f);
    g.setColour (juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

void PurpleLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int, int, int, int, juce::ComboBox& box)
{
    using namespace theme;

    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    g.setColour (juce::Colour (isButtonDown ? 0xff2a1450 : 0xff1d0d35));
    g.fillRoundedRectangle (r, 6.0f);

    if (box.isMouseOver (true) || box.hasKeyboardFocus (false))
    {
        g.setColour (violet.withAlpha (0.18f));
        g.drawRoundedRectangle (r.expanded (1.5f), 7.0f, 2.5f);
    }

    g.setColour (violet.withAlpha (box.isMouseOver (true) ? 0.95f : 0.6f));
    g.drawRoundedRectangle (r, 6.0f, 1.2f);

    juce::Path arrow;
    const float ax = (float) width - 14.0f;
    const float ay = (float) height * 0.5f;
    arrow.startNewSubPath (ax - 4.0f, ay - 2.0f);
    arrow.lineTo (ax, ay + 2.5f);
    arrow.lineTo (ax + 4.0f, ay - 2.0f);
    g.setColour (violetHi);
    g.strokePath (arrow, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font PurpleLookAndFeel::getComboBoxFont (juce::ComboBox&) { return theme::font (13.0f); }
juce::Font PurpleLookAndFeel::getPopupMenuFont() { return theme::font (13.5f); }
juce::Font PurpleLookAndFeel::getLabelFont (juce::Label&) { return theme::font (13.0f); }

//==============================================================================
// WelcomeButton
//==============================================================================
WelcomeButton::WelcomeButton()
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    startTimerHz (60);
}

void WelcomeButton::timerCallback()
{
    if (! isShowing())
        return;

    const float target = isMouseOver() ? 1.0f : 0.0f;   // hover state drives the animation
    const float next = hover + (target - hover) * 0.22f;

    if (std::abs (next - hover) > 0.001f || std::abs (target - next) > 0.002f)
    {
        hover = std::abs (target - next) < 0.004f ? target : next;
        repaint();
    }
}

void WelcomeButton::paint (juce::Graphics& g)
{
    using namespace theme;

    const auto b = getLocalBounds().toFloat().reduced (22.0f);
    const float h = hover;

    // crimson glow on hover
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (crimsonHi.withAlpha (0.035f * h * (float) (7 - i)));
        g.fillRoundedRectangle (b.expanded ((float) i * 2.6f), 18.0f + (float) i * 2.6f);
    }

    juce::ColourGradient grad (redDark.brighter (0.15f).interpolatedWith (crimson, 0.55f * h), b.getTopLeft(),
                               redDeep.interpolatedWith (crimson.darker (0.4f), 0.5f * h), b.getBottomRight(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (b, 18.0f);

    g.setColour (crimsonHi.withAlpha (0.45f + 0.55f * h));
    g.drawRoundedRectangle (b, 18.0f, 1.4f + 1.2f * h);

    // text cross-fade: Welcome -> Proceed
    g.setFont (font (28.0f, juce::Font::bold));
    g.setColour (juce::Colours::white.withAlpha (1.0f - h));
    g.drawText ("Welcome", b.toNearestInt(), juce::Justification::centred, false);

    if (h > 0.0f)
    {
        const auto tb = b.toNearestInt();
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (crimsonHi.withAlpha (0.10f * h));
            g.drawText ("Proceed", tb.expanded (i, i), juce::Justification::centred, false);
        }
        g.setColour (juce::Colours::white.withAlpha (h));
        g.drawText ("Proceed", tb, juce::Justification::centred, false);
    }
}

void WelcomeButton::mouseUp (const juce::MouseEvent& e)
{
    if (getLocalBounds().reduced (22).contains (e.getPosition()) && onClick != nullptr)
        onClick();
}

//==============================================================================
// WelcomeOverlay
//==============================================================================
WelcomeOverlay::WelcomeOverlay()
{
    setOpaque (true);
    addAndMakeVisible (button);
    button.onClick = [this]
    {
        if (onProceed != nullptr)
            onProceed();
        fadeOut();
    };
}

void WelcomeOverlay::resized()
{
    button.setBounds (juce::Rectangle<int> (260, 100).withCentre ({ getWidth() / 2, getHeight() / 2 + 18 }));
}

void WelcomeOverlay::paint (juce::Graphics& g)
{
    using namespace theme;

    const auto r = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (redDark, r.getCentreX(), r.getCentreY(), redDeep, 0.0f, 0.0f, true));
    g.fillRect (r);

    // soft crimson glow behind the card
    juce::ColourGradient glow (crimson.withAlpha (0.28f), r.getCentreX(), r.getCentreY() + 18.0f,
                               crimson.withAlpha (0.0f), r.getCentreX(), r.getCentreY() - 160.0f, true);
    g.setGradientFill (glow);
    g.fillRect (r);

    g.setColour (crimsonHi);
    g.setFont (font (13.0f, juce::Font::bold));
    g.drawText ("P I T C H   C O R R E C T I O N", getLocalBounds().withTrimmedTop (44).withHeight (20),
                juce::Justification::centred, false);

    g.setColour (juce::Colours::white);
    g.setFont (font (36.0f, juce::Font::bold));
    g.drawText ("KKARRI TUNE", getLocalBounds().withTrimmedTop (62).withHeight (46), juce::Justification::centred, false);

    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.setFont (font (11.5f));
    g.drawText ("zero look-ahead  -  time-domain  -  live tracking",
                getLocalBounds().withTrimmedTop (getHeight() - 38).withHeight (20), juce::Justification::centred, false);
}

void WelcomeOverlay::fadeOut()
{
    if (fading)
        return;
    fading = true;
    setInterceptsMouseClicks (false, false);
    startTimerHz (60);
}

void WelcomeOverlay::timerCallback()
{
    fade -= 0.09f;
    if (fade <= 0.0f)
    {
        stopTimer();
        setAlpha (1.0f);
        setVisible (false);
        return;
    }
    setAlpha (fade);
}

//==============================================================================
// PluginEditor
//==============================================================================
PluginEditor::PluginEditor (PluginProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (kEditorWidth, kEditorHeight);
    setResizable (false, false);

    // --- Combo boxes -------------------------------------------------------
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("micPreset")))
        presetBox.addItemList (choice->choices, 1);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("key")))
        keyBox.addItemList (choice->choices, 1);
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (processor.apvts.getParameter ("scale")))
        scaleBox.addItemList (choice->choices, 1);

    addAndMakeVisible (presetBox);
    addAndMakeVisible (keyBox);
    addAndMakeVisible (scaleBox);

    presetAttach = std::make_unique<ComboAttachment> (processor.apvts, "micPreset", presetBox);
    keyAttach    = std::make_unique<ComboAttachment> (processor.apvts, "key", keyBox);
    scaleAttach  = std::make_unique<ComboAttachment> (processor.apvts, "scale", scaleBox);

    lastPresetSelection = presetBox.getSelectedItemIndex();

    // Choosing a preset writes its Gate / Retune / Humanize defaults (the pre-filter follows automatically)
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedItemIndex();
        if (idx >= 0 && idx != lastPresetSelection)
        {
            lastPresetSelection = idx;
            processor.applyMicPreset (idx);
        }
    };

    // --- Rotary sliders ----------------------------------------------------
    auto setupKnob = [this] (juce::Slider& s, const juce::String& suffix, int decimals)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
        s.setTextValueSuffix (suffix);
        s.setNumDecimalPlacesToDisplay (decimals);
        s.setDoubleClickReturnValue (true, s.getValue());
        addAndMakeVisible (s);
    };

    setupKnob (retuneSlider, " ms", 1);
    setupKnob (humanizeSlider, " %", 0);
    setupKnob (gateSlider, " dB", 1);
    setupKnob (mixSlider, " %", 0);

    retuneAttach   = std::make_unique<SliderAttachment> (processor.apvts, "retune", retuneSlider);
    humanizeAttach = std::make_unique<SliderAttachment> (processor.apvts, "humanize", humanizeSlider);
    gateAttach     = std::make_unique<SliderAttachment> (processor.apvts, "gate", gateSlider);
    mixAttach      = std::make_unique<SliderAttachment> (processor.apvts, "mix", mixSlider);

    // Welcome overlay sits on top of everything
    setMainViewVisible (false);
    addAndMakeVisible (overlay);
    overlay.onProceed = [this] { setMainViewVisible (true); };

    startTimerHz (30);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PluginEditor::setMainViewVisible (bool shouldBeVisible)
{
    for (juce::Component* c : { (juce::Component*) &presetBox, (juce::Component*) &keyBox, (juce::Component*) &scaleBox,
                                (juce::Component*) &retuneSlider, (juce::Component*) &humanizeSlider,
                                (juce::Component*) &gateSlider, (juce::Component*) &mixSlider })
        c->setVisible (shouldBeVisible);
}

void PluginEditor::resized()
{
    overlay.setBounds (getLocalBounds());

    presetBox.setBounds (14, 24, 196, 26);
    keyBox.setBounds (218, 24, 64, 26);
    scaleBox.setBounds (290, 24, 120, 26);

    const int knobW = 128, knobH = 148, knobY = 190;
    const int gap = (kEditorWidth - 4 * knobW) / 5;
    juce::Slider* knobs[] = { &retuneSlider, &humanizeSlider, &gateSlider, &mixSlider };
    for (int i = 0; i < 4; ++i)
        knobs[i]->setBounds (gap + i * (knobW + gap), knobY, knobW, knobH);
}

void PluginEditor::timerCallback()
{
    if (! overlay.isVisible() || overlay.getAlpha() < 1.0f)
        repaint (14, 64, kEditorWidth - 28, 96);
}

void PluginEditor::paint (juce::Graphics& g)
{
    using namespace theme;

    const auto r = getLocalBounds().toFloat();

    // violet gradient background
    g.setGradientFill (juce::ColourGradient (purpleDark, 0.0f, 0.0f, purpleDeep, r.getRight(), r.getBottom(), false));
    g.fillRect (r);
    g.setGradientFill (juce::ColourGradient (violet.withAlpha (0.20f), r.getCentreX(), 120.0f,
                                             violet.withAlpha (0.0f), r.getCentreX(), 330.0f, true));
    g.fillRect (r);

    // top bar
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillRect (0.0f, 0.0f, r.getWidth(), 58.0f);
    g.setColour (violet.withAlpha (0.45f));
    g.fillRect (0.0f, 58.0f, r.getWidth(), 1.0f);

    g.setColour (textDim);
    g.setFont (font (10.0f, juce::Font::bold));
    g.drawText ("MIC PRESET", 16, 8, 120, 14, juce::Justification::left, false);
    g.drawText ("KEY", 220, 8, 60, 14, juce::Justification::left, false);
    g.drawText ("SCALE", 292, 8, 100, 14, juce::Justification::left, false);

    // credit, top-right
    g.setColour (juce::Colours::white.withAlpha (0.38f));
    g.setFont (font (11.0f));
    g.drawText ("made by @kkarri", getWidth() - 150, 8, 136, 16, juce::Justification::right, false);

    // --- live indicator panel ---------------------------------------------
    const auto panel = juce::Rectangle<float> (14.0f, 68.0f, (float) kEditorWidth - 28.0f, 90.0f);
    g.setColour (juce::Colour (0xff0b0414).withAlpha (0.62f));
    g.fillRoundedRectangle (panel, 10.0f);
    g.setColour (violet.withAlpha (0.4f));
    g.drawRoundedRectangle (panel, 10.0f, 1.2f);

    const float det = processor.getDetectedMidi();
    const float tgt = processor.getTargetMidi();
    const bool active = det >= 0.0f && tgt >= 0.0f;

    juce::String detText = "--", centsText = " ", tgtText = "--";
    if (active)
    {
        const int detNote = (int) std::lround (det);
        const int cents = (int) std::lround ((det - (float) detNote) * 100.0f);
        detText = noteName (detNote);
        centsText = juce::String (cents > 0 ? "+" : "") + juce::String (cents) + " cents";
        tgtText = noteName ((int) std::lround (tgt));
    }

    const float leftX = panel.getX() + 20.0f;
    const float colW = 170.0f;
    const float rightX = panel.getRight() - 20.0f - colW;

    g.setColour (textDim);
    g.setFont (font (10.0f, juce::Font::bold));
    g.drawText ("DETECTED", juce::Rectangle<float> (leftX, panel.getY() + 8.0f, colW, 14.0f), juce::Justification::centred, false);
    g.drawText ("TARGET", juce::Rectangle<float> (rightX, panel.getY() + 8.0f, colW, 14.0f), juce::Justification::centred, false);

    g.setColour (juce::Colours::white);
    g.setFont (font (34.0f, juce::Font::bold));
    g.drawText (detText, juce::Rectangle<float> (leftX, panel.getY() + 20.0f, colW, 40.0f), juce::Justification::centred, false);

    g.setColour (active ? violetHi : textDim);
    g.drawText (tgtText, juce::Rectangle<float> (rightX, panel.getY() + 20.0f, colW, 40.0f), juce::Justification::centred, false);

    g.setColour (textDim);
    g.setFont (font (11.0f));
    g.drawText (centsText, juce::Rectangle<float> (leftX, panel.getY() + 56.0f, colW, 14.0f), juce::Justification::centred, false);

    // arrow Detected -> Target
    const float ay = panel.getY() + 40.0f;
    const float ax0 = panel.getCentreX() - 26.0f, ax1 = panel.getCentreX() + 26.0f;
    juce::Path arrow;
    arrow.startNewSubPath (ax0, ay);
    arrow.lineTo (ax1, ay);
    arrow.startNewSubPath (ax1 - 9.0f, ay - 8.0f);
    arrow.lineTo (ax1, ay);
    arrow.lineTo (ax1 - 9.0f, ay + 8.0f);
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (violet.withAlpha (active ? 0.10f : 0.03f));
        g.strokePath (arrow, juce::PathStrokeType (2.5f + (float) i * 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (active ? violetHi : textDim.withAlpha (0.5f));
    g.strokePath (arrow, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // latency read-out
    g.setColour (textDim);
    g.setFont (font (11.0f));
    g.drawText ("Latency: " + juce::String (processor.getReportedLatencyMs(), 1) + " ms reported (0 smp look-ahead)   |   pitch path ~"
                    + juce::String (processor.getPitchPathDelayMs(), 1) + " ms avg",
                juce::Rectangle<float> (panel.getX(), panel.getBottom() - 20.0f, panel.getWidth(), 16.0f),
                juce::Justification::centred, false);

    // --- knob captions ----------------------------------------------------
    const int knobW = 128;
    const int gap = (kEditorWidth - 4 * knobW) / 5;
    const char* labels[] = { "RETUNE SPEED", "HUMANIZE", "GATE THRESHOLD", "DRY / WET" };
    g.setColour (violetHi);
    g.setFont (font (11.0f, juce::Font::bold));
    for (int i = 0; i < 4; ++i)
        g.drawText (labels[i], gap + i * (knobW + gap), 168, knobW, 18, juce::Justification::centred, false);
}
