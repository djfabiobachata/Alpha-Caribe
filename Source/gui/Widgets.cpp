#include "Widgets.h"
#include "../InstrumentData.h"
#include "../dsp/Dynamics.h"

using namespace juce;

namespace
{
    void drawScanlines (Graphics& g, Rectangle<int> r)
    {
        g.setColour (Colour (0x0affffff));
        for (int y = r.getY(); y < r.getBottom(); y += 3)
            g.fillRect (r.getX(), y, r.getWidth(), 1);
    }

    void drawLcdFrame (Graphics& g, Rectangle<float> r)
    {
        g.setColour (Theme::lcdBg);
        g.fillRect (r);
        ColourGradient vignette (Colour (0x00000000), r.getCentreX(), r.getCentreY(),
                                 Colour (0x66000000), r.getX(), r.getY(), true);
        g.setGradientFill (vignette);
        g.fillRect (r);
    }
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramID, const String& n, bool bipolar)
    : name (n)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setMouseDragSensitivity (220);
    slider.getProperties().set ("bipolar", bipolar);
    addAndMakeVisible (slider);

    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);

    if (auto* p = state.getParameter (paramID))
    {
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
        slider.setTooltip (p->getName (64) + "  (double-click: default)");
    }

    valueText = slider.getTextFromValue (slider.getValue());
    slider.onValueChange = [this]
    {
        auto t = slider.getTextFromValue (slider.getValue());
        if (t != valueText) { valueText = t; repaint (textArea); }
    };
}

void Knob::resized()
{
    auto r = getLocalBounds();
    textArea = r.removeFromBottom (28);
    const int d = jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (d, d));
}

void Knob::paint (Graphics& g)
{
    auto t = textArea;
    g.setFont (Theme::font (Theme::FontKind::Label, 12.0f));
    g.setColour (Theme::text);
    g.drawText (name, t.removeFromTop (14), Justification::centred, false);
    g.setFont (Theme::font (Theme::FontKind::Mono, 12.0f));
    g.setColour (Theme::green);
    g.drawText (valueText, t, Justification::centred, false);
}

//==============================================================================
LedButton::LedButton (const String& buttonText) : Button (buttonText) {}

void LedButton::paintButton (Graphics& g, bool highlighted, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool on = getToggleState();

    g.setColour (Colour (0xff050407));
    g.fillRoundedRectangle (r, 4.0f);
    auto inner = r.reduced (1.5f);

    if (! ledStyle && on)
        g.setGradientFill (ColourGradient (Theme::greenDim, 0, inner.getY(), Theme::greenDark, 0, inner.getBottom(), false));
    else
        g.setGradientFill (ColourGradient (Theme::buttonFill.brighter (highlighted ? 0.25f : 0.1f), 0, inner.getY(),
                                           Theme::buttonFill.darker (down ? 0.6f : 0.3f), 0, inner.getBottom(), false));
    g.fillRoundedRectangle (inner, 3.0f);
    g.setColour (! ledStyle && on ? Theme::green.withAlpha (0.8f) : Colour (0x22ffffff));
    g.drawRoundedRectangle (inner, 3.0f, 1.0f);

    auto content = inner.reduced (6.0f, 0.0f);
    if (ledStyle)
    {
        const float d = jmin (9.0f, inner.getHeight() * 0.42f);
        auto led = content.removeFromLeft (d).withSizeKeepingCentre (d, d);
        content.removeFromLeft (5.0f);
        if (on)
        {
            g.setColour (ledColour.withAlpha (0.25f));
            g.fillEllipse (led.expanded (3.0f));
            g.setColour (ledColour);
        }
        else
            g.setColour (Theme::greenDark.brighter (0.2f));
        g.fillEllipse (led);
    }

    g.setFont (Theme::font (Theme::FontKind::Label, fontSize));
    g.setColour (on ? (ledStyle ? Theme::text : Theme::green) : Theme::textDim);
    g.drawText (getButtonText(), content, ledStyle ? Justification::centredLeft : Justification::centred, false);
}

LedToggle::LedToggle (AudioProcessorValueTreeState& state, const String& paramID, const String& buttonText)
    : LedButton (buttonText)
{
    setClickingTogglesState (true);
    attachment = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (state, paramID, *this);
}

