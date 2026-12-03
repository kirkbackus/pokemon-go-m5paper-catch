#include "paper_ui.h"
#include "ui_assets.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace paper_ui {
namespace {
using assets::Font;
using assets::Glyph;
struct Bounds {
    int left = 0, top = 0, right = 0, bottom = 0;
    int w() const { return right - left; }
    int h() const { return bottom - top; }
};
const Font &font(int size) { return assets::fonts[std::clamp(size, 14, 56) - 14]; }
uint16_t next_code(const char *&text) {
    uint8_t c = static_cast<uint8_t>(*text++);
    if (c < 0x80)
        return c;
    const unsigned extra = c < 0xE0 ? 1 : 2;
    uint16_t code = c & (extra == 1 ? 0x1F : 0x0F);
    for (unsigned i = 0; i < extra; ++i) {
        if ((static_cast<uint8_t>(*text) & 0xC0) != 0x80)
            return '?';
        code = (code << 6) | (static_cast<uint8_t>(*text++) & 0x3F);
    }
    return code;
}
const Glyph &glyph(const Font &f, uint16_t code) {
    for (unsigned i = 0; i < f.count; ++i)
        if (f.glyphs[i].code == code)
            return f.glyphs[i];
    return f.glyphs[0];
}
Bounds measure(const char *text, int size) {
    const Font &f = font(size);
    Bounds b;
    int pen = 0;
    bool any = false;
    while (*text) {
        const auto &g = glyph(f, next_code(text));
        if (g.w && g.h) {
            const int x = (pen + 32) / 64 + g.left;
            if (!any)
                b = {x, g.top, x + g.w, g.top + g.h};
            else {
                b.left = std::min(b.left, x);
                b.top = std::min(b.top, static_cast<int>(g.top));
                b.right = std::max(b.right, x + g.w);
                b.bottom = std::max(b.bottom, g.top + g.h);
            }
            any = true;
        }
        pen += g.advance;
    }
    return b;
}
int fit(const char *value, int size, int maximum, int minimum = 14) {
    while (size > minimum && measure(value, size).w() > maximum)
        --size;
    return size;
}
void bitmap(Canvas &c, const uint8_t *bits, int x, int y, int w, int h, uint32_t color) {
    const int stride = (w + 7) / 8;
    for (int row = 0; row < h; ++row) {
        int start = -1;
        for (int col = 0; col <= w; ++col) {
            const bool on = col < w && (bits[row * stride + col / 8] & (0x80 >> (col % 8)));
            if (on && start < 0)
                start = col;
            if (!on && start >= 0) {
                c.fill_rect(x + start, y + row, col - start, 1, color);
                start = -1;
            }
        }
    }
}
// Anchor the visible ink, including descenders, rather than the font's line box.
void text(Canvas &c, const char *value, int x, int cy, int size, uint32_t color = black, int anchor = 0) {
    const auto bounds = measure(value, size);
    const int origin = x - bounds.left - (anchor == 1 ? bounds.w() / 2 : anchor == 2 ? bounds.w() : 0);
    const int baseline = cy - static_cast<int>(std::floor((bounds.top + bounds.bottom) / 2.0));
    const Font &f = font(size);
    int pen = 0;
    while (*value) {
        const auto &g = glyph(f, next_code(value));
        if (g.w)
            bitmap(c, assets::font_bits + g.offset, origin + (pen + 32) / 64 + g.left, baseline + g.top, g.w,
                   g.h, color);
        pen += g.advance;
    }
}
void circle(Canvas &c, int cx, int cy, int r, uint32_t color) {
    for (int y = -r; y <= r; ++y) {
        const int dx = static_cast<int>(std::sqrt(r * r - y * y));
        c.fill_rect(cx - dx, cy + y, dx * 2 + 1, 1, color);
    }
}
void rounded(Canvas &c, int x, int y, int w, int h, uint32_t color, int r = 8) {
    c.fill_rect(x, y + r, w, h - r * 2, color);
    for (int row = 0; row < r; ++row) {
        const double dy = r - row - 0.5;
        const int inset = static_cast<int>(std::ceil(r - std::sqrt(r * r - dy * dy)));
        c.fill_rect(x + inset, y + row, w - inset * 2, 1, color);
        c.fill_rect(x + inset, y + h - 1 - row, w - inset * 2, 1, color);
    }
}
void battery_text(char (&value)[20], const Options &o) {
    if (o.battery < 0)
        std::snprintf(value, sizeof(value), "—%%");
    else
        std::snprintf(value, sizeof(value), "%d%%%s", std::min(100, o.battery), o.charging ? " +" : "");
}
void heading(Canvas &c, const Options &o) {
    c.fill_rect(0, 0, width, height, white);
    c.fill_rect(0, 0, width, 88, red);
    circle(c, 42, 46, 21, white);
    circle(c, 42, 46, 18, black);
    circle(c, 42, 46, 16, white);
    for (int y = -16; y < 0; ++y) {
        const int dx = static_cast<int>(std::sqrt(16 * 16 - y * y));
        c.fill_rect(42 - dx, 46 + y, dx * 2 + 1, 1, red);
    }
    c.fill_rect(25, 45, 35, 2, black);
    circle(c, 42, 46, 6, black);
    circle(c, 42, 46, 4, white);
    text(c, "Paper Catch", 70, 46, 27, white);
    char battery[20];
    battery_text(battery, o);
    text(c, battery, 376, 46, 18, white, 2);
    c.fill_rect(0, 88, width, 80, yellow);
    c.fill_rect(144, 0, 112, 12, yellow);
    c.fill_rect(0, 35, 12, 60, green);
    c.fill_rect(0, 116, 12, 60, blue);
}
void donut(Canvas &c, const paper_counts_t &n) {
    const uint64_t attempts = static_cast<uint64_t>(n.caught) + n.fled;
    const double fraction = attempts ? static_cast<double>(n.caught) / attempts : 0;
    constexpr double tau = 6.2831853071795864769;
    // Pixel-center sampling gives a six-pixel ring, starting at twelve o'clock.
    for (int y = -49; y < 49; ++y) {
        int start = -50;
        uint32_t previous = black;
        for (int x = -49; x <= 49; ++x) {
            const double dx = x + 0.5, dy = y + 0.5, radius2 = dx * dx + dy * dy;
            const bool on = x < 49 && radius2 >= 43 * 43 && radius2 < 49 * 49;
            double angle = std::atan2(dx, -dy);
            if (angle < 0)
                angle += tau;
            const uint32_t color = on && attempts && angle < fraction * tau ? white : black;
            if (start != -50 && (!on || color != previous)) {
                c.fill_rect(306 + start, 298 + y, x - start, 1, previous);
                start = -50;
            }
            if (on && start == -50) {
                start = x;
                previous = color;
            }
        }
    }
    char rate[12];
    const unsigned percent = attempts ? static_cast<unsigned>(100ULL * n.caught / attempts) : 0;
    if (attempts)
        std::snprintf(rate, sizeof(rate), "%u%%", percent);
    else
        std::snprintf(rate, sizeof(rate), "—");
    text(c, rate, 306, 298, fit(rate, percent == 100 ? 32 : 36, 82, 28), white, 1);
}
void metric(Canvas &c, uint32_t value, int center, const uint8_t *icon, uint32_t color) {
    char number[16];
    std::snprintf(number, sizeof(number), "%lu", static_cast<unsigned long>(value));
    const int size = fit(number, 32, 108, 19);
    const int start = center - (32 + 12 + measure(number, size).w()) / 2;
    bitmap(c, icon, start, 380, 32, 32, color);
    text(c, number, start + 44, 396, size, color);
}
const char *mode(const paper_snapshot_t &s, uint8_t value) {
    return !s.connections ? "—" : value == 1 ? "ON" : value == 0 ? "OFF" : "MIXED";
}
const char *catch_label(const paper_snapshot_t &s) {
    return s.connections && s.catch_waiting ? "WAIT" : mode(s, s.catch_mode);
}
void control(Canvas &c, int x, uint32_t color, const uint8_t *icon, const char *value) {
    rounded(c, x, 424, 170, 64, color);
    const int start = x + (170 - 24 - 8 - measure(value, 24).w()) / 2;
    bitmap(c, icon, start, 444, 24, 24, white);
    text(c, value, start + 32, 456, 24, white);
}
void footer(Canvas &c, const paper_snapshot_t &s, const Options &o) {
    rounded(c, 24, 500, 352, 84, yellow);
    const char *press = o.lifetime ? "Press: show this session" : "Press: show lifetime totals";
    const char *hold = s.paused ? "Hold 2s: resume Bluetooth" : "Hold 2s: pause Bluetooth";
    const int h1 = measure(press, 20).h(), h2 = measure(hold, 18).h();
    const int top = 500 + (84 - h1 - 12 - h2) / 2;
    text(c, press, 200, top + h1 / 2, 20, black, 1);
    text(c, hold, 200, top + h1 + 12 + h2 / 2, 18, black, 1);
}
} // namespace

