#pragma once
#include <plugin_core/plugin_core.h>

class MultibandCompressorProcessor : public pc::PluginBase
{
public:
    static constexpr int maxBands = 6;
    static constexpr double lookaheadMs = 10.0;
    static juce::StringArray bandIds() { return { "mode", "thr", "ratio", "knee", "range", "attack", "release", "level", "bypass", "mute", "solo", "auto" }; }

    MultibandCompressorProcessor();
    void prepare (double, int) override;
    void clear() override;
    void render (juce::AudioBuffer<double>&, const juce::AudioBuffer<double>*) override;
    int latency() const override;
    int maxLatency() const override { return bank.linearLatency() + (int) (lookaheadMs * 0.001 * rate) + 2; }
    juce::AudioProcessorEditor* createEditor() override;

    pc::DynamicsSettings settings (int band) const;
    std::array<std::atomic<float>, maxBands> live {};   // momentary gain in dB

private:
    void updateCrossovers() noexcept;
    struct Refs { pc::ParamRef mode, thr, ratio, knee, range, attack, release, level, bypass, mute, solo, autoRelease; };
    std::array<Refs, maxBands> refs;
    std::array<pc::ParamRef, maxBands - 1> crossovers;
    pc::ParamRef bands, linear, lookOn, look, link, external, mix, output;
    double rate = 48000;
    pc::CrossoverBank<maxBands, chunk> bank, keyBank;
    std::array<pc::Dynamics, maxBands> dynamics;
    std::array<std::array<pc::Delay, 2>, maxBands> delay, keyDelay;
    std::array<pc::Ramp, maxBands> levels;
    pc::Ramp gain, wet;
};
