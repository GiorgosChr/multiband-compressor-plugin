#include "Processor.h"
#include "Editor.h"
using namespace pc;

namespace
{
param::Layout layout()
{
    param::Layout l;
    addCrossoverParameters (l, MultibandCompressorProcessor::maxBands, 4, { 120, 800, 5000, 9000, 13000 });
    for (int i = 1; i <= MultibandCompressorProcessor::maxBands; ++i)
    {
        const juce::String n (i), name = "Band " + n + " ";
        l.add (param::choice ("mode" + n, name + "Mode", { "Compress", "Expand", "Upward" }));
        l.add (param::db ("thr" + n, name + "Threshold", -72, 0, -24));
        l.add (param::number ("ratio" + n, name + "Ratio", param::skewed (1, 50, 4), 3, {}, [] (float v) { return juce::String (v, v < 10 ? 2 : 1) + ":1"; }));
        l.add (param::db ("knee" + n, name + "Knee", 0, 36, 8));
        l.add (param::db ("range" + n, name + "Range", 0, 48, 24));
        l.add (param::ms ("attack" + n, name + "Attack", 0.05f, 250, 15, i == 1 ? 25.0f : i == 2 ? 15.0f : i == 3 ? 8.0f : 4.0f));
        l.add (param::ms ("release" + n, name + "Release", 5, 2500, 150, i == 1 ? 200.0f : i == 2 ? 150.0f : i == 3 ? 110.0f : 80.0f));
        l.add (param::db ("level" + n, name + "Level", -24, 24, 0));
        l.add (param::toggle ("bypass" + n, name + "Bypass", false));
        l.add (param::toggle ("mute" + n, name + "Mute", false));
        l.add (param::toggle ("solo" + n, name + "Solo", false));
        l.add (param::toggle ("auto" + n, name + "Auto release", false));
    }
    l.add (param::choice ("phase", "Crossover phase", { "Minimum phase", "Linear phase" }));
    l.add (param::toggle ("lookOn", "Lookahead on", false));
    l.add (param::ms ("look", "Lookahead", 0, (float) MultibandCompressorProcessor::lookaheadMs, 3, 2));
    l.add (param::percent ("link", "Stereo link", 0, 100, 100));
    l.add (param::toggle ("external", "External sidechain", false));
    l.add (param::percent ("mix", "Mix", 0, 100, 100));
    l.add (param::db ("output", "Output", -24, 24, 0));
    return l;
}

std::vector<Preset> presets()
{
    return {
        { "Master, gentle", { { "bands", 4 }, { "phase", 1 }, { "thr1", -20 }, { "ratio1", 1.6f }, { "thr2", -22 }, { "ratio2", 1.5f }, { "thr3", -26 }, { "ratio3", 1.5f }, { "thr4", -32 }, { "ratio4", 1.6f }, { "range1", 4 }, { "range2", 4 }, { "range3", 4 }, { "range4", 4 } } },
        { "Tight low end",  { { "bands", 2 }, { "x1", 140 }, { "thr1", -28 }, { "ratio1", 5 }, { "attack1", 12 }, { "release1", 140 }, { "level1", 2 }, { "bypass2", 1 } } },
        { "Djent guitar bus", { { "bands", 3 }, { "x1", 190 }, { "x2", 3200 }, { "thr1", -30 }, { "ratio1", 6 }, { "attack1", 5 }, { "release1", 70 }, { "range1", 12 }, { "bypass2", 1 }, { "thr3", -34 }, { "ratio3", 2.5f }, { "range3", 6 } } },
        { "Vocal balance",  { { "bands", 3 }, { "x1", 260 }, { "x2", 4500 }, { "thr1", -30 }, { "ratio1", 3 }, { "thr2", -26 }, { "ratio2", 2.5f }, { "thr3", -36 }, { "ratio3", 4 }, { "attack3", 1 }, { "release3", 60 } } },
        { "Drum bus snap",  { { "bands", 3 }, { "x1", 130 }, { "x2", 3500 }, { "thr1", -24 }, { "ratio1", 3 }, { "attack1", 30 }, { "thr2", -24 }, { "ratio2", 3 }, { "attack2", 25 }, { "level2", -1 }, { "thr3", -34 }, { "ratio3", 2 }, { "attack3", 18 }, { "level3", 2 } } },
        { "Upward detail",  { { "bands", 3 }, { "x1", 200 }, { "x2", 4000 }, { "bypass1", 1 }, { "mode2", 2 }, { "thr2", -36 }, { "ratio2", 2 }, { "range2", 6 }, { "mode3", 2 }, { "thr3", -42 }, { "ratio3", 2 }, { "range3", 6 } } },
        { "Hiss expander",  { { "bands", 2 }, { "x1", 5000 }, { "bypass1", 1 }, { "mode2", 1 }, { "thr2", -52 }, { "ratio2", 2 }, { "range2", 18 }, { "attack2", 2 }, { "release2", 120 } } },
    };
}
}

MultibandCompressorProcessor::MultibandCompressorProcessor()
    : PluginBase ({ "Multiband Compressor", 0xffff8f5e, true, presets() }, layout()),
      bands (ref ("bands")), linear (ref ("phase")), lookOn (ref ("lookOn")), look (ref ("look")), link (ref ("link")), external (ref ("external")), mix (ref ("mix")), output (ref ("output"))
{
    for (int i = 0; i < maxBands; ++i)
    {
        const juce::String n (i + 1);
        refs[(size_t) i] = { ref ("mode" + n), ref ("thr" + n), ref ("ratio" + n), ref ("knee" + n), ref ("range" + n), ref ("attack" + n), ref ("release" + n),
                             ref ("level" + n), ref ("bypass" + n), ref ("mute" + n), ref ("solo" + n), ref ("auto" + n) };
        if (i < maxBands - 1) crossovers[(size_t) i] = ref ("x" + n);
    }
}