//==============================================================================
ChoiceSelector::ChoiceSelector (AudioProcessorValueTreeState& state, const String& paramID, const StringArray& labels)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new LedButton (labels[i].toUpperCase()));
        b->ledStyle = false;
        b->onClick = [this, i] { if (attachment) attachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }

    if (auto* p = state.getParameter (paramID))
    {
        attachment = std::make_unique<ParameterAttachment> (*p, [this] (float v) { setSelected (roundToInt (v)); }, nullptr);
        attachment->sendInitialUpdate();
    }
}

void ChoiceSelector::setSelected (int index)
{
    for (int i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState (i == index, dontSendNotification);
    if (index != selected)
    {
        selected = index;
        if (onChange) onChange (index);
    }
}

void ChoiceSelector::resized()
{
    auto r = getLocalBounds();
    const int n = jmax (1, buttons.size()), gap = 4;
    const int w = (r.getWidth() - gap * (n - 1)) / n;
    for (auto* b : buttons)
    {
        b->setBounds (r.removeFromLeft (w));
        r.removeFromLeft (gap);
    }
}

//==============================================================================
InstrumentSelector::InstrumentSelector (AudioProcessorValueTreeState& state)
{
    setTooltip ("Choose the instrument on this track: loads its recommended compression, EQ and saturation");
    if (auto* p = state.getParameter ("instrument"))
    {
        attachment = std::make_unique<ParameterAttachment> (*p, [this] (float v)
        {
            current = roundToInt (v);
            setSelectedId (current + 1, dontSendNotification);
            if (onInstrumentChange) onInstrumentChange (current);
        }, nullptr);
    }

    onChange = [this]
    {
        const int id = getSelectedId();
        if (id > 0 && id - 1 != current && attachment != nullptr)
            attachment->setValueAsCompleteGesture ((float) (id - 1));
    };

    setGenre (0);
    if (attachment) attachment->sendInitialUpdate();
}

void InstrumentSelector::setGenre (int g)
{
    if (g == genre) return;
    genre = g;

    const auto names = Caribe::instrumentNames();
    const auto& core = Caribe::instrumentsForGenre (g);

    clear (dontSendNotification);
    addSectionHeading (Caribe::genreNames()[g].toUpperCase() + " INSTRUMENTS");
    for (int i : core)
        addItem (names[i], i + 1);

    addSectionHeading ("OTHER");
    for (int i = 0; i < names.size(); ++i)
        if (std::find (core.begin(), core.end(), i) == core.end())
            addItem (names[i], i + 1);

    setSelectedId (current + 1, dontSendNotification);
}

//==============================================================================
int LevelMeter::segmentFor (float db)
{
    return jlimit (0, numSegments, (int) std::floor ((db + 48.0f) / 51.0f * (float) numSegments + 0.5f));
}

void LevelMeter::setLevelDb (float db)
{
    levelDb = jmax (db, levelDb - 1.2f); // fast attack, smooth release
    if (db >= holdDb) { holdDb = db; holdCounter = 45; }
    else if (--holdCounter <= 0) holdDb = jmax (-100.0f, holdDb - 1.5f);

    const int lit = segmentFor (levelDb), hold = segmentFor (holdDb);
    if (lit != litSegments || hold != holdSegment)
    {
        litSegments = lit;
        holdSegment = hold;
        repaint();
    }
}

void LevelMeter::paint (Graphics& g)
{
    g.fillAll (Colour (0xff050407));
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    const float segH = r.getHeight() / (float) numSegments;

    for (int i = 0; i < numSegments; ++i)
    {
        const float db = -48.0f + 51.0f * ((float) i + 0.5f) / (float) numSegments;
        const Colour c = db >= 0.0f ? Theme::hot : db >= -6.0f ? Theme::violet : Theme::green;
        const bool lit = i < litSegments || i == holdSegment - 1;
        const bool zone = showTargetZone && db >= -12.0f && db < -6.0f;
        auto seg = Rectangle<float> (r.getX(), r.getBottom() - segH * (float) (i + 1), r.getWidth(), segH).reduced (0.0f, 0.75f);
        g.setColour (lit ? c : (zone ? Theme::greenDim.withAlpha (0.6f) : c.withAlpha (0.10f)));
        g.fillRect (seg);
    }
}

//==============================================================================
void VuMeter::setGainReduction (float db)
{
    const float coeff = db > shown ? 0.55f : 0.18f;
    const float next = shown + (db - shown) * coeff;
    if (std::abs (next - shown) > 0.02f || (next < 0.02f && shown > 0.0f))
    {
        shown = next < 0.02f ? 0.0f : next;
        repaint();
    }
}

static float vuPos (float gr) { return std::pow (jlimit (0.0f, 20.0f, gr) / 20.0f, 0.6f); }

void VuMeter::renderFace (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xff050407));
    g.fillRoundedRectangle (r, 6.0f);
    auto faceR = r.reduced (4.0f);
    g.setGradientFill (ColourGradient (Colour (0xff1c1328), faceR.getCentreX(), faceR.getY(),
                                       Colour (0xff0a070f), faceR.getCentreX(), faceR.getBottom(), false));
    g.fillRoundedRectangle (faceR, 4.0f);

    const Point<float> pivot (faceR.getCentreX(), faceR.getBottom() + faceR.getHeight() * 0.30f);
    const float radius = faceR.getHeight() * 1.22f;
    const float a0 = -0.80f, a1 = 0.80f;

    Path arc;
    arc.addCentredArc (pivot.x, pivot.y, radius * 0.86f, radius * 0.86f, 0, a0, a1, true);
    g.setColour (Theme::green.withAlpha (0.8f));
    g.strokePath (arc, PathStrokeType (1.5f));

    Path hotArc;
    hotArc.addCentredArc (pivot.x, pivot.y, radius * 0.86f, radius * 0.86f, 0, a0 + (a1 - a0) * vuPos (10.0f), a1, true);
    g.setColour (Theme::hot.withAlpha (0.85f));
    g.strokePath (hotArc, PathStrokeType (3.0f));

    g.setFont (Theme::font (Theme::FontKind::Mono, 11.0f));
    for (float v : { 0.0f, 1.0f, 2.0f, 3.0f, 4.0f, 6.0f, 8.0f, 10.0f, 15.0f, 20.0f })
    {
        const float a = a0 + (a1 - a0) * vuPos (v);
        const auto p1 = pivot.getPointOnCircumference (radius * 0.86f, a);
        const auto p2 = pivot.getPointOnCircumference (radius * 0.93f, a);
        g.setColour (Theme::text.withAlpha (0.85f));
        g.drawLine ({ p1, p2 }, 1.5f);
        if (const int iv = (int) v; iv == 0 || iv == 2 || iv == 4 || iv == 6 || iv == 10 || iv == 20)
        {
            const auto tp = pivot.getPointOnCircumference (radius * 0.99f, a);
            g.drawText (String ((int) v), Rectangle<float> (24, 12).withCentre (tp), Justification::centred, false);
        }
    }

    g.setFont (Theme::font (Theme::FontKind::Label, 11.0f));
    g.setColour (Theme::textDim);
    g.drawText ("GR  dB", faceR.reduced (8, 6), Justification::bottomLeft, false);
}

