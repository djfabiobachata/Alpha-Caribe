#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace ParamIDs
{
    // Global
    inline constexpr const char* inGain     = "inGain";
    inline constexpr const char* outGain    = "outGain";
    inline constexpr const char* bypass     = "bypass";
    inline constexpr const char* genre      = "genre";
    inline constexpr const char* instrument = "instrument";

    // Compressor
    inline constexpr const char* compOn     = "compOn";
    inline constexpr const char* compThr    = "compThr";
    inline constexpr const char* compRatio  = "compRatio";
    inline constexpr const char* compAtk    = "compAtk";
    inline constexpr const char* compRel    = "compRel";
    inline constexpr const char* compMakeup = "compMakeup";
    inline constexpr const char* compMix    = "compMix";

    // EQ
    inline constexpr const char* eqOn       = "eqOn";
    inline constexpr const char* hpf        = "eqHpf";
    inline constexpr const char* lsFreq     = "eqLsFreq";
    inline constexpr const char* lsGain     = "eqLsGain";
    inline constexpr const char* p1Freq     = "eqP1Freq";
    inline constexpr const char* p1Gain     = "eqP1Gain";
    inline constexpr const char* p1Q        = "eqP1Q";
    inline constexpr const char* p2Freq     = "eqP2Freq";
    inline constexpr const char* p2Gain     = "eqP2Gain";
    inline constexpr const char* p2Q        = "eqP2Q";
    inline constexpr const char* hsFreq     = "eqHsFreq";
    inline constexpr const char* hsGain     = "eqHsGain";
    inline constexpr const char* lpf        = "eqLpf";

    // Saturation
    inline constexpr const char* satOn      = "satOn";
    inline constexpr const char* satType    = "satType";
    inline constexpr const char* satDrive   = "satDrive";
    inline constexpr const char* satMix     = "satMix";
}

namespace Ranges
{
    inline constexpr float gainMin = -24.0f, gainMax = 24.0f;
    inline constexpr float hpfMin = 20.0f,   hpfMax = 1000.0f;
    inline constexpr float lsMin = 30.0f,    lsMax = 600.0f;
    inline constexpr float p1Min = 80.0f,    p1Max = 2500.0f;
    inline constexpr float p2Min = 600.0f,   p2Max = 12000.0f;
    inline constexpr float hsMin = 2000.0f,  hsMax = 16000.0f;
    inline constexpr float lpfMin = 2000.0f, lpfMax = 20000.0f;
    inline constexpr float eqGain = 15.0f;
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