DynamicsSettings MultibandCompressorProcessor::settings (int band) const
{
    const auto& r = refs[(size_t) band];
    DynamicsSettings s;
    s.curve = { (DynamicsMode) r.mode.index(), r.thr, r.ratio, r.knee, r.range };
    s.attackMs = r.attack;
    s.releaseMs = r.release;
    s.autoRelease = r.autoRelease.on();
    s.link = link * 0.01;
    // bridge the gaps between the crests of the lowest note a band can carry
    s.decayMs = band == 0 ? 10.0 : 3.0;
    s.holdMs = band == 0 ? 10.0 : 2.0;
    return s;
}

int MultibandCompressorProcessor::latency() const
{
    return (lookOn.on() ? (int) std::lround (lookaheadMs * 0.001 * rate) : 0) + (linear.on() ? bank.linearLatency() : 0);
}

void MultibandCompressorProcessor::updateCrossovers() noexcept
{
    std::array<double, maxBands> freqs {};
    for (size_t i = 0; i < crossovers.size(); ++i) freqs[i] = crossovers[i];
    bank.set (linear.on(), (int) bands, freqs.data(), isNonRealtime());
    keyBank.set (linear.on(), (int) bands, freqs.data(), isNonRealtime());
}

void MultibandCompressorProcessor::prepare (double sr, int)
{
    rate = sr;
    bank.prepare (sr, true);
    keyBank.prepare (sr, true);
    updateCrossovers();   // the first call designs kernels and starts the design threads: not for the audio thread
    const auto longest = (int) (lookaheadMs * 0.001 * sr) + 1;
    for (size_t b = 0; b < maxBands; ++b)
    {
        dynamics[b].prepare (sr);
        for (auto& d : delay[b]) d.prepare (longest);
        for (auto& d : keyDelay[b]) d.prepare (longest);
        levels[b].prepare (sr);
        levels[b].snap (refs[b].mute.on() ? 0.0 : dbToGain (refs[b].level));
    }
    gain.prepare (sr); wet.prepare (sr);
    gain.snap (dbToGain (output)); wet.snap (mix * 0.01);
}

void MultibandCompressorProcessor::clear()
{
    bank.reset(); keyBank.reset();
    for (auto& d : dynamics) d.reset();
    for (auto* set : { &delay, &keyDelay }) for (auto& pair : *set) for (auto& d : pair) d.clear();
}

void MultibandCompressorProcessor::render (juce::AudioBuffer<double>& audio, const juce::AudioBuffer<double>* side)
{
    const auto n = audio.getNumSamples(), channels = audio.getNumChannels();
    updateCrossovers();
    const auto keyed = external.on() && side != nullptr;
    double input[chunk] {};
    for (int ch = 0; ch < channels; ++ch) for (int i = 0; i < n; ++i) input[i] = std::max (input[i], std::abs (audio.getSample (ch, i)));

    bank.process (audio.getArrayOfReadPointers(), channels, n);
    if (keyed) keyBank.process (side->getArrayOfReadPointers(), channels, n);
    audio.clear();

    const auto count = bank.numBands();
    auto anySolo = false;
    for (int b = 0; b < count; ++b) anySolo |= refs[(size_t) b].solo.on();
    const auto fixed = (int) std::lround (lookaheadMs * 0.001 * rate), wait = std::max (0, fixed - (int) std::lround (look * 0.001 * rate));
    const auto early = lookOn.on();
    wet.set (mix * 0.01);
    double wetBlock[chunk];
    for (int i = 0; i < n; ++i) wetBlock[i] = wet.next();
    double deepest[chunk] {};

    for (int b = 0; b < count; ++b)
    {
        const auto s = (size_t) b;
        const auto& r = refs[s];
        dynamics[s].set (settings (b));
        levels[s].set (r.mute.on() || (anySolo && ! r.solo.on()) ? 0.0 : dbToGain (r.level));
        const auto off = r.bypass.on();
        auto extreme = 0.0;
        for (int i = 0; i < n; ++i)
        {
            double k[2] {}, db[2] {};
            for (int ch = 0; ch < channels; ++ch)
            {
                k[ch] = keyed ? keyBank.band (b, ch)[i] : bank.band (b, ch)[i];
                if (early) k[ch] = keyDelay[s][(size_t) ch].process (k[ch], wait);
            }
            dynamics[s].tick (k, channels, db);
            if (off) db[0] = db[1] = 0.0;
            const auto level = levels[s].next();
            for (int ch = 0; ch < channels; ++ch)
            {
                auto x = bank.band (b, ch)[i];
                if (early) x = delay[s][(size_t) ch].process (x, fixed);
                // mixing inside the band keeps dry and wet in phase whatever the crossovers do
                audio.getWritePointer (ch)[i] += x * (1.0 + wetBlock[i] * (dbToGain (db[ch]) * level - 1.0));
                if (std::abs (db[ch]) > std::abs (extreme)) extreme = db[ch];
                if (std::abs (db[ch]) > std::abs (deepest[i])) deepest[i] = db[ch];
            }
        }
        live[s].store ((float) extreme, std::memory_order_relaxed);
    }

    gain.set (dbToGain (output));
    for (int i = 0; i < n; ++i)
    {
        const auto g = gain.next();
        double out = 0;
        for (int ch = 0; ch < channels; ++ch) { audio.getWritePointer (ch)[i] *= g; out = std::max (out, std::abs (audio.getSample (ch, i))); }
        scopeTick (input[i], out, deepest[i]);
    }
}

juce::AudioProcessorEditor* MultibandCompressorProcessor::createEditor() { return new MultibandCompressorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MultibandCompressorProcessor(); }
