#pragma once
#include "paper_snapshot.h"

// A span-only surface keeps the device and host preview on the same pixel renderer.
namespace paper_ui {
constexpr int width = 400, height = 600;
constexpr uint32_t white = 0xFFFFFF, black = 0x000000, red = 0xBF0000;
constexpr uint32_t green = 0x438A1C, blue = 0x6440FF, yellow = 0xFFF338;
class Canvas {
  public:
    virtual ~Canvas() = default;
    virtual void fill_rect(int x, int y, int w, int h, uint32_t color) = 0;
};
struct Options {
    bool lifetime = false;
    int battery = -1;
    bool charging = false;
    bool startup_error = false;
};
struct Status {
    char title[40];
    char detail[80];
    uint32_t color;
};
Status status(const paper_snapshot_t &s, bool startup_error = false);
// Compare the content that the renderer displays, including formatted status text.
bool same_content(const paper_snapshot_t &a, const Options &oa, const paper_snapshot_t &b, const Options &ob);
void render(Canvas &canvas, const paper_snapshot_t &snapshot, const Options &options = {});
} // namespace paper_ui
