#pragma once

#include <cmath>
#include <limits>
#include <algorithm>

// Feed-forward, stereo-linked peak compressor with a 6 dB soft knee.
// Gain reduction is smoothed in the dB domain (attack / release ballistics).
class Compressor
{
public:
    void prepare (double sampleRate) { fs = sampleRate; env = 0; }
    void reset() { env = 0; }
    /** False when a NaN / Inf got into the envelope (the caller resets the DSP). */
    bool isHealthy() const noexcept { return std::isfinite (env); }
   #if ALPHA_TEST_BUILD
    void debugPoison() noexcept { env = std::numeric_limits<float>::quiet_NaN(); }
   #endif

    void setParams (float thresholdDb, float ratioIn, float attackMs, float releaseMs)
    {
        thr = thresholdDb;
        slope = 1.0f - 1.0f / std::max (1.0f, ratioIn);
        att = (float) std::exp (-1.0 / (std::max (0.05, (double) attackMs) * 0.001 * fs));
        rel = (float) std::exp (-1.0 / (std::max (1.0, (double) releaseMs) * 0.001 * fs));
    }

    // Returns gain reduction in dB (>= 0) for the given linked detector level.
    inline float process (float peakAbs) noexcept
    {
        const float levelDb = 20.0f * std::log10 (peakAbs + 1.0e-9f);
        const float over = levelDb - thr;
        float target;
        if (2.0f * over < -knee)              target = 0.0f;
        else if (2.0f * std::fabs (over) <= knee)
        {
            const float t = over + knee * 0.5f;
            target = slope * t * t / (2.0f * knee);
        }
        else                                   target = slope * over;

        const float c = target > env ? att : rel;
        env = c * env + (1.0f - c) * target;
        if (env < 1.0e-7f) env = 0.0f;
        return env;
    }

private:
    double fs = 44100.0;
    float thr = -20.0f, slope = 0.66f, att = 0.9f, rel = 0.99f, env = 0.0f;
    static constexpr float knee = 6.0f;
};

// Static waveshapers for the saturation module (run at 2x oversampling).
namespace Shapers
{
    inline float tape (float v) noexcept { return std::tanh (v); }

    // Asymmetric: adds even harmonics like a single-ended tube stage. Output has DC, removed afterwards.
    inline float tube (float v) noexcept
    {
        constexpr float bias = 0.22f;
        static const float t0 = std::tanh (bias);
        return (std::tanh (v + bias) - t0) * 1.05f;
    }

    // Cubic soft clipper: transparent at low level, flat at |v| >= 1.5.
    inline float clip (float v) noexcept
    {
        if (v >= 1.5f)  return 1.0f;
        if (v <= -1.5f) return -1.0f;
        return v - (4.0f / 27.0f) * v * v * v;
    }

    inline float apply (int type, float v) noexcept
    {
        switch (type)
        {
            case 1:  return tube (v);
            case 2:  return clip (v);
            default: return tape (v);
        }
    }

    // Output compensation so a signal around -12 dBFS keeps roughly its level while drive increases.
    inline float compensation (int type, float driveGain) noexcept
    {
        constexpr float ref = 0.25f;
        const float y = std::fabs (apply (type, driveGain * ref));
        return y > 1.0e-6f ? ref / y : 1.0f;
    }
}
