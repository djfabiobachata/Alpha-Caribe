#include "PluginProcessor.h"
#include "AlphaSafety.h"
#include "gui/PluginEditor.h"

using namespace juce;

//==============================================================================
namespace
{
    NormalisableRange<float> logRange (float minV, float maxV)
    {
        return { minV, maxV,
                 [] (float s, float e, float t) { return s * std::pow (e / s, t); },
                 [] (float s, float e, float v) { return std::log (v / s) / std::log (e / s); },
                 [] (float s, float e, float v) { return jlimit (s, e, v); } };
    }

    String hzString (float v, int)
    {
        return v >= 1000.0f ? String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                            : String (roundToInt (v)) + " Hz";
    }

    String dbString (float v, int)  { return (v > 0.04f ? "+" : "") + String (v, 1) + " dB"; }
    String msString (float v, int)  { return v < 10.0f ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"; }
    String pctString (float v, int) { return String (roundToInt (v)) + " %"; }
    String ratioString (float v, int) { return String (v, v < 10.0f ? 1 : 0) + ":1"; }
    String qString (float v, int)   { return String (v, 2); }

    std::unique_ptr<AudioParameterFloat> floatParam (const char* id, const String& name, NormalisableRange<float> range,
                                                     float def, String (*fmt) (float, int))
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
                                                      AudioParameterFloatAttributes().withStringFromValueFunction (fmt));
    }

    std::unique_ptr<AudioParameterBool> boolParam (const char* id, const String& name, bool def)
    {
        return std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def);
    }
}

AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace ParamIDs;
    AudioProcessorValueTreeState::ParameterLayout layout;
    const auto def = Caribe::getPreset (Caribe::Salsa, Caribe::LeadVocal);

    layout.add (floatParam (inGain,  "Input",  { Ranges::gainMin, Ranges::gainMax, 0.01f }, 0.0f, dbString));
    layout.add (floatParam (outGain, "Output", { Ranges::gainMin, Ranges::gainMax, 0.01f }, 0.0f, dbString));
    layout.add (boolParam (bypass, "Bypass", false));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { genre, 1 }, "Genre", Caribe::genreNames(), 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { instrument, 1 }, "Instrument", Caribe::instrumentNames(), 0));

    NormalisableRange<float> ratioR { 1.0f, 20.0f, 0.01f }; ratioR.setSkewForCentre (4.0f);
    NormalisableRange<float> atkR { 0.1f, 100.0f, 0.01f };  atkR.setSkewForCentre (10.0f);
    NormalisableRange<float> relR { 10.0f, 1000.0f, 0.1f }; relR.setSkewForCentre (120.0f);

    layout.add (boolParam (compOn, "Comp On", true));
    layout.add (floatParam (compThr,    "Comp Threshold", { -60.0f, 0.0f, 0.01f }, def.thr, dbString));
    layout.add (floatParam (compRatio,  "Comp Ratio", ratioR, def.ratio, ratioString));
    layout.add (floatParam (compAtk,    "Comp Attack", atkR, def.atk, msString));
    layout.add (floatParam (compRel,    "Comp Release", relR, def.rel, msString));
    layout.add (floatParam (compMakeup, "Comp Makeup", { 0.0f, 24.0f, 0.01f }, def.makeup, dbString));
    layout.add (floatParam (compMix,    "Comp Mix", { 0.0f, 100.0f, 0.1f }, def.mix, pctString));

    const NormalisableRange<float> gainR { -Ranges::eqGain, Ranges::eqGain, 0.01f };
    layout.add (boolParam (eqOn, "EQ On", true));
    layout.add (floatParam (hpf,    "EQ HPF",        logRange (Ranges::hpfMin, Ranges::hpfMax), def.hpf, hzString));
    layout.add (floatParam (lsFreq, "EQ Low Freq",   logRange (Ranges::lsMin, Ranges::lsMax), def.lsF, hzString));
    layout.add (floatParam (lsGain, "EQ Low Gain",   gainR, def.lsG, dbString));
    layout.add (floatParam (p1Freq, "EQ Mid1 Freq",  logRange (Ranges::p1Min, Ranges::p1Max), def.p1F, hzString));
    layout.add (floatParam (p1Gain, "EQ Mid1 Gain",  gainR, def.p1G, dbString));
    layout.add (floatParam (p1Q,    "EQ Mid1 Q",     logRange (0.3f, 6.0f), def.p1Q, qString));
    layout.add (floatParam (p2Freq, "EQ Mid2 Freq",  logRange (Ranges::p2Min, Ranges::p2Max), def.p2F, hzString));
    layout.add (floatParam (p2Gain, "EQ Mid2 Gain",  gainR, def.p2G, dbString));
    layout.add (floatParam (p2Q,    "EQ Mid2 Q",     logRange (0.3f, 6.0f), def.p2Q, qString));
    layout.add (floatParam (hsFreq, "EQ High Freq",  logRange (Ranges::hsMin, Ranges::hsMax), def.hsF, hzString));
    layout.add (floatParam (hsGain, "EQ High Gain",  gainR, def.hsG, dbString));
    layout.add (floatParam (lpf,    "EQ LPF",        logRange (Ranges::lpfMin, Ranges::lpfMax), def.lpf, hzString));

    layout.add (boolParam (satOn, "Sat On", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { satType, 1 }, "Sat Type", StringArray { "Tape", "Tube", "Clip" }, def.satType));
    layout.add (floatParam (satDrive, "Sat Drive", { 0.0f, 24.0f, 0.01f }, def.drive, dbString));
    layout.add (floatParam (satMix,   "Sat Mix", { 0.0f, 100.0f, 0.1f }, def.satMix, pctString));
    return layout;
}

