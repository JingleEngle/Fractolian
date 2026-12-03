#pragma once
// Continuous Fractal XY scanner, ported from the optimized browser LiveSynth.
// Source preparation is worker-only. Voice owns no bank and does no allocation,
// locking, reference-count operation or reclamation in process().
#include "FractalCore.hpp"
#include "FastMath.hpp"
#if !defined(FRACTAL_LIVE_DISABLE_SSE2) && (defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2))
#include <emmintrin.h>
#define FRACTAL_LIVE_HAS_SSE2 1
#endif

// The voice has one loop per engine setting (see Voice::render). These keep
// each of them shaped like the single loop it grew from: the per-pass pieces
// inside the loop, the window measurement behind one call.
#if defined(__GNUC__) || defined(__clang__)
#define FRACTAL_LIVE_INLINE inline __attribute__((always_inline))
#define FRACTAL_LIVE_NOINLINE __attribute__((noinline))
#else
#define FRACTAL_LIVE_INLINE inline
#define FRACTAL_LIVE_NOINLINE
#endif

namespace fractal { namespace live {

constexpr int OVERSAMPLE = 2; // default, and the most a voice can be asked for
// Passes between control updates when a voice glides its controls (see
// Voice::setControlGlide): 4 samples at 2x oversampling, 8 samples without.
constexpr int CONTROL_STRIDE = 8;
// The furthest a gliding window may move between two control updates, in
// cycles of its band's highest harmonic, with its measurements interpolated.
constexpr double GLIDE_REACH = .1;
constexpr int TAPS = 47;
constexpr int GAIN_COLUMNS = 512;
constexpr int GAIN_ROWS = 25;
constexpr double LN2 = 0.693147180559945309417232121458;

enum PositionMode { Scan, Bend, Crossfade };
struct Settings {
    PositionMode mode=Scan;
    double frequency = 220;
    double x = .5, y = .5, smoothing = .25;
    double volume = 0.12589254117941673; // pow(10, -18 / 20)
    double position = .5, logZoom = 0, autoLevel = 1;
    double glideMs = 20, positionSlewMs = 80, zoomSlewMs = 35;
};

struct Table {
    int size=SIZE,stride=1;
    std::vector<double> coeff;
    // Energy and first-moment integrals are needed only during construction.
    // Keeping just area in the playable bank saves two thirds of that storage.
    std::vector<double> area;
};

struct Corner {
    uint32_t seed = 197703;
    int algorithm = 0;
    double roughness = .68;
    std::array<float, SIZE + 1> source{};
    std::array<Table, BANDS> live{};
    std::array<float, GAIN_COLUMNS * GAIN_ROWS> gainProfile{};
};

// The four corners' playable tables side by side. A voice reads every corner
// at the same table index, so storing them adjacently turns sixteen scattered
// reads per band into two cache lines that SIMD can load directly.
//   coeff: per index, [d0 d1 d2 d3 | c0 c1 c2 c3 | b0 b1 b2 b3 | a0 a1 a2 a3]
//   area:  per index, [area0 area1 area2 area3]
// Both hold size + 1 entries. A position a rounding error below a whole
// number reads index `size` (see detail::coordinate), which is the table's
// start again: entry `size` of coeff repeats entry 0.
struct PackedBand {
    int size = SIZE, stride = 1;
    std::vector<double> coeff, area;
};
struct PackedTables {
    std::array<PackedBand, BANDS> bands;
};

struct Bank {
    std::array<std::shared_ptr<const Corner>, 4> corners;
    // Built by pack() on the worker; shared (never copied) with previews.
    std::shared_ptr<const PackedTables> packed;
    // Publishers reusing fixed Bank slots increment this on every publication.
    uint64_t revision = 0;
    bool valid() const {
        for (const auto& corner : corners) if (!corner) return false;
        return true;
    }
};

// Worker-only: allocate and fill the packed tables for a complete bank.
// Voice::process is silent for a bank that has not been packed.
inline void pack(Bank& bank) {
    bank.packed.reset();
    if (!bank.valid()) return;
    auto packed = std::make_shared<PackedTables>();
    for (int band = 0; band < BANDS; ++band) {
        auto& out = packed->bands[band];
        const Table& first = bank.corners[0]->live[band];
        out.size = first.size; out.stride = first.stride;
        const size_t n = static_cast<size_t>(first.size);
        out.coeff.resize((n + 1)*16); out.area.resize((n + 1)*4);
        for (int j = 0; j < 4; ++j) {
            const Table& table = bank.corners[j]->live[band];
            if (table.size != first.size || table.coeff.size() != n*4 || table.area.size() != n + 1)
                throw std::logic_error("Corner tables of one band must share a size");
            for (size_t i = 0; i < n; ++i)
                for (int term = 0; term < 4; ++term)
                    out.coeff[i*16 + term*4 + j] = table.coeff[i*4 + term];
            for (size_t i = 0; i <= n; ++i) out.area[i*4 + j] = table.area[i];
        }
        for (int k = 0; k < 16; ++k) out.coeff[n*16 + k] = out.coeff[k];
    }
    bank.packed = std::move(packed);
}

namespace detail {

struct FullIntegrals {
    std::vector<double> energy;
    std::vector<double> moment;
};

inline void prepareTable(const float* samples, Table& table, FullIntegrals* full,int n=SIZE) {
    table.size=n;table.stride=n/SIZE;table.coeff.resize(n*4);table.area.resize(n+1);
    if(full){full->energy.resize(n+1);full->moment.resize(n+1);}
    const double h = 1.0 / n;
    double area = 0, energy = 0, moment = 0;
    for (int i = 0; i < n; ++i) {
        const double ym = samples[(i + n - 1) % n], y = samples[i];
        const double yp = samples[(i + 1) % n], ypp = samples[(i + 2) % n];
        const double d = y, c = (yp - ym) * .5;
        const double b = ym - 2.5 * y + 2 * yp - .5 * ypp;
        const double a = .5 * (ypp - ym) + 1.5 * (y - yp);
        const int at = i * 4;
        table.coeff[at] = d; table.coeff[at + 1] = c;
        table.coeff[at + 2] = b; table.coeff[at + 3] = a;
        const double I = d + c / 2 + b / 3 + a / 4;
        area += h * I;
        table.area[i + 1] = area;
        if (full) {
            const double E = d*d + d*c + (c*c + 2*d*b)/3
                + (2*d*a + 2*c*b)/4 + (b*b + 2*c*a)/5
                + 2*b*a/6 + a*a/7;
            const double J = d/2 + c/3 + b/4 + a/5;
            energy += h * E;
            moment += h*h*(i*I + J);
            full->energy[i + 1] = energy;
            full->moment[i + 1] = moment;
        }
    }
}

struct Coordinate {
    int index = 0;
    double fraction = 0, turns = 0;
};

inline Coordinate coordinate(double phase) {
    Coordinate out;
    out.turns = std::floor(phase);
    const double q = (phase - out.turns) * SIZE;
    out.index = std::min(SIZE - 1, static_cast<int>(q));
    out.fraction = q - out.index;
    return out;
}

inline Coordinate tableCoordinate(const Table& table,Coordinate point) {
    if(table.stride!=1){
        const double part=point.fraction*table.stride;
        // coordinate() gives a fraction of exactly 1 for a position a rounding
        // error below a whole number: that is the end of the last cell, not a
        // cell past the table.
        const int whole=std::min(table.stride-1,int(part));
        point.index=point.index*table.stride+whole;
        point.fraction=part-whole;
    }
    return point;
}
inline std::array<double, 4> primitive(const Table& table,
                                     const FullIntegrals& full, double phase) {
    const Coordinate point = tableCoordinate(table,coordinate(phase));
    const int i = point.index, k = i * 4;
    const double u = point.fraction, turns = point.turns;
    const double d = table.coeff[k], c = table.coeff[k + 1];
    const double b = table.coeff[k + 2], a = table.coeff[k + 3], u2 = u*u;
    const double value = ((a*u + b)*u + c)*u + d;
    const double I = u*(d + u*(c/2 + u*(b/3 + u*a/4)));
    const double E = u*(d*d + u*(d*c + u*((c*c + 2*d*b)/3
        + u*((2*d*a + 2*c*b)/4 + u*((b*b + 2*c*a)/5
        + u*(a*b/3 + u*a*a/7))))));
    const double J = u2*(d/2 + u*(c/3 + u*(b/4 + u*a/5)));
    const double area = table.area[i] + I/table.size;
    const double energy = full.energy[i] + E/table.size;
    const double moment = full.moment[i] + (i*I + J)/(table.size*table.size);
    return {{value, turns*table.area[table.size] + area,
        turns*full.energy[table.size] + energy,
        turns*full.moment[table.size] + turns*(turns - 1)*.5*table.area[table.size]
            + turns*area + moment}};
}

inline double variance(const Table& table, const FullIntegrals& full,
                       double start, double span) {
    const auto left = primitive(table, full, start);
    const auto right = primitive(table, full, start + span);
    const double delta = right[0] - left[0], I = right[1] - left[1];
    const double A = I/span;
    const double T = (right[3] - left[3] - start*I)/(span*span);
    const double mean = A - delta*.5;
    return std::max(0.0, (right[2] - left[2])/span - 2*delta*T
                           + delta*delta/3 - mean*mean);
}

inline double gain(double variance, double logZoom, double autoLevel) {
    const double t = clamp(logZoom, 0, 1), mix = t*t*(3 - 2*t)*autoLevel;
    const double g = std::min(256.0, .38/std::sqrt(std::max(0.0, variance) + 1e-8));
    return 1 + (g - 1)*mix;
}

inline void prepareGainProfile(Corner& corner, const FullIntegrals& full) {
    std::array<double, GAIN_COLUMNS> values{}, temp{};
    for (int row = 0; row < GAIN_ROWS; ++row) {
        const double z = static_cast<double>(row)*6/(GAIN_ROWS - 1);
        const double span = std::exp2(-z);
        for (int i = 0; i < GAIN_COLUMNS; ++i)
            values[i] = variance(corner.live[0], full,
                static_cast<double>(i)/GAIN_COLUMNS - span*.5, span);
        const int radius = std::max(1, static_cast<int>(std::ceil(span*GAIN_COLUMNS*.25)));
        for (int pass = 0; pass < 2; ++pass) {
            double sum = 0;
            for (int k = -radius; k <= radius; ++k)
                sum += values[(k + GAIN_COLUMNS) % GAIN_COLUMNS];
            for (int i = 0; i < GAIN_COLUMNS; ++i) {
                temp[i] = sum/(2*radius + 1);
                sum += values[(i + radius + 1) % GAIN_COLUMNS]
                     - values[(i - radius + GAIN_COLUMNS) % GAIN_COLUMNS];
            }
            values = temp;
        }
        for (int i = 0; i < GAIN_COLUMNS; ++i)
            corner.gainProfile[row*GAIN_COLUMNS + i]
                = static_cast<float>(gain(values[i], z, 1));
    }
}

struct ProfileCoordinate {
    int a = 0, b = 0, i = 0, j = 0;
    double u = 0, f = 0, autoLevel = 0;
    bool active = false;
};

inline ProfileCoordinate profileCoordinate(double position, double logZoom,
                                           double autoLevel) {
    ProfileCoordinate c;
    if (autoLevel == 0 || logZoom <= 0) return c;
    c.active = true; c.autoLevel = autoLevel;
    const double q = (position - std::floor(position))*GAIN_COLUMNS;
    c.i = static_cast<int>(q); c.u = q - c.i;
    // A position a rounding error below a whole number gives q == GAIN_COLUMNS
    // (a glided window can end up there): that is column 0 again.
    if (c.i >= GAIN_COLUMNS) c.i = 0;
    c.j = (c.i + 1) % GAIN_COLUMNS;
    const double r = clamp(logZoom, 0, 6)*(GAIN_ROWS - 1)/6;
    const int row = std::min(GAIN_ROWS - 2, static_cast<int>(r));
    c.f = r - row; c.a = row*GAIN_COLUMNS; c.b = c.a + GAIN_COLUMNS;
    return c;
}

inline double profileGain(const Corner& corner, const ProfileCoordinate& c) {
    if (!c.active) return 1;
    const auto& p = corner.gainProfile;
    // Promote samples BEFORE subtraction: JS Float32Array reads are doubles.
    const double a0 = p[c.a + c.i], a1 = p[c.a + c.j];
    const double b0 = p[c.b + c.i], b1 = p[c.b + c.j];
    const double g0 = a0 + (a1 - a0)*c.u;
    const double g1 = b0 + (b1 - b0)*c.u;
    return 1 + (g0 + (g1 - g0)*c.f - 1)*c.autoLevel;
}

inline double tableValue(const Table& table, const Coordinate& base) {
    const auto p=tableCoordinate(table,base);
    const int k = p.index*4; const double u = p.fraction;
    const auto& c = table.coeff;
    return ((c[k + 3]*u + c[k + 2])*u + c[k + 1])*u + c[k];
}

inline void bounds(const Table& table, const Coordinate& baseLeft,
                   const Coordinate& baseRight, double span,
                   double& delta, double& mean) {
    const auto left=tableCoordinate(table,baseLeft),right=tableCoordinate(table,baseRight);
    const auto& c = table.coeff;
    const int k = left.index*4, l = right.index*4;
    const double u = left.fraction, w = right.fraction;
    const double d = c[k], v = c[k + 1], b = c[k + 2], a = c[k + 3];
    const double first = ((a*u + b)*u + v)*u + d;
    const double area0 = left.turns*table.area[table.size] + table.area[left.index]
        + u*(d + u*(v*.5 + u*(b/3 + u*a*.25)))/table.size;
    const double dd = c[l], vv = c[l + 1], bb = c[l + 2], aa = c[l + 3];
    const double last = ((aa*w + bb)*w + vv)*w + dd;
    const double area1 = right.turns*table.area[table.size] + table.area[right.index]
        + w*(dd + w*(vv*.5 + w*(bb/3 + w*aa*.25)))/table.size;
    delta = last - first;
    mean = (area1 - area0)/span - delta*.5;
}

// One packed band as raw pointers. A voice resolves these when its bank or
// band changes instead of walking Bank -> PackedTables -> vector per read.
struct BandView {
    const double* coeff = nullptr;
    const double* area = nullptr;
    int size = SIZE, stride = 1;
    double inverseSize = 1./SIZE;
};
struct TableView {
    const Bank* bank = nullptr;
    uint64_t revision = 0;
    int band = -1;
    std::array<BandView, 2> bands; // [0] = band, [1] = band + 1 (when present)
};
// The index this returns can be band.size, with a fraction of 0 (a position
// a rounding error below a whole number): the packed tables hold that entry.
inline Coordinate tableCoordinate(const BandView& band, Coordinate point) {
    if(band.stride!=1){
        const double part=point.fraction*band.stride;
        const int whole=int(part);
        point.index=point.index*band.stride+whole;
        point.fraction=part-whole;
    }
    return point;
}
// Corner j's cubic at a packed table entry.
inline double cubic(const double* entry, int j, double u) {
    return ((entry[12 + j]*u + entry[8 + j])*u + entry[4 + j])*u + entry[j];
}
// How far a corner smoothed by a cubic B-spline (a unit step in slope) sits
// above the sharp one, `distance` samples from the corner.
inline double splineCorner(double distance) {
    if (distance >= 2) return 0;
    if (distance >= 1) { const double s = 2 - distance, q = s*s; return q*q*s*(1./120); }
    const double s = 1 - distance;
    return 1./120 + s*(1./24 + s*(1./12 + s*(1./12 + s*(1./24 - s*(1./40)))));
}
// The rounding used without oversampling: the B-spline corner, which removes
// the aliasing a sharp corner causes, sharpened by a three-point filter (the
// B-spline alone would dull the corner by 3.6 dB at a quarter of the sample
// rate; this leaves 1.2 dB). The filter has to be exactly this one: with
// -1/6, 4/3, -1/6 the rounding adds as much as it takes away. Any other
// weight shifts the wave up or down by an amount that grows with the square
// of the pitch, which thumps on every change of a high note. Zero from 3
// samples.
constexpr double CORNER_SHARPEN = 1./6;
constexpr int CORNER_REACH = 3;
inline double cornerResidual(double distance) {
    if (distance >= CORNER_REACH) return 0;
    const double triangle = distance < 1 ? 1 - distance : 0;
    return (1 + 2*CORNER_SHARPEN)*splineCorner(distance)
        - CORNER_SHARPEN*(splineCorner(std::abs(distance - 1)) + splineCorner(distance + 1) + triangle);
}
// The same for a unit step in CURVATURE, `t` samples after the corner
// (negative before it): the integral of splineCorner.
inline double splineCurve(double t) {
    const double d = std::abs(t);
    double g = 1./12;
    if (d < 1) {
        const double s = 1 - d;
        g = 59./720 - s*(1./120 + s*(1./48 + s*(1./36 + s*(1./48 + s*(1./120 - s*(1./240))))));
    } else if (d < 2) {
        const double s = 2 - d, q = s*s*s;
        g -= q*q*(1./720);
    }
    return t < 0 ? 1./12 - g : 1./12 + g;
}
// Its rounding, with the same filter: it leaves a parabola where it is, so
// the correction ends 3 samples either side of the corner.
inline double curveResidual(double t) {
    if (t <= -CORNER_REACH || t >= CORNER_REACH) return 0;
    const double difference = t <= -1 ? 0 : t >= 1 ? 1 : .5*(t + 1)*(t + 1) - (t > 0 ? t*t : 0);
    return (1 + 2*CORNER_SHARPEN)*splineCurve(t)
        - CORNER_SHARPEN*(splineCurve(t - 1) + splineCurve(t + 1) + difference);
}
// Corner j's slope and curvature at a packed table entry, per table cell.
inline double cubicSlope(const double* entry, int j, double u) {
    return (3*entry[12 + j]*u + 2*entry[8 + j])*u + entry[4 + j];
}
inline double cubicCurve(const double* entry, int j, double u) {
    return 6*entry[12 + j]*u + 2*entry[8 + j];
}

#if defined(FRACTAL_LIVE_HAS_SSE2)
// Two adjacent corners (0,1 or 2,3) evaluated together in double precision.
// Each lane performs the scalar expression's operations in the scalar order.
inline __m128d cubicPair(const double* entry, __m128d u) {
    __m128d value = _mm_add_pd(_mm_mul_pd(_mm_loadu_pd(entry + 12), u), _mm_loadu_pd(entry + 8));
    value = _mm_add_pd(_mm_mul_pd(value, u), _mm_loadu_pd(entry + 4));
    return _mm_add_pd(_mm_mul_pd(value, u), _mm_loadu_pd(entry));
}
// All four corners share endpoint coordinates and a span. SSE2 evaluates
// them two at a time and reuses the window's reciprocal span.
FRACTAL_LIVE_INLINE void boundsQuad(const BandView& view,
                       const Coordinate& left, const Coordinate& right,
                       double inverseSpan, double* deltas, double* means) {
    const __m128d half = _mm_set1_pd(.5), quarter = _mm_set1_pd(.25);
    const __m128d third = _mm_set1_pd(1./3), invSize = _mm_set1_pd(view.inverseSize);
    const __m128d scale = _mm_set1_pd(inverseSpan);
    const auto from=tableCoordinate(view,left),to=tableCoordinate(view,right);
    const __m128d u0 = _mm_set1_pd(from.fraction), u1 = _mm_set1_pd(to.fraction);
    const __m128d turns0 = _mm_set1_pd(from.turns), turns1 = _mm_set1_pd(to.turns);
    const double* entry0 = view.coeff + static_cast<size_t>(from.index)*16;
    const double* entry1 = view.coeff + static_cast<size_t>(to.index)*16;
    const double* area0p = view.area + static_cast<size_t>(from.index)*4;
    const double* area1p = view.area + static_cast<size_t>(to.index)*4;
    const double* totalp = view.area + static_cast<size_t>(view.size)*4;
    const auto endpoint = [&](const double* entry, const double* areas, const double* totals,
                              __m128d u, __m128d turns, __m128d& value, __m128d& area) {
        const __m128d d = _mm_loadu_pd(entry), c = _mm_loadu_pd(entry + 4);
        const __m128d b = _mm_loadu_pd(entry + 8), a = _mm_loadu_pd(entry + 12);
        value = _mm_add_pd(_mm_mul_pd(a, u), b);
        value = _mm_add_pd(_mm_mul_pd(value, u), c);
        value = _mm_add_pd(_mm_mul_pd(value, u), d);
        __m128d I = _mm_add_pd(_mm_mul_pd(b, third), _mm_mul_pd(_mm_mul_pd(u, a), quarter));
        I = _mm_add_pd(_mm_mul_pd(c, half), _mm_mul_pd(u, I));
        I = _mm_add_pd(d, _mm_mul_pd(u, I));
        I = _mm_mul_pd(_mm_mul_pd(u, I), invSize);
        area = _mm_add_pd(_mm_mul_pd(turns, _mm_loadu_pd(totals)), _mm_loadu_pd(areas));
        area = _mm_add_pd(area, I);
    };
    for (int j = 0; j < 4; j += 2) {
        __m128d first, last, area0, area1;
        endpoint(entry0 + j, area0p + j, totalp + j, u0, turns0, first, area0);
        endpoint(entry1 + j, area1p + j, totalp + j, u1, turns1, last, area1);
        const __m128d delta = _mm_sub_pd(last, first);
        const __m128d mean = _mm_sub_pd(_mm_mul_pd(_mm_sub_pd(area1, area0), scale),
                                         _mm_mul_pd(delta, half));
        _mm_storeu_pd(deltas + j, delta); _mm_storeu_pd(means + j, mean);
    }
}
#else
// Portable form of the same arithmetic, operation for operation, so every
// platform produces the same window measurements.
FRACTAL_LIVE_INLINE void boundsQuad(const BandView& view,
                       const Coordinate& left, const Coordinate& right,
                       double inverseSpan, double* deltas, double* means) {
    const auto from=tableCoordinate(view,left),to=tableCoordinate(view,right);
    const double* entry0 = view.coeff + static_cast<size_t>(from.index)*16;
    const double* entry1 = view.coeff + static_cast<size_t>(to.index)*16;
    const double* area0p = view.area + static_cast<size_t>(from.index)*4;
    const double* area1p = view.area + static_cast<size_t>(to.index)*4;
    const double* totalp = view.area + static_cast<size_t>(view.size)*4;
    const auto endpoint = [&](const double* entry, double areaBefore, double total,
                              double u, double turns, double& value, double& area) {
        const double d = entry[0], c = entry[4], b = entry[8], a = entry[12];
        value = ((a*u + b)*u + c)*u + d;
        double I = b*(1./3) + (u*a)*.25;
        I = c*.5 + u*I;
        I = d + u*I;
        I = (u*I)*view.inverseSize;
        area = (turns*total + areaBefore) + I;
    };
    for (int j = 0; j < 4; ++j) {
        double first, last, area0, area1;
        endpoint(entry0 + j, area0p[j], totalp[j], from.fraction, from.turns, first, area0);
        endpoint(entry1 + j, area1p[j], totalp[j], to.fraction, to.turns, last, area1);
        deltas[j] = last - first;
        means[j] = (area1 - area0)*inverseSpan - deltas[j]*.5;
    }
}
#endif

inline const std::array<double, TAPS>& firCoefficients() {
    static const std::array<double, TAPS> fir = [] {
        std::array<double, TAPS> taps{};
        const double mid = (TAPS - 1)/2.0, cut = .225;
        double sum = 0;
        for (int i = 0; i < TAPS; ++i) {
            const double x = i - mid;
            const double s = x == 0 ? 2*cut : std::sin(TAU*cut*x)/(PI*x);
            const double window = .42 - .5*std::cos(TAU*i/(TAPS - 1))
                + .08*std::cos(2*TAU*i/(TAPS - 1));
            taps[i] = s*window; sum += taps[i];
        }
        for (auto& value : taps) value /= sum;
        return taps;
    }();
    return fir;
}

} // namespace detail

// Worker-only entry point. No shared ownership is touched by Voice::process.
inline std::shared_ptr<const Corner> buildCorner(uint32_t seed, int algorithm,
                                                double roughness) {
    auto result = std::make_shared<Corner>();
    result->seed = seed;
    result->algorithm = std::max(0, std::min(ALGORITHMS - 1, algorithm));
    result->roughness = safe(roughness, 0, 1, .68);
    const auto raw = rawWave(result->roughness, seed, result->algorithm);
    for (int i = 0; i <= SIZE; ++i) result->source[i] = static_cast<float>(raw[i]);

    // The browser rounds the source to Float32 BEFORE its forward FFT.
    std::vector<double> re(SIZE), im(SIZE, 0), rr(SIZE), ii(SIZE);
    for (int i = 0; i < SIZE; ++i) re[i] = result->source[i];
    fft(re, im);
    std::array<std::vector<float>,BANDS> tables;
    double peak=0;
    for(int band=0;band<BANDS;++band){
        const int cap=caps()[band],n=std::max(SIZE,16*cap),stride=n/SIZE;
        rr.assign(n,0);ii.assign(n,0);
        for(int k=1;k<=cap;++k){
            const double taper=stride*(cap>=8&&k>cap*.8?.5+.5*std::cos(PI*(k-cap*.8)/(cap*.2)):1);
            rr[k]=re[k]*taper;ii[k]=im[k]*taper;
            rr[n-k]=re[SIZE-k]*taper;ii[n-k]=im[SIZE-k]*taper;
        }
        fft(rr,ii,true);
        auto& wave=tables[band];wave.assign(rr.begin(),rr.end());wave.push_back(wave.front());
        for(int i=0;i<n;i+=stride)peak=std::max(peak,std::abs(rr[i]));
    }
    const double scale=.95/std::max(.95,peak);
    detail::FullIntegrals full;
    for(int band=0;band<BANDS;++band){
        auto& wave=tables[band];
        if(scale<1)for(float& value:wave)value=float(value*scale);
        detail::prepareTable(wave.data(),result->live[band],band==0?&full:nullptr,int(wave.size())-1);
    }
    detail::prepareGainProfile(*result, full);
    return result;
}

inline double profileGain(const Corner& corner, double position, double logZoom,
                          double autoLevel) {
    return detail::profileGain(corner,
        detail::profileCoordinate(position, logZoom, autoLevel));
}

namespace detail {
    struct WindowCache {
        const Bank* bank = nullptr;
        uint64_t revision = 0;
        double start = std::numeric_limits<double>::quiet_NaN();
        double span = 0, logZoom = 0, autoLevel = 0;
        int band = -1;
        bool next = false;
        std::array<double, 8> delta{}, mean{};
        std::array<double, 4> gain{};
    };
}

// Optional module-local sharing. These are computed window measurements and
// gain TARGETS, never oscillator/filter/slew/gain state. Direct slots avoid a
// search in fully independent modulation. Entries remain valid across samples
// when every input matches, so no per-sample clearing is needed.
struct SharedFrame {
    struct Entry {
        detail::WindowCache window;
        std::array<const Corner*, 4> corners{{nullptr,nullptr,nullptr,nullptr}};
    };
    std::array<Entry, OVERSAMPLE*BANDS*2> entries{};
    uint64_t hits = 0, misses = 0;

