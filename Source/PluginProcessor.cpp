#include "PluginProcessor.h"
#include "PluginEditor.h"

RefugioProcessor::RefugioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                    .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "RefugioState", layout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout RefugioProcessor::layout() {
    juce::AudioProcessorValueTreeState::ParameterLayout result;
    result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"mode", 1}, "Perfil",
        juce::StringArray{"Voz", "Bateria", "Guitarra", "Bajo"}, 0));
    const char* ids[] = {"input", "body", "clarity", "compression", "character", "space", "echo", "mix", "output"};
    const char* names[] = {"Entrada", "Cuerpo", "Claridad", "Compresion", "Caracter", "Espacio", "Eco", "Mezcla", "Salida"};
    for (int k = 0; k < 9; ++k) {
        const bool db = k < 3 || k == 8;
        const float range = (k == 0 || k == 8) ? 24.0f : 12.0f;
        result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[k], 1}, names[k],
            juce::NormalisableRange<float>(db ? -range : 0.0f, db ? range : 100.0f, 0.1f),
            k == 7 ? 100.0f : 0.0f));
    }
    result.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"bypass", 1}, "Bypass", false));
    result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"width", 1}, "Doblado", juce::NormalisableRange<float>(0, 100, 0.1f), 0));
    const char* flavorIds[] = {"bassFlavor", "trebleFlavor", "compFlavor", "reverbFlavor", "delayFlavor", "widthFlavor"};
    const char* flavorNames[] = {"Graves variante", "Agudos variante", "Compresion variante", "Reverb variante", "Delay division", "Doblado variante"};
    const juce::StringArray choices[] = {{"Off", "Profundo", "Cuerpo", "Calidez"}, {"Off", "Presencia", "Brillo", "Aire"},
        {"Off", "Suave", "Firme", "Intensa"}, {"Off", "Corta", "Amplia", "Sala"},
        {"Off", "1/16", "1/8", "1/4"}, {"Off", "Sutil", "Ancho", "Doble"}};
    for (int k = 0; k < 6; ++k)
        result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{flavorIds[k], 1}, flavorNames[k], choices[k], k == 4 ? 2 : 1));
    result.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"sync", 1}, "Delay al tempo", true));
    result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"drumKind", 1}, "Pieza de bateria",
        juce::StringArray{"Bombo", "Caja", "Toms", "Overheads", "Room", "Campana / platos"}, 0));
    result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"ampStyle", 1}, "Modo de guitarra",
        juce::StringArray{"Limpio", "Crunch", "Pesado"}, 0));
    result.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"ampEnabled", 1}, "Amplificar DI", false));
    result.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"phaseInvert", 1}, "Invertir polaridad", false));
    const char* newIds[] = {"gate", "punch", "distortion", "sub"};
    const char* newNames[] = {"Puerta", "Pegada", "Distorsion", "Subgrave"};
    for (int k = 0; k < 4; ++k)
        result.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{newIds[k], 1}, newNames[k],
            juce::NormalisableRange<float>(k == 1 ? -100.0f : 0.0f, 100.0f, 0.1f), 0.0f));
    result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"gateFlavor", 1}, "Puerta variante",
        juce::StringArray{"Off", "Suave", "Firme"}, 1));
    result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"distortionFlavor", 1}, "Distorsion variante",
        juce::StringArray{"Off", "Calida", "Asimetrica", "Fuzz"}, 1));
    result.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"subFlavor", 1}, "Subgrave variante",
        juce::StringArray{"Off", "Cuerpo", "Octava", "Mezcla"}, 2));
    return result;
}
refugio::Controls RefugioProcessor::controls() const {
    auto value = [this](const char* id) { return parameters.getRawParameterValue(id)->load(); };
    refugio::Controls p{int(value("mode")), value("input"), value("body"), value("clarity"), value("compression"),
            value("character"), value("space"), value("echo"), value("mix"), value("output")};
    p.width = value("width");
    p.bassFlavor = int(value("bassFlavor")) - 1; p.trebleFlavor = int(value("trebleFlavor")) - 1;
    p.compFlavor = int(value("compFlavor")) - 1; p.reverbFlavor = int(value("reverbFlavor")) - 1;
    p.delayFlavor = int(value("delayFlavor")) - 1; p.widthFlavor = int(value("widthFlavor")) - 1;
    p.tempoSync = value("sync") > 0.5f;
    p.gate = value("gate"); p.punch = value("punch"); p.distortion = value("distortion"); p.sub = value("sub");
    p.drumKind = int(value("drumKind")); p.ampStyle = int(value("ampStyle"));
    p.gateFlavor = int(value("gateFlavor")) - 1; p.distortionFlavor = int(value("distortionFlavor")) - 1;
    p.subFlavor = int(value("subFlavor")) - 1;
    p.ampEnabled = value("ampEnabled") > 0.5f; p.phaseInvert = value("phaseInvert") > 0.5f;
    return p;
}
void RefugioProcessor::applyStartingPreset() {
    factoryPresetIndex.store(-1);
    auto set = [this](const char* id, float value) {
        if (auto* parameter = parameters.getParameter(id)) {
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
            parameter->endChangeGesture();
        }
    };
    for (auto id : {"input", "output", "body", "clarity", "compression", "character", "space", "echo", "width", "gate", "punch", "distortion", "sub", "ampEnabled", "phaseInvert", "bypass"}) set(id, 0);
    for (auto id : {"bassFlavor", "trebleFlavor", "compFlavor", "reverbFlavor", "widthFlavor", "gateFlavor", "distortionFlavor"}) set(id, 1);
    set("subFlavor", 2); set("delayFlavor", 2); set("mix", 100); set("sync", 1);
    const int mode = int(parameters.getRawParameterValue("mode")->load());
    if (mode == 0) { set("compression", 25); set("space", 12); set("echo", 8); set("width", 5); }
    else if (mode == 1) {
        const int piece = int(parameters.getRawParameterValue("drumKind")->load());
        set("compression", piece == 4 ? 45 : 25); set("body", piece < 3 ? 2 : -1);
        set("clarity", 2); set("punch", piece < 3 ? 22 : 8);
        set("gate", piece < 3 ? 35 : 0); set("space", piece == 0 ? 2 : 12);
        if (piece == 5) {set("echo", 15); set("delayFlavor", 1);}
    } else if (mode == 2) {
        const int style = int(parameters.getRawParameterValue("ampStyle")->load());
        set("ampEnabled", 1); set("distortion", style == 0 ? 0 : (style == 1 ? 18 : 30));
        set("compression", 15); set("space", 8); set("echo", 10); set("width", 8);
    } else { set("compression", 45); set("body", 2); set("sub", 18); set("distortion", 12); }
    set("output", -3);
}
void RefugioProcessor::applyFactoryPreset(int index) {
    const auto& presets = refugio::factoryPresets();
    if (index < 0 || index >= int(presets.size())) return;
    for (const auto& entry : refugio::presetParameterValues(presets[std::size_t(index)].controls)) {
        if (auto* parameter = parameters.getParameter(entry.first)) {
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost(parameter->convertTo0to1(entry.second));
            parameter->endChangeGesture();
        }
    }
    factoryPresetIndex.store(index);
}
bool RefugioProcessor::factoryPresetMatches() const {
    const int index = factoryPresetIndex.load();
    const auto& presets = refugio::factoryPresets();
    if (index < 0 || index >= int(presets.size())) return false;
    for (const auto& entry : refugio::presetParameterValues(presets[std::size_t(index)].controls))
        if (std::abs(parameters.getRawParameterValue(entry.first)->load() - entry.second) > 0.051f) return false;
    return true;
}
void RefugioProcessor::prepareToPlay(double sr, int) { engine.prepare(sr, controls()); }
bool RefugioProcessor::isBusesLayoutSupported(const BusesLayout& buses) const {
    const auto input = buses.getMainInputChannelSet();
    const auto output = buses.getMainOutputChannelSet();
    return (input == juce::AudioChannelSet::mono() && (output == input || output == juce::AudioChannelSet::stereo()))
        || (input == juce::AudioChannelSet::stereo() && output == input);
}
void RefugioProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    if (getTotalNumInputChannels() == 1 && audio.getNumChannels() == 2)
        audio.copyFrom(1, 0, audio, 0, 0, audio.getNumSamples());
    auto p = controls();
    if (auto* playhead = getPlayHead())
        if (const auto position = playhead->getPosition())
            if (const auto bpm = position->getBpm()) p.bpm = float(*bpm);
    if (parameters.getRawParameterValue("bypass")->load() < 0.5f)
        engine.process(audio.getArrayOfWritePointers(), audio.getNumChannels(), audio.getNumSamples(), p);
    float peak = 0;
    for (int c = 0; c < audio.getNumChannels(); ++c) peak = std::max(peak, audio.getMagnitude(c, 0, audio.getNumSamples()));
    meterDb.store(juce::Decibels::gainToDecibels(peak, -100.0f));
    reductionDb.store(engine.gainReductionDb());
}
juce::AudioProcessorEditor* RefugioProcessor::createEditor() { return new RefugioEditor(*this); }
void RefugioProcessor::getStateInformation(juce::MemoryBlock& dest) {
    auto state = parameters.copyState();
    state.setProperty("gasuiteFactoryPreset", factoryPresetIndex.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, dest);
}
void RefugioProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(parameters.state.getType())) {
            auto state = juce::ValueTree::fromXml(*xml);
            const int index = int(state.getProperty("gasuiteFactoryPreset", -1));
            factoryPresetIndex.store(index >= 0 && index < int(refugio::factoryPresets().size()) ? index : -1);
            parameters.replaceState(state);
        }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RefugioProcessor(); }
