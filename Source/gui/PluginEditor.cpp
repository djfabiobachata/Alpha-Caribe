#include "PluginEditor.h"

using namespace juce;

namespace Layout
{
    const Rectangle<int> top  { 14, 12, 1072, 84 };
    const Rectangle<int> comp { 14, 108, 350, 322 };
    const Rectangle<int> eq   { 376, 108, 710, 322 };
    const Rectangle<int> sat  { 14, 442, 350, 270 };
    const Rectangle<int> adv  { 376, 442, 710, 270 };

    // EQ columns (x, width) inside the EQ panel
    const int eqX = 388;
    const int eqCols[6] = { 88, 102, 152, 152, 102, 88 };
    const int eqRow1 = 278, eqRow2 = 352, eqKnobH = 72;

    inline Rectangle<int> eqColumn (int i)
    {
        int x = eqX;
        for (int k = 0; k < i; ++k) x += eqCols[k] + 1;
        return { x, eqRow1, eqCols[i], eqKnobH * 2 + 2 };
    }
}

//==============================================================================
MainPanel::MainPanel (AlphaCaribeProcessor& p)
    : proc (p), state (p.apvts),
      genreSelector (state, ParamIDs::genre, Caribe::genreNames()),
      instrumentSelector (state),
      inKnob (state, ParamIDs::inGain, "INPUT", true),
      outKnob (state, ParamIDs::outGain, "OUTPUT", true),
      bypassButton (state, ParamIDs::bypass, "BYPASS"),
      compOn (state, ParamIDs::compOn, "ON"),
      thr (state, ParamIDs::compThr, "THRESHOLD"), ratio (state, ParamIDs::compRatio, "RATIO"),
      atk (state, ParamIDs::compAtk, "ATTACK"), rel (state, ParamIDs::compRel, "RELEASE"),
      makeup (state, ParamIDs::compMakeup, "MAKEUP"), compMix (state, ParamIDs::compMix, "MIX"),
      eqOn (state, ParamIDs::eqOn, "ON"),
      hpf (state, ParamIDs::hpf, "HPF"),
      lsF (state, ParamIDs::lsFreq, "LOW FREQ"), lsG (state, ParamIDs::lsGain, "LOW GAIN", true),
      p1F (state, ParamIDs::p1Freq, "MID1 FREQ"), p1G (state, ParamIDs::p1Gain, "MID1 GAIN", true), p1Q (state, ParamIDs::p1Q, "MID1 Q"),
      p2F (state, ParamIDs::p2Freq, "MID2 FREQ"), p2G (state, ParamIDs::p2Gain, "MID2 GAIN", true), p2Q (state, ParamIDs::p2Q, "MID2 Q"),
      hsF (state, ParamIDs::hsFreq, "HIGH FREQ"), hsG (state, ParamIDs::hsGain, "HIGH GAIN", true),
      lpf (state, ParamIDs::lpf, "LPF"),
      satOn (state, ParamIDs::satOn, "ON"),
      satType (state, ParamIDs::satType, { "Tape", "Tube", "Clip" }),
      drive (state, ParamIDs::satDrive, "DRIVE"), satMix (state, ParamIDs::satMix, "MIX")
{
    setOpaque (true);

    for (Component* c : std::initializer_list<Component*> {
             &genreSelector, &instrumentSelector, &recallButton, &inKnob, &outKnob, &inMeter, &outMeter, &bypassButton,
             &compOn, &vu, &thr, &ratio, &atk, &rel, &makeup, &compMix,
             &eqOn, &eqDisplay, &hpf, &lsF, &lsG, &p1F, &p1G, &p1Q, &p2F, &p2G, &p2Q, &hsF, &hsG, &lpf,
             &satOn, &satType, &transfer, &drive, &satMix, &stageMap, &advice })
        addAndMakeVisible (c);

    inMeter.showTargetZone = true;
    inMeter.setTooltip ("Input level after the INPUT knob. Aim for peaks in the highlighted zone (-12 to -6 dBFS) so the presets react as intended.");
    outMeter.setTooltip ("Output level");
    bypassButton.ledColour = Theme::hot;
    bypassButton.fontSize = 15.0f;
    recallButton.ledStyle = false;
    recallButton.setTooltip ("Reload the recommended compressor, EQ and saturation for this genre and instrument");
    recallButton.onClick = [this] { proc.applyRecommendedForCurrentSelection(); };
    genreSelector.setTooltip ("Music style: changes the recommended settings and the mix advice");
    vu.setTooltip ("Compressor gain reduction");

    refreshSelection();
    timerTick();
}

