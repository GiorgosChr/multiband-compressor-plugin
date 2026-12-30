#include "TestKit.h"
#include "Processor.h"
using namespace pc;

using P = MultibandCompressorProcessor;
std::unique_ptr<PluginBase> createPlugin() { return std::make_unique<P>(); }
static tk::Settings open (int bands, float phase = 0)
{
    tk::Settings s { { "bands", (float) bands }, { "phase", phase } };
    for (int i = 1; i <= P::maxBands; ++i) s.push_back ({ "bypass" + juce::String (i), 1.f });
    return s;
}
std::vector<tk::Settings> transparentSettings()
{
    auto a = open (1), b = open (4, 1), c = open (6, 1);
    c.push_back ({ "lookOn", 1.f });
    return { a, b, c };
}
sig::Stereo showcaseSignal (double sr, double s) { return sig::mix (sr, s, 0.7); }
void showcase (PluginBase& p)
{
    tk::set (p, { { "bands", 4.f }, { "x1", 110.f }, { "x2", 700.f }, { "x3", 5200.f }, { "thr1", -30.f }, { "ratio1", 4.f }, { "level1", 3.f }, { "thr2", -34.f }, { "level2", 1.f }, { "thr3", -44.f }, { "ratio3", 3.f }, { "level3", 2.f },
                  { "thr4", -46.f }, { "ratio4", 4.f }, { "level4", 4.f } });
}

TEST ("Recombined bands are flat")
{
    for (int bands : { 2, 3, 4, 6 })
        for (auto sr : { 44100.0, 96000.0, 192000.0 })
        {
            P p;
            tk::set (p, open (bands));
            // an impulse gives the full response in one render
            const auto n = 1 << 16;
            const auto out = tk::render (p, tk::both (sig::impulse (n)), sr).out.l;
            std::vector<std::complex<double>> a (out.begin(), out.end());
            sig::fft (a);
            double worst = 0;
            for (int i = (int) (20 * n / sr); i < 20000 * n / sr; ++i) worst = std::max (worst, std::abs (gainToDb (std::abs (a[(size_t) i]))));
            tk::below ("Minimum phase, " + juce::String (bands) + " bands, " + juce::String (sr / 1000, 1) + " kHz: deviation from 0 dB, 20 Hz - 20 kHz", worst, 0.001, "dB");
        }
    for (int bands : { 2, 6 })
        for (auto sr : { 44100.0, 192000.0 })
        {
            P p;
            tk::set (p, open (bands, 1));
            const auto in = sig::mix (sr, 1.0);
            const auto out = tk::render (p, in, sr).out;
            const auto lat = p.getLatencySamples();
            double d = 0;
            for (int i = lat; i < in.size(); ++i) d = std::max (d, std::abs (out.l[(size_t) i] - in.l[(size_t) (i - lat)]));
            tk::below ("Linear phase, " + juce::String (bands) + " bands, " + juce::String (sr / 1000, 1) + " kHz: difference to the delayed input", gainToDb (d), -110, "dBFS");
        }
}

TEST ("Crossover isolation and slopes")
{
    // solo the middle band of three (200 Hz - 2 kHz) and compare with the Linkwitz-Riley law; the
    // minimum-phase crossover follows it on the bilinear (tan-warped) frequency axis
    for (float phase : { 0.f, 1.f })
        for (auto f : { 25.0, 50.0, 200.0, 632.0, 2000.0, 8000.0 })
        {
            P p;
            auto s = open (3, phase);
            s.push_back ({ "x1", 200.f }); s.push_back ({ "x2", 2000.f }); s.push_back ({ "solo2", 1.f });
            tk::set (p, s);
            auto axis = [&] (double hz) { return phase > 0 ? hz : std::tan (pi * hz / 48000); };
            auto lowPass = [&] (double fc) { return 1 / (1 + std::pow (axis (f) / axis (fc), 4)); };
            const auto want = phase > 0 ? lowPass (2000) - lowPass (200) : lowPass (2000) * (1 - lowPass (200));
            tk::near (juce::String (phase > 0 ? "Linear" : "Minimum") + " phase, band 200 Hz - 2 kHz: level at " + juce::String (f, 0) + " Hz", gainToDb (std::abs (tk::response (p, f, 48000, 0.5))), gainToDb (want), 0.1, "dB");
        }
}

TEST ("Bands compress independently")
{
    for (float phase : { 0.f, 1.f })
    {
        P p;
        tk::set (p, { { "bands", 3.f }, { "x1", 200.f }, { "x2", 2000.f }, { "phase", phase }, { "thr1", -30.f }, { "ratio1", 4.f }, { "knee1", 0.f }, { "thr2", 0.f }, { "thr3", 0.f }, { "attack1", 1.f }, { "release1", 300.f } });
        const auto n = 48000 * 3;
        const auto low = sig::sine (50, dbToGain (-10), 48000, n), mid = sig::sine (700, 0.1, 48000, n), high = sig::sine (9000, 0.1, 48000, n);
        sig::Mono x ((size_t) n);
        for (size_t i = 0; i < x.size(); ++i) x[i] = low[i] + mid[i] + high[i];
        const auto out = tk::render (p, tk::both (x), 48000).out.l;
        auto change = [&] (double f, double a) { return gainToDb (std::abs (sig::tone (out, f, 48000, 96000, 40000)) / a); };
        const juce::String tag = phase > 0 ? "Linear phase: " : "Minimum phase: ";
        tk::near (tag + "50 Hz at -10 dBFS, threshold -30, 4:1", change (50, dbToGain (-10)), -15, 0.3, "dB");
        tk::near (tag + "700 Hz untouched", change (700, 0.1), 0, 0.1, "dB");
        tk::near (tag + "9 kHz untouched", change (9000, 0.1), 0, 0.05, "dB");
    }
}

