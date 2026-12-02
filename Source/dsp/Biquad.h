#pragma once

#include <cmath>
#include <complex>

// Minimal RBJ-cookbook biquad. Coefficients in double for stable low-frequency
// filters at high sample rates; transposed direct form II state.
struct BiquadCoeffs
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;

    static constexpr double pi = 3.14159265358979323846;

    static double clampFreq (double f, double fs) { return std::fmax (5.0, std::fmin (f, fs * 0.45)); }

    static BiquadCoeffs normalise (double b0, double b1, double b2, double a0, double a1, double a2)
    {
        BiquadCoeffs c;
        c.b0 = b0 / a0; c.b1 = b1 / a0; c.b2 = b2 / a0; c.a1 = a1 / a0; c.a2 = a2 / a0;
        return c;
    }

    static BiquadCoeffs highPass (double fs, double f, double q)
    {
        const double w = 2 * pi * clampFreq (f, fs) / fs, cw = std::cos (w), al = std::sin (w) / (2 * q);
        return normalise ((1 + cw) / 2, -(1 + cw), (1 + cw) / 2, 1 + al, -2 * cw, 1 - al);
    }

    static BiquadCoeffs lowPass (double fs, double f, double q)
    {
        const double w = 2 * pi * clampFreq (f, fs) / fs, cw = std::cos (w), al = std::sin (w) / (2 * q);
        return normalise ((1 - cw) / 2, 1 - cw, (1 - cw) / 2, 1 + al, -2 * cw, 1 - al);
    }

    static BiquadCoeffs peak (double fs, double f, double q, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2 * pi * clampFreq (f, fs) / fs, cw = std::cos (w), al = std::sin (w) / (2 * q);
        return normalise (1 + al * A, -2 * cw, 1 - al * A, 1 + al / A, -2 * cw, 1 - al / A);
    }

    static BiquadCoeffs lowShelf (double fs, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2 * pi * clampFreq (f, fs) / fs, cw = std::cos (w);
        const double al = std::sin (w) / 2 * std::sqrt (2.0); // S = 1
        const double sA = 2 * std::sqrt (A) * al;
        return normalise (A * ((A + 1) - (A - 1) * cw + sA), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - sA),
                          (A + 1) + (A - 1) * cw + sA, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - sA);
    }

    static BiquadCoeffs highShelf (double fs, double f, double gainDb)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2 * pi * clampFreq (f, fs) / fs, cw = std::cos (w);
        const double al = std::sin (w) / 2 * std::sqrt (2.0);
        const double sA = 2 * std::sqrt (A) * al;
        return normalise (A * ((A + 1) + (A - 1) * cw + sA), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - sA),
                          (A + 1) - (A - 1) * cw + sA, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - sA);
    }

    // Magnitude response at frequency f (used by the UI curve only).
    double magnitude (double f, double fs) const
    {
        const double w = 2 * pi * f / fs;
        const std::complex<double> z1 = std::polar (1.0, -w), z2 = z1 * z1;
        const auto num = b0 + b1 * z1 + b2 * z2;
        const auto den = 1.0 + a1 * z1 + a2 * z2;
        return std::abs (num / den);
    }
};

struct Biquad
{
    BiquadCoeffs c;
    double s1 = 0, s2 = 0;

    void reset() { s1 = s2 = 0; }

    inline float process (float xin) noexcept
    {
        const double x = xin;
        const double y = c.b0 * x + s1;
        s1 = c.b1 * x - c.a1 * y + s2;
        s2 = c.b2 * x - c.a2 * y;
        return (float) y;
    }

    void snapDenormals() noexcept
    {
        if (std::fabs (s1) < 1e-20) s1 = 0;
        if (std::fabs (s2) < 1e-20) s2 = 0;
    }
};
