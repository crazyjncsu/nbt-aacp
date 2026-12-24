// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// m_dial.hpp - Sport HUD's "M View" for the 6WA's colour head-up display: the curved engine speed scale with its red zone,
// the shift lights above it and the gear, as filled polygons in nbt_cluster's areas 0x04 / 0x05.
// After Sport HUD by ryseek, https://github.com/dmorgan2010/sport-hud (docs/m-view.png, renderer/render.cpp mView()),
// PolyForm Noncommercial License 1.0.0 (NOTICE.md). Sport HUD sends video to an NBT Evo's display. This display takes
// filled polygons only: a picture sent to its 286 x 150 area 0x15 is accepted and not shown (Metsavend's F11, discussion
// 85). So the shapes are made for its own pixels, x 24..144 and y 0..120 there: whole numbers, edges level, upright or at
// 45 degrees, strokes of an even width.
// A whole picture is some 60 messages of 15 ms, so between two of them only what changed is drawn over it: a piece of the
// scale, a light, the gear (on a black box; black is nothing on a windscreen).
// Pure: no MOST, no files; test_m_gauge_host.cpp.
#ifndef M_DIAL_HPP
#define M_DIAL_HPP

#include <math.h>
#include <stddef.h>
#include "m_gauge.hpp"

namespace mdial {
using mgauge::Pt;
using mgauge::Polygon;
using mgauge::Scale;

// the colour HUD's palette (fkt 21B), Metsavend's F11, discussion 56: 24 colours shown on the car
const unsigned char kAmber = 0x02, kWhite = 0x04, kRed = 0x05, kBlack = 0x09, kGrey = 0x0D;
struct Shape { unsigned char colour; Polygon p; };
typedef std::vector<Shape> Shapes;
inline void add(Shapes& out, unsigned char colour, const Polygon& p) { Shape s; s.colour = colour; s.p = p; out.push_back(s); }
inline Pt pt(int x, int y) { const Pt p = { x, y }; return p; }
inline Polygon box(int x0, int y0, int x1, int y1) {
    Polygon p; p.push_back(pt(x0, y0)); p.push_back(pt(x1, y0)); p.push_back(pt(x1, y1)); p.push_back(pt(x0, y1));
    return p;
}

// The scale: a slope of 45 degrees, a bend of radius 28 and a flat part, 7 thick. It is cut into steps with whole corners,
// so a piece drawn over another covers it exactly.
const int kTop = 49, kSlope = 18, kBend = 4, kFlat = 78, kSteps = kSlope + kBend + kFlat, kBendEnd = 64;
inline Pt upper(int i) {
    static const int b[kBend][2] = { { -20, 8 }, { -16, 5 }, { -11, 2 }, { -5, 0 } };
    if (i < kSlope) return pt(kBendEnd - 20 - (kSlope - i), kTop + 8 + (kSlope - i));
    if (i < kSlope + kBend) return pt(kBendEnd + b[i - kSlope][0], kTop + b[i - kSlope][1]);
    return pt(kBendEnd + i - kSlope - kBend, kTop);
}
inline Pt lower(int i) {
    static const int b[kBend][2] = { { -15, 13 }, { -12, 10 }, { -8, 8 }, { -4, 7 } };
    if (i < kSlope) return pt(kBendEnd - 15 - (kSlope - i), kTop + 13 + (kSlope - i));
    if (i < kSlope + kBend) return pt(kBendEnd + b[i - kSlope][0], kTop + b[i - kSlope][1]);
    return pt(kBendEnd + i - kSlope - kBend, kTop + 7);
}
// a corner on the line between its neighbours is left out
inline void corner(Polygon& p, const Pt& n) {
    if (p.size() > 1) {
        const Pt &a = p[p.size() - 2], &b = p[p.size() - 1];
        if ((b.x - a.x) * (n.y - b.y) == (b.y - a.y) * (n.x - b.x) && (b.x - a.x) * (n.x - b.x) + (b.y - a.y) * (n.y - b.y) > 0) p.pop_back();
    }
    p.push_back(n);
}
inline Polygon piece(int from, int to) {
    Polygon p;
    for (int i = from; i <= to; ++i) corner(p, upper(i));
    for (int i = to; i >= from; --i) corner(p, lower(i));
    return p;
}
// how far along the scale a step is, by the middle of its thickness
inline double along(int step) {
    double d = 0;
    for (int i = 1; i <= step; ++i) {
        const Pt a = upper(i - 1), b = lower(i - 1), c = upper(i), e = lower(i);
        d += hypot((c.x + e.x - a.x - b.x) / 2.0, (c.y + e.y - a.y - b.y) / 2.0);
    }
    return d;
}
inline int step(int rpm, const Scale& s) {
    const int r = rpm < 0 ? 0 : rpm > s.maximum ? s.maximum : rpm;
    const double want = along(kSteps) * r / s.maximum;
    int i = 0;
    while (i < kSteps && along(i + 1) <= want) ++i;
    return i < kSteps && want - along(i) > along(i + 1) - want ? i + 1 : i;
}

// The shift lights: six amber ones over the last 500 rpm before the red line, then three red ones; an outline when off
const int kLights = 9, kAmberLights = 6, kLightTop = 38, kLightHeight = 7;
inline int lights(int rpm, const Scale& s) {
    if (rpm >= s.red) return kLights;
    const int over = rpm - (s.red - 500);
    return over < 0 ? 0 : over * kAmberLights / 500 + 1;
}
inline Polygon light(int i, int in) {
    const int x = 54 + 9 * i, w = i == kLights - 1 ? 9 : 7, y0 = kLightTop + in, y1 = kLightTop + kLightHeight - in;
    const int side = in ? 2 : 0;   // the slanted edges look as wide as the level ones
    Polygon p;
    p.push_back(pt(x + in + side, y1)); p.push_back(pt(x + kLightHeight - in + side, y0));
    p.push_back(pt(x + kLightHeight + w - in - side, y0)); p.push_back(pt(x + w + in - side, y1));
    return p;
}
inline unsigned char lightColour(int i) { return i < kAmberLights ? kAmber : kRed; }

// driving.gear: 1 N, 2 R, 3 P, 5..12 the gears 1..8 (Sport HUD, seen on a G30: 8 in fourth); 0: not known
inline char gearOf(int code) {
    return code >= 5 && code <= 12 ? (char)('1' + code - 5) : code == 1 ? 'N' : code == 2 ? 'R' : code == 3 ? 'P' : 0;
}

// Letters 12 x 10, strokes 3 wide and 2 high, in pieces without holes, none crossing itself; whole at every whole size
inline void outline(std::vector<Polygon>& out, const signed char* v, size_t n, bool mirrored = false) {
    Polygon p;
    for (size_t i = 0; i + 1 < n; i += 2) p.push_back(pt(mirrored ? 12 - v[i] : v[i], v[i + 1]));
    out.push_back(p);
}
#define M_OUT(...) do { static const signed char v[] = { __VA_ARGS__ }; outline(out, v, sizeof(v)); } while (0)
#define M_BOTH(...) do { static const signed char v[] = { __VA_ARGS__ }; outline(out, v, sizeof(v)); outline(out, v, sizeof(v), true); } while (0)
inline std::vector<Polygon> letter(char c) {
    std::vector<Polygon> out;
    switch (c) {
        case '0': M_BOTH(6,0, 0,0, 0,10, 6,10, 6,8, 3,8, 3,2, 6,2); break;
        case '1': M_OUT(1,3, 4,0, 8,0, 8,10, 5,10, 5,3); break;
        case '2': M_OUT(0,0, 12,0, 12,6, 3,6, 3,8, 12,8, 12,10, 0,10, 0,4, 9,4, 9,2, 0,2); break;
        case '3': M_OUT(0,0, 12,0, 12,10, 0,10, 0,8, 9,8, 9,6, 2,6, 2,4, 9,4, 9,2, 0,2); break;
        case '4': M_OUT(5,0, 7,0, 7,2, 3,6, 7,6, 7,8, 0,8, 0,5);
                  M_OUT(7,0, 10,0, 10,6, 12,6, 12,8, 10,8, 10,10, 7,10); break;
        case '5': M_OUT(0,0, 12,0, 12,2, 3,2, 3,4, 12,4, 12,10, 0,10, 0,8, 9,8, 9,6, 0,6); break;
        case '6': M_OUT(0,0, 12,0, 12,2, 3,2, 3,4, 6,4, 6,6, 3,6, 3,8, 6,8, 6,10, 0,10);
                  M_OUT(6,4, 12,4, 12,10, 6,10, 6,8, 9,8, 9,6, 6,6); break;
        case '7': M_OUT(0,0, 12,0, 12,3, 5,10, 1,10, 9,2, 0,2); break;
        case '8': M_BOTH(6,0, 0,0, 0,10, 6,10, 6,8, 3,8, 3,6, 6,6, 6,4, 3,4, 3,2, 6,2); break;
        case 'N': M_OUT(0,0, 3,0, 9,6, 9,0, 12,0, 12,10, 9,10, 3,4, 3,10, 0,10); break;
        case 'P': case 'R':
            M_OUT(0,0, 6,0, 6,2, 3,2, 3,5, 6,5, 6,7, 3,7, 3,10, 0,10);
            M_OUT(6,0, 12,0, 12,7, 6,7, 6,5, 9,5, 9,2, 6,2);
            if (c == 'R') M_OUT(5,7, 9,7, 12,10, 8,10);
            break;
        default: break;
    }
    return out;
}
#undef M_OUT
#undef M_BOTH
inline void write(Shapes& out, char c, int left, int top, int size, unsigned char colour) {
    const std::vector<Polygon> v = letter(c);
    for (size_t i = 0; i < v.size(); ++i) {
        Polygon p;
        for (size_t k = 0; k < v[i].size(); ++k) p.push_back(pt(left + v[i][k].x * size, top + v[i][k].y * size));
        add(out, colour, p);
    }
}

// what the picture shows
struct View {
    int step, lights; char gear;
    bool operator==(const View& o) const { return step == o.step && lights == o.lights && gear == o.gear; }
};
inline View viewOf(int rpm, int gearCode, const Scale& s) {
    const View v = { step(rpm, s), lights(rpm, s), gearOf(gearCode) };
    return v;
}

const int kGearLeft = 46, kGearTop = 77, kGearSize = 4;
// the scale without the engine speed: grey, red from the red line on
inline void unlit(Shapes& out, int from, int to, int red) {
    if (from < red) add(out, kGrey, piece(from, to < red ? to : red));
    if (to > red) add(out, kRed, piece(from > red ? from : red, to));
}

// the whole picture; shapes of one colour together, as a colour is a message too
inline Shapes whole(const View& v, const Scale& s) {
    Shapes out;
    unlit(out, v.step, kSteps, step(s.red, s));
    for (int i = kLights - 1; i >= 0; --i) add(out, lightColour(i), light(i, 0));
    for (int i = v.lights; i < kLights; ++i) add(out, kBlack, light(i, 1));
    if (v.step > 0) add(out, kWhite, piece(0, v.step));
    // a mark under every thousand, a number under every second one
    for (int n = 0; n <= s.maximum; n += 1000) {
        const int i = step(n, s);
        const Pt e = lower(i);
        if (i < kSlope) {
            Polygon p;
            p.push_back(pt(e.x + 2, e.y + 1)); p.push_back(pt(e.x + 3, e.y)); p.push_back(pt(e.x + 5, e.y + 2)); p.push_back(pt(e.x + 4, e.y + 3));
            if (n) add(out, kWhite, p);
        } else { const int x = i == kSteps ? e.x - 2 : e.x - 1; add(out, kWhite, box(x, kTop + 9, x + 2, kTop + 11)); }
        if (n % 2000 == 0 && n < 10000) {
            if (n == 0) write(out, '0', 26, kTop + 35, 1, kWhite);
            else write(out, (char)('0' + n / 1000), e.x - 6, kTop + 13, 1, kWhite);
        }
    }
    write(out, v.gear, kGearLeft, kGearTop, kGearSize, kWhite);
    return out;
}
// from one picture to the next, drawn over it
inline Shapes change(const View& a, const View& b, const Scale& s) {
    Shapes out;
    if (b.step > a.step) add(out, kWhite, piece(a.step, b.step));
    else if (b.step < a.step) unlit(out, b.step, a.step, step(s.red, s));
    for (int i = a.lights; i < b.lights; ++i) add(out, lightColour(i), light(i, 0));
    for (int i = b.lights; i < a.lights; ++i) add(out, kBlack, light(i, 1));
    if (a.gear != b.gear) {
        add(out, kBlack, box(kGearLeft - 1, kGearTop - 1, kGearLeft + 12 * kGearSize + 1, kGearTop + 10 * kGearSize + 1));
        write(out, b.gear, kGearLeft, kGearTop, kGearSize, kWhite);
    }
    return out;
}

}  // namespace mdial
#endif