void VuMeter::paint (Graphics& g)
{
    if (face.needsRender (g, getLocalBounds()))
    {
        auto fg = face.beginRender();
        renderFace (*fg);
    }
    face.draw (g, getLocalBounds());

    auto faceR = getLocalBounds().toFloat().reduced (4.0f);
    const Point<float> pivot (faceR.getCentreX(), faceR.getBottom() + faceR.getHeight() * 0.30f);
    const float radius = faceR.getHeight() * 1.22f;
    const float a = -0.80f + 1.6f * vuPos (shown);

    g.saveState();
    g.reduceClipRegion (faceR.toNearestInt());
    const auto tip = pivot.getPointOnCircumference (radius * 0.90f, a);
    const auto base = pivot.getPointOnCircumference (radius * 0.30f, a);
    g.setColour (Colour (0x66000000));
    g.drawLine ({ base.translated (2, 2), tip.translated (2, 2) }, 2.0f);
    g.setColour (Theme::green);
    g.drawLine ({ base, tip }, 2.0f);
    g.restoreState();

    g.setColour (Colour (0xff050407));
    g.fillRect (faceR.withTop (faceR.getBottom() - 6.0f));
}

//==============================================================================
float EqDisplay::xForFreq (float f) const
{
    return plot.getX() + plot.getWidth() * std::log (f / 20.0f) / std::log (1000.0f);
}