//==============================================================================
AlphaCaribeProcessor::AlphaCaribeProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AlphaCaribe", createParameterLayout())
{
    using namespace ParamIDs;
    auto raw = [this] (const char* id) { auto* p = apvts.getRawParameterValue (id); jassert (p != nullptr); return p; };

    inGainParam = raw (inGain);   outGainParam = raw (outGain);
    genreParam = raw (genre);     instrumentParam = raw (instrument);
    compOn = raw (ParamIDs::compOn); compThr = raw (ParamIDs::compThr); compRatio = raw (ParamIDs::compRatio);
    compAtk = raw (ParamIDs::compAtk); compRel = raw (ParamIDs::compRel); compMakeup = raw (ParamIDs::compMakeup);
    compMix = raw (ParamIDs::compMix);
    eqOn = raw (ParamIDs::eqOn);
    const char* eqIds[12] = { hpf, lsFreq, lsGain, p1Freq, p1Gain, p1Q, p2Freq, p2Gain, p2Q, hsFreq, hsGain, lpf };
    for (size_t i = 0; i < 12; ++i) eqParams[i] = raw (eqIds[i]);
    satOn = raw (ParamIDs::satOn); satType = raw (ParamIDs::satType);
    satDrive = raw (ParamIDs::satDrive); satMix = raw (ParamIDs::satMix);
    bypassParam = dynamic_cast<AudioParameterBool*> (apvts.getParameter (bypass));

    loadedGenre = 0;
    loadedInstrument = 0;

    // Report the (sample-rate independent) oversampling latency up front so hosts never see it change.
    dsp::Oversampling<float> probe (2, 1, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    setLatencySamples ((int) std::lround (probe.getLatencyInSamples()));

    startTimerHz (10);
}

AlphaCaribeProcessor::~AlphaCaribeProcessor() { stopTimer(); }

bool AlphaCaribeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return out == AudioChannelSet::mono() || out == AudioChannelSet::stereo();
}

//==============================================================================
void AlphaCaribeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate > 0 ? sampleRate : 44100.0;
    currentSampleRate = fs;
    maxChunk = jlimit (64, 2048, samplesPerBlock > 0 ? samplesPerBlock : 512);

    oversampling = std::make_unique<dsp::Oversampling<float>> (2, 1, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampling->initProcessing ((size_t) maxChunk);
    latency = (int) std::lround (oversampling->getLatencyInSamples());
    setLatencySamples (latency);

    dryDelay.setSize (2, latency + 1);
    dryDelay.clear();
    dryWritePos = 0;
    dryScratch.setSize (2, maxChunk);

    compressor.prepare (fs);
    for (auto& ch : eqFilters) for (auto& f : ch) f.reset();
    dcX = {}; dcY = {};
    dcCoeff = (float) std::exp (-2.0 * MathConstants<double>::pi * 4.0 / fs);

    const double ramp = 0.02;
    auto initSm = [&] (SmoothedValue<float>& s, float v, double secs) { s.reset (fs, secs); s.setCurrentAndTargetValue (v); };
    initSm (inGainSm,  Decibels::decibelsToGain (inGainParam->load()), ramp);
    initSm (outGainSm, Decibels::decibelsToGain (outGainParam->load()), ramp);
    initSm (makeupSm,  compMakeup->load(), ramp);
    initSm (compAmountSm, compOn->load() > 0.5f ? compMix->load() * 0.01f : 0.0f, ramp);
    initSm (eqAmountSm,   eqOn->load() > 0.5f ? 1.0f : 0.0f, ramp);
    initSm (satAmountSm,  satOn->load() > 0.5f ? satMix->load() * 0.01f : 0.0f, ramp);
    initSm (driveSm,      satDrive->load(), ramp);
    initSm (bypassSm,     bypassParam->get() ? 1.0f : 0.0f, 0.03);
    for (size_t i = 0; i < 12; ++i)
    {
        const float v = eqParams[i]->load();
        initSm (eqSm[i], eqIsLog[i] ? std::log (v) : v, 0.03);
    }
    eqNeedsDesign = true;
    satTypeCurrent = (int) satType->load();
}