    void clear() {
        for (auto& entry : entries) entry.window.bank = nullptr;
        hits = misses = 0;
    }
};

// Both gestures and the audio-rate follower compare the same 24 matched phases.
// The bank is immutable and all probe storage is on the stack.
inline double shapeRate(const Bank& bank,const Settings& c,double from,double distance,
                        double span,int band,double blend){
    const double width=std::min(std::abs(distance),span/128);
    if(width<1e-14)return std::numeric_limits<double>::infinity();
    const double to=from+std::copysign(width,distance);
    const auto w=weights(c.x,c.y);
    double waves[2][24]={};
    for(int side=0;side<2;++side){
        const double pos=side?to:from,start=pos-span*.5;
        const auto left=detail::coordinate(start),right=detail::coordinate(start+span);
        const auto profile=detail::profileCoordinate(pos,c.logZoom,c.autoLevel);
        for(int j=0;j<4;++j){
            const auto& corner=*bank.corners[j];
            const double g=w[j]*detail::profileGain(corner,profile);
            if(g==0)continue;
            for(int offset=0;offset<2;++offset){
                const double weight=g*(offset?1-blend:blend);
                if(!weight||band+offset>=BANDS)continue;
                const auto& table=corner.live[band+offset];
                double delta,mean;
                detail::bounds(table,left,right,span,delta,mean);
                for(int i=0;i<24;++i){
                    const double phase=(i+(i%2?.73:.31))/24.;
                    waves[side][i]+=weight*(detail::tableValue(table,detail::coordinate(start+span*phase))-delta*phase-mean);
                }
            }
        }
    }
    double diff=0,energy=0;
    for(int i=0;i<24;++i){
        const double a=waves[0][i],b=waves[1][i];
        diff+=(b-a)*(b-a);energy+=(a*a+b*b)*.5;
    }
    const double relative=std::sqrt(diff/std::max(energy,24*.025*.025));
    return relative>1e-8?.65*width/relative:std::numeric_limits<double>::infinity();
}

inline void selectBand(double speed,double sr,int& band,double& blend){
    const double level=clamp(fastmath::log2(caps()[0]*speed/(sr*.40)),0,BANDS-1);
    band=int(level);if(band<level)++band; // ceil() of a value in 0..BANDS-1
    blend=band==BANDS-1?1:(level==0?clamp(fastmath::log2(sr*.40/(speed*caps()[0])),0,1):band-level);
}

class Voice {
    using WindowCache = detail::WindowCache;
    struct WindowGeometry {
        double start = std::numeric_limits<double>::quiet_NaN(), span = 0;
        double position = 0, logZoom = 0, autoLevel = 0;
        detail::Coordinate left, right;
        detail::ProfileCoordinate profile;
    };

