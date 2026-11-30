// Original Sheets47 code, MIT license.
#pragma once
#include "app/application.hpp"
#include <array>
#include <cstdint>
#include <string_view>

namespace sheets47 {
// One-bit frame matching the DMCP5 LCD: rows of 50 bytes, MSB is the leftmost pixel.
inline constexpr int ScreenWidth = 400, ScreenHeight = 240, ScreenStride = ScreenWidth / 8;

class DisplayPort {
public:
    virtual ~DisplayPort() = default;
    virtual void row(unsigned y, const uint8_t* pixels) = 0;
    virtual void refresh(unsigned first, unsigned count) = 0;
};

class Canvas {
public:
    std::array<uint8_t, ScreenStride * ScreenHeight> pixels{};
    void clear() { pixels.fill(0); }
    void pixel(int x, int y, bool black = true);
    void rect(int x, int y, int w, int h, bool black = true);
    void outline(int x, int y, int w, int h, int weight = 1);
    // 5x7 glyphs scaled by sx/sy; characters that would cross max_width are dropped.
    void text(int x, int y, std::string_view text, int sx = 1, int sy = 2, bool inverted = false,
              int max_width = ScreenWidth);
};

class Renderer {
public:
    Canvas canvas;
    // Allocates only inside Workbook::display, which shows #MEM! on failure,
    // so a redraw does not throw when memory is full.
    void draw(const Application&);
    // Sends only rows that changed since the last call (all rows when forced).
    unsigned present(DisplayPort&, bool force = false);
    void invalidate() { valid_ = false; }

private:
    std::array<uint8_t, ScreenStride * ScreenHeight> previous_{};
    bool valid_ = false;
    void worksheet(const Application&);
    void overlay(const Application&);
};
}  // namespace sheets47