void MainPanel::resized()
{
    background.invalidate();
    using namespace Layout;

    // Header
    genreSelector.setBounds (446, 20, 300, 28);
    instrumentSelector.setBounds (446, 56, 226, 30);
    recallButton.setBounds (678, 56, 68, 30);
    inKnob.setBounds (768, 14, 62, 80);
    inMeter.setBounds (836, 22, 11, 66);
    outMeter.setBounds (851, 22, 11, 66);
    outKnob.setBounds (868, 14, 62, 80);
    bypassButton.setBounds (944, 34, 88, 34);

    // 01 Compressor
    compOn.setBounds (comp.getRight() - 64, comp.getY() + 7, 52, 20);
    vu.setBounds (comp.getX() + 55, 146, 240, 100);
    {
        Knob* ks[] = { &thr, &ratio, &atk, &rel, &makeup, &compMix };
        for (int i = 0; i < 6; ++i)
            ks[i]->setBounds (comp.getX() + 15 + (i % 3) * 107, 254 + (i / 3) * 86, 106, 84);
    }

    // 02 EQ
    eqOn.setBounds (eq.getRight() - 64, eq.getY() + 7, 52, 20);
    eqDisplay.setBounds (388, 144, 686, 126);
    {
        auto c0 = eqColumn (0), c1 = eqColumn (1), c2 = eqColumn (2), c3 = eqColumn (3), c4 = eqColumn (4), c5 = eqColumn (5);
        auto top = [] (Rectangle<int> c) { return c.withHeight (eqKnobH); };
        auto bot = [] (Rectangle<int> c) { return c.withY (eqRow2).withHeight (eqKnobH); };
        hpf.setBounds (top (c0));
        lsF.setBounds (top (c1)); lsG.setBounds (bot (c1));
        p1F.setBounds (top (c2).removeFromLeft (76)); p1Q.setBounds (top (c2).removeFromRight (76)); p1G.setBounds (bot (c2));
        p2F.setBounds (top (c3).removeFromLeft (76)); p2Q.setBounds (top (c3).removeFromRight (76)); p2G.setBounds (bot (c3));
        hsF.setBounds (top (c4)); hsG.setBounds (bot (c4));
        lpf.setBounds (top (c5));
    }

    // 03 Saturation
    satOn.setBounds (sat.getRight() - 64, sat.getY() + 7, 52, 20);
    satType.setBounds (sat.getX() + 14, 482, 322, 28);
    transfer.setBounds (sat.getX() + 14, 520, 156, 168);
    drive.setBounds (sat.getX() + 176, 516, 84, 114);
    satMix.setBounds (sat.getX() + 262, 528, 80, 100);

    // 04 Advisor
    stageMap.setBounds (388, 478, 412, 222);
    advice.setBounds (806, 478, 268, 222);
}

//==============================================================================
namespace
{
    void drawScrew (Graphics& g, Point<float> c, float r = 5.0f)
    {
        g.setGradientFill (ColourGradient (Colour (0xff8d8598), c.x - r, c.y - r, Colour (0xff2a2630), c.x + r, c.y + r, false));
        g.fillEllipse (Rectangle<float> (r * 2, r * 2).withCentre (c));
        g.setColour (Colour (0xff0a090c));
        g.drawEllipse (Rectangle<float> (r * 2, r * 2).withCentre (c), 1.0f);
        g.drawLine ({ c.translated (-r * 0.6f, r * 0.6f), c.translated (r * 0.6f, -r * 0.6f) }, 1.4f);
    }

