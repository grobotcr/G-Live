#include "DSP.h"
#include "Presets.h"
#include <iostream>
#include <random>
#include <stdexcept>
using namespace refugio;
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
int main() {
    try {
        std::mt19937 rng(42);
        std::uniform_real_distribution<float> random(-0.7f, 0.7f);
        for (double sr : {44100.0, 48000.0, 96000.0, 192000.0}) {
            for (int channels : {1, 2}) {
                for (int mode = 0; mode < 4; ++mode) {
                    Controls p; p.mode = mode;
                    Engine engine; engine.prepare(sr, p);
                    std::array<std::vector<float>, 2> data;
                    for (auto& c : data) { c.resize(4096); for (auto& s : c) s = random(rng); }
                    const auto original = data;
                    float* audio[] = {data[0].data(), data[1].data()};
                    engine.process(audio, channels, 4096, p);
                    for (int c = 0; c < channels; ++c) for (int n = 0; n < 4096; ++n)
                        require(std::abs(data[c][n] - original[c][n]) < 1e-6f, "Default must be transparent");
                    p.input = 24; p.body = 12; p.clarity = 12; p.compression = 100;
                    p.character = 100; p.echo = 100; p.space = 100; p.output = 24;
                    engine.prepare(sr, p);
                    for (int b = 0; b < 32; ++b) {
                        for (auto& c : data) for (auto& s : c) s = random(rng);
                        engine.process(audio, channels, 4096, p);
                        for (int c = 0; c < channels; ++c) for (auto s : data[c])
                            require(std::isfinite(s) && std::abs(s) < 10000, "Extreme settings must remain finite");
                    }
                    engine.reset();
                    for (auto& c : data) std::fill(c.begin(), c.end(), 0);
                    engine.process(audio, channels, 4096, p);
                    for (int c = 0; c < channels; ++c) for (auto s : data[c]) require(s == 0, "Reset must clear tails");
                }
            }
        }
        Controls p; p.compression = 100;
        Engine compressor; compressor.prepare(48000, p);
        std::vector<float> wave(48000, 0.8f); float* ptr[] = {wave.data()};
        compressor.process(ptr, 1, int(wave.size()), p);
        require(compressor.gainReductionDb() > 15, "Compression must reduce sustained loud signals");
        require(std::abs(wave.back()) < 0.2f, "Compression must attenuate signal");
        p = {}; p.echo = 100; p.tempoSync = false;
        Engine echo; echo.prepare(48000, p);
        wave.assign(48000, 0); wave[0] = 0.5f; ptr[0] = wave.data();
        echo.process(ptr, 1, int(wave.size()), p);
        require(std::abs(wave[14400] - 0.3f) < 0.001f, "Voice echo must occur at 300 ms");
        p.tempoSync = true; p.bpm = 120; p.delayFlavor = 1;
        echo.prepare(48000, p); wave.assign(48000, 0); wave[0] = 0.5f; ptr[0] = wave.data();
        echo.process(ptr, 1, int(wave.size()), p);
        require(std::abs(wave[12000] - 0.3f) < 0.001f, "Synced eighth delay at 120 BPM must be 250 ms");
        for (int flavor = 0; flavor < 3; ++flavor) {
            p = {}; p.width = 100; p.widthFlavor = flavor;
            Engine chorus; chorus.prepare(48000, p);
            wave.assign(48000, 0); wave[0] = 0.5f; ptr[0] = wave.data();
            chorus.process(ptr, 1, int(wave.size()), p);
            float delayedEnergy = 0;
            for (int n = 1; n < int(wave.size()); ++n) delayedEnergy += std::abs(wave[n]);
            require(delayedEnergy > 0.1f, "Each doubling mode must produce delayed audio");
        }
        p = {}; p.body = 12; p.clarity = 12; p.compression = 100;
        p.space = 100; p.echo = 100; p.width = 100;
        p.bassFlavor = p.trebleFlavor = p.compFlavor = p.reverbFlavor = p.delayFlavor = p.widthFlavor = -1;
        Engine disabled; disabled.prepare(48000, p);
        wave.assign(48000, 0.4f); ptr[0] = wave.data();
        disabled.process(ptr, 1, int(wave.size()), p);
        require(std::abs(wave.back() - 0.4f) < 1e-6f, "Disabled sections must leave audio transparent");
        p = {}; p.echo = 100;
        p.mix = 0; p.input = 24; p.compression = 100;
        Engine dry; dry.prepare(48000, p);
        wave.assign(48000, 0.4f); ptr[0] = wave.data(); dry.process(ptr, 1, int(wave.size()), p);
        require(std::abs(wave.back() - 0.4f) < 1e-6f, "Mix zero must preserve dry audio");
        // Sample results must not depend on the host's block size.
        p = {}; p.compression = 67; p.space = 45; p.echo = 30; p.body = 4;
        Engine a, b; a.prepare(48000, p); b.prepare(48000, p);
        std::vector<float> one(24000), split;
        for (auto& s : one) s = random(rng);
        split = one;
        float* ap[] = {one.data()}; a.process(ap, 1, int(one.size()), p);
        for (int pos = 0; pos < int(split.size()); pos += 127) {
            float* bp[] = {split.data() + pos}; b.process(bp, 1, std::min(127, int(split.size()) - pos), p);
        }
        for (std::size_t i = 0; i < one.size(); ++i) require(one[i] == split[i], "Block size consistency");
        p = {}; p.mode = 1; p.gate = 100; p.gateFlavor = 1;
        Engine gate; gate.prepare(48000, p);
        wave.assign(96000, 0.001f); ptr[0] = wave.data(); gate.process(ptr, 1, int(wave.size()), p);
        require(std::abs(wave.back()) < 1e-7f, "Hard drum gate must suppress quiet bleed");
        p = {}; p.mode = 1; p.phaseInvert = true;
        Engine polarity; polarity.prepare(48000, p);
        wave.assign(1000, 0.25f); ptr[0] = wave.data(); polarity.process(ptr, 1, int(wave.size()), p);
        require(std::abs(wave.back() + 0.25f) < 1e-6f, "Drum polarity must invert the input");
        p = {}; p.mode = 1; p.punch = 100;
        Engine punch; punch.prepare(48000, p);
        wave.assign(4096, 0); std::fill(wave.begin(), wave.begin() + 100, 0.2f);
        ptr[0] = wave.data(); punch.process(ptr, 1, int(wave.size()), p);
        require(wave[20] > 0.3f, "Positive punch must accentuate the attack");
        p = {}; p.mode = 3; p.sub = 100; p.subFlavor = 1;
        Engine sub; sub.prepare(48000, p);
        wave.resize(96000);
        for (int n = 0; n < int(wave.size()); ++n) wave[n] = 0.4f * std::sin(float(2 * pi * 60 * n / 48000));
        ptr[0] = wave.data(); sub.process(ptr, 1, int(wave.size()), p);
        double real = 0, imag = 0;
        for (int n = 48000; n < 96000; ++n) {
            real += wave[n] * std::cos(2 * pi * 30 * n / 48000);
            imag += wave[n] * std::sin(2 * pi * 30 * n / 48000);
        }
        require(2 * std::hypot(real, imag) / 48000 > 0.05, "Bass sub must generate a lower octave from a 60 Hz tone");
        for (int mode : {1, 2, 3}) for (int variant = 0; variant < 3; ++variant) {
            p = {}; p.mode = mode; p.drumKind = variant; p.gate = 75; p.punch = 100;
            p.sub = 100; p.subFlavor = variant; p.distortion = 100; p.distortionFlavor = variant;
            p.ampStyle = variant; p.ampEnabled = true; p.width = 100; p.widthFlavor = variant;
            p.compression = 70; p.space = 40;
            Engine instrument; instrument.prepare(48000, p);
            wave.resize(48000); for (auto& s : wave) s = random(rng);
            ptr[0] = wave.data(); instrument.process(ptr, 1, int(wave.size()), p);
            for (auto s : wave) require(std::isfinite(s) && std::abs(s) < 100, "Instrument modes must remain finite");
        }
        p = {}; p.mode = 2; p.ampEnabled = true; p.ampStyle = 1;
        Engine amp; amp.prepare(48000, p);
        wave.resize(48000); for (int n = 0; n < 48000; ++n) wave[n] = 0.3f * std::sin(float(2 * pi * 440 * n / 48000));
        ptr[0] = wave.data(); amp.process(ptr, 1, int(wave.size()), p);
        require(std::abs(wave[24010] - 0.3f * std::sin(float(2 * pi * 440 * 24010 / 48000))) > 0.01f, "Guitar amplifier must process the signal");
        require(factoryPresets().size() == 26, "Factory catalog must contain ten voice and sixteen drum presets");
        int voiceCount = 0, drumCount = 0;
        for (const auto& preset : factoryPresets()) {
            const auto& s = preset.controls;
            voiceCount += s.mode == 0; drumCount += s.mode == 1;
            require(s.input == 0 && s.output == 0 && !s.phaseInvert, "Factory presets must not specify gain or polarity changes");
            require(s.mode == 0 || s.mode == 1, "Factory preset module must be voice or drums");
            require(s.compression >= 0 && s.compression <= 100 && s.gate >= 0 && s.gate <= 100 && s.mix > 0 && s.mix <= 100, "Factory controls must be in range");
            for (const auto& value : presetParameterValues(s))
                require(std::string(value.first) != "input" && std::string(value.first) != "output" && std::string(value.first) != "phaseInvert", "Loading a preset must preserve gain and polarity parameters");
            Engine presetEngine; presetEngine.prepare(48000, s);
            std::vector<float> left(12000), right(12000);
            for (auto& sample : left) sample = random(rng) * 0.2f;
            right = left; float* stereo[] = {left.data(), right.data()};
            presetEngine.process(stereo, 2, int(left.size()), s);
            for (int c = 0; c < 2; ++c) for (int n = 0; n < int(left.size()); ++n)
                require(std::isfinite(stereo[c][n]) && std::abs(stereo[c][n]) < 1, "Factory presets must remain finite on nominal-level audio");
        }
        require(voiceCount == 10 && drumCount == 16, "Factory category counts");
        std::cout << "PASS: transparency, mono/stereo, sample rates, profiles, reset, compression, echo, dry mix, block sizes, drum gate, polarity, punch, bass octave, instrument variants, guitar amplifier\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
