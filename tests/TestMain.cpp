// Offline test harness: DSP sanity, CPU cost, state handling and GUI paint timing.
#include "PluginProcessor.h"
#include "AlphaSafetyTest.h"
#include "gui/PluginEditor.h"
#include <chrono>
#include <iostream>

using namespace juce;
using Clock = std::chrono::high_resolution_clock;

static int failures = 0;
#define CHECK(cond, msg) do { if (! (cond)) { ++failures; std::cout << "  FAIL: " << msg << "\n"; } else std::cout << "  ok: " << msg << "\n"; } while (0)

static void setParam (AlphaCaribeProcessor& p, const char* id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static double runAudio (AlphaCaribeProcessor& p, double fs, int block, int channels, double seconds, bool& finite, float& peak)
{
    p.setPlayConfigDetails (channels, channels, fs, block);
    p.prepareToPlay (fs, block);
    AudioBuffer<float> buf (channels, block);
    MidiBuffer midi;
    Random rng (1);
    const int total = (int) (fs * seconds);
    double phase = 0;
    finite = true; peak = 0;
    auto t0 = Clock::now();
    for (int pos = 0; pos < total; pos += block)
    {
        for (int c = 0; c < channels; ++c)
            for (int i = 0; i < block; ++i)
                buf.setSample (c, i, 0.3f * (float) std::sin (phase + i * 2 * MathConstants<double>::pi * 220.0 / fs)
                                     + 0.05f * (rng.nextFloat() * 2 - 1));
        phase += block * 2 * MathConstants<double>::pi * 220.0 / fs;
        p.processBlock (buf, midi);
        for (int c = 0; c < channels; ++c)
            for (int i = 0; i < block; ++i)
            {
                const float s = buf.getSample (c, i);
                if (! std::isfinite (s)) finite = false;
                peak = jmax (peak, std::abs (s));
            }
    }
    const double elapsed = std::chrono::duration<double> (Clock::now() - t0).count();
    return elapsed / seconds; // fraction of real time used
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    const String outDir = argc > 1 ? argv[1] : ".";

    std::cout << "== DSP ==\n";
    {
        AlphaCaribeProcessor p;
        bool finite; float peak;
        for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            const double load = runAudio (p, fs, 256, 2, 5.0, finite, peak);
            std::cout << "  fs " << fs << "  CPU " << String (load * 100.0, 3) << "% of one core, latency " << p.getLatencySamples() << " samples\n";
            CHECK (finite, "finite output at " + String (fs));
            CHECK (load < 0.05, "CPU below 5% of a core");
        }
        for (int block : { 1, 7, 64, 333, 4096, 8192 })
        {
            runAudio (p, 48000, block, 2, 1.0, finite, peak);
            CHECK (finite && peak < 4.0f, "block size " + String (block) + " (peak " + String (peak, 2) + ")");
        }
        runAudio (p, 48000, 512, 1, 1.0, finite, peak);
        CHECK (finite && peak > 0.05f, "mono layout");

        // Extreme settings
        setParam (p, ParamIDs::satDrive, 24); setParam (p, ParamIDs::satType, 1);
        setParam (p, ParamIDs::compRatio, 20); setParam (p, ParamIDs::compThr, -60); setParam (p, ParamIDs::compMakeup, 24);
        setParam (p, ParamIDs::p1Gain, 15); setParam (p, ParamIDs::p1Q, 6); setParam (p, ParamIDs::hpf, 1000); setParam (p, ParamIDs::lpf, 2000);
        const double load = runAudio (p, 192000, 32, 2, 2.0, finite, peak);
        CHECK (finite, "extreme settings stay finite (peak " + String (peak, 2) + ", CPU " + String (load * 100, 2) + "%)");
    }

    std::cout << "== Bypass ==\n";
    {
        AlphaCaribeProcessor p;
        setParam (p, ParamIDs::bypass, 1.0f);
        p.setPlayConfigDetails (2, 2, 48000, 256);
        p.prepareToPlay (48000, 256);
        const int lat = p.getLatencySamples();
        AudioBuffer<float> in (2, 256), buf (2, 256);
        MidiBuffer midi;
        std::vector<float> history;
        float maxErr = 0;
        for (int b = 0; b < 40; ++b)
        {
            for (int i = 0; i < 256; ++i)
            {
                const float s = (float) std::sin ((b * 256 + i) * 0.05);
                in.setSample (0, i, s); in.setSample (1, i, s);
                history.push_back (s);
            }
            buf.makeCopyOf (in);
            p.processBlock (buf, midi);
            if (b > 10)
                for (int i = 0; i < 256; ++i)
                {
                    const size_t idx = (size_t) (b * 256 + i - lat);
                    maxErr = jmax (maxErr, std::abs (buf.getSample (0, i) - history[idx]));
                }
        }
        CHECK (maxErr < 1.0e-6f, "bypass is bit-exact delayed dry (err " + String (maxErr) + ", latency " + String (lat) + ")");
    }

    std::cout << "== Presets & state ==\n";
    {
        AlphaCaribeProcessor p;
        p.applyRecommended (Caribe::Bachata, Caribe::Guira);
        const auto pr = Caribe::getPreset (Caribe::Bachata, Caribe::Guira);
        CHECK (std::abs (p.apvts.getRawParameterValue (ParamIDs::hpf)->load() - pr.hpf) < 1.0f, "bachata guira HPF loaded");
        CHECK (std::abs (p.apvts.getRawParameterValue (ParamIDs::compThr)->load() - pr.thr) < 0.05f, "threshold loaded");

        setParam (p, ParamIDs::genre, Caribe::Bachata);
        setParam (p, ParamIDs::instrument, Caribe::Guira);
        p.applyRecommendedForCurrentSelection();
        setParam (p, ParamIDs::p2Gain, 7.5f); // user tweak
        MemoryBlock mb;
        p.getStateInformation (mb);

        AlphaCaribeProcessor q;
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        // let the processor's selection timer run: it must NOT overwrite restored settings
        MessageManager::getInstance()->runDispatchLoopUntil (400);
        CHECK (q.getGenre() == Caribe::Bachata && q.getInstrument() == Caribe::Guira, "selection restored");
        CHECK (std::abs (q.apvts.getRawParameterValue (ParamIDs::p2Gain)->load() - 7.5f) < 0.05f, "user tweak survives reload");

        // Changing the instrument loads its preset
        setParam (q, ParamIDs::instrument, Caribe::ElectricBass);
        MessageManager::getInstance()->runDispatchLoopUntil (400);
        const auto bp = Caribe::getPreset (Caribe::Bachata, Caribe::ElectricBass);
        CHECK (std::abs (q.apvts.getRawParameterValue (ParamIDs::lpf)->load() - bp.lpf) < 5.0f, "instrument change loads preset");

        int count = 0;
        for (int g = 0; g < Caribe::numGenres; ++g)
            for (int i = 0; i < Caribe::numInstruments; ++i)
            {
                auto x = Caribe::getPreset (g, i);
                auto inRange = [] (float v, float lo, float hi) { return v >= lo && v <= hi; };
                if (! (inRange (x.hpf, Ranges::hpfMin, Ranges::hpfMax) && inRange (x.lsF, Ranges::lsMin, Ranges::lsMax)
                       && inRange (x.p1F, Ranges::p1Min, Ranges::p1Max) && inRange (x.p2F, Ranges::p2Min, Ranges::p2Max)
                       && inRange (x.hsF, Ranges::hsMin, Ranges::hsMax) && inRange (x.lpf, Ranges::lpfMin, Ranges::lpfMax)
                       && x.lpf > x.hpf * 2))
                    std::cout << "  preset out of range: genre " << g << " inst " << i << "\n", ++count;
            }
        CHECK (count == 0, "all presets inside parameter ranges");
    }

    std::cout << "== GUI ==\n";
    {
        AlphaCaribeProcessor p;
        p.setPlayConfigDetails (2, 2, 48000, 512);
        p.prepareToPlay (48000, 512);
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);

        for (auto [g, i, name] : { std::tuple { 0, (int) Caribe::Congas, "salsa_congas" },
                                   std::tuple { 1, (int) Caribe::Requinto, "bachata_requinto" },
                                   std::tuple { 2, (int) Caribe::Tambora, "merengue_tambora" } })
        {
            setParam (p, ParamIDs::genre, (float) g);
            setParam (p, ParamIDs::instrument, (float) i);
            p.applyRecommendedForCurrentSelection();
            MessageManager::getInstance()->runDispatchLoopUntil (200);
            p.inputPeak = 0.3f; p.outputPeak = 0.5f; p.gainReductionDb = 5.0f;
            for (int k = 0; k < 8; ++k) { static_cast<MainPanel*> (ed->getChildComponent (0))->timerTick(); }
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            File (outDir).getChildFile (String (name) + ".png").deleteFile();
            FileOutputStream os (File (outDir).getChildFile (String (name) + ".png"));
            PNGImageFormat().writeImageToStream (img, os);
        }

        // Paint timing: first paint (renders caches) vs steady state
        auto timePaint = [&] (Rectangle<int> area, int reps)
        {
            Image img (Image::ARGB, ed->getWidth(), ed->getHeight(), true);
            auto t0 = Clock::now();
            for (int r = 0; r < reps; ++r)
            {
                Graphics g (img);
                g.reduceClipRegion (area);
                ed->paintEntireComponent (g, true);
            }
            return std::chrono::duration<double, std::milli> (Clock::now() - t0).count() / reps;
        };
        auto* panel = static_cast<MainPanel*> (ed->getChildComponent (0));
        ed->setSize (1100, 740);
        std::cout << "  full paint (cold caches): " << timePaint (ed->getLocalBounds(), 1) << " ms\n";
        const double full = timePaint (ed->getLocalBounds(), 20);
        std::cout << "  full paint (warm):        " << full << " ms\n";
        const double meters = timePaint ({ 836, 22, 26, 66 }, 200);
        std::cout << "  meter area repaint:       " << meters << " ms\n";
        const double vu = timePaint ({ 69, 146, 240, 100 }, 200);
        std::cout << "  VU area repaint:          " << vu << " ms\n";
        const double eq = timePaint ({ 388, 144, 686, 126 }, 100);
        std::cout << "  EQ display repaint:       " << eq << " ms\n";
        const double knob = timePaint ({ 29, 254, 106, 84 }, 200);
        std::cout << "  single knob repaint:      " << knob << " ms\n";

        // Timer tick cost with changing meters + EQ curve recompute
        auto t0 = Clock::now();
        for (int k = 0; k < 300; ++k)
        {
            p.inputPeak = 0.1f + 0.4f * (float) (k % 7) / 7.0f;
            p.gainReductionDb = (float) (k % 10);
            setParam (p, ParamIDs::p1Gain, (float) (k % 12) - 6.0f);
            panel->timerTick();
        }
        const double tick = std::chrono::duration<double, std::milli> (Clock::now() - t0).count() / 300.0;
        std::cout << "  timer tick incl. EQ curve rebuild: " << tick << " ms\n";

        CHECK (full < 40.0, "full repaint under 40 ms (software renderer)");
        CHECK (meters < 1.0 && vu < 2.5, "meter repaints are cheap");
        CHECK (tick < 2.0, "UI timer tick under 2 ms");

        ed->setSize (1650, 1110);
        auto big = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File (outDir).getChildFile ("scaled_150.png").deleteFile();
        FileOutputStream os (File (outDir).getChildFile ("scaled_150.png"));
        PNGImageFormat().writeImageToStream (big, os);
        std::cout << "  scaled full paint (warm): " << timePaint (ed->getLocalBounds(), 5) << " ms\n";
        ed = nullptr;
    }

    std::cout << "== Recovery from NaN / Inf (the plug-in must not stay silent) ==\n";
    {
        for (int block : { 64, 512 })
        {
            AlphaCaribeProcessor ref, p;
            const auto clean = alpha_safety_test::runCleanReference (ref, 48000, block, 2);
            const auto r = alpha_safety_test::runPoisonTest (p, 48000, block, 2);
            CHECK (r.finite, "output stays finite after a NaN/Inf input block (block " + String (block) + ")");
            CHECK (alpha_safety_test::backToNormal (r, clean), "level is back to normal after a NaN/Inf input block (block "
                   + String (block) + ", after " + String (r.peakAfter, 3) + ", clean run " + String (clean.peakAfter, 3) + ")");
        }
        {
            // NaN born inside the DSP (filter state), not coming from the host
            AlphaCaribeProcessor ref, p;
            const auto clean = alpha_safety_test::runCleanReference (ref, 48000, 256, 2);
            const auto r = alpha_safety_test::runPoisonTest (p, 48000, 256, 2, nullptr, [&p] { p.debugPoisonDspState(); });
            CHECK (r.finite, "output stays finite with a NaN inside the filter state");
            CHECK (alpha_safety_test::backToNormal (r, clean), "level is back to normal after a NaN inside the filter state (after "
                   + String (r.peakAfter, 3) + ", clean run " + String (clean.peakAfter, 3) + ")");
        }
    }

    std::cout << (failures == 0 ? "ALL TESTS PASSED\n" : "SOME TESTS FAILED\n");
    return failures == 0 ? 0 : 1;
}