void AlphaCaribeProcessor::updateEqTargets()
{
    for (size_t i = 0; i < 12; ++i)
    {
        const float v = eqParams[i]->load();
        eqSm[i].setTargetValue (eqIsLog[i] ? std::log (v) : v);
    }
}

void AlphaCaribeProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    const int numCh = jmin (2, numIn, buffer.getNumChannels());
    const int n = buffer.getNumSamples();
    if (numCh == 0 || n == 0 || oversampling == nullptr)
        return;

    // Block-rate parameter targets
    inGainSm.setTargetValue (Decibels::decibelsToGain (inGainParam->load()));
    outGainSm.setTargetValue (Decibels::decibelsToGain (outGainParam->load()));
    makeupSm.setTargetValue (compMakeup->load());
    compAmountSm.setTargetValue (compOn->load() > 0.5f ? compMix->load() * 0.01f : 0.0f);
    eqAmountSm.setTargetValue (eqOn->load() > 0.5f ? 1.0f : 0.0f);
    satAmountSm.setTargetValue (satOn->load() > 0.5f ? satMix->load() * 0.01f : 0.0f);
    driveSm.setTargetValue (satDrive->load());
    bypassSm.setTargetValue (bypassParam->get() ? 1.0f : 0.0f);
    compressor.setParams (compThr->load(), compRatio->load(), compAtk->load(), compRel->load());
    satTypeCurrent = (int) satType->load();
    updateEqTargets();

    float* ptrs[2] = { buffer.getWritePointer (0), numCh > 1 ? buffer.getWritePointer (1) : nullptr };

    // Hosts and other plug-ins can send NaN / Inf / absurd values: never let them in.
    alpha_safety::sanitizeInput (ptrs, numCh, n);

    dspFault = false;
    for (int pos = 0; pos < n; pos += maxChunk)
    {
        const int len = jmin (maxChunk, n - pos);
        float* chunk[2] = { ptrs[0] + pos, ptrs[1] != nullptr ? ptrs[1] + pos : nullptr };
        processChunk (chunk, numCh, len);
    }

    // Self-healing: a non-finite value got into a filter / envelope state. Without this the
    // state feeds itself forever and the plug-in stays silent until it is re-inserted.
    if (dspFault || ! compressor.isHealthy() || ! alpha_safety::isClean (ptrs, numCh, n))
    {
        for (int c = 0; c < numCh; ++c)
            buffer.clear (c, 0, n);
        resetDspState();
    }
}

void AlphaCaribeProcessor::resetDspState() noexcept
{
    compressor.reset();
    for (auto& ch : eqFilters)
        for (auto& f : ch)
            f.reset();
    dcX = {};
    dcY = {};
    if (oversampling != nullptr)
        oversampling->reset();
    dryDelay.clear();
    eqNeedsDesign = true;
}