    // osr_ is the rate of the audio passes; crate_ the rate at which the
    // control smoothers and the Bend tracker run (the same unless gliding).
    double sr_ = 48000, osr_ = 96000, crate_ = 96000;
    int oversample_ = OVERSAMPLE, stride_ = 1;
    int sinceLoop_ = detail::CORNER_REACH;
    // The steps in slope and curvature where the window loops, per unit of
    // phase: for the loop just passed and for the one coming up.
    struct LoopCorner { double slope = 0, curve = 0; };
    // The same corner in the band's table and in the next band's (zero when
    // the blend does not reach that one). A pass mixes the two by its blend.
    struct BandCorners { LoopCorner band, next; };
    // The corner ahead is measured once, for the tables in use then
    // (cornerBand_, cornerTwo_), and mixed by each pass's own blend
    // (cornerAhead_, the mix at cornerBlend_). The corner behind keeps the
    // mix and the phase step it was crossed at, and counts the samples since.
    BandCorners cornerNext_;
    LoopCorner cornerPast_, cornerAhead_;
    // What the last measurement was made for, when nothing was fading. A
    // voice whose window and corner mix are still has the same corner loop
    // after loop, and a high note loops every few samples.
    struct CornerKey {
        const Bank* bank = nullptr;
        uint64_t revision = 0;
        int band = -1;
        bool next = false;
        double start = 0, span = 0, x = 0, y = 0;
        std::array<double, 4> gains{};
        BandCorners corners;
    } cornerKey_;
    bool cornerArmed_ = false, cornerTwo_ = false;
    int cornerBand_ = -1;
    double cornerBlend_ = 0, pastStep_ = 0, pastSince_ = 0;
    Settings current_, target_;
    const Bank* bank_ = nullptr;
    const Bank* old_ = nullptr;
    uint64_t bankRevision_ = 0, oldRevision_ = 0;
    std::array<double, 4> gains_{{1,1,1,1}}, oldGains_{{1,1,1,1}};
    WindowCache cache_, oldCache_;
    detail::TableView tables_, oldTables_;
    WindowGeometry geometry_;
    double gate_ = 0, dc_ = 0, filter1_ = 0, filter2_ = 0, lastX_ = 0, lastY_ = 0;
    double shapeStep_ = 0, gateStep_ = 0, gainStep_ = 0, gainAttack_ = 0, fadeStep_ = 0;
    double motionRise_ = 0, motionFall_ = 0, glideStep_ = 0, positionStep_ = 0, zoomStep_ = 0;
    double glideMs_ = -1, positionSlewMs_ = -1, zoomSlewMs_ = -1;
    double motionSpeed_ = 0, span_ = 1, lastLogZoom_ = std::numeric_limits<double>::quiet_NaN();
    double lastSpeed_ = std::numeric_limits<double>::quiet_NaN();
    double lastFilterFrequency_ = std::numeric_limits<double>::quiet_NaN();
    double lastSmoothing_ = std::numeric_limits<double>::quiet_NaN(), filterK_ = 1, filterMix_ = 1;
    double blend_ = 1;
    int band_ = 0, head_ = 0;
    std::array<double, TAPS*2> history_{};
    uint64_t boundsUpdates_ = 0, frames_ = 0;

