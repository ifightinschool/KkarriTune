#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "DSP/MicPresets.h"
#include "DSP/PitchCorrector.h"
#include "DSP/PitchDetector.h"
#include "DSP/PitchShifter.h"

#include <atomic>

class PluginProcessor : public juce::AudioProcessor
{
public:
    PluginProcessor();
    ~PluginProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "KkarriTune"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Message thread: writes the preset's Gate / Retune / Humanize defaults into the parameters.
    void applyMicPreset (int presetIndex);

    // UI read-outs (lock-free)
    float getDetectedMidi() const noexcept { return detectedMidi.load(); }
    float getTargetMidi() const noexcept { return targetMidi.load(); }
    float getReportedLatencyMs() const noexcept;
    float getPitchPathDelayMs() const noexcept { return pitchPathDelayMs.load(); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setParameterValue (const char* id, float plainValue);

    std::atomic<float>* micPresetParam = nullptr;
    std::atomic<float>* keyParam = nullptr;
    std::atomic<float>* scaleParam = nullptr;
    std::atomic<float>* retuneParam = nullptr;
    std::atomic<float>* humanizeParam = nullptr;
    std::atomic<float>* gateParam = nullptr;
    std::atomic<float>* mixParam = nullptr;

    dsp::PitchDetector detector;
    dsp::PitchCorrector corrector;
    dsp::DelayLinePitchShifter shifters[2];

    int appliedPreset = -1;
    double currentSampleRate = 48000.0;

    std::atomic<float> detectedMidi { -1.0f };
    std::atomic<float> targetMidi { -1.0f };
    std::atomic<float> pitchPathDelayMs { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PluginProcessor)
};
