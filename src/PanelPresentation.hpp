#pragma once
// Host-independent geometry and formatting for the compact 24 HP native panel.
#include "FractalCore.hpp"
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>

namespace fractal { namespace panel {
constexpr double WIDTH_MM = 121.92;   // 24 HP
constexpr double HEIGHT_MM = 128.5;
constexpr int CONTROL_COUNT = 12;
// Left column: XY pad, the four seed rows, then Morph X and Y.
// Right column: source scope over output scope, then two rows of four
// controls with Level bottom right above the output.
constexpr double SPLIT = 48.77;
constexpr double ROW0 = 54.7;         // top of the first control row
constexpr double ROW_H = 30.9;
constexpr double SEED_H = ROW_H / 4;  // one of the A, B, C, D rows
constexpr double READOUT_H = 5.2;
// Panel controls, in readout order: X, Y, Zoom, Position, Roughness,
// Smoothing, Tune, Octave, Glide, Level, Position slew, Zoom slew.
// The two slews are small knobs inside the Zoom and Position cells.
inline bool hasCell(int control) { return control >= 0 && control < 10; }
inline bool hasSlew(int control) { return control == 2 || control == 3; }
inline int rowOf(int control) { return control < 2 || control >= 6 ? 1 : 0; }
inline double cellWidth(int control) { return control < 2 ? (SPLIT - 2) / 2 : (WIDTH_MM - 2 - SPLIT) / 4; }
inline double cellLeft(int control) {
    return control < 2 ? 2 + cellWidth(control) * control : SPLIT + cellWidth(control) * ((control - 2) % 4);
}
inline double cellTop(int control) { return ROW0 + ROW_H * rowOf(control); }
inline double cellX(int control) { return cellLeft(control) + cellWidth(control) * .5; }
// The big knob moves left in a cell that also holds a slew knob.
inline double controlX(int control) { return cellX(control) - (hasSlew(control) ? 2.1 : 0); }
inline double titleY(int control) { return cellTop(control) + 2.6; }
inline double mainY(int control) { return cellTop(control) + 9.3; }
inline double readoutY(int control) { return cellTop(control) + 17.1; }
inline double legendY(int control) { return cellTop(control) + 22.4; }
inline double modulationY(int control) { return cellTop(control) + 27.2; }
inline double readoutWidth(int control) { return std::min(24., cellWidth(control) - 1.6); }
// Attenuverter left and CV jack right of the cell centre.
inline double modDx(int control) { return std::min(7., cellWidth(control) * .5 - 3.5); }
inline double slewX(int control) { return cellX(control) + 6.2; }
inline double slewY(int control) { return mainY(control) - 1.2; }
// The SLEW label sits low, between this cell's big knob and the next cell's, where it has room at full size.
inline double slewLabelX(int control) { return cellX(control) + 6.8; }
inline double slewLabelY(int control) { return mainY(control) + 4; }
inline double seedY(int corner) { return ROW0 + SEED_H * (corner + .5) + .2; }
// Seed row, left to right: letter, new-seed button, trigger jack, seed (10 digits), algorithm.
constexpr double SEED_BUTTON_X = 8.0;
constexpr double SEED_BUTTON_W = 4.6;
constexpr double SEED_JACK_X = 15.6;
constexpr double SEED_BOX_X = 19.0;
constexpr double SEED_BOX_W = 14.0;   // 7 digits at full size
constexpr double ALGO_BOX_X = SEED_BOX_X + SEED_BOX_W + .4;  // room for "Mandel."
constexpr double ALGO_BOX_W = SPLIT - 1.2 - ALGO_BOX_X;
constexpr double PAD_W = SPLIT - 3.2;
constexpr double SCOPE_X = SPLIT + 1.4;
constexpr double SCOPE_W = WIDTH_MM - 2 - SCOPE_X;
constexpr double SCOPE_H = 21.3;      // each of the two stacked scopes
constexpr double SCOPE_GAP = 1.2;
constexpr double OUT_X = WIDTH_MM - 20.4;   // left edge of the output plate
inline int algorithmIndex(double value) {
    return static_cast<int>(std::llround(safe(value, 0, ALGORITHMS - 1)));
}
inline std::string fixed(double value, int places) {
    if (!std::isfinite(value)) value = 0;
    if (std::abs(value) < .5 * std::pow(10., -places)) value = 0;
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(places) << value;
    return out.str();
}
// Zoom, frequency, time, and level are supplied in physical units.
// Panel readouts are drawn at one fixed size (Jingle, 2.5.9: sizes must match, nothing shrinks to fit),
// so every string here is at most READOUT_CHARS characters; tooltips keep the full precision.
constexpr int READOUT_CHARS = 7;
inline std::string hertz(double hz) {
    if (hz < 100) return fixed(hz, 2) + "Hz";
    if (hz < 1000) return fixed(hz, 1) + "Hz";
    if (hz < 10000) return fixed(hz / 1000, 2) + "kHz";
    if (hz < 100000) return fixed(hz / 1000, 1) + "kHz";
    return fixed(hz / 1000, 0) + "kHz";
}
inline std::string millis(double ms) {
    if (ms < 10) return fixed(ms, 2) + "ms";
    if (ms < 100) return fixed(ms, 1) + "ms";
    if (ms < 1000) return fixed(ms, 0) + "ms";
    return fixed(ms / 1000, 2) + "s";
}
inline std::string readout(int control, double value) {
    switch (control) {
        case 0: case 1: case 3: case 4:
            return fixed(safe(value, 0, 1, .5), 5);
        case 2: return fixed(safe(value, 1, 64, 1), 3) + "x";
        case 5: return fixed(safe(value, 0, 1, .25) * 100, 1) + "%";
        case 6: return hertz(safe(value, .05, 1000000, 220));
        case 7: return fixed(std::round(safe(value, 0, 8, 4)), 0);
        case 8: return millis(safe(value, 0, 5000, 20));
        case 9: return fixed(safe(value, -60, -3, -18), 1) + "dB";
        case 10: return millis(safe(value, 0, 5000));
        case 11: return millis(safe(value, 0, 1000));
        default: return "";
    }
}
inline double defaultValue(int control) {
    const double values[] = {.5, .5, 1, .5, .68, .25, 261.63, 4, 20, -18, 80, 35};
    return control >= 0 && control < CONTROL_COUNT ? values[control] : 0;
}
}} // namespace fractal::panel