float EqDisplay::yForDb (float db) const
{
    return plot.getCentreY() - db / 18.0f * plot.getHeight() * 0.5f;
}

void EqDisplay::resized()
{
    plot = getLocalBounds().toFloat().reduced (10.0f, 8.0f);
    grid.invalidate();
    if (hasLast) { hasLast = false; update (last, lastFs, enabled); }
}

void EqDisplay::update (const EqParams& p, double fs, bool en)
{
    if (hasLast && en == enabled && exactlyEqual (fs, lastFs) && std::memcmp (&p, &last, sizeof (EqParams)) == 0)
        return;
    last = p; lastFs = fs; enabled = en; hasLast = true;

    if (plot.isEmpty()) return;
    const auto c = ChannelEq::design (p, fs);
    const int n = jmax (32, (int) plot.getWidth() / 2);

    curve.clear();
    for (int i = 0; i <= n; ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / (float) n;
        const float f = 20.0f * std::pow (1000.0f, (float) i / (float) n);
        const float db = jlimit (-30.0f, 30.0f, (float) ChannelEq::responseDb (c, f, fs));
        const float y = jlimit (plot.getY() - 2, plot.getBottom() + 2, yForDb (db));
        if (i == 0) curve.startNewSubPath (x, y); else curve.lineTo (x, y);
    }
    fill = curve;
    fill.lineTo (plot.getRight(), yForDb (0));
    fill.lineTo (plot.getX(), yForDb (0));
    fill.closeSubPath();

    nodes.clearQuick();
    auto at = [&] (float f) { return yForDb ((float) ChannelEq::responseDb (c, f, fs)); };
    nodes.add ({ xForFreq (p.hpf), at (p.hpf) });
    nodes.add ({ xForFreq (p.lsF), yForDb (p.lsG * 0.5f) });
    nodes.add ({ xForFreq (p.p1F), yForDb (p.p1G) });
    nodes.add ({ xForFreq (p.p2F), yForDb (p.p2G) });
    nodes.add ({ xForFreq (p.hsF), yForDb (p.hsG * 0.5f) });
    nodes.add ({ xForFreq (jmin (p.lpf, 19999.0f)), at (jmin (p.lpf, 19999.0f)) });
    repaint();
}

void EqDisplay::paint (Graphics& g)
{
    if (grid.needsRender (g, getLocalBounds()))
    {
        auto gg = grid.beginRender();
        auto& G = *gg;
        auto b = getLocalBounds().toFloat();
        drawLcdFrame (G, b);
        G.setFont (Theme::font (Theme::FontKind::Mono, 10.0f));
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            const float x = xForFreq (f);
            G.setColour (Theme::lcdGrid);
            G.drawVerticalLine (roundToInt (x), plot.getY(), plot.getBottom());
            G.setColour (Theme::greenDim);
            G.drawText (f >= 1000 ? String ((int) (f / 1000)) + "k" : String ((int) f), Rectangle<float> (x + 2, plot.getBottom() - 12, 30, 12), Justification::left, false);
        }
        for (float db : { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f })
        {
            const float y = yForDb (db);
            G.setColour (exactlyEqual (db, 0.0f) ? Theme::greenDim : Theme::lcdGrid);
            G.drawHorizontalLine (roundToInt (y), plot.getX(), plot.getRight());
            if (! exactlyEqual (db, 0.0f))
            {
                G.setColour (Theme::greenDim);
                G.drawText ((db > 0 ? "+" : "") + String ((int) db), Rectangle<float> (plot.getX() + 2, y - 11, 26, 11), Justification::left, false);
            }
        }
        drawScanlines (G, getLocalBounds());
    }
    grid.draw (g, getLocalBounds());

    const Colour c = enabled ? Theme::green : Theme::textDim;
    g.setColour (c.withAlpha (0.13f));
    g.fillPath (fill);
    g.setColour (c);
    g.strokePath (curve, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));

    g.setFont (Theme::font (Theme::FontKind::Mono, 9.0f));
    const char* tags[] = { "H", "L", "1", "2", "H", "P" };
    for (int i = 0; i < nodes.size(); ++i)
    {
        auto pt = nodes[i];
        auto r = Rectangle<float> (12, 12).withCentre (pt);
        g.setColour (Theme::lcdBg);
        g.fillEllipse (r);
        g.setColour (enabled ? Theme::violet : Theme::textDim);
        g.drawEllipse (r, 1.5f);
        g.setColour (Theme::text);
        g.drawText (i == 0 ? "HP" : i == 5 ? "LP" : String (tags[i]), r.expanded (4), Justification::centred, false);
    }
}

