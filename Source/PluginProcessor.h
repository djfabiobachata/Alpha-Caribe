#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>

#include "Parameters.h"
#include "InstrumentData.h"
#include "dsp/ChannelEq.h"
#include "dsp/Dynamics.h"

class AlphaCaribeProcessor : public juce::AudioProcessor,
                             private juce::Timer
{
public:
    AlphaCaribeProcessor();
    ~AlphaCaribeProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Alpha Caribe"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    // Message thread: load the recommended compressor / EQ / saturation for a genre + instrument.
    void applyRecommended (int genre, int instrument);
    void applyRecommendedForCurrentSelection();

    int getGenre() const      { return (int) genreParam->load(); }
    int getInstrument() const { return (int) instrumentParam->load(); }

    juce::AudioProcessorValueTreeState apvts;

    // Metering (written by the audio thread, read by the UI timer)
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f }, gainReductionDb { 0.0f };
    std::atomic<double> currentSampleRate { 44100.0 };

    float uiScale = 1.0f; // persisted editor size

   #if ALPHA_TEST_BUILD
    /** Tests only: puts a NaN straight into the DSP state, as a numerical accident would. */
    void debugPoisonDspState() noexcept
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        for (auto& ch : eqFilters) for (auto& f : ch) { f.s1 = nan; f.s2 = nan; }
        dcY = { nan, nan };
        compressor.debugPoison();
    }
   #endif

private:
    void timerCallback() override;
    void processChunk (float* const* channels, int numChannels, int numSamples);
    void updateEqTargets();
    /** Clears every filter / envelope / oversampler state (real-time safe). */
    void resetDspState() noexcept;

    // Raw parameter pointers (lock-free reads)
    std::atomic<float>* inGainParam = nullptr;  std::atomic<float>* outGainParam = nullptr;
    std::atomic<float>* genreParam = nullptr;   std::atomic<float>* instrumentParam = nullptr;
    std::atomic<float>* compOn = nullptr; std::atomic<float>* compThr = nullptr; std::atomic<float>* compRatio = nullptr;
    std::atomic<float>* compAtk = nullptr; std::atomic<float>* compRel = nullptr; std::atomic<float>* compMakeup = nullptr;
    std::atomic<float>* compMix = nullptr;
    std::atomic<float>* eqOn = nullptr;
    std::array<std::atomic<float>*, 12> eqParams {};
    std::atomic<float>* satOn = nullptr; std::atomic<float>* satType = nullptr;
    std::atomic<float>* satDrive = nullptr; std::atomic<float>* satMix = nullptr;
    juce::AudioParameterBool* bypassParam = nullptr;

    // DSP state
    double fs = 44100.0;
    int maxChunk = 512;
    Compressor compressor;
    ChannelEq::CoeffSet eqCoeffs {};
    std::array<std::array<Biquad, ChannelEq::numStages>, 2> eqFilters {};
    // EQ parameters are smoothed linearly; frequencies and Q in the log domain.
    std::array<juce::SmoothedValue<float>, 12> eqSm;
    static constexpr std::array<bool, 12> eqIsLog { true, true, false, true, false, true, true, false, true, true, false, true };
    bool eqNeedsDesign = true;

    juce::SmoothedValue<float> inGainSm, outGainSm, makeupSm, compAmountSm, eqAmountSm, satAmountSm, bypassSm, driveSm;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    std::array<float, 2> dcX {}, dcY {};
    float dcCoeff = 0.9995f;
    int satTypeCurrent = 0;
    bool dspFault = false;   // set when a non-finite value was produced in this block

    // Dry path for latency-compensated bypass
    juce::AudioBuffer<float> dryDelay;
    int dryWritePos = 0, latency = 0;
    juce::AudioBuffer<float> dryScratch;

    // Preset bookkeeping (message thread)
    int loadedGenre = -1, loadedInstrument = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaCaribeProcessor)
};
