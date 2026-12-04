#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP.h"
#include "Presets.h"

class RefugioProcessor final : public juce::AudioProcessor {
public:
    RefugioProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "G-LIVE"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> meterDb{-100}, reductionDb{0};
    void applyStartingPreset();
    void applyFactoryPreset(int index);
    bool factoryPresetMatches() const;
    std::atomic<int> factoryPresetIndex{-1};
private:
    refugio::Engine engine;
    refugio::Controls controls() const;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RefugioProcessor)
};
