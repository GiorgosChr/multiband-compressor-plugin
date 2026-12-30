#include "Editor.h"
using namespace pc;

MultibandCompressorEditor::MultibandCompressorEditor (MultibandCompressorProcessor& p)
    : EditorBase (p, 1080, 680, 940, 560),
      graph (p, MultibandCompressorProcessor::maxBands, MultibandCompressorProcessor::bandIds(), "level"),
      transfer (p, [this, &p] (double l) { return p.settings (graph.selected).curve (l); }), mode (p, "mode1"), phase (p, "phase"),
      threshold (p, "thr1", "Threshold"), ratio (p, "ratio1", "Ratio"), knee (p, "knee1", "Knee"), range (p, "range1", "Range"), attack (p, "attack1", "Attack"), release (p, "release1", "Release"), level (p, "level1", "Level"),
      look (p, "look", "Lookahead"), link (p, "link", "Stereo link"), mix (p, "mix", "Mix"), output (p, "output", "Output"),
      bypassBand (p, "bypass1", "Bypass band"), mute (p, "mute1", "Mute"), solo (p, "solo1", "Solo"), autoRelease (p, "auto1", "Auto release"), lookOn (p, "lookOn", "Lookahead"), external (p, "external", "External sidechain")
{
    for (auto* c : std::initializer_list<juce::Component*> { &graph, &transfer, &title, &mode, &phase, &threshold, &ratio, &knee, &range, &attack, &release, &level, &look, &link, &mix, &output,
             &bypassBand, &mute, &solo, &autoRelease, &lookOn, &external })
        addAndMakeVisible (c);
    title.setFont (theme::font (14.0f, true));
    graph.liveGain = [&p] (int b) { return (double) p.live[(size_t) b].load(); };
    graph.onSelect = [this] (int i) { bandSelected (i); };
    bandSelected (0);
    open();
}

void MultibandCompressorEditor::bandSelected (int i)
{
    const juce::String n (i + 1);
    const auto c = theme::band (i);
    const std::pair<Knob*, const char*> knobs[] { { &threshold, "thr" }, { &ratio, "ratio" }, { &knee, "knee" }, { &range, "range" }, { &attack, "attack" }, { &release, "release" }, { &level, "level" } };
    for (auto [k, id] : knobs) { k->bind (id + n); k->setColour (c); }
    const std::pair<Toggle*, const char*> toggles[] { { &bypassBand, "bypass" }, { &mute, "mute" }, { &solo, "solo" }, { &autoRelease, "auto" } };
    for (auto [t, id] : toggles) t->bind (id + n);
    mode.bind ("mode" + n);
    title.setText ("Band " + n, juce::dontSendNotification);
    title.setColour (juce::Label::textColourId, c);
}

void MultibandCompressorEditor::refresh()
{
    look.setEnabled (lookOn.getToggleState());
    graph.refresh();
    transfer.refresh();
}

void MultibandCompressorEditor::layoutBody (juce::Rectangle<int> r)
{
    auto strip = r.removeFromBottom (232).withTrimmedTop (10);
    graph.setBounds (r);
    transfer.setBounds (strip.removeFromRight (strip.getHeight()));
    strip.removeFromRight (12);
    auto head = strip.removeFromTop (28);
    title.setBounds (head.removeFromLeft (76));
    mode.setBounds (head.removeFromLeft (260)); head.removeFromLeft (10);
    layoutRow (head, { &bypassBand, &mute, &solo, &autoRelease }, 4);
    strip.removeFromTop (6);
    layoutRow (strip.removeFromTop (100), { &threshold, &ratio, &knee, &range, &attack, &release, &level }, 4);
    layoutRow (strip, { &look, &link, &mix, &output }, 4);
}

void MultibandCompressorEditor::layoutFooter (juce::Rectangle<int> r)
{
    phase.setBounds (r.removeFromLeft (250)); r.removeFromLeft (10);
    lookOn.setBounds (r.removeFromLeft (100)); r.removeFromLeft (6);
    external.setBounds (r.removeFromLeft (150));
}