    void drawPanel (Graphics& g, Rectangle<int> ri, const String& number, const String& title, const String& subtitle = {})
    {
        auto r = ri.toFloat();
        // shadow
        for (int i = 4; i > 0; --i)
        {
            g.setColour (Colour (0x16000000));
            g.fillRoundedRectangle (r.translated (0, 3).expanded ((float) i), 10.0f);
        }
        g.setColour (Theme::panelEdge);
        g.fillRoundedRectangle (r, 9.0f);
        auto body = r.reduced (2.0f);
        g.setGradientFill (ColourGradient (Theme::panelTop, 0, body.getY(), Theme::panelBottom, 0, body.getBottom(), false));
        g.fillRoundedRectangle (body, 8.0f);
        g.setColour (Theme::panelLight.withAlpha (0.45f));
        g.drawHorizontalLine ((int) body.getY() + 1, body.getX() + 8, body.getRight() - 8);

        // header strip
        auto header = Rectangle<float> (body.getX() + 6, body.getY() + 4, body.getWidth() - 12, 22);
        g.setColour (Theme::headerFill);
        g.fillRoundedRectangle (header, 4.0f);
        g.setColour (Colour (0x30ffffff));
        g.drawRoundedRectangle (header, 4.0f, 1.0f);

        g.setFont (Theme::font (Theme::FontKind::Display, 16.0f));
        g.setColour (Theme::green);
        g.drawText (number, header.withTrimmedLeft (10).withWidth (30), Justification::centredLeft, false);
        g.setColour (Theme::headerText);
        g.drawText (title, header.withTrimmedLeft (38), Justification::centredLeft, false);
        if (subtitle.isNotEmpty())
        {
            g.setFont (Theme::font (Theme::FontKind::Label, 11.0f));
            g.setColour (Theme::textDim);
            g.drawText (subtitle, header.withTrimmedLeft (200).withTrimmedRight (72), Justification::centredRight, false);
        }

        drawScrew (g, { body.getX() + 9, body.getBottom() - 9 }, 4.0f);
        drawScrew (g, { body.getRight() - 9, body.getBottom() - 9 }, 4.0f);
    }

    void drawInset (Graphics& g, Rectangle<int> r)
    {
        g.setColour (Colour (0xff050407));
        g.fillRoundedRectangle (r.toFloat().expanded (3.0f), 6.0f);
        g.setColour (Colour (0x22ffffff));
        g.drawRoundedRectangle (r.toFloat().expanded (3.5f), 6.0f, 1.0f);
    }
}

