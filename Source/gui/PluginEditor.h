#pragma once

#include "../PluginProcessor.h"
#include "AlphaLookAndFeel.h"
#include "Widgets.h"

// All controls live in a fixed-size (1100 x 740) panel that is scaled with an
// affine transform, so the layout is identical at every editor size.
class MainPanel : public juce::Component
{
public:
    static constexpr int W = 1100, H = 740;
    explicit MainPanel (AlphaCaribeProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

    void timerTick();

private:
    void renderBackground (juce::Graphics&);
    void refreshSelection();

    AlphaCaribeProcessor& proc;
    juce::AudioProcessorValueTreeState& state;
    ImageCache background;

    // Header
    ChoiceSelector genreSelector;
    InstrumentSelector instrumentSelector;
    LedButton recallButton { "RECALL" };
    Knob inKnob, outKnob;
    LevelMeter inMeter, outMeter;
    LedToggle bypassButton;

    // 01 Compressor
    LedToggle compOn;
    VuMeter vu;
    Knob thr, ratio, atk, rel, makeup, compMix;

    // 02 EQ
    LedToggle eqOn;
    EqDisplay eqDisplay;
    Knob hpf, lsF, lsG, p1F, p1G, p1Q, p2F, p2G, p2Q, hsF, hsG, lpf;

    // 03 Saturation
    LedToggle satOn;
    ChoiceSelector satType;
    TransferDisplay transfer;
    Knob drive, satMix;

    // 04 Mix advisor
    StageMap stageMap;
    AdviceScreen advice;

    int shownGenre = -1, shownInstrument = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainPanel)
};

//==============================================================================
class AlphaCaribeEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit AlphaCaribeEditor (AlphaCaribeProcessor&);
    ~AlphaCaribeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    AlphaCaribeProcessor& proc;
    AlphaLookAndFeel lnf;
    MainPanel panel;
    juce::TooltipWindow tooltips { this, 700 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaCaribeEditor)
};
