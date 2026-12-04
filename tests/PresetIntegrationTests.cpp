#include "PluginProcessor.h"
#include <iostream>
#include <stdexcept>

void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI initialiser;
    try {
        RefugioProcessor processor;
        auto set = [](RefugioProcessor& p, const char* id, float value) {
            auto* parameter = p.parameters.getParameter(id);
            parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
        };
        auto get = [](RefugioProcessor& p, const char* id) { return p.parameters.getRawParameterValue(id)->load(); };
        check(processor.getName() == "G-LIVE", "Product name");
        for (int i = 0; i < int(refugio::factoryPresets().size()); ++i) {
            set(processor, "input", 6.5f); set(processor, "output", -7.5f);
            set(processor, "phaseInvert", 1); set(processor, "bypass", 1);
            processor.applyFactoryPreset(i);
            check(std::abs(get(processor, "input") - 6.5f) < 0.01f, "Preset must preserve input gain");
            check(std::abs(get(processor, "output") + 7.5f) < 0.01f, "Preset must preserve output gain");
            check(get(processor, "phaseInvert") == 1 && get(processor, "bypass") == 1, "Preset must preserve polarity and bypass");
            check(processor.factoryPresetMatches(), "Loaded preset must match native parameters");
            const float editedBody = get(processor, "body") + 0.7f;
            set(processor, "body", editedBody);
            check(!processor.factoryPresetMatches(), "Manual edits must mark preset as adjusted");
            juce::MemoryBlock state;
            processor.getStateInformation(state);
            RefugioProcessor restored;
            restored.setStateInformation(state.getData(), int(state.getSize()));
            check(restored.factoryPresetIndex.load() == i, "Session must remember factory preset name");
            check(std::abs(get(restored, "body") - editedBody) < 0.01f, "Session restore must preserve edits without reapplying factory values");
            check(!restored.factoryPresetMatches(), "Restored custom preset must remain adjusted");
            set(restored, "bypass", 0);
            restored.prepareToPlay(48000, 128);
            juce::AudioBuffer<float> audio(2, 128); juce::MidiBuffer midi;
            for (int c = 0; c < 2; ++c) for (int n = 0; n < 128; ++n) audio.setSample(c, n, 0.08f * std::sin(float(n) * 0.1f));
            restored.processBlock(audio, midi);
            for (int c = 0; c < 2; ++c) for (int n = 0; n < 128; ++n)
                check(std::isfinite(audio.getSample(c, n)), "Restored preset must process finite audio");
        }
        if (argc > 1) {
            set(processor, "mode", 0);
            std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
            const auto snapshot = editor->createComponentSnapshot(editor->getLocalBounds(), true, 1.0f);
            check(snapshot.isValid(), "Editor snapshot must be valid");
            auto output = juce::File(juce::String::fromUTF8(argv[1])).createOutputStream();
            check(output != nullptr, "Editor preview file");
            check(juce::PNGImageFormat().writeImageToStream(snapshot, *output), "Editor preview PNG");
        }
        std::cout << "PASS: 26 factory presets, preserved gains/polarity/bypass, edited indicator, session restore, audio processing\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