TEST ("Modes: expansion and upward compression")
{
    auto gain = [] (int mode, double level)
    {
        P p;
        tk::set (p, { { "bands", 1.f }, { "mode1", (float) mode }, { "thr1", -30.f }, { "ratio1", 2.f }, { "knee1", 0.f }, { "range1", 12.f }, { "attack1", 1.f }, { "release1", 200.f } });
        const auto x = sig::sine (1000, dbToGain (level), 48000, 144000);
        return gainToDb (sig::rms (tk::render (p, tk::both (x), 48000).out.l, 120000) / sig::rms (x, 120000));
    };
    tk::near ("Expand 1:2, 6 dB below threshold", gain (1, -36), -6, 0.6, "dB");
    tk::near ("Expand, far below: stops at the range", gain (1, -60), -12, 0.1, "dB");
    tk::near ("Expand, above threshold", gain (1, -20), 0, 0.05, "dB");
    tk::near ("Upward 2:1, 10 dB below threshold", gain (2, -40), 5, 0.3, "dB");
    tk::near ("Upward, far below: stops at the range", gain (2, -65), 12, 0.3, "dB");
    tk::near ("Upward, silence is not lifted (-95 dBFS)", gain (2, -95), 0, 0.05, "dB");
}

TEST ("Mix, mute and parallel phase")
{
    // half mix of a flat but phase-shifting crossover must not comb
    P p;
    auto s = open (6);
    s.push_back ({ "mix", 50.f });
    tk::set (p, s);
    double worst = 0;
    for (auto f : { 60.0, 120.0, 400.0, 800.0, 2500.0, 5000.0, 9000.0, 13000.0 }) worst = std::max (worst, std::abs (gainToDb (std::abs (tk::response (p, f, 48000)))));
    tk::below ("50 % mix, six bypassed bands: deviation from 0 dB", worst, 0.01, "dB");
    P q;
    tk::set (q, open (1));
    tk::set (q, { { "mute1", 1.f } });
    const auto in = sig::mix (48000, 1);
    tk::below ("Muted band", gainToDb (sig::peak (tk::render (q, in, 48000).out.l, 4800)), -190, "dBFS");
}

TEST ("Moving crossovers and changing the band count")
{
    // sub-bass tone, crossovers swept hard: clicks would appear above 3 kHz
    for (float phase : { 0.f, 1.f })
    {
        P p;
        tk::set (p, open (4, phase));
        const auto x = sig::sine (60, 0.5, 48000, 96000);
        const auto out = tk::render (p, tk::both (x), 48000, { 256 }, nullptr, [&] (int at)
        {
            const auto t = at / 48000.0;
            tk::set (p, { { "x1", (float) (120 * std::exp2 (std::sin (t * 9))) }, { "x2", (float) (900 * std::exp2 (std::sin (t * 7))) } });
        }).out;
        auto y = out.l;
        const auto hp = FilterDesign::make ({ FilterType::lowCut, 3000, 0, 0.7071, 8 }, 48000);
        for (int s = 0; s < hp.count; ++s) { SvfState st; st.process (y.data(), (int) y.size(), hp.sections[(size_t) s]); }
        tk::below (juce::String (phase > 0 ? "Linear" : "Minimum") + " phase, two crossovers sweeping +/- 1 octave: residue above 3 kHz", gainToDb (sig::peak (y, 24000)), -70, "dBFS");
    }
    P p;
    tk::set (p, open (2));
    const auto out = tk::render (p, tk::both (sig::sine (60, 0.5, 48000, 96000)), 48000, { 256 }, nullptr, [&] (int at) { if (at >= 48000) tk::set (p, { { "bands", 5.f } }); }).out;
    double jump = 0; for (size_t i = 24001; i < out.l.size(); ++i) jump = std::max (jump, std::abs (out.l[i] - out.l[i - 1]));
    tk::below ("Two to five bands while playing: largest sample step (the tone itself: 0.004)", jump, 0.012);
}

TEST ("CPU: six bands, linear phase, lookahead")
{
    P p;
    tk::set (p, { { "bands", 6.f }, { "phase", 1.f }, { "lookOn", 1.f } });
    const auto r = tk::render (p, sig::mix (48000, 4), 48000);
    tk::below ("Stereo, 48 kHz: share of one core", 100 * r.seconds / 4, 12, "%");
}
