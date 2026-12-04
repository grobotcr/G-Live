#pragma once
#include "DSP.h"
#include <utility>

namespace refugio {
struct FactoryPreset { const char* name; const char* description; Controls controls; };
inline const std::vector<FactoryPreset>& factoryPresets() {
    static const auto presets = [] {
        std::vector<FactoryPreset> result;
        auto add = [&](const char* name, const char* description, const Controls& p) { result.push_back({name, description, p}); };
        Controls p;
        p.compression = 24; p.clarity = 0.8f; p.space = 6;
        add("Voz - Natural", "Compresion moderada y ambiente corto. Ajusta Compresion escuchando la voz en la mezcla.", p);
        p = {}; p.compression = 32; p.body = -1.2f; p.bassFlavor = 2; p.clarity = 1; p.character = 12; p.space = 3;
        add("Voz - Principal en vivo", "Voz centrada, poco ambiente y sin doblado. Ajusta Entrada y evita exceso de agudos.", p);
        p = {}; p.body = -1.5f; p.bassFlavor = 2; p.clarity = 2; p.trebleFlavor = 0; p.compression = 26; p.space = 5;
        add("Voz - Grave con claridad", "Reduce cuerpo amplio y aporta presencia. Baja Agudos si la consonante se vuelve dura.", p);
        p = {}; p.body = 0.7f; p.clarity = -1.5f; p.trebleFlavor = 1; p.character = 24; p.compression = 25; p.space = 7;
        add("Voz - Brillante suavizada", "Suaviza agudos y sibilancia. Reduce Caracter si pierde naturalidad.", p);
        p = {}; p.compression = 20; p.body = 0.5f; p.space = 14; p.reverbFlavor = 2; p.echo = 5; p.delayFlavor = 1;
        add("Voz - Adoracion intima", "Dinamica suave y ambiente de sala. Si las palabras se pierden, reduce Reverb.", p);
        p = {}; p.compression = 30; p.clarity = 1; p.space = 22; p.reverbFlavor = 1; p.echo = 13; p.delayFlavor = 2; p.width = 7;
        add("Voz - Adoracion amplia", "Espacio amplio y delay a negras. Para baladas; reduce efectos en arreglos densos.", p);
        p = {}; p.compression = 38; p.compFlavor = 1; p.clarity = 1.5f; p.space = 5; p.echo = 7; p.delayFlavor = 0;
        add("Voz - Pop presente", "Control mas firme y delay corto al tempo. Escucha que la compresion no aplaste la frase.", p);
        p = {}; p.compression = 33; p.compFlavor = 1; p.clarity = -0.7f; p.space = 15; p.reverbFlavor = 2; p.width = 20; p.widthFlavor = 1;
        add("Voz - Coros suaves", "Coros mas suaves y anchos. Comprueba tambien en mono y conserva la principal centrada.", p);
        p = {}; p.compression = 26; p.body = -1; p.bassFlavor = 2; p.clarity = 1.2f; p.character = 10;
        add("Voz - Predicacion / hablada", "Inteligibilidad y control moderado, sin reverb ni delay para priorizar la palabra.", p);
        p = {}; p.compression = 34; p.character = 8;
        add("Voz - Seca controlada", "Sin espacio ni doblado. Util para grabar o enviar a reverbs externas.", p);

        auto drum = [](int kind) { Controls d; d.mode = 1; d.drumKind = kind; return d; };
        p = drum(0); p.body = 1; p.clarity = 0.5f; p.compression = 22; p.gate = 18; p.punch = 10;
        add("Bombo - Natural", "Control suave y puerta discreta. Ajusta Puerta hasta conservar cada golpe.", p);
        p = drum(0); p.body = 3; p.bassFlavor = 0; p.clarity = 0.5f; p.compression = 28; p.gate = 22; p.punch = 12;
        add("Bombo - Profundo", "Mas cuerpo grave. Revisa la relacion con el bajo antes de subir Graves.", p);
        p = drum(0); p.body = 0.5f; p.clarity = 3; p.trebleFlavor = 0; p.compression = 25; p.gate = 28; p.punch = 25;
        add("Bombo - Definido", "Ataque mas visible en la mezcla. Reduce Pegada o Agudos si domina demasiado.", p);
        p = drum(1); p.body = 0.7f; p.bassFlavor = 1; p.clarity = 1; p.compression = 22; p.space = 6; p.punch = 8;
        add("Caja - Natural", "Conserva golpes suaves; puerta apagada para no cortar el hi-hat ni notas fantasma.", p);
        p = drum(1); p.clarity = 2.5f; p.trebleFlavor = 0; p.compression = 30; p.punch = 20; p.space = 8;
        add("Caja - Presente", "Mas ataque y compresion sin puerta. Reduce Pegada si pierde cuerpo.", p);
        p = drum(1); p.body = 1.2f; p.bassFlavor = 1; p.compression = 20; p.space = 22; p.reverbFlavor = 2; p.punch = 4;
        add("Caja - Balada", "Sala mas amplia y ataque natural. Ajusta Reverb para que no tape la voz.", p);
        p = drum(2); p.body = 1.5f; p.bassFlavor = 1; p.clarity = 1; p.compression = 22; p.gate = 22; p.space = 7; p.punch = 10;
        add("Toms - Naturales", "Puerta suave y cola conservada. El umbral depende de la afinacion y del microfono.", p);
        p = drum(2); p.body = 2.5f; p.clarity = 2; p.compression = 30; p.gate = 30; p.punch = 20; p.space = 12; p.reverbFlavor = 2;
        add("Toms - Rock", "Toms con mas cuerpo y ataque. Baja Puerta si desaparecen los golpes suaves.", p);
        p = drum(3); p.body = -1; p.bassFlavor = 2; p.clarity = 0.4f; p.compression = 12;
        add("Overheads - Naturales", "Compresion ligera, sin puerta ni ambiente extra. Conserva el balance del kit.", p);
        p = drum(3); p.clarity = -2.5f; p.trebleFlavor = 1; p.compression = 15; p.punch = -8;
        add("Overheads - Platos suaves", "Suaviza platos duros y ataques. No uses puerta sobre el conjunto.", p);
        p = drum(4); p.compression = 22; p.body = -0.5f; p.clarity = -0.5f;
        add("Room - Natural", "Control ligero del ambiente ya grabado; sin reverb adicional.", p);
        p = drum(4); p.compression = 65; p.compFlavor = 1; p.mix = 35; p.clarity = -1;
        add("Room - Paralelo", "Compresion fuerte mezclada con señal seca. Aumenta Mezcla poco a poco.", p);
        p = drum(5); p.compression = 15; p.clarity = -0.5f;
        add("Campana / platos - Secos", "Control suave y sin delay para preservar el ritmo original.", p);
        p = drum(5); p.compression = 18; p.echo = 15; p.delayFlavor = 1; p.space = 4;
        add("Campana - Ritmica", "Delay de corchea con puntillo al tempo del DAW. Reduce Delay si ensucia el ritmo.", p);
        p = drum(3); p.compression = 16; p.body = 0.5f; p.punch = 4;
        add("Bateria completa - Natural", "Para una pista estereo del kit: compresion moderada y sin puerta.", p);
        p = drum(4); p.compression = 45; p.compFlavor = 1; p.mix = 45; p.punch = 5; p.clarity = 0.5f;
        add("Bateria completa - Paralela", "Realce paralelo del conjunto, sin puerta. Comprueba el balance de platos y caja.", p);
        return result;
    }();
    return presets;
}

// Native parameter values; fader gains and polarity intentionally remain user-controlled.
inline std::array<std::pair<const char*, float>, 26> presetParameterValues(const Controls& p) {
    return {{{"mode", float(p.mode)}, {"drumKind", float(p.drumKind)}, {"ampStyle", float(p.ampStyle)}, {"ampEnabled", p.ampEnabled ? 1.0f : 0.0f},
        {"body", p.body}, {"clarity", p.clarity}, {"compression", p.compression}, {"character", p.character},
        {"space", p.space}, {"echo", p.echo}, {"width", p.width}, {"mix", p.mix},
        {"gate", p.gate}, {"punch", p.punch}, {"distortion", p.distortion}, {"sub", p.sub},
        {"bassFlavor", float(p.bassFlavor + 1)}, {"trebleFlavor", float(p.trebleFlavor + 1)}, {"compFlavor", float(p.compFlavor + 1)},
        {"reverbFlavor", float(p.reverbFlavor + 1)}, {"delayFlavor", float(p.delayFlavor + 1)}, {"widthFlavor", float(p.widthFlavor + 1)},
        {"gateFlavor", float(p.gateFlavor + 1)}, {"distortionFlavor", float(p.distortionFlavor + 1)}, {"subFlavor", float(p.subFlavor + 1)},
        {"sync", p.tempoSync ? 1.0f : 0.0f}}};
}
} // namespace refugio
