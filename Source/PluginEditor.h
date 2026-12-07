#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "PluginProcessor.h"

//==============================================================================
// Shared fonts / palette
namespace theme
{
inline juce::Font font (float size, int style = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (size, style));
}

// Red (welcome screen)
inline const juce::Colour redDeep   { 0xff14040a };
inline const juce::Colour redDark   { 0xff3a0814 };
inline const juce::Colour crimson   { 0xffdc143c };
inline const juce::Colour crimsonHi { 0xffff3b5c };

// Purple (main view)
inline const juce::Colour purpleDeep { 0xff0d0518 };
inline const juce::Colour purpleDark { 0xff2a0f4d };
inline const juce::Colour violet     { 0xff9d4dff };
inline const juce::Colour violetHi   { 0xffc88bff };
inline const juce::Colour textDim    { 0xffa990cc };
}

//==============================================================================
class PurpleLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PurpleLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
};

//==============================================================================
class WelcomeButton : public juce::Component, private juce::Timer
{
public:
    WelcomeButton();
    std::function<void()> onClick;

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    float hover = 0.0f;
};

//==============================================================================
class WelcomeOverlay : public juce::Component, private juce::Timer
{
public:
    WelcomeOverlay();

    std::function<void()> onProceed;

    void paint (juce::Graphics&) override;
    void resized() override;
    void fadeOut();

private:
    void timerCallback() override;

    WelcomeButton button;
    float fade = 1.0f;
    bool fading = false;
};

//==============================================================================
class PluginEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor (PluginProcessor&);
    ~PluginEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setMainViewVisible (bool shouldBeVisible);

    PluginProcessor& processor;

    PurpleLookAndFeel lookAndFeel;

    juce::ComboBox presetBox, keyBox, scaleBox;
    juce::Slider retuneSlider, humanizeSlider, gateSlider, mixSlider;

    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<ComboAttachment> presetAttach, keyAttach, scaleAttach;
    std::unique_ptr<SliderAttachment> retuneAttach, humanizeAttach, gateAttach, mixAttach;

    WelcomeOverlay overlay;

    int lastPresetSelection = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginEditor)
};
