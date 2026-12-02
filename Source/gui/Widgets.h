#pragma once

#include "Theme.h"
#include "../dsp/ChannelEq.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>

// Helper for components that render a static layer once and blit it afterwards.
struct ImageCache
{
    juce::Image image;
    float scale = 0.0f;

    // Returns true if the cache must be (re)rendered for this component size / pixel scale.
    bool needsRender (juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        const float s = Theme::physicalScale (g);
        const int w = juce::roundToInt ((float) bounds.getWidth() * s), h = juce::roundToInt ((float) bounds.getHeight() * s);
        if (image.isValid() && std::abs (s - scale) < 0.001f && image.getWidth() == w && image.getHeight() == h)
            return false;
        scale = s;
        image = juce::Image (juce::Image::ARGB, juce::jmax (1, w), juce::jmax (1, h), true);
        return true;
    }

    // Graphics that draws into the cache in component coordinates.
    std::unique_ptr<juce::Graphics> beginRender()
    {
        auto g = std::make_unique<juce::Graphics> (image);
        g->addTransform (juce::AffineTransform::scale (scale));
        return g;
    }

    void draw (juce::Graphics& g, juce::Rectangle<int> bounds) const
    {
        g.drawImage (image, bounds.toFloat(), juce::RectanglePlacement::stretchToFit);
    }

    void invalidate() { image = {}; }
};

//==============================================================================
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& name, bool bipolar = false);
    void resized() override;
    void paint (juce::Graphics&) override;

    juce::Slider slider;

private:
    juce::String name, valueText;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::Rectangle<int> textArea;
};

//==============================================================================
class LedButton : public juce::Button
{
public:
    explicit LedButton (const juce::String& text);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
    bool ledStyle = true;     // LED dot + text
    juce::Colour ledColour = Theme::green;
    float fontSize = 13.0f;
};

class LedToggle : public LedButton
{
public:
    LedToggle (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& text);
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

//==============================================================================
// Row of buttons bound to a choice parameter.
class ChoiceSelector : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChoiceSelector (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::StringArray& labels);
    void resized() override;
    std::function<void (int)> onChange;
    int getSelected() const { return selected; }

private:
    void setSelected (int index);
    juce::OwnedArray<LedButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    int selected = -1;
};

//==============================================================================
// Instrument picker: genre core instruments first, the rest under "OTHER".
class InstrumentSelector : public juce::ComboBox
{
public:
    explicit InstrumentSelector (juce::AudioProcessorValueTreeState&);
    void setGenre (int genre);
    std::function<void (int)> onInstrumentChange;

private:
    std::unique_ptr<juce::ParameterAttachment> attachment;
    int genre = -1, current = 0;
};

//==============================================================================
class LevelMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    LevelMeter() { setOpaque (true); }
    void setLevelDb (float db);   // call from UI timer
    void paint (juce::Graphics&) override;
    bool showTargetZone = false;

private:
    float levelDb = -100.0f, holdDb = -100.0f;
    int holdCounter = 0, litSegments = -1, holdSegment = -1;
    static constexpr int numSegments = 26;
    static int segmentFor (float db);
};

//==============================================================================
// Analog-style needle meter for compressor gain reduction.
class VuMeter : public juce::Component, public juce::SettableTooltipClient
{
public:
    VuMeter() { setOpaque (true); }
    void setGainReduction (float db);  // call from UI timer
    void paint (juce::Graphics&) override;
    void resized() override { face.invalidate(); }

private:
    void renderFace (juce::Graphics&);
    ImageCache face;
    float shown = 0.0f;
};

//==============================================================================
class EqDisplay : public juce::Component
{
public:
    EqDisplay() { setOpaque (true); }
    void update (const EqParams&, double sampleRate, bool enabled);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    float xForFreq (float f) const;
    float yForDb (float db) const;
    ImageCache grid;
    juce::Path curve, fill;
    juce::Array<juce::Point<float>> nodes;
    bool enabled = true;
    EqParams last; double lastFs = 0; bool hasLast = false;
    juce::Rectangle<float> plot;
};

//==============================================================================
class TransferDisplay : public juce::Component
{
public:
    TransferDisplay() { setOpaque (true); }
    void update (int type, float driveDb, float mix, bool enabled);
    void paint (juce::Graphics&) override;
    void resized() override { grid.invalidate(); rebuild(); }

private:
    void rebuild();
    ImageCache grid;
    juce::Path curve;
    int type = 0; float drive = 0, mix = 0; bool enabled = true;
};

//==============================================================================
// Bird's-eye view of the stage: pan on X, level (front = loud) on Y.
class StageMap : public juce::Component
{
public:
    StageMap() { setOpaque (true); }
    void update (int genre, int instrument);
    void paint (juce::Graphics&) override;
    void resized() override { cache.invalidate(); }

private:
    void render (juce::Graphics&);
    ImageCache cache;   // everything except the highlight ring is static per selection
    int genre = -1, instrument = -1;
};

//==============================================================================
class AdviceScreen : public juce::Component
{
public:
    AdviceScreen() { setOpaque (true); }
    void update (int genre, int instrument);
    void paint (juce::Graphics&) override;

private:
    int genre = -1, instrument = -1;
};
