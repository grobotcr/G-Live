#include "PluginEditor.h"
#include "BinaryData.h"
RefugioEditor::RefugioEditor(RefugioProcessor& p) : AudioProcessorEditor(p), processor(p) {
    look.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffe5aa56));
    look.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff3d3c38));
    look.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xfff1e6cf));
    brandLogo = juce::Drawable::createFromImageData(GLiveAssets::glivelogo_svg, GLiveAssets::glivelogo_svgSize);
    setLookAndFeel(&look);
    mode.addItemList({"VOZ", "BATERIA", "GUITARRA", "BAJO"}, 1);
    addAndMakeVisible(mode); addAndMakeVisible(bypass); addAndMakeVisible(meter);
    meter.setJustificationType(juce::Justification::centredRight);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters, "mode", mode);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters, "bypass", bypass);
    addAndMakeVisible(sync);
    syncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters, "sync", sync);
    const char* ids[] = {"input", "body", "clarity", "compression", "character", "space", "echo", "mix", "output", "width", "gate", "punch", "distortion", "sub"};
    const char* names[] = {"ENTRADA", "GRAVES", "AGUDOS", "COMPRESION", "CARACTER", "REVERB", "DELAY", "MEZCLA", "SALIDA", "DOBLADO", "PUERTA", "PEGADA", "DISTORSION", "SUBGRAVE"};
    for (int k = 0; k < 14; ++k) {
        sliders[k].setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        sliders[k].setTextBoxStyle(juce::Slider::TextBoxBelow, false, 86, 22);
        sliders[k].setTextValueSuffix(k < 3 || k == 8 ? " dB" : " %");
        sliders[k].setName(names[k]);
        labels[k].setText(names[k], juce::dontSendNotification);
        labels[k].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(sliders[k]); addAndMakeVisible(labels[k]);
        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, ids[k], sliders[k]));
    }
    const char* flavorIds[] = {"bassFlavor", "trebleFlavor", "compFlavor", "reverbFlavor", "delayFlavor", "widthFlavor", "gateFlavor", "distortionFlavor", "subFlavor"};
    const juce::StringArray choices[] = {{"Off", "Profundo", "Cuerpo", "Calidez"}, {"Off", "Presencia", "Brillo", "Aire"},
        {"Off", "Suave", "Firme", "Intensa"}, {"Off", "Corta", "Amplia", "Sala"},
        {"Off", "1/16", "1/8", "1/4"}, {"Off", "Sutil", "Ancho", "Doble"},
        {"Off", "Suave", "Firme"}, {"Off", "Calida", "Asimetrica", "Fuzz"}, {"Off", "Cuerpo", "Octava", "Mezcla"}};
    for (int k = 0; k < 9; ++k) {
        flavors[k].addItemList(choices[k], 1); addAndMakeVisible(flavors[k]);
        flavorAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters, flavorIds[k], flavors[k]));
    }
    drumKind.addItemList({"Bombo", "Caja", "Toms", "Overheads", "Room", "Campana / platos"}, 1);
    ampStyle.addItemList({"Limpio", "Crunch", "Pesado"}, 1);
    addAndMakeVisible(drumKind); addAndMakeVisible(ampStyle); addAndMakeVisible(ampEnabled); addAndMakeVisible(polarity);
    drumAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters, "drumKind", drumKind);
    ampAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters, "ampStyle", ampStyle);
    extraButtons.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters, "ampEnabled", ampEnabled));
    extraButtons.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters, "phaseInvert", polarity));
    addAndMakeVisible(startingPreset);
    startingPreset.onClick = [this] { processor.applyStartingPreset(); };
    startingPreset.setTooltip("Carga ajustes iniciales para el modulo y la pieza o estilo seleccionados.");
    ampEnabled.setTooltip("Activa amplificacion y filtro de cabina para una guitarra directa. Desactiva si ya grabaste un amplificador.");
    sliders[10].setTooltip("Mayor valor: mayor umbral de la puerta de ruido.");
    sliders[11].setTooltip("Realza o suaviza los ataques de la bateria.");
    sliders[13].setTooltip("Refuerzo grave. Octava funciona mejor con un bajo monofonico.");
    addAndMakeVisible(presetPicker); addAndMakeVisible(reloadPreset);
    addAndMakeVisible(presetLabel); addAndMakeVisible(presetNote);
    presetLabel.setText("PRESET", juce::dontSendNotification);
    presetNote.setText("Conserva Entrada / Salida / polaridad", juce::dontSendNotification);
    presetNote.setFont(12.0f);
    presetPicker.onChange = [this] {
        if (presetPicker.getSelectedId() > 0) processor.applyFactoryPreset(presetPicker.getSelectedId() - 1);
    };
    reloadPreset.onClick = [this] {
        if (presetPicker.getSelectedId() > 0) processor.applyFactoryPreset(presetPicker.getSelectedId() - 1);
    };
    reloadPreset.setTooltip("Vuelve a cargar el preset elegido. Un asterisco indica ajustes manuales.");
    setSize(780, 625);
    refreshLayout();
    startTimerHz(20);
}
RefugioEditor::~RefugioEditor() { stopTimer(); setLookAndFeel(nullptr); }
void RefugioEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff1b1d1c));
    if (brandLogo) brandLogo->drawWithin(g, {24.0f, 5.0f, 330.0f, 77.0f}, juce::RectanglePlacement::centred, 1.0f);
    else {
        g.setColour(juce::Colour(0xfff1e6cf)); g.setFont(juce::Font(32.0f, juce::Font::bold));
        g.drawText("G-LIVE", 24, 14, 340, 44, juce::Justification::centredLeft);
    }
    g.setColour(juce::Colour(0xffc1b99f)); g.setFont(11.0f);
    g.drawText("LIVE MIXING / v0.5", 380, 26, 150, 22, juce::Justification::centredLeft);
    const char* descriptions[] = {"Voz: tono, dinamica, espacio y doblado.", "Bateria: selecciona la pieza, controla ruido y define la pegada.",
        "Guitarra: limpio, crunch o pesado. Amplificar DI para una senal directa.", "Bajo: cuerpo, compresion, subgrave, distorsion y modulacion."};
    const auto& presets = refugio::factoryPresets();
    const int index = processor.factoryPresetIndex.load();
    const char* description = index >= 0 && index < int(presets.size()) && presets[std::size_t(index)].controls.mode == lastMode
        ? presets[std::size_t(index)].description : descriptions[std::clamp(lastMode, 0, 3)];
    g.setFont(12.0f);
    g.drawText(description, 24, 583, 730, 27, juce::Justification::centredLeft);
}
void RefugioEditor::resized() {
    mode.setBounds(540, 24, 150, 30); bypass.setBounds(690, 24, 82, 30);
    meter.setBounds(425, 62, 335, 22);
    startingPreset.setBounds(576, 88, 184, 27);
    presetLabel.setBounds(24, 127, 65, 27); presetPicker.setBounds(90, 127, 333, 27);
    reloadPreset.setBounds(432, 127, 70, 27); presetNote.setBounds(513, 127, 247, 27);
    drumKind.setBounds(24, 88, 190, 27); ampStyle.setBounds(24, 88, 130, 27);
    ampEnabled.setBounds(160, 88, 150, 27); polarity.setBounds(225, 88, 170, 27);
    sync.setBounds(lastMode == 2 ? 320 : (lastMode == 1 ? 395 : 24), 88, lastMode == 0 ? 250 : 175, 27);
    for (int k = 0; k < 14; ++k) { sliders[k].setVisible(false); labels[k].setVisible(false); }
    for (auto& f : flavors) f.setVisible(false);
    std::vector<int> visible;
    if (lastMode == 0) visible = {0, 1, 2, 3, 4, 5, 6, 9, 7, 8};
    else if (lastMode == 1) visible = {0, 1, 2, 3, lastDrum == 5 ? 6 : 10, 11, 5, 7, 8};
    else if (lastMode == 2) visible = {0, 1, 2, 3, 12, 5, 6, 9, 7, 8};
    else visible = {0, 1, 2, 3, 12, 13, 9, 7, 8};
    const int controlIndices[] = {1, 2, 3, 5, 6, 9, 10, 12, 13};
    for (int pos = 0; pos < int(visible.size()); ++pos) {
        const int k = visible[std::size_t(pos)], row = pos / 5, col = pos % 5, x = 24 + col * 149;
        labels[k].setVisible(true); sliders[k].setVisible(true);
        labels[k].setBounds(x, 178 + row * 195, 137, 22);
        sliders[k].setBounds(x, 200 + row * 195, 137, 128);
        for (int f = 0; f < 9; ++f) if (controlIndices[f] == k) {
            flavors[f].setVisible(true); flavors[f].setBounds(x, 332 + row * 195, 137, 28);
        }
    }
}
void RefugioEditor::refreshLayout() {
    lastMode = int(processor.parameters.getRawParameterValue("mode")->load());
    lastDrum = int(processor.parameters.getRawParameterValue("drumKind")->load());
    drumKind.setVisible(lastMode == 1); polarity.setVisible(lastMode == 1);
    ampStyle.setVisible(lastMode == 2); ampEnabled.setVisible(lastMode == 2);
    sync.setVisible(lastMode == 0 || lastMode == 2 || (lastMode == 1 && lastDrum == 5));
    flavors[4].changeItemText(3, lastMode == 1 && lastDrum == 5 ? "1/8 puntillo" : "1/8");
    labels[9].setText(lastMode == 3 ? "MODULACION" : "DOBLADO", juce::dontSendNotification);
    flavors[5].changeItemText(2, lastMode == 3 ? "Chorus" : "Sutil");
    flavors[5].changeItemText(4, lastMode == 3 ? "Flanger" : "Doble");
    refreshPresetPicker(); resized(); repaint();
}
void RefugioEditor::refreshPresetPicker() {
    presetPicker.clear(juce::dontSendNotification);
    const auto& presets = refugio::factoryPresets();
    for (int i = 0; i < int(presets.size()); ++i)
        if (presets[std::size_t(i)].controls.mode == lastMode) presetPicker.addItem(presets[std::size_t(i)].name, i + 1);
    lastPreset = processor.factoryPresetIndex.load();
    lastPresetMatch = processor.factoryPresetMatches();
    if (lastPreset >= 0 && lastPreset < int(presets.size()) && presets[std::size_t(lastPreset)].controls.mode == lastMode) {
        presetPicker.changeItemText(lastPreset + 1, juce::String(presets[std::size_t(lastPreset)].name) + (lastPresetMatch ? "" : " *"));
        presetPicker.setSelectedId(lastPreset + 1, juce::dontSendNotification);
    }
    presetPicker.setTextWhenNothingSelected(lastMode < 2 ? "Elegir preset..." : "Presets de voz y bateria");
    presetPicker.setEnabled(lastMode < 2); reloadPreset.setEnabled(lastMode < 2 && presetPicker.getSelectedId() > 0);
    repaint();
}
void RefugioEditor::timerCallback() {
    if (lastMode != int(processor.parameters.getRawParameterValue("mode")->load())
        || lastDrum != int(processor.parameters.getRawParameterValue("drumKind")->load())) refreshLayout();
    if (lastPreset != processor.factoryPresetIndex.load() || lastPresetMatch != processor.factoryPresetMatches()) refreshPresetPicker();
    meter.setText("Salida " + juce::String(processor.meterDb.load(), 1) + " dBFS  |  GR "
        + juce::String(processor.reductionDb.load(), 1) + " dB", juce::dontSendNotification);
}
