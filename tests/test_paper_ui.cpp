#include "../main/paper_ui.cpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <limits>
#include <set>
#include <string>
#include <vector>

using namespace paper_ui;
struct Surface : Canvas {
    std::vector<uint32_t> pixels = std::vector<uint32_t>(width * height, 0x123456);
    void fill_rect(int x, int y, int w, int h, uint32_t color) override {
        assert(w > 0 && h > 0 && x >= 0 && y >= 0 && x + w <= width && y + h <= height);
        assert(color == white || color == black || color == red || color == green || color == blue ||
               color == yellow);
        for (int row = y; row < y + h; ++row)
            std::fill(pixels.begin() + row * width + x, pixels.begin() + row * width + x + w, color);
    }
    uint32_t at(int x, int y) const { return pixels[y * width + x]; }
    void save(const std::filesystem::path &path) const {
        std::ofstream out(path, std::ios::binary);
        out << "P6\n400 600\n255\n";
        for (const auto pixel : pixels) {
            const char rgb[] = {static_cast<char>(pixel >> 16), static_cast<char>(pixel >> 8),
                                static_cast<char>(pixel)};
            out.write(rgb, 3);
        }
        assert(out.good());
    }
};
paper_snapshot_t connected() {
    paper_snapshot_t s = {};
    s.credentials = true;
    s.connections = 1;
    s.catch_mode = s.spin_mode = 1;
    s.connected_seconds = 32 * 60;
    s.session = {24, 8, 17};
    s.lifetime = {240, 80, 170};
    return s;
}
double white_ring(const Surface &c) {
    int filled = 0, total = 0;
    for (int y = -49; y < 49; ++y)
        for (int x = -49; x < 49; ++x) {
            const double d = (x + .5) * (x + .5) + (y + .5) * (y + .5);
            if (d >= 43 * 43 && d < 49 * 49) {
                assert(c.at(306 + x, 298 + y) == white || c.at(306 + x, 298 + y) == black);
                ++total;
                filled += c.at(306 + x, 298 + y) == white;
            }
        }
    return static_cast<double>(filled) / total;
}
int main(int argc, char **argv) {
    const auto output = argc > 1 ? std::filesystem::path(argv[1]) : std::filesystem::path();
    if (!output.empty())
        std::filesystem::create_directories(output);
    auto check = [&](const char *name, const paper_snapshot_t &s, const Options &o = Options{}) {
        Surface c;
        render(c, s, o);
        if (!output.empty())
            c.save(output / (std::string(name) + ".ppm"));
        return c;
    };
    auto s = connected();
    auto typical = check("connected", s, {false, 82});
    assert(std::abs(white_ring(typical) - .75) < .005);
    // The donut is hollow and exactly six pixels thick, including at 100%.
    assert(typical.at(306, 264) == green);
    s.session.fled = 0;
    auto caught = check("all-caught", s);
    assert(white_ring(caught) == 1);
    for (int y = 249; y < 255; ++y)
        assert(caught.at(306, y) == white);
    assert(caught.at(306, 255) == green);
    s.session = {0, 8, 17};
    assert(white_ring(check("all-fled", s)) == 0);
    s.session = {};
    assert(white_ring(check("empty", s)) == 0);
    s = connected();
    const uint32_t maximum = std::numeric_limits<uint32_t>::max();
    s.session = s.lifetime = {maximum, maximum, maximum};
    assert(std::abs(white_ring(check("large", s, {true, 100, true})) - .5) < .005);
    s = connected();
    s.catch_mode = 2;
    s.spin_mode = 0;
    check("mixed", s, {false, 12});
    s = connected();
    s.catch_waiting = 1;
    assert(std::string(status(s).title) == "Catch waiting");
    check("catch-wait", s, {false, 82});
    s.connections = 4;
    assert(std::string(status(s).detail) == "1 of 4 phones in catch cooldown");
    check("catch-wait-multi", s, {false, 82});
    s = connected();
    check("lifetime", s, {true, 82});
    for (int warning = 1; warning <= 3; ++warning) {
        s.warning = static_cast<uint8_t>(warning);
        check(("warning-" + std::to_string(warning)).c_str(), s, {false, 82});
        assert(status(s).color == red);
    }
    std::snprintf(s.notice, sizeof(s.notice), "Could not save; please retry");
    assert(std::string(status(s).title) == "Could not save");
    check("save-error", s, {false, 82});
    s = connected();
    s.connections = 0;
    check("ready", s, {false, 82});
    s.pairing = true;
    assert(std::string(status(s).title) == "Pairing…");
    check("pairing", s, {false, 82});
    s.pairing = false;
    std::snprintf(s.notice, sizeof(s.notice), "Connect in Pokemon GO first");
    check("connect-first", s, {false, 82});
    std::snprintf(s.notice, sizeof(s.notice), "Ready to pair again");
    assert(std::string(status(s).detail) == "Reconnect in Pokémon GO");
    check("ready-again", s, {false, 82});
    s.paused = true;
    s.warning = 1; // Stale warnings must not hide the pause state.
    assert(std::string(status(s).title) == "Paused");
    check("paused", s, {false, 82});
    std::snprintf(s.notice, sizeof(s.notice), "Update window open for 2 minutes");
    assert(std::string(status(s).detail).find("Bluetooth paused") != std::string::npos);
    check("ota-paused", s, {false, 82});
    s.paused = false;
    check("ota", s, {false, 82});
    s.credentials = false;
    assert(std::string(status(s).title) == "Setup needed");
    check("setup", s);
    assert(std::string(status(s, true).title) == "Could not start");
    check("error", s, {false, -1, false, true});
    // Exercise every mode, count width, battery width and view with bounds checks.
    for (uint32_t count :
         {0U, 9U, 99U, 999U, 9999U, 99999U, 999999U, 9999999U, 99999999U, 999999999U, maximum}) {
        s = connected();
        s.session = s.lifetime = {count, count, count};
        for (bool lifetime : {false, true})
            for (int battery : {-1, 0, 9, 82, 100})
                for (int mode = 0; mode <= 2; ++mode) {
                    s.catch_mode = s.spin_mode = static_cast<uint8_t>(mode);
                    Surface c;
                    render(c, s, {lifetime, battery, true});
                }
    }
    return 0;
}
