#pragma once
#include "Processor.h"

class MultibandCompressorEditor : public pc::EditorBase
{
public:
    explicit MultibandCompressorEditor (MultibandCompressorProcessor&);

private:
    void layoutBody (juce::Rectangle<int>) override;
    void layoutFooter (juce::Rectangle<int>) override;
    void refresh() override;
    void bandSelected (int);

    pc::BandGraph graph;
    pc::TransferView transfer;
    juce::Label title;
    pc::Segments mode, phase;
    pc::Knob threshold, ratio, knee, range, attack, release, level, look, link, mix, output;
    pc::Toggle bypassBand, mute, solo, autoRelease, lookOn, external;
};
