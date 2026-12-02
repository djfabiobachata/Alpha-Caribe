#pragma once

#include "Biquad.h"
#include <array>

// Six-band channel EQ: HPF 24 dB/oct, low shelf, two bells, high shelf, LPF 12 dB/oct.
struct EqParams
{
    float hpf = 20, lsF = 100, lsG = 0, p1F = 400, p1G = 0, p1Q = 1, p2F = 3000, p2G = 0, p2Q = 1,
          hsF = 10000, hsG = 0, lpf = 20000;
};

struct ChannelEq
{
    static constexpr int numStages = 7;
    using CoeffSet = std::array<BiquadCoeffs, numStages>;

    static CoeffSet design (const EqParams& p, double fs)
    {
        CoeffSet c;
        // 4th-order Butterworth high-pass = two biquads with Q 0.5412 and 1.3066
        c[0] = BiquadCoeffs::highPass (fs, p.hpf, 0.54119610);
        c[1] = BiquadCoeffs::highPass (fs, p.hpf, 1.30656296);
        c[2] = BiquadCoeffs::lowShelf (fs, p.lsF, p.lsG);
        c[3] = BiquadCoeffs::peak (fs, p.p1F, p.p1Q, p.p1G);
        c[4] = BiquadCoeffs::peak (fs, p.p2F, p.p2Q, p.p2G);
        c[5] = BiquadCoeffs::highShelf (fs, p.hsF, p.hsG);
        // LPF fully open at the top of its range (no top-end loss at 44.1/48 kHz)
        c[6] = p.lpf >= 19990.0f ? BiquadCoeffs{} : BiquadCoeffs::lowPass (fs, p.lpf, 0.70710678);
        return c;
    }

    // Total response in dB at frequency f (UI only).
    static double responseDb (const CoeffSet& c, double f, double fs)
    {
        double m = 1.0;
        for (auto& s : c) m *= s.magnitude (f, fs);
        return 20.0 * std::log10 (std::fmax (m, 1e-9));
    }
};