void AlphaCaribeProcessor::processChunk (float* const* ch, int numCh, int n)
{
    // 1) Dry path (for bypass), delayed by the plugin latency
    const int dlen = dryDelay.getNumSamples();
    for (int c = 0; c < numCh; ++c)
    {
        auto* d = dryDelay.getWritePointer (c);
        auto* s = dryScratch.getWritePointer (c);
        int w = dryWritePos;
        for (int i = 0; i < n; ++i)
        {
            d[w] = ch[c][i];
            int r = w - latency; if (r < 0) r += dlen;
            s[i] = d[r];
            if (++w >= dlen) w = 0;
        }
    }
    dryWritePos = (dryWritePos + n) % dlen;

    const bool fullyBypassed = ! bypassSm.isSmoothing() && bypassSm.getTargetValue() >= 1.0f;

    // 2) Input gain + input meter
    float inPk = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = inGainSm.getNextValue();
        for (int c = 0; c < numCh; ++c)
        {
            ch[c][i] *= g;
            inPk = jmax (inPk, std::abs (ch[c][i]));
        }
    }

    // 3) Compressor
    float maxGr = 0.0f;
    const bool compActive = compAmountSm.isSmoothing() || compAmountSm.getTargetValue() > 0.0f;
    if (compActive && ! fullyBypassed)
    {
        for (int i = 0; i < n; ++i)
        {
            float pk = std::abs (ch[0][i]);
            if (numCh > 1) pk = jmax (pk, std::abs (ch[1][i]));
            const float gr = compressor.process (pk);
            const float makeup = makeupSm.getNextValue();
            const float amt = compAmountSm.getNextValue();
            const float g = std::exp ((makeup - gr) * 0.11512925f); // dB -> gain
            const float k = 1.0f + amt * (g - 1.0f);
            for (int c = 0; c < numCh; ++c) ch[c][i] *= k;
            maxGr = jmax (maxGr, gr * (amt > 0.0f ? 1.0f : 0.0f));
        }
    }
    else
    {
        compressor.reset();
        makeupSm.skip (n);
        compAmountSm.skip (n);
    }

    // 4) EQ
    const bool eqActive = eqAmountSm.isSmoothing() || eqAmountSm.getTargetValue() > 0.0f;
    if (eqActive && ! fullyBypassed)
    {
        constexpr int sub = 32;
        for (int pos = 0; pos < n; pos += sub)
        {
            const int len = jmin (sub, n - pos);
            bool smoothing = eqNeedsDesign;
            for (auto& s : eqSm) smoothing = smoothing || s.isSmoothing();
            if (smoothing)
            {
                EqParams p;
                float v[12];
                for (size_t k = 0; k < 12; ++k)
                {
                    const float x = eqSm[k].skip (len);
                    v[k] = eqIsLog[k] ? std::exp (x) : x;
                }
                p.hpf = v[0]; p.lsF = v[1]; p.lsG = v[2]; p.p1F = v[3]; p.p1G = v[4]; p.p1Q = v[5];
                p.p2F = v[6]; p.p2G = v[7]; p.p2Q = v[8]; p.hsF = v[9]; p.hsG = v[10]; p.lpf = v[11];
                eqCoeffs = ChannelEq::design (p, fs);
                for (auto& chf : eqFilters) for (size_t k = 0; k < chf.size(); ++k) chf[k].c = eqCoeffs[k];
                eqNeedsDesign = false;
            }

            for (int i = pos; i < pos + len; ++i)
            {
                const float amt = eqAmountSm.getNextValue();
                for (int c = 0; c < numCh; ++c)
                {
                    auto& f = eqFilters[(size_t) c];
                    const float x = ch[c][i];
                    float y = x;
                    for (auto& bq : f) y = bq.process (y);
                    ch[c][i] = x + amt * (y - x);
                }
            }
        }
        for (int c = 0; c < numCh; ++c) for (auto& bq : eqFilters[(size_t) c]) bq.snapDenormals();
    }
    else
    {
        eqAmountSm.skip (n);
        for (auto& s : eqSm) s.skip (n);
        eqNeedsDesign = true;
        for (auto& chf : eqFilters) for (auto& bq : chf) bq.reset();
    }

    // 5) Saturation at 2x oversampling (always run so latency stays constant)
    {
        dsp::AudioBlock<float> block (ch, (size_t) numCh, (size_t) n);
        auto up = oversampling->processSamplesUp (block);
        const bool satActive = satAmountSm.isSmoothing() || satAmountSm.getTargetValue() > 0.0f;
        if (satActive && ! fullyBypassed)
        {
            const int type = satTypeCurrent;
            const int upN = (int) up.getNumSamples();
            float amt = satAmountSm.getCurrentValue(), drive = driveSm.getCurrentValue();
            float dg = Decibels::decibelsToGain (drive), comp = Shapers::compensation (type, dg);
            for (int i = 0; i < upN; ++i)
            {
                if ((i & 1) == 0)
                {
                    amt = satAmountSm.getNextValue();
                    if (driveSm.isSmoothing() || i == 0)
                    {
                        drive = driveSm.getNextValue();
                        dg = Decibels::decibelsToGain (drive);
                        comp = Shapers::compensation (type, dg);
                    }
                }
                for (int c = 0; c < numCh; ++c)
                {
                    auto* d = up.getChannelPointer ((size_t) c);
                    const float x = d[i];
                    const float y = Shapers::apply (type, x * dg) * comp;
                    d[i] = x + amt * (y - x);
                }
            }
        }
        else
        {
            satAmountSm.skip (n);
            driveSm.skip (n);
        }
        oversampling->processSamplesDown (block);

        // DC blocker (removes the offset the asymmetric tube shaper creates)
        if (satActive && ! fullyBypassed)
        {
            for (int c = 0; c < numCh; ++c)
            {
                auto& x1 = dcX[(size_t) c]; auto& y1 = dcY[(size_t) c];
                for (int i = 0; i < n; ++i)
                {
                    const float x = ch[c][i];
                    const float y = x - x1 + dcCoeff * y1;
                    x1 = x; y1 = std::abs (y) < 1.0e-20f ? 0.0f : y;
                    ch[c][i] = y;
                }
            }
        }
        else { dcX = {}; dcY = {}; }
    }

    // 6) Output gain, bypass crossfade, output meter
    float outPk = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = outGainSm.getNextValue();
        const float b = bypassSm.getNextValue();
        for (int c = 0; c < numCh; ++c)
        {
            const float wet = ch[c][i] * g;
            const float dry = dryScratch.getReadPointer (c)[i];
            float y = wet + b * (dry - wet);
            if (! std::isfinite (y)) { y = 0.0f; dspFault = true; }
            ch[c][i] = y;
            outPk = jmax (outPk, std::abs (y));
        }
    }

    // Meters: keep the max until the UI collects it
    auto storeMax = [] (std::atomic<float>& a, float v)
    {
        float cur = a.load (std::memory_order_relaxed);
        while (v > cur && ! a.compare_exchange_weak (cur, v, std::memory_order_relaxed)) {}
    };
    storeMax (inputPeak, inPk);
    storeMax (outputPeak, outPk);
    storeMax (gainReductionDb, maxGr);
}