    double guide_=.5,follow_=.5,bendStep_=0,pitchStep_=0,bendRatio_=0,playHz_=220;
    double gestureSpeed_=0,gestureScale_=1,gestureLimit_=1e30,shapeLimit_=1e30;
    double gestureUnit_=-std::expm1(-1./24);
    double incrementHz_=std::numeric_limits<double>::quiet_NaN(),increment_=0;
    // True once a pass over the shape/motion smoothers left every one of
    // them bit-for-bit unchanged. Until a target changes, further passes
    // would recompute the same values, so they are skipped.
    bool settled_=false;
    // What the audio passes of a gliding voice read between control updates:
    // each value is its target, and `step` per remaining pass short of it.
    struct Glide {
        bool valid = false, next = false, exact = false;
        bool jumped = false; // a finished position crossfade has moved the window
        bool moved = false;  // a control target has changed since the last update (see setTargets)
        const Bank* bank = nullptr;
        uint64_t revision = 0;
        int band = -1, remaining = 0, summed = 0;
        // The control targets of the `summed` frames since the last update,
        // added up once one of them has moved: x, y, smoothing, volume,
        // autoLevel, logZoom, position. And the targets themselves, set
        // aside while an update works from the average.
        std::array<double, 7> sum{}, held{};
        double logZoom = 0, autoLevel = 0;
        double start = 0, span = 1, x = .5, y = .5, volume = 0, gate = 0, bend = 0;
        double startStep = 0, spanStep = 0, xStep = 0, yStep = 0, volumeStep = 0, gateStep = 0, bendStep = 0;
        // The smoothing filter's cutoff ratio and mix, gliding to a new
        // Smoothing setting over the filterLeft passes still to come.
        double ratioStep = 0, mixStep = 0;
        int filterLeft = 0;
        std::array<double, 8> delta{}, mean{}, deltaStep{}, meanStep{};
        std::array<double, 4> gain{};
    };
    Glide glide_;
    struct ShapeState {
        double x,y,smoothing,volume,autoLevel,logZoom,position;
        double gate,span,guide,follow,bendRatio,motionSpeed;
        int probeWait;
        bool operator==(const ShapeState& b) const {
            return x==b.x&&y==b.y&&smoothing==b.smoothing&&volume==b.volume&&autoLevel==b.autoLevel
                &&logZoom==b.logZoom&&position==b.position&&gate==b.gate&&span==b.span&&guide==b.guide
                &&follow==b.follow&&bendRatio==b.bendRatio&&motionSpeed==b.motionSpeed&&probeWait==b.probeWait;
        }
    };
    ShapeState probeState_{};
    ShapeState shapeState() const {
        return {current_.x,current_.y,current_.smoothing,current_.volume,current_.autoLevel,
            current_.logZoom,current_.position,gate_,span_,guide_,follow_,bendRatio_,motionSpeed_,probeWait_};
    }
    double lastCutoff_=std::numeric_limits<double>::quiet_NaN(),smoothingRatio_=1;
    uint64_t gestureFrame_=0;
    bool hasGesture_=false,largeMove_=false;
    int probeWait_=0,probeDirection_=0;
    double fadeTo_=-1,positionMix_=0;
    int fadeIndex_=0,fadeLength_=1;
    WindowCache incomingCache_,incomingOldCache_;
    std::array<double,4> incomingGains_{},incomingOldGains_{};

    void trackGesture(double position){
        const double gap=hasGesture_?1000.*(frames_-gestureFrame_)/sr_:1e6;
        const double dt=gap>180?40:std::max(1.,gap);
        const double speed=1000*std::abs(position-target_.position)/dt;
        // Audio-rate position CV arrives every sample, where dt is always 1.
        gestureSpeed_=gap>180?speed:gestureSpeed_+(speed-gestureSpeed_)*(dt==1?gestureUnit_:-std::expm1(-dt/24));
        hasGesture_=true;gestureFrame_=frames_;
        const double excess=std::max(0.,gestureSpeed_-.6);
        gestureScale_=std::max(.3,1/(1+.65*excess));
        gestureLimit_=(.20+.70/(1+.8*excess))/crate_;
        const double large=clamp(1.5*span_,.04,.25),remaining=std::abs(position-current_.position);
        if(remaining>=large)largeMove_=true;
        else if(remaining<large*.125)largeMove_=false;
    }

    // The Bend tracker keeps its speed limits per control update. When an
    // engine option changes how often that is, a move that is under way
    // keeps its speed per second.
    void keepControlSpeeds(double before) {
        const double ratio = before/crate_;
        gestureLimit_ *= ratio; shapeLimit_ *= ratio; probeWait_ = 0;
    }

    FRACTAL_LIVE_INLINE double advanceBend(const Bank& bank){
        const double pos=target_.position,distance=pos-guide_,before=current_.position;
        if(pos==before&&pos==guide_&&pos==follow_)return 0;
        double scale=1;
        if(largeMove_){
            const double near=clamp(1.5*span_,.04,.25)*.25;
            const double u=clamp((std::abs(distance)-near)/(3*near),0,1);
            scale-=.6*u*u*(3-2*u);
        }
        double limit=std::min(.72*current_.frequency*span_*scale/crate_,gestureLimit_);
        const double wanted=distance*bendStep_*scale,coarse=.85*gestureScale_;
        const double floor=(largeMove_?coarse:std::max(.008,std::min(coarse,2.5*std::abs(distance))))/crate_;
        if(std::min(std::abs(wanted),limit)>floor&&std::isfinite(lastSpeed_)){
            const int direction=distance<0?-1:1;
            if(probeWait_--<=0||probeDirection_!=direction){
                shapeLimit_=shapeRate(bank,current_,guide_,distance,span_,band_,blend_)/crate_;
                probeWait_=std::max(1,int(std::round(crate_*.012)))-1;probeDirection_=direction;
            }
            limit=std::min(limit,std::max(floor,shapeLimit_*gestureScale_));
        }else probeWait_=0;
        guide_+=clamp(wanted,-limit,limit);
        follow_+=(guide_-follow_)*bendStep_;
        current_.position+=(follow_-current_.position)*bendStep_;
        if(std::abs(pos-guide_)<1e-12&&std::abs(pos-follow_)<1e-12&&std::abs(pos-current_.position)<1e-12){
            guide_=follow_=current_.position=pos;largeMove_=false;
        }
        return current_.position-before;
    }

    void initializeGains(const Bank* bank, std::array<double, 4>& gains) {
        const auto p = detail::profileCoordinate(current_.position, current_.logZoom,
                                                 current_.autoLevel);
        for (int j = 0; j < 4; ++j) gains[j] = detail::profileGain(*bank->corners[j], p);
    }

    FRACTAL_LIVE_INLINE void synchronizeBanks(const Bank* bank, const Bank* old) {
        if (bank != bank_ || bank->revision != bankRevision_) {
            if (old) {
                if (old == bank_ && old->revision == bankRevision_) {
                    oldGains_=gains_;incomingOldGains_=incomingGains_;
                }
                else if (old != old_ || old->revision != oldRevision_) initializeGains(old, oldGains_);
            }
            initializeGains(bank, gains_);
            if(fadeTo_>=0)for(int j=0;j<4;++j)incomingGains_[j]=profileGain(*bank->corners[j],fadeTo_,current_.logZoom,current_.autoLevel);
            cache_.bank = nullptr;
            cornerKey_.bank = nullptr;
            bank_ = bank;
            bankRevision_ = bank->revision;
        } else if (old && (old != old_ || old->revision != oldRevision_)) {
            initializeGains(old, oldGains_);
        }
        if (old != old_ || (old && old->revision != oldRevision_)) {
            oldCache_.bank = nullptr; old_ = old; oldRevision_ = old ? old->revision : 0;
        }
    }

    void prepareGeometry(double start, double span) {
        if (geometry_.start != start || geometry_.span != span) {
            geometry_.start = start; geometry_.span = span;
            geometry_.left = detail::coordinate(start);
            geometry_.right = detail::coordinate(start + span);
        }
        const double center=start+span*.5;
        if (geometry_.position != center || geometry_.logZoom != current_.logZoom
            || geometry_.autoLevel != current_.autoLevel) {
            geometry_.position = center;
            geometry_.logZoom = current_.logZoom; geometry_.autoLevel = current_.autoLevel;
            geometry_.profile = detail::profileCoordinate(center,
                current_.logZoom, current_.autoLevel);
        }
    }

    bool windowMatches(const WindowCache& cache, const Bank* bank, double start,
                       double span, int band, bool next) const {
        return cache.bank == bank && cache.revision == bank->revision
            && cache.start == start && cache.span == span
            && cache.band == band && cache.next == next
            && cache.logZoom == current_.logZoom && cache.autoLevel == current_.autoLevel;
    }

    // Raw table pointers for (bank, band). Validated by bank identity and
    // revision exactly as the window caches are, so a republished slot is
    // never read through stale pointers.
    static const detail::TableView& resolve(const Bank* bank, int band, detail::TableView& view) {
        if (view.bank != bank || view.revision != bank->revision || view.band != band) {
            view.bank = bank; view.revision = bank->revision; view.band = band;
            for (int offset = 0; offset < 2; ++offset) {
                const PackedBand& table = bank->packed->bands[std::min(BANDS - 1, band + offset)];
                auto& out = view.bands[offset];
                out.coeff = table.coeff.data(); out.area = table.area.data();
                out.size = table.size; out.stride = table.stride; out.inverseSize = 1./table.size;
            }
        }
        return view;
    }

