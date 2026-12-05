#pragma once
// Table-driven exp2/log2 for the per-sample control paths.
// Both are accurate to a few units in the last place of a double (far below
// audibility), need no platform libm call, and fall back to <cmath> outside
// the range the synthesis code uses. Tables are built once, off the audio
// thread (Voice's constructor forces it).
#include <cmath>
#include <cstdint>
#include <cstring>

namespace fractal { namespace fastmath {

constexpr int BINS = 128;
constexpr double LN2 = 0.693147180559945309417232121458;
constexpr double INV_LN2 = 1.44269504088896340735992468100;
constexpr double LOG2_10 = 3.32192809488736234787031942949;

struct Tables {
    double power[BINS];      // 2^(i/BINS)
    double inverse[BINS];    // 1/c, c = centre of mantissa bin i
    double logCentre[BINS];  // log2(c)
    Tables() {
        for (int i = 0; i < BINS; ++i) {
            power[i] = std::exp2(static_cast<double>(i)/BINS);
            const double centre = 1 + (i + .5)/BINS;
            inverse[i] = 1/centre;
            // Use the ROUNDED reciprocal so table and reduction agree exactly.
            logCentre[i] = -std::log2(inverse[i]);
        }
    }
};
inline const Tables& tables() {
    static const Tables t;
    return t;
}

inline double exp2(double x) {
    if (!(x > -960 && x < 960)) return std::exp2(x);
    const Tables& t = tables();
    const int k = static_cast<int>(x*BINS + (x < 0 ? -.5 : .5));
    const double z = (x - k*(1./BINS))*LN2;          // |z| <= ln2/256
    const double p = 1 + z*(1 + z*(.5 + z*(1./6 + z*(1./24 + z*(1./120)))));
    const uint64_t bits = static_cast<uint64_t>(1023 + (k >> 7)) << 52;
    double scale;
    std::memcpy(&scale, &bits, sizeof scale);
    return t.power[k & (BINS - 1)]*p*scale;
}

inline double log2(double x) {
    uint64_t bits;
    std::memcpy(&bits, &x, sizeof bits);
    const int exponent = static_cast<int>(bits >> 52);
    // Zero, subnormal, negative, infinite and NaN inputs keep libm semantics.
    if (exponent <= 0 || exponent >= 0x7ff) return std::log2(x);
    const Tables& t = tables();
    const int i = static_cast<int>(bits >> 45) & (BINS - 1);
    bits = (bits & 0x000fffffffffffffULL) | 0x3ff0000000000000ULL;
    double mantissa;
    std::memcpy(&mantissa, &bits, sizeof mantissa);
    const double r = mantissa*t.inverse[i] - 1;      // |r| < 1/256
    const double series = r*(1 - r*(.5 - r*(1./3 - r*(.25 - r*(.2 - r*(1./6))))));
    return (exponent - 1023) + (t.logCentre[i] + series*INV_LN2);
}

inline double exp(double x) { return exp2(x*INV_LN2); }
// 10^x for decibel conversions.
inline double exp10(double x) { return exp2(x*LOG2_10); }

}} // namespace fractal::fastmath