//==============================================================================
void AlphaCaribeProcessor::applyRecommended (int g, int inst)
{
    const auto p = Caribe::getPreset (g, inst);
    auto set = [this] (const char* id, float v)
    {
        if (auto* param = apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (v));
            param->endChangeGesture();
        }
    };
    namespace P = ParamIDs;
    set (P::compThr, p.thr); set (P::compRatio, p.ratio); set (P::compAtk, p.atk); set (P::compRel, p.rel);
    set (P::compMakeup, p.makeup); set (P::compMix, p.mix);
    set (P::hpf, p.hpf); set (P::lsFreq, p.lsF); set (P::lsGain, p.lsG);
    set (P::p1Freq, p.p1F); set (P::p1Gain, p.p1G); set (P::p1Q, p.p1Q);
    set (P::p2Freq, p.p2F); set (P::p2Gain, p.p2G); set (P::p2Q, p.p2Q);
    set (P::hsFreq, p.hsF); set (P::hsGain, p.hsG); set (P::lpf, p.lpf);
    set (P::satType, (float) p.satType); set (P::satDrive, p.drive); set (P::satMix, p.satMix);
    loadedGenre = g;
    loadedInstrument = inst;
}

void AlphaCaribeProcessor::applyRecommendedForCurrentSelection()
{
    applyRecommended (getGenre(), getInstrument());
}

void AlphaCaribeProcessor::timerCallback()
{
    // Selecting a genre or instrument (from our UI, the host or automation) loads its recommended settings.
    const int g = getGenre(), i = getInstrument();
    if (g != loadedGenre || i != loadedInstrument)
        applyRecommended (g, i);
}

//==============================================================================
void AlphaCaribeProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("uiScale", uiScale, nullptr);
    state.setProperty ("version", ALPHA_VERSION_STRING, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AlphaCaribeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = ValueTree::fromXml (*xml);
            apvts.replaceState (state);
            // The restored settings belong to the restored selection: never overwrite them with a preset.
            loadedGenre = getGenre();
            loadedInstrument = getInstrument();
            uiScale = jlimit (0.6f, 2.0f, (float) state.getProperty ("uiScale", 1.0f));
        }
    }
}

//==============================================================================
AudioProcessorEditor* AlphaCaribeProcessor::createEditor() { return new AlphaCaribeEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AlphaCaribeProcessor(); }