Status status(const paper_snapshot_t &s, bool startup_error) {
    Status result = {};
    auto set = [&](const char *title, const char *detail, uint32_t color) {
        std::snprintf(result.title, sizeof(result.title), "%s", title);
        std::snprintf(result.detail, sizeof(result.detail), "%s", detail);
        result.color = color;
    };
    if (startup_error)
        set("Could not start", "Restart, then check USB logs", red);
    else if (!s.credentials)
        set("Setup needed", "Add GO Plus credentials over USB", red);
    else if (std::strcmp(s.notice, "Update window open for 2 minutes") == 0)
        set("Update window open", s.paused ? "Open for 2 minutes · Bluetooth paused" : "Open for 2 minutes",
            blue);
    else if (s.paused && !s.connections)
        set("Paused", "Disconnected · catch and spin paused", black);
    else if (std::strcmp(s.notice, "Could not save; please retry") == 0)
        set("Could not save", "Please try the button again", red);
    else if (s.connections && s.warning == 1)
        set("Bag full", "Connected · make room for items", red);
    else if (s.connections && s.warning == 2)
        set("Pokémon storage full", "Connected · transfer Pokémon to make room", red);
    else if (s.connections && s.catch_waiting) {
        set("Catch waiting", "Catching will retry automatically", black);
        if (s.connections > 1)
            std::snprintf(result.detail, sizeof(result.detail), "%u of %u phones in catch cooldown",
                          s.catch_waiting, s.connections);
    } else if (s.connections && s.warning == 3)
        set("Check balls / range", "No Poké Balls, or stop out of range", red);
    else if (s.connections) {
        set("Connected", "", green);
        std::snprintf(result.detail, sizeof(result.detail), "%u phone%s · longest link %lu min",
                      s.connections, s.connections == 1 ? "" : "s",
                      static_cast<unsigned long>(s.connected_seconds / 60));
    } else if (s.pairing)
        set("Pairing…", "Complete pairing in Pokémon GO", blue);
    else if (std::strcmp(s.notice, "Connect in Pokemon GO first") == 0)
        set("Ready to pair", "Connect in Pokémon GO first", blue);
    else if (std::strcmp(s.notice, "Ready to pair again") == 0)
        set("Ready to pair", "Reconnect in Pokémon GO", blue);
    else
        set("Ready to pair", "Pokémon GO · Settings > Accessory Devices", blue);
    return result;
}
bool same_content(const paper_snapshot_t &a, const Options &oa, const paper_snapshot_t &b,
                  const Options &ob) {
    char battery_a[20], battery_b[20];
    battery_text(battery_a, oa);
    battery_text(battery_b, ob);
    if (std::strcmp(battery_a, battery_b) || oa.startup_error != ob.startup_error)
        return false;
    if (oa.startup_error)
        return true;
    const Status sa = status(a), sb = status(b);
    if (sa.color != sb.color || std::strcmp(sa.title, sb.title) || std::strcmp(sa.detail, sb.detail) ||
        a.credentials != b.credentials)
        return false;
    if (!a.credentials)
        return true;
    if (oa.lifetime != ob.lifetime || a.paused != b.paused)
        return false;
    const auto &ca = oa.lifetime ? a.lifetime : a.session;
    const auto &cb = ob.lifetime ? b.lifetime : b.session;
    return ca.caught == cb.caught && ca.fled == cb.fled && ca.spins == cb.spins &&
           std::strcmp(catch_label(a), catch_label(b)) == 0 &&
           std::strcmp(mode(a, a.spin_mode), mode(b, b.spin_mode)) == 0;
}
void render(Canvas &c, const paper_snapshot_t &s, const Options &o) {
    heading(c, o);
    const Status strip = status(s, o.startup_error);
    circle(c, 29, 111, 5, strip.color);
    text(c, strip.title, 44, 111, fit(strip.title, 26, 332));
    text(c, strip.detail, 24, 146, fit(strip.detail, 18, 352));
    if (o.startup_error) {
        text(c, "Restart Paper Catch.", 24, 222, 28);
        text(c, "If it happens again, connect USB", 24, 277, 18);
        text(c, "and check the device logs.", 24, 307, 18);
        return;
    }
    if (!s.credentials) {
        text(c, "Set up Paper Catch", 24, 219, 28);
        text(c, "1. Connect to your computer by USB.", 24, 269, 18);
        text(c, "2. Import GO Plus credentials.", 24, 309, 18);
        text(c, "3. Restart the device.", 24, 349, 18);
        text(c, "Catching and spinning will be", 24, 429, 20);
        text(c, "available after setup.", 24, 459, 20);
        return;
    }
    text(c, o.lifetime ? "Lifetime totals" : "This session", 24, o.lifetime ? 190 : 200, 26);
    if (o.lifetime)
        text(c, "All remembered phones", 24, 217, 18);
    const auto &n = o.lifetime ? s.lifetime : s.session;
    rounded(c, 24, 232, 352, 132, green);
    bitmap(c, assets::ball_40, 48, 278, 40, 40, white);
    char number[16];
    std::snprintf(number, sizeof(number), "%lu", static_cast<unsigned long>(n.caught));
    text(c, number, 104, 298, fit(number, 56, 136, 24), white);
    donut(c, n);
    metric(c, n.fled, 112, assets::fled_32, red);
    metric(c, n.spins, 288, assets::stop_32, blue);
    c.fill_rect(200, 380, 1, 32, black);
    control(c, 24, green, assets::ball_24, catch_label(s));
    control(c, 206, blue, assets::stop_24, mode(s, s.spin_mode));
    footer(c, s, o);
}
} // namespace paper_ui
