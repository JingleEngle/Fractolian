// Standalone benchmark and output dump for fractal::live::Voice. It drives
// the voices the way FractalXY::process does and needs no Rack SDK.
//
//   g++ -std=c++11 -O3 -march=nehalem -fno-fast-math -ffp-contract=off
//       -Isrc dev/voice_bench.cpp -o voice_bench      (one command line)
//   ./voice_bench            # nanoseconds per voice per sample, by scenario
//   ./voice_bench out.raw    # also write every output sample (float32)
//
// To check that a change keeps the sound, dump before and after and compare
// the two files. Environment: RATE (48000), VOICES (3), SECS (4),
// STEPSEC (.37, period of the stepped scenarios), SCEN (run one scenario).
// Engine options: OVERSAMPLE (2, or 1 for none) and GLIDE (0, or 1 to update
// moving controls every few samples and glide in between).
#include "FractalLive.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
using namespace fractal;
using namespace fractal::live;

struct Scenario {
    const char* name;
    PositionMode mode;
    bool lfoPos, lfoZoom, lfoXY, lfoPitch, polyWindow;
    int steps;   // 0 = none, 1 = stepped controls, 2 = stepped + cycling modes
    bool swap;   // periodically switch source banks (15 ms fade)
    bool notes;  // stepped pitch (sequenced melody)
};
static bool same(const live::Settings& a, const live::Settings& b) {
    return a.mode == b.mode && a.frequency == b.frequency && a.x == b.x && a.y == b.y && a.smoothing == b.smoothing
        && a.volume == b.volume && a.position == b.position && a.logZoom == b.logZoom && a.autoLevel == b.autoLevel
        && a.glideMs == b.glideMs && a.positionSlewMs == b.positionSlewMs && a.zoomSlewMs == b.zoomSlewMs;
}
int main(int argc, char** argv) {
    const char* dump = argc > 1 ? argv[1] : nullptr;
    const double sr = getenv("RATE") ? atof(getenv("RATE")) : 48000;
    const int voicesN = std::min(16, std::max(1, getenv("VOICES") ? atoi(getenv("VOICES")) : 3));
    live::Bank banks[2];
    const uint32_t seeds[2][4] = {{4372907, 9395679, 4, 15107226}, {197703, 50293, 87631, 310733}};
    const int algos[2][4] = {{6, 3, 8, 5}, {3, 4, 8, 9}};
    for (int b = 0; b < 2; ++b) {
        for (int i = 0; i < 4; ++i) banks[b].corners[i] = buildCorner(seeds[b][i], algos[b][i], b ? .68 : 1.0);
        banks[b].revision = b + 1;
        pack(banks[b]);
    }
    Scenario scenarios[] = {
        {"static", Bend, false, false, false, false, false, 0, false, false},
        {"melody, static timbre", Bend, false, false, false, false, false, 0, false, true},
        {"pitch LFO (vibrato)", Bend, false, false, false, true, false, 0, false, false},
        {"XY LFO", Bend, false, false, true, false, false, 0, false, false},
        {"position LFO (bend)", Bend, true, false, false, false, false, 0, false, false},
        {"position LFO (scan)", Scan, true, false, false, false, false, 0, false, false},
        {"zoom LFO", Bend, false, true, false, false, false, 0, false, false},
        {"X/Y/zoom/position LFOs", Bend, true, true, true, false, false, 0, false, true},
        {"all LFOs, poly window CV", Bend, true, true, true, true, true, 0, false, false},
        {"crossfade mode, pos LFO", Crossfade, true, false, false, false, false, 0, false, false},
        {"stepped controls", Bend, false, false, false, false, false, 1, false, true},
        {"stepped, all modes, swaps", Bend, false, false, false, false, false, 2, true, true},
        {"LFOs with bank swaps", Scan, true, true, true, true, false, 0, true, false},
    };
    FILE* out = dump ? std::fopen(dump, "wb") : nullptr;
    const int seconds = getenv("SECS") ? atoi(getenv("SECS")) : 4, frames = int(sr) * seconds;
    int scenIndex = -1;
    const int only = getenv("SCEN") ? atoi(getenv("SCEN")) : -1;
    for (auto& s : scenarios) {
        ++scenIndex;
        if (only >= 0 && scenIndex != only) continue;
        std::array<live::Voice, 16> voices;
        SharedFrame shared;
        for (int v = 0; v < voicesN; ++v) {
            voices[v].setSampleRate(sr);
            if (getenv("OVERSAMPLE")) voices[v].setOversampling(atoi(getenv("OVERSAMPLE")));
            if (getenv("GLIDE")) voices[v].setControlGlide(atoi(getenv("GLIDE")) != 0);
        }
        std::vector<float> buffer;
        buffer.reserve(size_t(frames) * voicesN);
        std::vector<live::Settings> plan(size_t(frames) * voicesN);
        Random rng(1234 + scenIndex);
        double stepVals[8] = {.44, .55, 0, .5, 1.096, 1, 0, 0};
        for (int f = 0; f < frames; ++f) {
            const double t = f / sr;
            if (s.steps && f % int(sr * (getenv("STEPSEC") ? atof(getenv("STEPSEC")) : .37)) == 0) {
                stepVals[0] = rng.unit(); stepVals[1] = rng.unit(); stepVals[2] = rng.unit() < .5 ? 0 : rng.unit();
                stepVals[3] = rng.unit(); stepVals[4] = rng.unit() < .3 ? 0 : 6 * rng.unit(); stepVals[5] = rng.unit() < .3 ? 0 : 1;
                stepVals[6] = s.steps == 2 ? int(rng.unit() * 3) : 1; stepVals[7] = rng.unit() < .5 ? 0 : 300 * rng.unit();
            }
            const int note = s.notes ? int(t / .125) : 0;
            for (int v = 0; v < voicesN; ++v) {
                live::Settings& st = plan[size_t(f) * voicesN + v];
                st.mode = s.steps ? PositionMode(int(stepVals[6])) : s.mode;
                const double ph = s.polyWindow ? v * .37 : 0;
                st.frequency = 130.81 * std::exp2(v * 7 / 12.0 + ((note * 7) % 12) / 12.0 + (s.lfoPitch ? .3 * std::sin(TAU * 5 * t) : 0));
                st.x = stepVals[0] + (s.lfoXY ? .3 * std::sin(TAU * .7 * t + v) : 0);
                st.y = stepVals[1] + (s.lfoXY ? .3 * std::sin(TAU * .5 * t + v) : 0);
                st.smoothing = stepVals[2];
                st.volume = std::pow(10., -18 / 20.);
                st.position = stepVals[3] + (s.lfoPos ? .3 * std::sin(TAU * .4 * t + ph) : 0);
                st.logZoom = stepVals[4] + (s.lfoZoom ? .8 * std::sin(TAU * .3 * t + ph) : 0);
                st.autoLevel = stepVals[5];
                st.glideMs = s.steps ? stepVals[7] / 10 : .2;
                st.positionSlewMs = s.steps ? stepVals[7] : 1846.67;
                st.zoomSlewMs = s.steps ? stepVals[7] / 3 : 0;
            }
        }
        std::vector<live::Settings> last(voicesN);
        int active = 0, previous = -1; double bankMix = 1;
        auto t0 = std::chrono::steady_clock::now();
        for (int f = 0; f < frames; ++f) {
            if (s.swap && f && f % int(sr * .29) == 0 && previous < 0) {
                previous = active; active ^= 1; bankMix = 0;
                banks[active].revision += 2; // a fresh publication of that slot
            }
            for (int v = 0; v < voicesN; ++v) {
                const live::Settings& st = plan[size_t(f) * voicesN + v];
                // The module only forwards targets when a control changed.
                if (f == 0) voices[v].initialize(st); else if (!same(st, last[v])) voices[v].setTargets(st);
                last[v] = st;
                const double y = voices[v].process(&banks[active], previous >= 0 ? &banks[previous] : nullptr, bankMix,
                                                   s.polyWindow ? nullptr : &shared);
                buffer.push_back(float(y));
            }
            if (previous >= 0) { bankMix = std::min(1., bankMix + 1. / (sr * .015)); if (bankMix >= 1) previous = -1; }
        }
        auto t1 = std::chrono::steady_clock::now();
        const double ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / (double(frames) * voicesN);
        std::printf("%-28s %7.1f ns/voice-sample\n", s.name, ns);
        if (out) std::fwrite(buffer.data(), sizeof(float), buffer.size(), out);
    }
    if (out) std::fclose(out);
}
