#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "AlphaAssets.h"

namespace Theme
{
    using juce::Colour;

    // Palette: black chassis, violet panels, neon green accents
    inline const Colour bg            { 0xff07060a };
    inline const Colour chassis       { 0xff121017 };
    inline const Colour chassisEdge   { 0xff2b2436 };
    inline const Colour panelTop      { 0xff3e2266 };
    inline const Colour panelBottom   { 0xff281445 };
    inline const Colour panelEdge     { 0xff12081f };
    inline const Colour panelLight    { 0xff7a4fb8 };
    inline const Colour headerFill    { 0xff1b0f2e };
    inline const Colour headerText    { 0xffe4d6ff };
    inline const Colour violet        { 0xffa463ff };
    inline const Colour violetDim     { 0xff5b2f99 };
    inline const Colour green         { 0xff3dff8f };
    inline const Colour greenMid      { 0xff22b866 };
    inline const Colour greenDim      { 0xff145c36 };
    inline const Colour greenDark     { 0xff082a18 };
    inline const Colour lcdBg         { 0xff030806 };
    inline const Colour lcdGrid       { 0xff0e2619 };
    inline const Colour text          { 0xffece4f8 };
    inline const Colour textDim       { 0xffa596bf };
    inline const Colour knobBody      { 0xff1a181f };
    inline const Colour knobEdge      { 0xff45404f };
    inline const Colour buttonFill    { 0xff1d1925 };
    inline const Colour hot           { 0xffff4f8b };

    enum class FontKind { Display, Label, Mono };

    struct Fonts
    {
        juce::Typeface::Ptr display, label, mono;
        Fonts()
        {
            display = juce::Typeface::createSystemTypefaceFor (AlphaAssets::AntonRegular_ttf, (size_t) AlphaAssets::AntonRegular_ttfSize);
            label   = juce::Typeface::createSystemTypefaceFor (AlphaAssets::FiraSansSemiBold_ttf, (size_t) AlphaAssets::FiraSansSemiBold_ttfSize);
            mono    = juce::Typeface::createSystemTypefaceFor (AlphaAssets::AnonymousProBold_ttf, (size_t) AlphaAssets::AnonymousProBold_ttfSize);
        }
    };

    inline const Fonts& fonts()
    {
        static Fonts f;
        return f;
    }

    inline juce::Font font (FontKind kind, float height)
    {
        auto& f = fonts();
        auto tf = kind == FontKind::Display ? f.display : kind == FontKind::Mono ? f.mono : f.label;
        return juce::Font (juce::FontOptions (tf).withHeight (height));
    }

    // Physical pixel scale of a graphics context (display scale x component transform).
    inline float physicalScale (juce::Graphics& g)
    {
        return juce::jmax (0.25f, g.getInternalContext().getPhysicalPixelScaleFactor());
    }
}
