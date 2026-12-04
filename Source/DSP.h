#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace refugio {
constexpr double pi = 3.14159265358979323846;
inline float gain(float db) { return std::pow(10.0f, db / 20.0f); }
struct Controls {
    int mode = 0;
    float input = 0, body = 0, clarity = 0, compression = 0, character = 0;
    float space = 0, echo = 0, mix = 100, output = 0;
    float width = 0;
    int bassFlavor = 0, trebleFlavor = 0, compFlavor = 0;
    int reverbFlavor = 0, delayFlavor = 1, widthFlavor = 0;
    bool tempoSync = true;
    float bpm = 120;
    float gate = 0, punch = 0, distortion = 0, sub = 0;
    int drumKind = 0, gateFlavor = 0, distortionFlavor = 0, subFlavor = 1;
    int ampStyle = 0;
    bool ampEnabled = false, phaseInvert = false;
};
struct Profile { float low, high, attackMs, releaseMs, ratio, delayMs; };
inline Profile profile(int mode) {
    static constexpr Profile profiles[] = {
        {220, 4500, 8, 110, 3, 300},
        {100, 6000, 25, 100, 4, 160},
        {250, 3500, 15, 140, 3, 260},
        {140, 2200, 18, 180, 4, 210}
    };
    return profiles[std::clamp(mode, 0, 3)];
}
class Smooth {
    float value = 0, coefficient = 0;
public:
    void prepare(double sr, float initial) { value = initial; coefficient = float(std::exp(-1.0 / (sr * 0.02))); }
    float next(float target) { return value = target + coefficient * (value - target); }
};
class Ring {
    std::vector<float> data;
    std::size_t pos = 0;
public:
    void prepare(int size) { data.assign(std::max(1, size), 0); pos = 0; }
    void clear() { std::fill(data.begin(), data.end(), 0.0f); pos = 0; }
    float read(int lag) const {
        auto n = data.size();
        auto delay = std::size_t(std::clamp(lag, 1, int(n)));
        return data[(pos + n - delay) % n];
    }
    float readFractional(float lag) const {
        lag = std::clamp(lag, 1.0f, float(data.size() - 1));
        const int whole = int(lag);
        const float fraction = lag - float(whole);
        return read(whole) * (1 - fraction) + read(whole + 1) * fraction;
    }
    void push(float v) { data[pos] = v; pos = (pos + 1) % data.size(); }
};
// All memory is allocated in prepare(), never on the audio thread.
class Engine {
    double sr = 48000;
    std::array<float, 2> low{}, highLow{}, sibilanceLow{};
    float envelope = 0, reduction = 0;
    std::array<Smooth, 15> smooth;
    float gateEnvelope = 0, gateGain = 1, fastEnvelope = 0, slowEnvelope = 0;
    int gateHold = 0;
    float subInput = 0, subEnvelope = 0, subTone = 0, subTone2 = 0;
    bool subArmed = false, subPositive = false;
    std::array<float, 2> ampLow{}, ampHigh{}, ampHigh2{}, distortionDc{};
    std::array<Ring, 2> delays;
    std::array<Ring, 2> modulation;
    float phase = 0;
    std::array<std::array<Ring, 4>, 2> combs;
    std::array<std::array<float, 4>, 2> damp{};
    static constexpr float combMs[4] = {29.7f, 37.1f, 41.1f, 43.7f};
public:
    void prepare(double sampleRate, const Controls& p = {}) {
        sr = std::clamp(sampleRate, 8000.0, 384000.0);
        const float initial[] = {p.input, p.bassFlavor >= 0 ? p.body : 0.0f,
            p.trebleFlavor >= 0 ? p.clarity : 0.0f, p.compFlavor >= 0 ? p.compression : 0.0f,
            p.mode == 0 ? p.character : 0.0f, p.mode != 3 && p.reverbFlavor >= 0 ? p.space : 0.0f,
            p.mode != 3 && (p.mode != 1 || p.drumKind == 5) && p.delayFlavor >= 0 ? p.echo : 0.0f,
            p.mix, p.output, p.mode != 1 && p.widthFlavor >= 0 ? p.width : 0.0f,
            p.mode == 1 && p.drumKind != 5 && p.gateFlavor >= 0 ? p.gate : 0.0f,
            p.mode == 1 ? p.punch : 0.0f,
            (p.mode == 2 || p.mode == 3) && p.distortionFlavor >= 0 ? p.distortion : 0.0f,
            p.mode == 3 && p.subFlavor >= 0 ? p.sub : 0.0f, p.mode == 1 && p.phaseInvert ? -1.0f : 1.0f};
        for (int k = 0; k < 15; ++k) smooth[k].prepare(sr, initial[k]);
        for (int c = 0; c < 2; ++c) {
            delays[c].prepare(int(sr * 4.1));
            modulation[c].prepare(int(sr * 0.08));
            for (int k = 0; k < 4; ++k) combs[c][k].prepare(int(sr * 0.16));
        }
        reset();
    }
    void reset() {
        low = {}; highLow = {}; sibilanceLow = {}; damp = {};
        envelope = reduction = phase = 0;
        gateEnvelope = fastEnvelope = slowEnvelope = subInput = subEnvelope = subTone = subTone2 = 0;
        gateGain = 1; gateHold = 0; subArmed = subPositive = false;
        ampLow = {}; ampHigh = {}; ampHigh2 = {}; distortionDc = {};
        for (int c = 0; c < 2; ++c) { delays[c].clear(); modulation[c].clear(); for (auto& comb : combs[c]) comb.clear(); }
    }
    float gainReductionDb() const { return reduction; }
    void process(float* const* audio, int channels, int samples, const Controls& p) {
        if (channels < 1 || samples < 1) return;
        auto pr = profile(p.mode);
        if (p.mode == 1) {
            static constexpr Profile drums[] = {
                {70, 3500, 24, 100, 4, 160}, {190, 5000, 15, 120, 4, 160},
                {120, 4500, 20, 180, 4, 160}, {300, 8500, 25, 180, 2.5f, 160},
                {150, 6000, 30, 250, 5, 160}, {450, 6500, 12, 100, 3, 160}};
            pr = drums[std::clamp(p.drumKind, 0, 5)];
        }
        static constexpr float lowFactors[] = {0.55f, 1.0f, 1.8f};
        static constexpr float highFactors[] = {0.65f, 1.0f, 1.5f};
        const float al = float(std::exp(-2 * pi * pr.low * lowFactors[std::clamp(p.bassFlavor, 0, 2)] / sr));
        const float ah = float(std::exp(-2 * pi * std::min(pr.high * highFactors[std::clamp(p.trebleFlavor, 0, 2)], float(sr * 0.4)) / sr));
        const float as = float(std::exp(-2 * pi * 6000 / sr));
        const int compressionFlavor = std::clamp(p.compFlavor, 0, 2);
        const float attackMs = compressionFlavor == 0 ? pr.attackMs : (compressionFlavor == 1 ? 2.0f : 0.7f);
        const float releaseMs = compressionFlavor == 2 ? 220.0f : pr.releaseMs;
        const float attack = float(std::exp(-1.0 / (sr * attackMs / 1000)));
        const float release = float(std::exp(-1.0 / (sr * releaseMs / 1000)));
        const float maxRatio = compressionFlavor == 0 ? pr.ratio : (compressionFlavor == 1 ? 6.0f : 12.0f);
        const int rf = std::clamp(p.reverbFlavor, 0, 2);
        const float roomScale = rf == 0 ? 1.0f : (rf == 1 ? 2.8f : 1.7f);
        const float roomFeedback = rf == 0 ? 0.65f : (rf == 1 ? 0.79f : 0.73f);
        const int wf = std::clamp(p.widthFlavor, 0, 2);
        const bool bassFlanger = p.mode == 3 && wf == 2;
        const float modulationHz = bassFlanger ? 0.3f : (wf == 0 ? 0.45f : (wf == 1 ? 0.7f : 1.1f));
        const float modulationDepth = bassFlanger ? 1.5f : (wf == 0 ? 1.2f : (wf == 1 ? 3.5f : 6.0f));
        const float divisions[] = {0.25f, 0.5f, 1.0f};
        const float delayMs = p.tempoSync ? 60000.0f / std::clamp(p.bpm, 20.0f, 400.0f)
            * (p.mode == 1 && p.drumKind == 5 && p.delayFlavor == 1 ? 0.75f : divisions[std::clamp(p.delayFlavor, 0, 2)]) : pr.delayMs;
        const float gateAttack = float(std::exp(-1.0 / (sr * 0.001)));
        const float gateRelease = float(std::exp(-1.0 / (sr * (p.drumKind == 2 ? 0.22 : 0.13))));
        const float detectorRelease = float(std::exp(-1.0 / (sr * 0.045)));
        const float slow = float(std::exp(-1.0 / (sr * 0.045)));
        const float fast = float(std::exp(-1.0 / (sr * 0.0015)));
        const float subA = float(std::exp(-2 * pi * 110 / sr));
        const float subB = float(std::exp(-2 * pi * 80 / sr));
        const float subRelease = float(std::exp(-1.0 / (sr * 0.12)));
        const float dcA = float(std::exp(-2 * pi * 18 / sr));
        const float ampHp = float(std::exp(-2 * pi * 65 / sr));
        const float ampLp = float(std::exp(-2 * pi * (p.ampStyle == 2 ? 3800 : 5200) / sr));
        channels = std::clamp(channels, 1, 2);
        for (int n = 0; n < samples; ++n) {
            const float in = gain(smooth[0].next(p.input));
            const float body = gain(smooth[1].next(p.bassFlavor < 0 ? 0.0f : p.body)) - 1;
            const float clarity = gain(smooth[2].next(p.trebleFlavor < 0 ? 0.0f : p.clarity)) - 1;
            const float comp = smooth[3].next(p.compFlavor < 0 ? 0.0f : p.compression) * 0.01f;
            const float character = smooth[4].next(p.mode == 0 ? p.character : 0.0f) * 0.01f;
            const float space = smooth[5].next(p.reverbFlavor < 0 || p.mode == 3 ? 0.0f : p.space) * 0.01f;
            const float echo = smooth[6].next(p.delayFlavor < 0 || p.mode == 3 || (p.mode == 1 && p.drumKind != 5) ? 0.0f : p.echo) * 0.01f;
            const float wet = smooth[7].next(p.mix) * 0.01f;
            const float out = gain(smooth[8].next(p.output));
            const float width = smooth[9].next(p.widthFlavor < 0 || p.mode == 1 ? 0.0f : p.width) * 0.01f;
            const float gate = smooth[10].next(p.mode == 1 && p.drumKind != 5 && p.gateFlavor >= 0 ? p.gate : 0.0f) * 0.01f;
            const float punch = smooth[11].next(p.mode == 1 ? p.punch : 0.0f) * 0.01f;
            const float distortion = smooth[12].next((p.mode == 2 || p.mode == 3) && p.distortionFlavor >= 0 ? p.distortion : 0.0f) * 0.01f;
            const float sub = smooth[13].next(p.mode == 3 && p.subFlavor >= 0 ? p.sub : 0.0f) * 0.01f;
            const float polarity = smooth[14].next(p.mode == 1 && p.phaseInvert ? -1.0f : 1.0f);
            std::array<float, 2> dry{}, x{};
            float peak = 0;
            for (int c = 0; c < channels; ++c) {
                dry[c] = audio[c][n] * polarity; x[c] = dry[c] * in;
                low[c] = al * low[c] + (1 - al) * x[c];
                highLow[c] = ah * highLow[c] + (1 - ah) * x[c];
                x[c] += body * low[c] + clarity * (x[c] - highLow[c]);
                peak = std::max(peak, std::abs(x[c]));
            }
            gateEnvelope = peak > gateEnvelope ? gateAttack * gateEnvelope + (1 - gateAttack) * peak
                : detectorRelease * gateEnvelope + (1 - detectorRelease) * peak;
            const float gateThreshold = gain(-60 + 45 * gate);
            if (gateEnvelope > gateThreshold) gateHold = int(sr * 0.035);
            else if (gateHold > 0) --gateHold;
            const float gateTarget = gate < 0.00001f || gateHold > 0 ? 1.0f
                : (p.gateFlavor == 1 ? 0.0f : 0.05f);
            const float gateCoefficient = gateTarget > gateGain ? gateAttack : gateRelease;
            gateGain = gateTarget + gateCoefficient * (gateGain - gateTarget);
            fastEnvelope = fast * fastEnvelope + (1 - fast) * peak;
            slowEnvelope = slow * slowEnvelope + (1 - slow) * peak;
            const float transient = std::clamp((fastEnvelope - slowEnvelope) / (slowEnvelope + 0.001f), 0.0f, 1.0f);
            const float punchGain = std::max(0.15f, 1 + punch * transient * (punch >= 0 ? 2.0f : 0.85f));
            const float ec = peak > envelope ? attack : release;
            envelope = ec * envelope + (1 - ec) * peak;
            const float level = 20 * std::log10(std::max(envelope, 1.0e-9f));
            const float threshold = -6 - 30 * comp;
            const float ratio = 1 + (maxRatio - 1) * comp;
            reduction = std::max(0.0f, level - threshold) * (1 - 1 / ratio);
            const float cg = gain(-reduction);
            // Linked mono detector keeps the added bass octave centred.
            const float mono = channels == 2 ? (x[0] + x[1]) * 0.5f : x[0];
            subInput = subA * subInput + (1 - subA) * mono;
            subEnvelope = std::abs(subInput) > subEnvelope ? std::abs(subInput)
                : subRelease * subEnvelope + (1 - subRelease) * std::abs(subInput);
            if (subInput < -0.002f) subArmed = true;
            if (subArmed && subInput > 0.002f) { subPositive = !subPositive; subArmed = false; }
            const float octave = subEnvelope > 0.002f ? (subPositive ? subEnvelope : -subEnvelope) : 0.0f;
            subTone = subB * subTone + (1 - subB) * octave;
            subTone2 = subB * subTone2 + (1 - subB) * subTone;
            const float subSignal = p.subFlavor == 0 ? subInput * 0.65f
                : (p.subFlavor == 1 ? subTone2 : subTone2 * 0.7f + subInput * 0.35f);
            for (int c = 0; c < channels; ++c) {
                x[c] *= cg * gateGain * punchGain;
                if (p.mode == 2 || p.mode == 3) {
                    const bool amp = p.mode == 2 && p.ampEnabled;
                    const float baseDrive = amp ? (p.ampStyle == 0 ? 1.8f : (p.ampStyle == 1 ? 6.0f : 18.0f)) : 1.0f;
                    const float d = baseDrive + distortion * (p.mode == 3 ? 14 : 22);
                    float shaped;
                    if (p.distortionFlavor == 1) shaped = (std::tanh((x[c] + 0.1f) * d) - std::tanh(0.1f * d)) / std::sqrt(d);
                    else if (p.distortionFlavor == 2) shaped = std::clamp(x[c] * d, -0.9f, 0.9f) / std::sqrt(d);
                    else shaped = std::tanh(x[c] * d) / std::sqrt(d);
                    float nonlinear = amp ? shaped : x[c] + distortion * (shaped - x[c]);
                    distortionDc[c] = dcA * distortionDc[c] + (1 - dcA) * nonlinear;
                    if (amp || distortion > 0.00001f) nonlinear -= distortionDc[c];
                    if (amp) {
                        ampLow[c] = ampHp * ampLow[c] + (1 - ampHp) * nonlinear;
                        nonlinear -= ampLow[c];
                        ampHigh[c] = ampLp * ampHigh[c] + (1 - ampLp) * nonlinear;
                        ampHigh2[c] = ampLp * ampHigh2[c] + (1 - ampLp) * ampHigh[c];
                        nonlinear = ampHigh2[c];
                    }
                    x[c] = nonlinear + sub * subSignal * cg * 0.8f;
                }
                sibilanceLow[c] = as * sibilanceLow[c] + (1 - as) * x[c];
                // Voice: automatic HF attenuation tied to Character. Other modes: coloration.
                if (p.mode == 0) {
                    const float hf = x[c] - sibilanceLow[c];
                    const float amount = character * std::clamp((std::abs(hf) - 0.04f) * 8, 0.0f, 0.75f);
                    x[c] -= hf * amount;
                }
                const float drive = 1 + character * 4;
                const float coloured = std::tanh(x[c] * drive) / drive;
                x[c] += character * (coloured - x[c]);
                const int lag = int(sr * (delayMs + (p.tempoSync ? 0 : c * 19)) / 1000);
                const float delayed = delays[c].read(lag);
                delays[c].push(x[c] + delayed * 0.32f);
                float reverb = 0;
                for (int k = 0; k < 4; ++k) {
                    const int delay = int(sr * (combMs[k] + c * 1.7f) * roomScale / 1000);
                    const float v = combs[c][k].read(delay);
                    damp[c][k] = 0.6f * damp[c][k] + 0.4f * v;
                    combs[c][k].push(x[c] * 0.25f + roomFeedback * damp[c][k]);
                    reverb += v;
                }
                modulation[c].push(x[c]);
                const float offset = c == 0 ? 0.0f : float(pi * 0.5);
                const float modulationMs = (bassFlanger ? 4.0f : 22.0f) + modulationDepth * std::sin(phase + offset);
                const float doubled = modulation[c].readFractional(float(sr * modulationMs / 1000));
                const float processed = x[c] + delayed * echo * 0.6f + reverb * space * 0.6f + doubled * width * 0.55f;
                audio[c][n] = (dry[c] + wet * (processed - dry[c])) * out;
            }
            phase += float(2 * pi * modulationHz / sr);
            if (phase >= float(2 * pi)) phase -= float(2 * pi);
        }
    }
};
} // namespace refugio
