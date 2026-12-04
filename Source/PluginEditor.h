#pragma once
#include "PluginProcessor.h"
class RefugioEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit RefugioEditor(RefugioProcessor&);
    ~RefugioEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void refreshLayout();
    void refreshPresetPicker();
    RefugioProcessor& processor;
    juce::LookAndFeel_V4 look;
    std::unique_ptr<juce::Drawable> brandLogo;
    juce::ComboBox mode;
    juce::ComboBox drumKind, ampStyle;
    juce::ToggleButton ampEnabled{"Amplificar DI"}, polarity{"Invertir polaridad"};
    juce::TextButton startingPreset{"Punto de partida"};
    juce::ComboBox presetPicker;
    juce::TextButton reloadPreset{"Cargar"};
    juce::Label presetLabel, presetNote;
    int lastPreset = -2;
    bool lastPresetMatch = false;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> extraButtons;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> drumAttachment, ampAttachment;
    int lastMode = -1, lastDrum = -1;
    juce::ToggleButton bypass{"Bypass"};
    juce::ToggleButton sync{"Delay al tempo del DAW"};
    juce::Label meter;
    std::array<juce::Slider, 14> sliders;
    std::array<juce::Label, 14> labels;
    std::array<juce::ComboBox, 9> flavors;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> flavorAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RefugioEditor)
};