//==============================================================================
void TransferDisplay::update (int t, float d, float m, bool en)
{
    if (t == type && exactlyEqual (d, drive) && exactlyEqual (m, mix) && en == enabled && ! curve.isEmpty())
        return;
    type = t; drive = d; mix = m; enabled = en;
    rebuild();
    repaint();
}

void TransferDisplay::rebuild()
{
    curve.clear();
    auto r = getLocalBounds().toFloat().reduced (8.0f);
    if (r.isEmpty()) return;
    const float dg = Decibels::decibelsToGain (drive), comp = Shapers::compensation (type, dg);
    const float amt = mix * 0.01f;
    const int n = 80;
    for (int i = 0; i <= n; ++i)
    {
        const float x = -1.0f + 2.0f * (float) i / (float) n;
        const float y0 = Shapers::apply (type, x * dg) * comp;
        // remove static offset of the asymmetric shaper for display
        const float y = x + amt * (y0 - x);
        const float px = r.getX() + r.getWidth() * (x + 1.0f) * 0.5f;
        const float py = r.getCentreY() - jlimit (-1.2f, 1.2f, y) * r.getHeight() * 0.42f;
        if (i == 0) curve.startNewSubPath (px, py); else curve.lineTo (px, py);
    }
}

void TransferDisplay::paint (Graphics& g)
{
    if (grid.needsRender (g, getLocalBounds()))
    {
        auto gg = grid.beginRender();
        auto& G = *gg;
        auto b = getLocalBounds().toFloat();
        drawLcdFrame (G, b);
        auto r = b.reduced (8.0f);
        G.setColour (Theme::lcdGrid);
        G.drawHorizontalLine (roundToInt (r.getCentreY()), r.getX(), r.getRight());
        G.drawVerticalLine (roundToInt (r.getCentreX()), r.getY(), r.getBottom());
        G.setColour (Theme::greenDim.withAlpha (0.5f));
        G.drawLine (r.getX(), r.getCentreY() + r.getHeight() * 0.42f, r.getRight(), r.getCentreY() - r.getHeight() * 0.42f, 1.0f);
        G.setFont (Theme::font (Theme::FontKind::Mono, 9.0f));
        G.setColour (Theme::greenDim);
        G.drawText ("TRANSFER", b.reduced (6, 4), Justification::topLeft, false);
        drawScanlines (G, getLocalBounds());
    }
    grid.draw (g, getLocalBounds());
    g.setColour (enabled ? Theme::green : Theme::textDim);
    g.strokePath (curve, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
}

//==============================================================================
void StageMap::update (int g, int i)
{
    if (g == genre && i == instrument) return;
    genre = g; instrument = i;
    cache.invalidate();
    repaint();
}

void StageMap::paint (Graphics& g)
{
    if (cache.needsRender (g, getLocalBounds()))
    {
        auto cg = cache.beginRender();
        render (*cg);
    }
    cache.draw (g, getLocalBounds());
}

void StageMap::render (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawLcdFrame (g, b);

    auto area = b.reduced (34.0f, 22.0f).withTrimmedBottom (6.0f);
    auto xFor = [&] (int pan)    { return area.getCentreX() + area.getWidth() * 0.5f * (float) pan / 100.0f; };
    auto yFor = [&] (float lvl)  { return area.getY() + area.getHeight() * (1.0f - jlimit (0.0f, 1.0f, -lvl / 16.0f)); };

    // Stage floor (trapezoid: back is narrower)
    Path floor;
    floor.startNewSubPath (area.getX() + area.getWidth() * 0.08f, area.getY() - 6);
    floor.lineTo (area.getRight() - area.getWidth() * 0.08f, area.getY() - 6);
    floor.lineTo (area.getRight() + 10, area.getBottom() + 8);
    floor.lineTo (area.getX() - 10, area.getBottom() + 8);
    floor.closeSubPath();
    g.setColour (Theme::violetDim.withAlpha (0.12f));
    g.fillPath (floor);
    g.setColour (Theme::violetDim.withAlpha (0.6f));
    g.strokePath (floor, PathStrokeType (1.0f));

    g.setFont (Theme::font (Theme::FontKind::Mono, 10.0f));
    for (int pan : { -100, -50, 0, 50, 100 })
    {
        g.setColour (pan == 0 ? Theme::greenDim : Theme::lcdGrid);
        g.drawVerticalLine (roundToInt (xFor (pan)), area.getY(), area.getBottom());
        g.setColour (Theme::greenDim);
        g.drawText (Caribe::panToString (pan), Rectangle<float> (40, 12).withCentre ({ xFor (pan), area.getBottom() + 15 }), Justification::centred, false);
    }
    for (float lvl : { 0.0f, -4.0f, -8.0f, -12.0f, -16.0f })
    {
        g.setColour (Theme::lcdGrid);
        g.drawHorizontalLine (roundToInt (yFor (lvl)), area.getX(), area.getRight());
        g.setColour (Theme::greenDim);
        g.drawText (String ((int) lvl), Rectangle<float> (b.getX() + 2, yFor (lvl) - 6, 28, 12), Justification::right, false);
    }
    g.setColour (Theme::textDim);
    g.drawText ("BACK / QUIET", Rectangle<float> (area.getRight() - 120, b.getY() + 4, 150, 12), Justification::right, false);
    g.drawText ("dB vs VOX", Rectangle<float> (b.getX() + 4, b.getY() + 4, 120, 12), Justification::left, false);
    g.drawText ("FRONT / LOUD", Rectangle<float> (area.getRight() - 150, area.getBottom() - 14, 146, 12), Justification::right, false);

    Array<Rectangle<float>> usedLabels;
    auto placeLabel = [&] (Rectangle<float> wanted, float x, float y, float off)
    {
        const float h = wanted.getHeight();
        const Point<float> candidates[] = { { x, y - off }, { x, y + off + 2 }, { x - wanted.getWidth() * 0.5f - 8, y },
                                            { x + wanted.getWidth() * 0.5f + 8, y }, { x, y - off - h }, { x, y + off + h + 2 } };
        for (auto c : candidates)
        {
            auto r = wanted.withCentre (c);
            bool clash = false;
            for (auto& u : usedLabels) if (u.intersects (r)) { clash = true; break; }
            if (! clash) { usedLabels.add (r); return r; }
        }
        auto r = wanted.withCentre ({ x, y - off });
        usedLabels.add (r);
        return r;
    };

    auto drawInstrument = [&] (int inst, bool selected)
    {
        const auto pl = Caribe::getPlacement (genre, inst);
        const float y = yFor (pl.levelDb);
        const float x = xFor (pl.pan);
        const Colour c = selected ? (pl.core ? Theme::green : Theme::hot) : Theme::greenMid.withAlpha (0.55f);

        if (pl.spread > 0)
        {
            const float x1 = xFor (jmax (-100, pl.pan - pl.spread)), x2 = xFor (jmin (100, pl.pan + pl.spread));
            auto bar = Rectangle<float> (x1, y - 3.0f, x2 - x1, 6.0f);
            g.setColour (c.withAlpha (selected ? 0.35f : 0.10f));
            g.fillRoundedRectangle (bar, 3.0f);
            g.setColour (selected ? c : c.withAlpha (0.35f));
            g.drawRoundedRectangle (bar, 3.0f, selected ? 1.5f : 1.0f);
        }
        const float d = selected ? 10.0f : 7.0f;
        if (selected)
        {
            g.setColour (c.withAlpha (0.25f));
            g.fillEllipse (Rectangle<float> (d + 10, d + 10).withCentre ({ x, y }));
        }
        g.setColour (c);
        g.fillEllipse (Rectangle<float> (d, d).withCentre ({ x, y }));

        const auto font = Theme::font (Theme::FontKind::Mono, selected ? 13.0f : 10.0f);
        const auto label = Caribe::shortName (inst);
        const float lw = GlyphArrangement::getStringWidth (font, label) + 4.0f;
        auto lr = placeLabel (Rectangle<float> (lw, selected ? 14.0f : 11.0f), x, y, selected ? 15.0f : 10.0f);
        if (selected)
        {
            g.setColour (Theme::lcdBg.withAlpha (0.85f));
            g.fillRect (lr);
        }
        g.setFont (font);
        g.setColour (selected ? Theme::text : Theme::greenMid);
        g.drawText (label, lr, Justification::centred, false);
    };

    // Reserve the selected label spot first so it never gets displaced
    if (instrument >= 0)
    {
        const auto pl = Caribe::getPlacement (genre, instrument);
        const auto font = Theme::font (Theme::FontKind::Mono, 13.0f);
        const float lw = GlyphArrangement::getStringWidth (font, Caribe::shortName (instrument)) + 4.0f;
        usedLabels.add (Rectangle<float> (lw, 14.0f).withCentre ({ xFor (pl.pan), yFor (pl.levelDb) - 15.0f }));
    }
    for (int inst : Caribe::instrumentsForGenre (genre))
        if (inst != instrument)
            drawInstrument (inst, false);
    if (instrument >= 0)
    {
        usedLabels.clearQuick(); // the selected label always takes its preferred spot
        drawInstrument (instrument, true);
    }

    drawScanlines (g, getLocalBounds());
}

//==============================================================================
void AdviceScreen::update (int g, int i)
{
    if (g == genre && i == instrument) return;
    genre = g; instrument = i;
    repaint();
}

void AdviceScreen::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawLcdFrame (g, b);
    if (genre < 0 || instrument < 0) return;

    const auto pl = Caribe::getPlacement (genre, instrument);
    auto r = getLocalBounds().reduced (10, 8);
    const int lh = 17;

    g.setFont (Theme::font (Theme::FontKind::Mono, 13.0f));
    g.setColour (Theme::greenDim);
    g.drawText ("ALPHA//MIX ADVISOR", r.removeFromTop (lh), Justification::left, false);

    g.setColour (Theme::green);
    g.drawText ("> " + Caribe::genreNames()[genre].toUpperCase() + " :: " + Caribe::shortName (instrument),
                r.removeFromTop (lh), Justification::left, false);
    r.removeFromTop (3);

    auto row = [&] (const String& k, const String& v, Colour vc)
    {
        auto line = r.removeFromTop (lh);
        g.setColour (Theme::greenDim.brighter (0.3f));
        g.drawText (k, line.removeFromLeft (62), Justification::left, false);
        g.setColour (vc);
        g.drawText (v, line, Justification::left, false);
    };
    const String lvl = exactlyEqual (pl.levelDb, 0.0f) ? "0 dB  (REFERENCE)" : String (roundToInt (pl.levelDb)) + " dB vs LEAD VOX";
    row ("LEVEL", lvl, Theme::text);
    row ("PAN", Caribe::panToString (pl.pan), Theme::text);
    row ("IMAGE", Caribe::imageToString (pl.spread), Theme::text);
    r.removeFromTop (6);

    g.setFont (Theme::font (Theme::FontKind::Mono, 12.0f));
    g.setColour (pl.core ? Theme::green : Theme::hot);
    auto foot = r.removeFromBottom (14);
    g.drawFittedText (pl.tip, r, Justification::topLeft, jmax (1, r.getHeight() / 15), 1.0f);

    g.setFont (Theme::font (Theme::FontKind::Mono, 10.0f));
    g.setColour (Theme::greenDim);
    g.drawText ("SET VOLUME & PAN IN YOUR DAW MIXER", foot, Justification::left, false);
    drawScanlines (g, getLocalBounds());
}