    FRACTAL_LIVE_NOINLINE void fillWindow(const Bank* bank, const detail::TableView& view, double start, double span,
                    int band, bool next, WindowCache& cache) {
        prepareGeometry(start, span);
        cache.bank = bank; cache.start = start; cache.span = span;
        cache.revision = bank->revision;
        cache.band = band; cache.next = next;
        cache.logZoom = current_.logZoom; cache.autoLevel = current_.autoLevel;
        ++boundsUpdates_;
        const double inverseSpan = 1/span;
        detail::boundsQuad(view.bands[0], geometry_.left, geometry_.right, inverseSpan,
                           cache.delta.data(), cache.mean.data());
        if (next) detail::boundsQuad(view.bands[1], geometry_.left, geometry_.right, inverseSpan,
                                     cache.delta.data() + 4, cache.mean.data() + 4);
        for (int j = 0; j < 4; ++j)
            cache.gain[j] = detail::profileGain(*bank->corners[j], geometry_.profile);
    }

    FRACTAL_LIVE_INLINE const WindowCache& prepareWindow(const Bank* bank, const detail::TableView& view,
                       double start, double span,
                       int band, bool next, WindowCache& local,
                       SharedFrame* shared, int sub, bool old) {
        if (windowMatches(local, bank, start, span, band, next)) return local;
        if (shared) {
            auto& entry = shared->entries[(sub*BANDS + band)*2 + (old ? 1 : 0)];
            if (windowMatches(entry.window, bank, start, span, band, next)
                && entry.corners[0] == bank->corners[0].get()
                && entry.corners[1] == bank->corners[1].get()
                && entry.corners[2] == bank->corners[2].get()
                && entry.corners[3] == bank->corners[3].get()) {
                ++shared->hits;
                return entry.window;
            }
            ++shared->misses;
            fillWindow(bank, view, start, span, band, next, entry.window);
            for (int j = 0; j < 4; ++j) entry.corners[j] = bank->corners[j].get();
            return entry.window;
        }
        fillWindow(bank, view, start, span, band, next, local);
        return local;
    }

    // One read of a bank: the window's measurements, then the mix. The main
    // read of every pass is compiled into the loop (scanInline); the extra
    // reads of a bank change or a position crossfade share one copy (scan).
    FRACTAL_LIVE_INLINE double scanInline(const Bank* bank, std::array<double, 4>& gains,
                double start, double span, int band, double blend,
                const detail::Coordinate& coordinate, WindowCache& local,
                SharedFrame* shared, int sub, bool old, detail::TableView& tables,
                double x, double y) {
        const bool next = blend < 1 && band < BANDS - 1;
        const auto& view = resolve(bank, band, tables);
        const auto& cache = prepareWindow(bank, view, start, span, band, next, local, shared, sub, old);
        return mix(view, next, blend, coordinate, cache.delta.data(), cache.mean.data(),
                   cache.gain.data(), gains, x, y);
    }
    FRACTAL_LIVE_NOINLINE double scan(const Bank* bank, std::array<double, 4>& gains,
                double start, double span, int band, double blend,
                const detail::Coordinate& coordinate, WindowCache& local,
                SharedFrame* shared, int sub, bool old, detail::TableView& tables,
                double x, double y) {
        return scanInline(bank, gains, start, span, band, blend, coordinate, local, shared, sub, old, tables, x, y);
    }

    // Reads the four corners (two bands of each when `next`) at `coordinate`
    // for a window whose measurements are delta/mean (eight values each: the
    // band, then the next band), moves the corner gains toward `wanted`, and
    // mixes the corners by x and y.
    FRACTAL_LIVE_INLINE double mix(const detail::TableView& view, bool next, double blend,
               const detail::Coordinate& coordinate, const double* delta, const double* mean,
               const double* wanted, std::array<double, 4>& gains, double x, double y) {
        // The table coordinate depends only on the band, not on the corner.
        const auto& near = view.bands[0];
        const auto p = detail::tableCoordinate(near, coordinate);
        const double* entry = near.coeff + static_cast<size_t>(p.index)*16;
#if defined(FRACTAL_LIVE_HAS_SSE2)
        const __m128d ph = _mm_set1_pd(phase);
        __m128d u = _mm_set1_pd(p.fraction);
        __m128d low = _mm_sub_pd(_mm_sub_pd(detail::cubicPair(entry, u),
            _mm_mul_pd(_mm_loadu_pd(delta), ph)), _mm_loadu_pd(mean));
        __m128d high = _mm_sub_pd(_mm_sub_pd(detail::cubicPair(entry + 2, u),
            _mm_mul_pd(_mm_loadu_pd(delta + 2), ph)), _mm_loadu_pd(mean + 2));
        if (next) {
            const auto& far = view.bands[1];
            const auto q = detail::tableCoordinate(far, coordinate);
            const double* other = far.coeff + static_cast<size_t>(q.index)*16;
            u = _mm_set1_pd(q.fraction);
            const __m128d weight = _mm_set1_pd(blend);
            const __m128d b0 = _mm_sub_pd(_mm_sub_pd(detail::cubicPair(other, u),
                _mm_mul_pd(_mm_loadu_pd(delta + 4), ph)), _mm_loadu_pd(mean + 4));
            const __m128d b1 = _mm_sub_pd(_mm_sub_pd(detail::cubicPair(other + 2, u),
                _mm_mul_pd(_mm_loadu_pd(delta + 6), ph)), _mm_loadu_pd(mean + 6));
            low = _mm_add_pd(b0, _mm_mul_pd(_mm_sub_pd(low, b0), weight));
            high = _mm_add_pd(b1, _mm_mul_pd(_mm_sub_pd(high, b1), weight));
        }
        const __m128d attack = _mm_set1_pd(gainAttack_), release = _mm_set1_pd(gainStep_);
        // Lane 0 holds corners A/C (weight 1 - x), lane 1 holds B/D (weight x).
        const __m128d across = _mm_set_pd(x, 1 - x);
        const auto level = [&](double* gain, const double* desired, __m128d value) {
            __m128d g = _mm_loadu_pd(gain);
            const __m128d want = _mm_loadu_pd(desired);
            const __m128d falling = _mm_cmplt_pd(want, g);
            const __m128d step = _mm_or_pd(_mm_and_pd(falling, attack), _mm_andnot_pd(falling, release));
            g = _mm_add_pd(g, _mm_mul_pd(_mm_sub_pd(want, g), step));
            _mm_storeu_pd(gain, g);
            value = _mm_mul_pd(_mm_mul_pd(value, g), across);
            return _mm_cvtsd_f64(value) + _mm_cvtsd_f64(_mm_unpackhi_pd(value, value));
        };
        const double top = level(gains.data(), wanted, low);
        const double bottom = level(gains.data() + 2, wanted + 2, high);
#else
        double values[4];
        for (int j = 0; j < 4; ++j)
            values[j] = detail::cubic(entry, j, p.fraction) - delta[j]*phase - mean[j];
        if (next) {
            const auto& far = view.bands[1];
            const auto q = detail::tableCoordinate(far, coordinate);
            const double* other = far.coeff + static_cast<size_t>(q.index)*16;
            for (int j = 0; j < 4; ++j) {
                const double b = detail::cubic(other, j, q.fraction)
                    - delta[j + 4]*phase - mean[j + 4];
                values[j] = b + (values[j] - b)*blend;
            }
        }
        for (int j = 0; j < 4; ++j) {
            const double desired = wanted[j];
            gains[j] += (desired - gains[j])*(desired < gains[j] ? gainAttack_ : gainStep_);
            values[j] *= gains[j];
        }
        const double top = values[0]*(1 - x) + values[1]*x;
        const double bottom = values[2]*(1 - x) + values[3]*x;
#endif
        return top*(1 - y) + bottom*y;
    }

    // The window is tilted so that its two ends meet, but its slope and its
    // curvature still step where it loops. These are those steps for one
    // scan's mixed output, per unit of phase: the value just after the loop
    // point minus the value just before it, in the band's table and (when
    // `next`) in the next band's. A window that spans the whole table has
    // none.
    BandCorners corner(const Bank* bank, const std::array<double, 4>& gains,
                       double start, double span, int band, bool next, detail::TableView& tables,
                       double x, double y) const {
        BandCorners result;
        if (span == 1) return result;
        const auto& view = resolve(bank, band, tables);
        const auto left = detail::coordinate(start), right = detail::coordinate(start + span);
        const double weight[4] = {gains[0]*(1 - x)*(1 - y), gains[1]*x*(1 - y),
                                  gains[2]*(1 - x)*y, gains[3]*x*y};
        for (int offset = next ? 1 : 0; offset >= 0; --offset) {
            const auto& table = view.bands[offset];
            const auto from = detail::tableCoordinate(table, left), to = detail::tableCoordinate(table, right);
            const double* first = table.coeff + static_cast<size_t>(from.index)*16;
            const double* last = table.coeff + static_cast<size_t>(to.index)*16;
            const double scale = span*table.size;
            LoopCorner& out = offset ? result.next : result.band;
            for (int j = 0; j < 4; ++j) {
                out.slope += (detail::cubicSlope(first, j, from.fraction)
                    - detail::cubicSlope(last, j, to.fraction))*scale*weight[j];
                out.curve += (detail::cubicCurve(first, j, from.fraction)
                    - detail::cubicCurve(last, j, to.fraction))*scale*scale*weight[j];
            }
        }
        return result;
    }
    static LoopCorner blendCorner(const LoopCorner& a, const LoopCorner& b, double weight) {
        LoopCorner c;
        c.slope = a.slope + (b.slope - a.slope)*weight;
        c.curve = a.curve + (b.curve - a.curve)*weight;
        return c;
    }
    static BandCorners blendCorners(const BandCorners& a, const BandCorners& b, double weight) {
        BandCorners c;
        c.band = blendCorner(a.band, b.band, weight);
        c.next = blendCorner(a.next, b.next, weight);
        return c;
    }
    // The corner of everything a pass mixes: the bank, the bank it is fading
    // from, and the window a position crossfade is fading to. Measured once
    // per loop, a few samples ahead of it; fades are slow against that. The
    // blend between the two bands is not: a leap or audio-rate modulation of
    // the pitch moves it within those samples, so the bands stay apart here.
    // With no fade the result depends only on what cornerKey_ records, so
    // the last measurement is returned when the next one finds the key
    // equal. A change of bank or of its revision clears the key, as it
    // clears cache_.
    FRACTAL_LIVE_NOINLINE BandCorners loopCorner(const Bank* bank, const Bank* old, double sourceMix,
                                               double start, double span, double x, double y, bool next) {
        const bool fading = old && sourceMix < 1;
        const bool plain = !fading && fadeTo_ < 0;
        auto& key = cornerKey_;
        if (plain && key.bank == bank && key.revision == bank->revision && key.band == band_
            && key.next == next && key.start == start && key.span == span && key.x == x && key.y == y
            && key.gains == gains_)
            return key.corners;
        key.bank = plain ? bank : nullptr;
        if (plain) {
            key.revision = bank->revision; key.band = band_; key.next = next;
            key.start = start; key.span = span; key.x = x; key.y = y; key.gains = gains_;
        }
        BandCorners c = corner(bank, gains_, start, span, band_, next, tables_, x, y);
        if (plain) return key.corners = c;
        if (fading) c = blendCorners(corner(old, oldGains_, start, span, band_, next, oldTables_, x, y), c, sourceMix);
        if (fadeTo_ >= 0) {
            const double begin = fadeTo_ - span*.5;
            BandCorners in = corner(bank, incomingGains_, begin, span, band_, next, tables_, x, y);
            if (fading) in = blendCorners(corner(old, incomingOldGains_, begin, span, band_, next, oldTables_, x, y), in, sourceMix);
            c = blendCorners(c, in, positionMix_);
        }
        return c;
    }

public:
    double phase = 0;

