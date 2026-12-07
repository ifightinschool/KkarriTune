#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr const char* kIdPreset   = "micPreset";
constexpr const char* kIdKey      = "key";
constexpr const char* kIdScale    = "scale";
constexpr const char* kIdRetune   = "retune";
constexpr const char* kIdHumanize = "humanize";
constexpr const char* kIdGate     = "gate";
constexpr const char* kIdMix      = "mix";
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    micPresetParam = apvts.getRawParameterValue (kIdPreset);
    keyParam       = apvts.getRawParameterValue (kIdKey);
    scaleParam     = apvts.getRawParameterValue (kIdScale);
    retuneParam    = apvts.getRawParameterValue (kIdRetune);
    humanizeParam  = apvts.getRawParameterValue (kIdHumanize);
    gateParam      = apvts.getRawParameterValue (kIdGate);
    mixParam       = apvts.getRawParameterValue (kIdMix);

    // Zero look-ahead: nothing in the signal path reads from the future.
    setLatencySamples (0);
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    StringArray presetNames;
    for (const auto& p : kMicPresets)
        presetNames.add (p.name);

    const auto& def = kMicPresets[0];

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { kIdPreset, 1 }, "Mic Preset", presetNames, 0));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { kIdKey, 1 }, "Key",
                    StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { kIdScale, 1 }, "Scale",
                    StringArray { "Chromatic", "Major", "Minor", "Harmonic Minor", "Pentatonic" }, 0));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { kIdRetune, 1 }, "Retune Speed",
                    NormalisableRange<float> (0.0f, 200.0f, 0.1f), def.retuneMs,
                    AudioParameterFloatAttributes().withLabel ("ms")));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { kIdHumanize, 1 }, "Humanize",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), def.humanizePct,
                    AudioParameterFloatAttributes().withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { kIdGate, 1 }, "Gate Threshold",
                    NormalisableRange<float> (-60.0f, -10.0f, 0.1f), def.gateDb,
                    AudioParameterFloatAttributes().withLabel ("dB")));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { kIdMix, 1 }, "Dry/Wet",
                    NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
                    AudioParameterFloatAttributes().withLabel ("%")));

    return layout;
}

void PluginProcessor::setParameterValue (const char* id, float plainValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
        p->endChangeGesture();
    }
}

void PluginProcessor::applyMicPreset (int presetIndex)
{
    presetIndex = juce::jlimit (0, (int) kMicPresets.size() - 1, presetIndex);
    const auto& p = kMicPresets[(size_t) presetIndex];
    setParameterValue (kIdGate, p.gateDb);
    setParameterValue (kIdRetune, p.retuneMs);
    setParameterValue (kIdHumanize, p.humanizePct);
    // The pre-filter curve follows the Mic Preset parameter itself (see processBlock).
}

float PluginProcessor::getReportedLatencyMs() const noexcept
{
    return (float) (1000.0 * (double) getLatencySamples() / currentSampleRate);
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;

    detector.prepare (sampleRate);
    corrector.prepare (sampleRate, detector.getHopSeconds());
    for (auto& s : shifters)
        s.prepare (sampleRate);

    appliedPreset = juce::jlimit (0, (int) kMicPresets.size() - 1, (int) micPresetParam->load());
    detector.setPreset (kMicPresets[(size_t) appliedPreset]);

    pitchPathDelayMs.store ((float) (1000.0 * (double) shifters[0].getAverageDelaySamples() / sampleRate));
    setLatencySamples (0);
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numChannels = std::min (buffer.getNumChannels(), 2);

    for (int ch = getTotalNumInputChannels(); ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    if (numChannels < 1)
        return;

    // Pre-filter curve follows the Mic Preset
    const int presetIdx = juce::jlimit (0, (int) kMicPresets.size() - 1, (int) micPresetParam->load());
    if (presetIdx != appliedPreset)
    {
        appliedPreset = presetIdx;
        detector.setPreset (kMicPresets[(size_t) presetIdx]);
    }

    detector.setGateThresholdDb (gateParam->load());
    corrector.setParameters ((int) keyParam->load(), (int) scaleParam->load(),
                             retuneParam->load(), humanizeParam->load());
    const float mix = juce::jlimit (0.0f, 1.0f, mixParam->load() * 0.01f);

    float* data[2] = { buffer.getWritePointer (0), numChannels > 1 ? buffer.getWritePointer (1) : nullptr };

    for (int i = 0; i < numSamples; ++i)
    {
        const float mono = numChannels > 1 ? 0.5f * (data[0][i] + data[1][i]) : data[0][i];

        if (detector.pushSample (mono))
        {
            const auto& r = detector.getResult();
            corrector.onDetection (r.voiced, r.frequency);
        }

        const float shift = corrector.nextShift();
        const float ratio = std::exp2 (shift * (1.0f / 12.0f));

        // For corrections smaller than ~2-10 cents the shifted path is blended out in favour of the
        // untouched signal, which avoids two-tap comb colouration when there is nothing to correct.
        const float wetAmount = dsp::smoothstep01 ((std::abs (shift) - 0.02f) / 0.08f);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = data[ch][i];
            const float shifted = shifters[ch].process (dry, ratio);
            const float tuned = dry + wetAmount * (shifted - dry);
            data[ch][i] = dry + mix * (tuned - dry);
        }
    }

    detectedMidi.store (corrector.getDetectedMidi());
    targetMidi.store (corrector.getTargetMidi());
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