void MainPanel::renderBackground (Graphics& g)
{
    using namespace Layout;
    const auto all = Rectangle<float> ((float) W, (float) H);

    g.fillAll (Theme::bg);
    g.setGradientFill (ColourGradient (Colour (0xff17141d), 0, 0, Colour (0xff09080c), 0, (float) H, false));
    g.fillRoundedRectangle (all.reduced (2.0f), 12.0f);
    g.setColour (Theme::chassisEdge);
    g.drawRoundedRectangle (all.reduced (2.0f), 12.0f, 2.0f);

    // brushed texture
    Random rng (4242);
    for (int i = 0; i < 1800; ++i)
    {
        g.setColour (Colour (rng.nextBool() ? 0x07ffffffu : 0x0a000000u));
        g.fillRect ((float) rng.nextInt (W), (float) rng.nextInt (H), (float) (4 + rng.nextInt (24)), 1.0f);
    }

    // ---- Top bar
    {
        auto t = top.toFloat();
        g.setColour (Colour (0xff050407));
        g.fillRoundedRectangle (t, 9.0f);
        g.setGradientFill (ColourGradient (Colour (0xff221c2b), 0, t.getY(), Colour (0xff121016), 0, t.getBottom(), false));
        g.fillRoundedRectangle (t.reduced (2.0f), 8.0f);
        g.setColour (Theme::violetDim.withAlpha (0.5f));
        g.drawRoundedRectangle (t.reduced (2.0f), 8.0f, 1.0f);
        drawScrew (g, { t.getX() + 10, t.getY() + 10 }, 4.0f);
        drawScrew (g, { t.getX() + 10, t.getBottom() - 10 }, 4.0f);
        drawScrew (g, { t.getRight() - 10, t.getY() + 10 }, 4.0f);
        drawScrew (g, { t.getRight() - 10, t.getBottom() - 10 }, 4.0f);

        // Logo
        const auto logoFont = Theme::font (Theme::FontKind::Display, 46.0f);
        g.setFont (logoFont);
        const String a ("ALPHA"), b ("CARIBE");
        const float aw = GlyphArrangement::getStringWidth (logoFont, a);
        const float x0 = 34.0f, y0 = 14.0f;
        g.setColour (Colour (0xff000000));
        g.drawText (a, Rectangle<float> (x0 + 2, y0 + 3, 200, 56), Justification::centredLeft, false);
        g.drawText (b, Rectangle<float> (x0 + aw + 12 + 2, y0 + 3, 220, 56), Justification::centredLeft, false);
        g.setColour (Theme::green);
        g.drawText (a, Rectangle<float> (x0, y0, 200, 56), Justification::centredLeft, false);
        g.setColour (Theme::violet.brighter (0.35f));
        g.drawText (b, Rectangle<float> (x0 + aw + 12, y0, 220, 56), Justification::centredLeft, false);

        g.setFont (Theme::font (Theme::FontKind::Label, 11.0f));
        g.setColour (Theme::textDim);
        g.drawText ("LATIN CHANNEL STRIP  /  SALSA  BACHATA  MERENGUE", Rectangle<float> (x0, 70, 330, 16), Justification::centredLeft, false);

        g.setFont (Theme::font (Theme::FontKind::Label, 11.0f));
        g.setColour (Theme::headerText);
        g.drawText ("GENRE", Rectangle<float> (378, 20, 64, 28), Justification::centredRight, false);
        g.drawText ("INSTRUMENT", Rectangle<float> (370, 57, 72, 28), Justification::centredRight, false);

        drawInset (g, { 836, 22, 26, 66 });
        g.setFont (Theme::font (Theme::FontKind::Mono, 9.0f));
        g.setColour (Theme::textDim);
        g.drawText ("I", Rectangle<float> (836, 88, 11, 10), Justification::centred, false);
        g.drawText ("O", Rectangle<float> (851, 88, 11, 10), Justification::centred, false);

        // Vent grille
        auto v = Rectangle<float> (1042, 24, 36, 60);
        g.setColour (Colour (0xff050407));
        g.fillRoundedRectangle (v, 5.0f);
        for (int i = 0; i < 6; ++i)
        {
            auto slit = Rectangle<float> (v.getX() + 5 + (float) i * 5.0f, v.getY() + 6, 2.5f, v.getHeight() - 12);
            g.setColour (Theme::violetDim.withAlpha (0.9f));
            g.fillRoundedRectangle (slit, 1.2f);
        }
    }

    // ---- Panels
    drawPanel (g, comp, "01", "COMPRESSOR", {});
    drawPanel (g, eq, "02", "EQUALIZER", "6 BANDS  /  DOUBLE-CLICK A KNOB = DEFAULT");
    drawPanel (g, sat, "03", "SATURATION", {});
    drawPanel (g, adv, "04", "MIX ADVISOR", "RECOMMENDED FADER LEVEL + PAN FOR YOUR DAW MIXER");

    drawInset (g, vu.getBounds());
    drawInset (g, eqDisplay.getBounds());
    drawInset (g, transfer.getBounds());
    drawInset (g, stageMap.getBounds());
    drawInset (g, advice.getBounds());

    // EQ band column separators and labels
    g.setFont (Theme::font (Theme::FontKind::Label, 10.0f));
    for (int i = 0; i < 6; ++i)
    {
        auto c = eqColumn (i);
        if (i > 0)
        {
            g.setColour (Colour (0x40000000));
            g.drawVerticalLine (c.getX() - 1, (float) c.getY() + 4, (float) c.getBottom() - 4);
            g.setColour (Colour (0x18ffffff));
            g.drawVerticalLine (c.getX(), (float) c.getY() + 4, (float) c.getBottom() - 4);
        }
    }
    g.setColour (Theme::textDim);
    g.setFont (Theme::font (Theme::FontKind::Mono, 11.0f));
    g.drawText ("24 dB/OCT", eqColumn (0).withY (Layout::eqRow2 + 20).withHeight (16), Justification::centred, false);
    g.drawText ("12 dB/OCT", eqColumn (5).withY (Layout::eqRow2 + 20).withHeight (16), Justification::centred, false);

    // Saturation note
    g.setFont (Theme::font (Theme::FontKind::Mono, 10.0f));
    g.setColour (Theme::textDim);
    g.drawText ("2X OVERSAMPLED", Rectangle<int> (sat.getX() + 176, 640, 170, 14), Justification::centred, false);
    g.drawText ("LEVEL-COMPENSATED", Rectangle<int> (sat.getX() + 176, 654, 170, 14), Justification::centred, false);

    // Signal flow arrow between compressor and EQ
    {
        Path arrow;
        const float y = 120.0f, x = 366.0f;
        arrow.addTriangle (x, y - 5, x, y + 5, x + 8, y);
        g.setColour (Theme::green.withAlpha (0.7f));
        g.fillPath (arrow);
    }

    // Footer
    g.setFont (Theme::font (Theme::FontKind::Mono, 11.0f));
    g.setColour (Theme::textDim);
    g.drawText ("ALPHA CARIBE  v" ALPHA_VERSION_STRING, Rectangle<int> (22, 716, 300, 18), Justification::centredLeft, false);
    g.drawText ("COMP > EQ > SAT > ADVICE", Rectangle<int> (W - 330, 716, 300, 18), Justification::centredRight, false);
}