    explicit Voice(double rate = 48000) {
        // Force static filter construction outside the audio callback.
        (void)detail::firCoefficients();
        (void)fastmath::tables();
        setSampleRate(rate);
        initialize(Settings{});
    }

    void setSampleRate(double rate) {
        sr_ = safe(rate, 8000, 384000, 48000); osr_ = sr_*oversample_; crate_ = osr_/stride_;
        incrementHz_ = std::numeric_limits<double>::quiet_NaN();
        settled_ = false;
        current_.frequency = std::min(current_.frequency, sr_*.42);
        fadeStep_ = 1/(osr_*.015);
        dc_ = std::exp(-TAU*3/osr_);
        shapeStep_ = response(crate_, .020); gateStep_ = response(crate_, .007);
        gainStep_ = response(osr_, .025); gainAttack_ = response(osr_, .010);
        motionRise_ = response(crate_, .001); motionFall_ = response(crate_, .030);
        glideMs_ = positionSlewMs_ = zoomSlewMs_ = -1;
        lastSpeed_ = lastFilterFrequency_ = lastSmoothing_ = lastCutoff_ = std::numeric_limits<double>::quiet_NaN();
        glide_.filterLeft = 0;
        setTargets(target_);
    }

    // Engine options. Both are choices of quality against CPU, not controls:
    // the defaults (2x oversampling, no control glide) are the reference
    // sound, and with them a voice plays exactly what it always has.
    //
    // Oversampling 1 runs the voice once per output sample and skips the
    // decimation filter: a little over half the work. Table harmonics stay
    // below 0.4*sr either way. What the filter also removed was the aliasing
    // of the place where a zoomed window loops: its slope and its curvature
    // step there. Without the filter those two steps are rounded directly
    // (detail::cornerResidual, detail::curveResidual). Not covered: steps in
    // higher derivatives, which only matter for the very highest notes, and
    // the soft clipper, which only acts near full level.
    void setOversampling(int factor) {
        factor = factor >= OVERSAMPLE ? OVERSAMPLE : 1;
        if (factor == oversample_) return;
        const double before = crate_;
        oversample_ = factor;
        history_.fill(0); head_ = 0; sinceLoop_ = detail::CORNER_REACH; cornerArmed_ = false;
        setSampleRate(sr_);
        keepControlSpeeds(before);
    }
    int oversampling() const { return oversample_; }
    // Control glide. Normally every pass moves the control smoothers and the
    // Bend tracker and re-measures a moving window. With glide on that is
    // done every CONTROL_STRIDE passes, from the average of the control
    // targets since the last time, and the window, its measurements, X/Y,
    // level and bend glide linearly in between. Pitch still moves on every
    // pass. A voice whose controls are still sounds the same either way (to
    // the last bit or two); moving controls arrive a fraction of a
    // millisecond later. It is meant for controls that move at LFO or
    // envelope speed: position or zoom modulated at audio rate with the
    // slews at minimum is traced as a line through every CONTROL_STRIDE-th
    // pass, which adds faint images of the modulation.
    void setControlGlide(bool enabled) {
        const int stride = enabled ? CONTROL_STRIDE : 1;
        if (stride == stride_) return;
        const double before = crate_;
        stride_ = stride; glide_ = Glide{};
        setSampleRate(sr_);
        keepControlSpeeds(before);
    }
    bool controlGlide() const { return stride_ > 1; }

    void setTargets(const Settings& input) {
        const Settings before = target_;
        target_.frequency = safe(input.frequency, .05, sr_*.42, 220);
        target_.x = safe(input.x, 0, 1, .5); target_.y = safe(input.y, 0, 1, .5);
        target_.smoothing = safe(input.smoothing, 0, 1, .25);
        target_.volume = safe(input.volume, 0, 1, .12589254117941673);
        const double destination=safe(input.position,0,1,.5);
        if(input.mode!=target_.mode){
            guide_=follow_=current_.position;hasGesture_=largeMove_=false;gestureSpeed_=0;
            gestureScale_=1;gestureLimit_=1e30;probeWait_=0;
        }
        if(input.mode==Bend&&destination!=target_.position)trackGesture(destination);
        target_.mode=input.mode;target_.position=destination;
        target_.logZoom = safe(input.logZoom, 0, 6, 0);
        target_.autoLevel = safe(input.autoLevel, 0, 1, 1);
        target_.glideMs = safe(input.glideMs, 0, 5000, 20);
        target_.positionSlewMs = safe(input.positionSlewMs, 0, 5000, 80);
        target_.zoomSlewMs = safe(input.zoomSlewMs, 0, 1000, 35);
        if (target_.glideMs != glideMs_) {
            glideMs_ = target_.glideMs; glideStep_ = response(osr_, glideMs_/1000);
        }
        if (target_.positionSlewMs != positionSlewMs_) {
            positionSlewMs_ = target_.positionSlewMs;
            positionStep_ = response(crate_, std::max(2.0, positionSlewMs_)/1000);
            const double sec=(positionSlewMs_<32?16+.5*positionSlewMs_:positionSlewMs_)/4000.;
            bendStep_=response(crate_,sec);pitchStep_=response(crate_,std::max(.01,sec*.5));
        }
        if (target_.zoomSlewMs != zoomSlewMs_) {
            zoomSlewMs_ = target_.zoomSlewMs;
            zoomStep_ = response(crate_, std::max(2.0, zoomSlewMs_)/1000);
        }
        // Pitch and glide do not feed the shape/motion smoothers, so a voice
        // that is only being played (sequenced, bent, vibrato) stays settled.
        if (target_.x != before.x || target_.y != before.y || target_.smoothing != before.smoothing
            || target_.volume != before.volume || target_.position != before.position
            || target_.logZoom != before.logZoom || target_.autoLevel != before.autoLevel
            || target_.mode != before.mode || target_.positionSlewMs != before.positionSlewMs
            || target_.zoomSlewMs != before.zoomSlewMs) {
            settled_ = false;
            // A gliding voice works from the average of its targets since the
            // last update. They stood still until now, so the sum starts here.
            if (!glide_.moved) {
                const double n = glide_.summed;
                glide_.sum = {{before.x*n, before.y*n, before.smoothing*n, before.volume*n,
                               before.autoLevel*n, before.logZoom*n, before.position*n}};
                glide_.moved = true;
            }
        }
    }

    void initialize(const Settings& settings) {
        setTargets(settings); current_ = target_; settled_ = false;
        guide_=follow_=current_.position;bendRatio_=0;playHz_=current_.frequency;
        gestureSpeed_=0;gestureScale_=1;gestureLimit_=shapeLimit_=1e30;
        probeWait_=0;hasGesture_=largeMove_=false;fadeTo_=-1;positionMix_=0;
        phase = gate_ = filter1_ = filter2_ = lastX_ = lastY_ = motionSpeed_ = 0;
        sinceLoop_ = detail::CORNER_REACH; cornerArmed_ = false; cornerKey_ = CornerKey{}; glide_ = Glide{};
        bank_ = old_ = nullptr;
        bankRevision_ = oldRevision_ = 0;
        gains_.fill(1); oldGains_.fill(1); history_.fill(0);
        cache_ = WindowCache{}; oldCache_ = WindowCache{}; geometry_ = WindowGeometry{};
        tables_ = detail::TableView{}; oldTables_ = detail::TableView{};
        lastLogZoom_ = lastSpeed_ = lastFilterFrequency_ = lastSmoothing_ = lastCutoff_
            = std::numeric_limits<double>::quiet_NaN();
        span_ = 1; band_ = 0; blend_ = 1; filterK_ = filterMix_ = 1; head_ = 0;
        boundsUpdates_ = frames_ = 0;
    }

