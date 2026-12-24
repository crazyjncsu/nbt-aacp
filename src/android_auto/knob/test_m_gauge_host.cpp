// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Host test of m_gauge.hpp: the car's values, when the gauge may show, and that its picture stays in the HUD's window.
//   g++ -std=gnu++0x -Wall -Wextra -Isrc/android_auto/knob src/android_auto/knob/test_m_gauge_host.cpp -o /tmp/tmg && /tmp/tmg
#include "m_gauge.hpp"
using namespace mgauge;

static int g_n, g_bad;
static void check(const char* what, bool ok) { ++g_n; if (!ok) { ++g_bad; printf("FAIL %s\n", what); } }
static bool scale(const char* text, int maximum, int red) { const Scale s = scaleOf(text); return s.maximum == maximum && s.red == red; }
static bool shows(int rpm, int gear, int pdc, int bmw, long long age) {
    Car c; c.rpm = rpm; c.gear = gear; c.pdc = pdc; c.bmwGuides = bmw; c.rpmAt = 100000;
    return mayShow(c, 100000 + age);
}
static bool inside(const Picture& p) {
    for (size_t i = 0; i < p.shapes.size(); ++i)
        for (size_t k = 0; k < p.shapes[i].size(); ++k) {
            const Pt& q = p.shapes[i][k];
            if (q.x < kMinX || q.x > kMaxX || q.y < kMinY || q.y > kMaxY) return false;
        }
    return true;
}

int main() {
    check("a value", cdsNumber("{\"RPMSpeed\":812}", "RPMSpeed") == 812);
    check("a value with spaces and a line end", cdsNumber(" { \"gear\" : 3 } \n", "gear") == 3);
    check("zero", cdsNumber("{\"guidanceStatus\":0}", "guidanceStatus") == 0);
    check("an error is no value", cdsNumber("{\"error\":400}", "RPMSpeed") == -1);
    check("nothing, half a value, more after it, too long, negative",
          cdsNumber("", "gear") == -1 && cdsNumber("{\"gear\":", "gear") == -1 && cdsNumber("{\"gear\":3", "gear") == -1 &&
          cdsNumber("{\"gear\":3}x", "gear") == -1 && cdsNumber("{\"gear\":12345678}", "gear") == -1 &&
          cdsNumber("{\"gear\":-3}", "gear") == -1);

    check("the scale's defaults", scale("", 6000, 5000) && scale("\n", 6000, 5000));
    check("a scale", scale("7000 6500\n", 7000, 6500));
    check("a scale not taken", scale("7000", 6000, 5000) && scale("5000 6000", 6000, 5000) && scale("7000 6500 1", 6000, 5000) &&
                               scale("99999 5000", 6000, 5000) && scale("fast", 6000, 5000));

    check("in Park with the engine running", shows(800, 3, 2, 0, 0) && shows(800, 3, 2, 0, kRpmMaxAgeMs));
    check("not with an old engine speed, nor one from after now", !shows(800, 3, 2, 0, kRpmMaxAgeMs + 1) && !shows(800, 3, 2, 0, -1));
    check("not with the engine off or its speed unknown", !shows(0, 3, 2, 0, 0) && !shows(-1, 3, 2, 0, 0) && !shows(16001, 3, 2, 0, 0));
    bool other = false;
    for (int gear = -1; gear < 20; ++gear) other = other || (gear != 3 && shows(800, gear, 2, 0, 0));
    check("in no other gear, nor an unknown one", !other);
    check("not with the parking display on or unknown", !shows(800, 3, 1, 0, 0) && !shows(800, 3, -1, 0, 0));
    check("not while BMW's navigation guides or that is unknown", !shows(800, 3, 2, 1, 0) && !shows(800, 3, 2, -1, 0));

    bool in = true, text = true;
    const Scale scales[] = { { 6000, 5000 }, { 3000, 1500 }, { 12000, 12000 }, { 7000, 7000 }, { 8000, 1500 } };
    for (size_t s = 0; s < sizeof(scales) / sizeof(scales[0]); ++s)
        for (int rpm = 1; rpm <= 16000; ++rpm) {
            const Picture p = compose(rpm, scales[s]);
            in = in && inside(p);
            text = text && p.top.size() < 22 && p.number.size() < 5 && p.unit.size() < 5;
        }
    check("every speed and scale inside the HUD's window", in);
    check("the texts fit their areas", text);

    Picture p = compose(3000, scaleOf(""));
    const Pt band[] = { { 36, 59 }, { 36, 53 }, { 60, 47 }, { 60, 59 } };
    check("half way: Sport HUD's band", p.shapes.size() == 3 && p.shapes[0] == Polygon(band, band + 4));
    check("the red line's mark", p.shapes[1][0].x == 76 && p.shapes[1][2].y == 62);
    check("the texts", p.top == "3000 / 6000 RPM" && p.number == "P" && p.unit == "GEAR");
    check("below the red line, at it", compose(4999, scaleOf("")).top == "4999 / 6000 RPM" && compose(5000, scaleOf("")).top == "5000 / 6000 SHIFT");
    check("past the full scale: the band full, the digits true", compose(9000, scaleOf("")).shapes == compose(6000, scaleOf("")).shapes &&
                                                                compose(9000, scaleOf("")).top == "9000 / 6000 SHIFT");
    check("hardly turning: no band", compose(50, scaleOf("")).shapes.size() == 2);
    const Pt corner = { 33, 29 }, other2 = { 87, 73 }, middle = { 60, 51 };
    const Pt c1 = onColourHud(corner), c2 = onColourHud(other2), c3 = onColourHud(middle);
    check("the colour HUD's place", c1.x == 43 && c1.y == 37 && c2.x == 129 && c2.y == 107 && c3.x == 86 && c3.y == 72);
    check("which shape is the mark", p.shapes[p.mark][0].x == 76 && compose(50, scaleOf("")).mark == 0);
    printf("%d checks, %d failed\n", g_n, g_bad);
    return g_bad ? 1 : 0;
}
