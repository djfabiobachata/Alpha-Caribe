#include "AlphaLookAndFeel.h"

using namespace juce;

namespace
{
    constexpr float knobStart = MathConstants<float>::pi * -0.75f;
    constexpr float knobEnd   = MathConstants<float>::pi *  0.75f;
}

AlphaLookAndFeel::AlphaLookAndFeel()
{
    setColour (PopupMenu::backgroundColourId, Theme::lcdBg);
    setColour (PopupMenu::textColourId, Theme::green);
    setColour (PopupMenu::highlightedBackgroundColourId, Theme::violetDim);
    setColour (PopupMenu::highlightedTextColourId, Theme::text);
    setColour (PopupMenu::headerTextColourId, Theme::violet);
    setColour (ComboBox::textColourId, Theme::green);
    setColour (ComboBox::backgroundColourId, Theme::lcdBg);
    setColour (ComboBox::outlineColourId, Theme::panelEdge);
    setColour (ComboBox::arrowColourId, Theme::green);
    setColour (TooltipWindow::backgroundColourId, Theme::lcdBg);
    setColour (TooltipWindow::textColourId, Theme::green);
    setColour (TooltipWindow::outlineColourId, Theme::greenDim);
    setColour (Label::textColourId, Theme::text);
}

const Image& AlphaLookAndFeel::getKnobBody (int p)
{
    p = jlimit (8, 1024, p);
    auto it = knobCache.find (p);
    if (it != knobCache.end())
        return it->second;

    if (knobCache.size() > 24) // sizes change only on resize; keep memory bounded
        knobCache.clear();

    Image img (Image::ARGB, p, p, true);
    Graphics g (img);
    const float R = (float) p * 0.5f;
    const Point<float> c (R, R);

    // Tick marks
    g.setColour (Theme::textDim.withAlpha (0.75f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = knobStart + (knobEnd - knobStart) * (float) i / 10.0f;
        const float r1 = R * 0.90f, r2 = R * (i % 5 == 0 ? 1.0f : 0.97f);
        const auto p1 = c.getPointOnCircumference (r1, a), p2 = c.getPointOnCircumference (r2, a);
        g.drawLine ({ p1, p2 }, jmax (1.0f, R * 0.035f));
    }

    // Arc track
    {
        Path track;
        track.addCentredArc (c.x, c.y, R * 0.79f, R * 0.79f, 0.0f, knobStart, knobEnd, true);
        g.setColour (Colour (0xff0b0910));
        g.strokePath (track, PathStrokeType (R * 0.085f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // Outer bezel
    const float rb = R * 0.66f;
    g.setGradientFill (ColourGradient (Theme::knobEdge.brighter (0.4f), c.x - rb, c.y - rb, Colour (0xff050407), c.x + rb, c.y + rb, false));
    g.fillEllipse (c.x - rb, c.y - rb, rb * 2, rb * 2);

    // Violet ring
    const float rr = R * 0.60f;
    g.setGradientFill (ColourGradient (Theme::violet, c.x, c.y - rr, Theme::violetDim.darker (0.5f), c.x, c.y + rr, false));
    g.fillEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2);

    // Grip notches on the cap edge
    const float rc = R * 0.53f;
    g.setGradientFill (ColourGradient (Colour (0xff3a3641), c.x - rc * 0.6f, c.y - rc * 0.8f, Colour (0xff0d0c11), c.x + rc * 0.5f, c.y + rc, true));
    g.fillEllipse (c.x - rc, c.y - rc, rc * 2, rc * 2);
    g.setColour (Colour (0x30000000));
    for (int i = 0; i < 24; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / 24.0f;
        g.drawLine ({ c.getPointOnCircumference (rc * 0.86f, a), c.getPointOnCircumference (rc, a) }, jmax (1.0f, R * 0.03f));
    }

    // Top face
    const float rf = R * 0.40f;
    g.setGradientFill (ColourGradient (Colour (0xff2e2b35), c.x, c.y - rf, Colour (0xff141218), c.x, c.y + rf, false));
    g.fillEllipse (c.x - rf, c.y - rf, rf * 2, rf * 2);
    g.setColour (Colour (0x22ffffff));
    g.drawEllipse (c.x - rf, c.y - rf, rf * 2, rf * 2, jmax (1.0f, R * 0.02f));

    return knobCache.emplace (p, std::move (img)).first->second;
}

void AlphaLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                         float, float, Slider& s)
{
    const float d = (float) jmin (w, h);
    const auto area = Rectangle<float> (d, d).withCentre (Rectangle<int> (x, y, w, h).toFloat().getCentre());
    const float R = d * 0.5f;
    const auto c = area.getCentre();

    const int physical = roundToInt (d * Theme::physicalScale (g));
    g.drawImage (getKnobBody (physical), area, RectanglePlacement::stretchToFit);

    const float angle = knobStart + pos * (knobEnd - knobStart);
    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const float from = bipolar ? 0.0f : knobStart;

    if (std::abs (angle - from) > 0.01f)
    {
        Path arc;
        arc.addCentredArc (c.x, c.y, R * 0.79f, R * 0.79f, 0.0f, jmin (from, angle), jmax (from, angle), true);
        g.setColour (s.isEnabled() ? Theme::green : Theme::textDim);
        g.strokePath (arc, PathStrokeType (R * 0.085f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // Pointer
    const auto p1 = c.getPointOnCircumference (R * 0.12f, angle);
    const auto p2 = c.getPointOnCircumference (R * 0.50f, angle);
    g.setColour (Colour (0xff050407));
    g.drawLine ({ p1, p2 }, R * 0.15f);
    g.setColour (Theme::green);
    g.drawLine ({ p1, p2 }, R * 0.075f);
}

//==============================================================================
void AlphaLookAndFeel::drawComboBox (Graphics& g, int width, int height, bool, int, int, int, int, ComboBox& box)
{
    const auto r = Rectangle<float> ((float) width, (float) height);
    g.setColour (Colour (0xff09070d));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (Theme::lcdBg);
    g.fillRoundedRectangle (r.reduced (2.0f), 3.0f);
    g.setColour (box.hasKeyboardFocus (true) || box.isMouseOver (true) ? Theme::greenDim : Theme::lcdGrid);
    g.drawRoundedRectangle (r.reduced (2.0f), 3.0f, 1.0f);

    // Arrow
    const float ax = (float) width - 18.0f, ay = (float) height * 0.5f;
    Path tri;
    tri.addTriangle (ax - 5, ay - 3, ax + 5, ay - 3, ax, ay + 4);
    g.setColour (Theme::green);
    g.fillPath (tri);
}

Font AlphaLookAndFeel::getComboBoxFont (ComboBox& box)
{
    return Theme::font (Theme::FontKind::Mono, jmin (16.0f, (float) box.getHeight() * 0.55f));
}

void AlphaLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

Font AlphaLookAndFeel::getPopupMenuFont() { return Theme::font (Theme::FontKind::Mono, 16.0f); }

void AlphaLookAndFeel::drawPopupMenuBackground (Graphics& g, int width, int height)
{
    g.fillAll (Theme::lcdBg);
    g.setColour (Theme::greenDim);
    g.drawRect (0, 0, width, height, 1);
}

//==============================================================================
void AlphaLookAndFeel::drawTooltip (Graphics& g, const String& text, int width, int height)
{
    g.fillAll (Theme::lcdBg);
    g.setColour (Theme::greenDim);
    g.drawRect (0, 0, width, height, 1);
    g.setColour (Theme::green);
    g.setFont (Theme::font (Theme::FontKind::Mono, 14.0f));
    g.drawFittedText (text, Rectangle<int> (width, height).reduced (8, 4), Justification::centredLeft, 4);
}

Rectangle<int> AlphaLookAndFeel::getTooltipBounds (const String& tipText, Point<int> screenPos, Rectangle<int> parentArea)
{
    const int w = jmin (360, 16 + tipText.length() * 8);
    const int lines = 1 + (tipText.length() * 8) / 344;
    const int h = 10 + 16 * lines;
    return Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                           screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6, w, h)
               .constrainedWithin (parentArea);
}

void AlphaLookAndFeel::drawCornerResizer (Graphics& g, int w, int h, bool isMouseOver, bool isMouseDragging)
{
    g.setColour ((isMouseOver || isMouseDragging) ? Theme::green : Theme::textDim.withAlpha (0.6f));
    for (float i = 0.3f; i < 1.0f; i += 0.3f)
        g.drawLine ((float) w * i, (float) h, (float) w, (float) h * i, 1.5f);
}