    // bank/old lifetime is controlled by the module. fade is the linear source
    // transition value at the beginning of this HOST sample (15ms at 2x rate).
    double process(const Bank* bank, const Bank* old = nullptr, double fade = 1,
                   SharedFrame* shared = nullptr) {
        if (stride_ == 1)
            return oversample_ == 1 ? render<1, 1>(bank, old, fade, shared)
                                    : render<OVERSAMPLE, 1>(bank, old, fade, shared);
        return oversample_ == 1 ? render<1, CONTROL_STRIDE>(bank, old, fade, shared)
                                : render<OVERSAMPLE, CONTROL_STRIDE>(bank, old, fade, shared);
    }

private:
    // A control update for a gliding voice: choose the band, measure the
    // window the controls have reached, and aim every glided value at it.
    // Values start from wherever the previous glide has got to, so an update
    // may come at any time (a new bank, other tables for a new note, the end
    // of a position crossfade).
    FRACTAL_LIVE_NOINLINE void retarget(const Bank* bank, SharedFrame* shared, int sub) {
        auto& g = glide_; const auto& c = current_;
        const double span = span_, start = c.position - span*.5;
        const double speed = std::max(1.0, c.frequency*(1 + bendRatio_)*span + motionSpeed_);
        if (speed != lastSpeed_) { lastSpeed_ = speed; selectBand(speed, sr_, band_, blend_); }
        const bool next = blend_ < 1 && band_ < BANDS - 1;
        const double r = g.valid ? g.remaining : 0;
        const double length = 1./CONTROL_STRIDE;
        // Where the window is now. A voice with no glide yet starts at the
        // window its controls ask for.
        const double nowStart = g.valid ? g.start - g.startStep*r : start;
        const double nowSpan = g.valid ? g.span - g.spanStep*r : span;
        // The straight line between two measurements is what is playing only
        // if it is a line through these tables, the window was not being
        // measured on every pass instead, and it has not been moved.
        const bool line = g.valid && g.bank == bank && g.revision == bank->revision
            && g.band == band_ && g.next == next && !g.jumped && !(g.exact && r > 0);
        bool moving = r > 0;
        if (line && g.start == start && g.span == span
            && g.logZoom == c.logZoom && g.autoLevel == c.autoLevel) {
            // The same target: what is left of the way there, over a whole
            // update again (nothing, once the glide has arrived).
            const double rest = r*length;
            for (int j = 0; j < 8; ++j) { g.deltaStep[j] *= rest; g.meanStep[j] *= rest; }
        } else {
            const auto& view = resolve(bank, band_, tables_);
            const bool arrived = nowStart == start && nowSpan == span;
            std::array<double, 8> fromDelta{}, fromMean{};
            if (line) {
                for (int j = 0; j < 8; ++j) {
                    fromDelta[j] = g.delta[j] - g.deltaStep[j]*r;
                    fromMean[j] = g.mean[j] - g.meanStep[j]*r;
                }
            } else if (!arrived) {
                // No line to continue: measure these tables where the
                // window is now, so that the window itself does not jump.
                WindowCache here;
                fillWindow(bank, view, nowStart, nowSpan, band_, next, here);
                fromDelta = here.delta; fromMean = here.mean;
            }
            const WindowCache& fresh = prepareWindow(bank, view, start, span, band_, next, cache_, shared, sub, false);
            const bool glides = line || !arrived;
            for (int j = 0; j < 8; ++j) {
                g.deltaStep[j] = glides ? (fresh.delta[j] - fromDelta[j])*length : 0;
                g.meanStep[j] = glides ? (fresh.mean[j] - fromMean[j])*length : 0;
            }
            g.delta = fresh.delta; g.mean = fresh.mean; g.gain = fresh.gain;
            g.bank = bank; g.revision = bank->revision; g.band = band_; g.next = next;
            g.logZoom = c.logZoom; g.autoLevel = c.autoLevel;
            if (glides) moving = true;
        }
        const auto aim = [&](double& value, double& step, double from, double to) {
            step = (to - from)*length;
            if (to != from) moving = true;
            value = to;
        };
        aim(g.start, g.startStep, nowStart, start); aim(g.span, g.spanStep, nowSpan, span);
        // Measurements glide in a straight line, which is only true to the
        // table while the window moves a small part of the band's finest
        // wave per update. A faster window is measured on every pass.
        g.exact = (std::abs(g.startStep) + std::abs(g.spanStep))*CONTROL_STRIDE*caps()[band_] > GLIDE_REACH;
        aim(g.x, g.xStep, g.x - g.xStep*r, c.x); aim(g.y, g.yStep, g.y - g.yStep*r, c.y);
        aim(g.volume, g.volumeStep, g.volume - g.volumeStep*r, c.volume);
        aim(g.gate, g.gateStep, g.gate - g.gateStep*r, gate_);
        aim(g.bend, g.bendStep, g.bend - g.bendStep*r, bendRatio_);
        g.remaining = moving ? CONTROL_STRIDE : 0;
        g.valid = true; g.jumped = false;
    }