void MainPanel::paint (Graphics& g)
{
    if (background.needsRender (g, getLocalBounds()))
    {
        auto bg = background.beginRender();
        renderBackground (*bg);
    }
    background.draw (g, getLocalBounds());
}

//==============================================================================
void MainPanel::refreshSelection()
{
    const int g = proc.getGenre(), i = proc.getInstrument();
    if (g == shownGenre && i == shownInstrument) return;
    shownGenre = g; shownInstrument = i;
    instrumentSelector.setGenre (g);
    stageMap.update (g, i);
    advice.update (g, i);
}

void MainPanel::timerTick()
{
    refreshSelection();

    // EQ curve: update() returns immediately when nothing changed
    auto v = [this] (const char* id) { return state.getRawParameterValue (id)->load(); };
    EqParams e;
    e.hpf = v (ParamIDs::hpf); e.lsF = v (ParamIDs::lsFreq); e.lsG = v (ParamIDs::lsGain);
    e.p1F = v (ParamIDs::p1Freq); e.p1G = v (ParamIDs::p1Gain); e.p1Q = v (ParamIDs::p1Q);
    e.p2F = v (ParamIDs::p2Freq); e.p2G = v (ParamIDs::p2Gain); e.p2Q = v (ParamIDs::p2Q);
    e.hsF = v (ParamIDs::hsFreq); e.hsG = v (ParamIDs::hsGain); e.lpf = v (ParamIDs::lpf);
    eqDisplay.update (e, proc.currentSampleRate.load(), v (ParamIDs::eqOn) > 0.5f);

    transfer.update ((int) v (ParamIDs::satType), v (ParamIDs::satDrive), v (ParamIDs::satMix), v (ParamIDs::satOn) > 0.5f);

    // Meters
    auto toDb = [] (float x) { return Decibels::gainToDecibels (x, -100.0f); };
    inMeter.setLevelDb (toDb (proc.inputPeak.exchange (0.0f)));
    outMeter.setLevelDb (toDb (proc.outputPeak.exchange (0.0f)));
    vu.setGainReduction (proc.gainReductionDb.exchange (0.0f));
}

//==============================================================================
AlphaCaribeEditor::AlphaCaribeEditor (AlphaCaribeProcessor& p)
    : AudioProcessorEditor (p), proc (p), panel (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);
    addAndMakeVisible (panel);

    const float s = jlimit (0.6f, 1.6f, proc.uiScale);
    setResizable (true, true);
    setResizeLimits (roundToInt (MainPanel::W * 0.6), roundToInt (MainPanel::H * 0.6),
                     roundToInt (MainPanel::W * 1.6), roundToInt (MainPanel::H * 1.6));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) MainPanel::W / (double) MainPanel::H);
    setSize (roundToInt (MainPanel::W * s), roundToInt (MainPanel::H * s));

    startTimerHz (30);
}

AlphaCaribeEditor::~AlphaCaribeEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void AlphaCaribeEditor::paint (Graphics& g) { g.fillAll (Theme::bg); }

void AlphaCaribeEditor::resized()
{
    const float s = (float) getWidth() / (float) MainPanel::W;
    panel.setBounds (0, 0, MainPanel::W, MainPanel::H);
    panel.setTransform (AffineTransform::scale (s));
    proc.uiScale = s;
}

void AlphaCaribeEditor::timerCallback() { panel.timerTick(); }