    // One host sample at RATE passes per sample. STRIDE is 1 when every pass
    // updates the controls and measures the window, or CONTROL_STRIDE when a
    // voice does that only every CONTROL_STRIDE passes and glides in between.
    // Both are compile-time constants so that each setting gets its own loop.
    template <int RATE, int STRIDE>
    double render(const Bank* bank, const Bank* old, double fade, SharedFrame* shared) {
        if (!bank || !bank->packed) return 0;
        if (old && !old->packed) old = nullptr;
        synchronizeBanks(bank, old);
        double subFade = clamp(fade, 0, 1);
        double last = 0;
        for (int sub = 0; sub < RATE; ++sub) {
            auto& c = current_; const auto& t = target_;
            c.frequency += (t.frequency - c.frequency)*glideStep_;
            if (std::abs(t.frequency - c.frequency) < 1e-10) c.frequency = t.frequency;
            // A gliding voice updates its controls on every STRIDE-th pass.
            const bool tick = STRIDE == 1 || (sub == 0 && (frames_ & (STRIDE/RATE - 1)) == 0);
            // It would then see only every STRIDE-th value of a control that
            // changes on every frame, and fast or noisy CV would fold down
            // into slow movement. So an update works from the average of the
            // targets since the last one. (Not a Crossfade position: that is
            // a place to jump to, never a place in between.)
            bool averaged = false;
            if (STRIDE > 1) {
                auto& g = glide_;
                if (!g.valid) {
                    // Nothing to glide from yet: start where the controls
                    // stand before this pass moves them.
                    g.x = c.x; g.y = c.y; g.volume = c.volume; g.gate = gate_; g.bend = bendRatio_;
                }
                if (sub == 0) {
                    if (g.moved) {
                        g.sum[0] += t.x; g.sum[1] += t.y; g.sum[2] += t.smoothing; g.sum[3] += t.volume;
                        g.sum[4] += t.autoLevel; g.sum[5] += t.logZoom; g.sum[6] += t.position;
                    }
                    ++g.summed;
                    if (tick) {
                        if (g.moved && g.summed > 1) {
                            averaged = true;
                            const double share = 1./g.summed;
                            g.held = {{t.x, t.y, t.smoothing, t.volume, t.autoLevel, t.logZoom, t.position}};
                            target_.x = g.sum[0]*share; target_.y = g.sum[1]*share;
                            target_.smoothing = g.sum[2]*share; target_.volume = g.sum[3]*share;
                            target_.autoLevel = g.sum[4]*share; target_.logZoom = g.sum[5]*share;
                            if (t.mode != Crossfade) target_.position = g.sum[6]*share;
                        }
                        g.summed = 0; g.moved = false;
                    }
                }
            }
            if (!settled_ && tick) {
                // Probe for the settled state occasionally; the comparison is
                // not free, and an unsettled voice is usually being modulated.
                const bool probe = sub == 0 && (frames_ & 63u) == 0 && fadeTo_ < 0;
                if (probe) probeState_ = shapeState();
                c.x += (t.x - c.x)*shapeStep_; c.y += (t.y - c.y)*shapeStep_;
                c.smoothing += (t.smoothing - c.smoothing)*shapeStep_;
                c.volume += (t.volume - c.volume)*shapeStep_;
                c.autoLevel += (t.autoLevel - c.autoLevel)*shapeStep_;
                double dp=0;
                const double dz = (t.logZoom - c.logZoom)*zoomStep_;
                c.logZoom += dz; gate_ += (1 - gate_)*gateStep_;

                if (std::abs(t.logZoom - c.logZoom) < 1e-13) c.logZoom = t.logZoom;
                if (std::abs(t.smoothing - c.smoothing) < 1e-13) c.smoothing = t.smoothing;
                if (std::abs(t.autoLevel - c.autoLevel) < 1e-13) c.autoLevel = t.autoLevel;
                if (c.logZoom != lastLogZoom_) { lastLogZoom_ = c.logZoom; span_ = fastmath::exp2(-c.logZoom); }
                double pitchTarget=0;
                if(fadeTo_<0){
                    if(t.mode==Bend){
                        dp=advanceBend(*bank);
                        const double travel=std::abs(dp)*crate_/(span_*c.frequency);
                        pitchTarget=std::max(-.3325800729149828,-.9*std::max(0.,travel-.015));
                    }else if(t.mode==Scan){
                        dp=(t.position-c.position)*positionStep_;c.position+=dp;
                        if(std::abs(t.position-c.position)<1e-13)c.position=t.position;
                    }else if(!old&&t.position!=c.position){
                        fadeTo_=t.position;fadeIndex_=0;
                        fadeLength_=std::max(1,int(std::ceil(osr_*std::max(12.,t.positionSlewMs)/1000)));
                        for(int j=0;j<4;++j)incomingGains_[j]=profileGain(*bank->corners[j],fadeTo_,c.logZoom,c.autoLevel);
                    }
                }
                bendRatio_+=(pitchTarget-bendRatio_)*pitchStep_;
                if(pitchTarget==0&&std::abs(bendRatio_)<1e-11)bendRatio_=0;
                const double motion = std::abs(dp)*crate_ + span_*.5*std::abs(dz)*LN2*crate_;
                motionSpeed_ += (motion - motionSpeed_)*(motion > motionSpeed_ ? motionRise_ : motionFall_);
                if (motionSpeed_ < 1e-12) motionSpeed_ = 0;
                // A crossfade jump still waiting for a source transition to
                // finish is pending work, not a settled voice. Nor is a pass
                // that worked from averaged targets: resting on the average
                // is not yet resting on the target.
                if (probe && !averaged && fadeTo_ < 0 && !(t.mode == Crossfade && t.position != c.position)
                    && probeState_ == shapeState()) settled_ = true;
            }
            if (STRIDE > 1 && averaged) {
                const auto& held = glide_.held;
                target_.x = held[0]; target_.y = held[1]; target_.smoothing = held[2]; target_.volume = held[3];
                target_.autoLevel = held[4]; target_.logZoom = held[5]; target_.position = held[6];
            }
            // The window and mix this pass plays, and where to find its
            // measurements.
            double start, span, x, y, volume, gate;
            const double* delta = nullptr; const double* mean = nullptr;
            double glidedDelta[8], glidedMean[8];
            if (STRIDE == 1) {
                playHz_=c.frequency*(1+bendRatio_);
                span = span_; start = c.position - span*.5;
                x = c.x; y = c.y; volume = c.volume; gate = gate_;
                const double speed = std::max(1.0, playHz_*span + motionSpeed_);
                if (speed != lastSpeed_) {
                    lastSpeed_ = speed;
                    selectBand(speed,sr_,band_,blend_);
                }
            } else {
                auto& g = glide_;
                // An update is due on every tick while the controls move or
                // a glide is under way, and at once for a new bank, after a
                // position crossfade, and when the pitch has moved to other
                // tables (a new note needs its band now; within the same
                // tables only the blend between them follows the pitch, on
                // ticks exactly and in between once it is 2% out).
                bool update = (tick && (!settled_ || g.remaining > 0))
                    || !g.valid || g.jumped || g.bank != bank || g.revision != bank->revision;
                if (!update) {
                    const double speed = std::max(1.0, c.frequency*(1 + bendRatio_)*span_ + motionSpeed_);
                    if (tick ? speed != lastSpeed_ : std::abs(speed - lastSpeed_) > .02*lastSpeed_) {
                        lastSpeed_ = speed;
                        selectBand(speed, sr_, band_, blend_);
                        update = band_ != g.band || (blend_ < 1 && band_ < BANDS - 1) != g.next;
                    }
                }
                if (update) retarget(bank, shared, sub);
                start = g.start; span = g.span; x = g.x; y = g.y; volume = g.volume; gate = g.gate;
                double bend = g.bend;
                delta = g.delta.data(); mean = g.mean.data();
                if (g.remaining > 0 && --g.remaining > 0) {
                    const double r = g.remaining;
                    start -= g.startStep*r; span -= g.spanStep*r; x -= g.xStep*r; y -= g.yStep*r;
                    volume -= g.volumeStep*r; gate -= g.gateStep*r; bend -= g.bendStep*r;
                    if (g.exact) {
                        // Voices on one window (mono position and zoom CV)
                        // share this measurement as they do without glide.
                        WindowCache own;
                        const WindowCache& here = prepareWindow(bank, resolve(bank, band_, tables_), start, span,
                                                                band_, g.next, own, shared, sub, false);
                        for (int j = 0; j < 8; ++j) { glidedDelta[j] = here.delta[j]; glidedMean[j] = here.mean[j]; }
                    } else {
                        for (int j = 0; j < 8; ++j) {
                            glidedDelta[j] = g.delta[j] - g.deltaStep[j]*r;
                            glidedMean[j] = g.mean[j] - g.meanStep[j]*r;
                        }
                    }
                    delta = glidedDelta; mean = glidedMean;
                }
                playHz_ = c.frequency*(1 + bend);
            }
            // Without oversampling, the corner where the window loops is
            // rounded over the three samples either side of it (see
            // corner()). `rounding` is how far the rounded window sits above
            // the sharp one at this sample.
            double rounding = 0;
            if (RATE == 1) {
                if (playHz_ != incrementHz_) { incrementHz_ = playHz_; increment_ = playHz_/osr_; }
                const double step = increment_;
                if (sinceLoop_ < detail::CORNER_REACH) {
                    // The corner behind was crossed at the pitch of that
                    // moment, whatever the pitch has done since.
                    if (cornerPast_.slope != 0 || cornerPast_.curve != 0) {
                        rounding += (cornerPast_.slope*detail::cornerResidual(pastSince_)
                            + cornerPast_.curve*pastStep_*detail::curveResidual(pastSince_))*pastStep_;
                    }
                    pastSince_ += 1; ++sinceLoop_;
                }
                if (phase + detail::CORNER_REACH*step >= 1) {
                    // The corner ahead. A note that leaps to other tables in
                    // these last samples has another corner: measure again.
                    // Moving between the same two tables only changes their
                    // mix, which every pass takes from its own blend.
                    const bool two = blend_ < 1 && band_ < BANDS - 1;
                    if (!cornerArmed_ || band_ != cornerBand_ || two != cornerTwo_) {
                        cornerNext_ = loopCorner(bank, old, subFade, start, span, x, y, two);
                        cornerArmed_ = true; cornerBand_ = band_; cornerTwo_ = two;
                        cornerBlend_ = std::numeric_limits<double>::quiet_NaN();
                    }
                    if (blend_ != cornerBlend_) {
                        cornerBlend_ = blend_;
                        cornerAhead_ = two ? blendCorner(cornerNext_.next, cornerNext_.band, blend_)
                                           : cornerNext_.band;
                    }
                    if (cornerAhead_.slope != 0 || cornerAhead_.curve != 0) {
                        const double until = (1 - phase)/step;
                        rounding += (cornerAhead_.slope*detail::cornerResidual(until)
                            - cornerAhead_.curve*step*detail::curveResidual(until))*step;
                    }
                }
            }
            const auto coordinate = detail::coordinate(start + span*phase);
            double value;
            if (STRIDE == 1) {
                value = scanInline(bank, gains_, start, span, band_, blend_, coordinate, cache_, shared, sub, false, tables_, x, y);
            } else {
                value = mix(resolve(bank, band_, tables_), glide_.next, blend_, coordinate, delta, mean,
                            glide_.gain.data(), gains_, x, y);
            }
            if (old && subFade < 1) {
                const double previous = scan(old, oldGains_, start, span, band_, blend_, coordinate, oldCache_, shared, sub, true, oldTables_, x, y);
                value = previous + (value - previous)*subFade;
                subFade = std::min(1.0, subFade + fadeStep_);
            }
            if(fadeTo_>=0){
                const double begin=fadeTo_-span*.5;
                const auto point=detail::coordinate(begin+phase*span);
                double incoming=scan(bank,incomingGains_,begin,span,band_,blend_,point,incomingCache_,nullptr,sub,false,tables_,x,y);
                if(old&&fade<1){
                    const double weight=clamp(fade+sub*fadeStep_,0,1);
                    const double prior=scan(old,incomingOldGains_,begin,span,band_,blend_,point,incomingOldCache_,nullptr,sub,true,oldTables_,x,y);
                    incoming=prior+(incoming-prior)*weight;
                }
                const double u=double(++fadeIndex_)/fadeLength_;
                positionMix_=u*u*u*(10+u*(-15+6*u));value+=(incoming-value)*positionMix_;
                if(fadeIndex_>=fadeLength_){
                    // The window jumps to where the fade went. A gliding voice
                    // jumps with it and goes on gliding everything else.
                    if (STRIDE > 1) { glide_.start += fadeTo_ - c.position; glide_.jumped = true; }
                    guide_=follow_=c.position=fadeTo_;fadeTo_=-1;positionMix_=0;
                    gains_=incomingGains_;oldGains_=incomingOldGains_;
                }
            }
            if (RATE == 1) value += rounding;
            // A gliding voice moves Smoothing only on its updates. What the
            // filter takes from it (the cutoff's ratio to the pitch, and the
            // mix) then glides to the new setting instead of stepping there.
            // The pitch's own part in the cutoff is never glided: it follows
            // on every pass. (No glide on the first pass, which has nothing
            // to glide from: lastSmoothing_ is not a number yet.)
            const bool smoothingMoved = STRIDE > 1 && c.smoothing != lastSmoothing_
                && lastSmoothing_ == lastSmoothing_;
            double ratioWas = 0, mixWas = 0;
            if (smoothingMoved) {
                ratioWas = smoothingRatio_ - glide_.ratioStep*glide_.filterLeft;
                mixWas = filterMix_ - glide_.mixStep*glide_.filterLeft;
            }
            if (c.frequency != lastFilterFrequency_ || c.smoothing != lastSmoothing_) {
                if (c.smoothing != lastSmoothing_) {
                    lastSmoothing_ = c.smoothing;
                    smoothingRatio_ = fastmath::exp2(7*(1 - c.smoothing));
                    filterMix_ = std::min(1.0, c.smoothing*5);
                }
                lastFilterFrequency_ = c.frequency;
                // The cutoff sits at its ceiling for most of the pitch range,
                // so pitch movement usually leaves the coefficient unchanged.
                const double cutoff = std::min(sr_*.45, c.frequency*smoothingRatio_);
                if (cutoff != lastCutoff_) {
                    lastCutoff_ = cutoff;
                    filterK_ = 1 - fastmath::exp(-TAU*cutoff/osr_);
                }
            }
            double filterK = filterK_, filterMix = filterMix_;
            if (STRIDE > 1) {
                auto& g = glide_;
                if (smoothingMoved) {
                    g.ratioStep = (smoothingRatio_ - ratioWas)*(1./STRIDE);
                    g.mixStep = (filterMix_ - mixWas)*(1./STRIDE);
                    g.filterLeft = STRIDE;
                }
                if (g.filterLeft > 0 && --g.filterLeft > 0) {
                    // On the way: the coefficient for the ratio reached so
                    // far, at the pitch of this pass. (filterK_ is the one
                    // for lastCutoff_, often the ceiling for both.)
                    const double cutoff = std::min(sr_*.45,
                        c.frequency*(smoothingRatio_ - g.ratioStep*g.filterLeft));
                    if (cutoff != lastCutoff_) filterK = 1 - fastmath::exp(-TAU*cutoff/osr_);
                    filterMix -= g.mixStep*g.filterLeft;
                }
            }
            filter1_ += (value - filter1_)*filterK;
            filter2_ += (filter1_ - filter2_)*filterK;
            value += (filter2_ - value)*filterMix;
            const double dc = value - lastX_ + dc_*lastY_; lastX_ = value; lastY_ = dc;
            value = dc*volume*gate;
            if (!std::isfinite(value)) value = 0;
            if (std::abs(value) > .8)
                value = std::copysign(.8 + .18*std::tanh((std::abs(value) - .8)/.18), value);
            history_[head_] = history_[head_ + TAPS] = last = value;
            if (++head_ == TAPS) head_ = 0;
            if (playHz_ != incrementHz_) { incrementHz_ = playHz_; increment_ = playHz_/osr_; }
            phase += increment_;
            if (phase >= 1) {
                phase -= 1; sinceLoop_ = 0;
                if (RATE == 1) {
                    cornerPast_ = cornerArmed_ ? cornerAhead_ : LoopCorner{}; cornerArmed_ = false;
                    pastStep_ = increment_; pastSince_ = phase/increment_;
                }
            }
        }
        ++frames_;
        // Without oversampling there is nothing to decimate.
        if (RATE == 1) return clamp(last, -.98, .98);
        const auto& fir = detail::firCoefficients();
        // Four independent partial sums: the processor can overlap them
        // instead of waiting on one 24-term chain of additions.
        constexpr int middle = (TAPS - 1)/2;
        const double* h = history_.data() + head_;
        double sum0 = h[middle]*fir[middle], sum1 = 0, sum2 = 0, sum3 = 0;
        int j = 0;
        for (; j + 3 < middle; j += 4) {
            sum0 += (h[j] + h[TAPS - 1 - j])*fir[j];
            sum1 += (h[j + 1] + h[TAPS - 2 - j])*fir[j + 1];
            sum2 += (h[j + 2] + h[TAPS - 3 - j])*fir[j + 2];
            sum3 += (h[j + 3] + h[TAPS - 4 - j])*fir[j + 3];
        }
        for (; j < middle; ++j) sum1 += (h[j] + h[TAPS - 1 - j])*fir[j];
        const double output = (sum0 + sum1) + (sum2 + sum3);
        return std::isfinite(output) ? clamp(output, -.98, .98) : 0;
    }

public:
    const Settings& current() const { return current_; }
    const Settings& target() const { return target_; }
    double sampleRate() const { return sr_; }
    double motionSpeed() const { return motionSpeed_; }
    int band() const { return band_; }
    double blend() const { return blend_; }
    double gate() const { return gate_; }
    const std::array<double, 4>& gains() const { return gains_; }
    const std::array<double, 4>& oldGains() const { return oldGains_; }
    uint64_t boundsUpdates() const { return boundsUpdates_; }
    uint64_t frames() const { return frames_; }
    double playFrequency() const {return playHz_;}
    double windowPosition() const {return fadeTo_<0?current_.position:current_.position+(fadeTo_-current_.position)*positionMix_;}
    double windowLogZoom() const { return current_.logZoom; }
    double windowZoom() const { return std::exp2(current_.logZoom); }
};

}} // namespace fractal::live
