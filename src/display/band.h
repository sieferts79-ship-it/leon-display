#pragma once

#include <LovyanGFX.hpp>
#include <functional>

// Drawing target for animated pages. Coordinates are those of the whole screen, whatever
// part of it is being drawn, and everything outside that part is skipped.
class Painter {
 public:
  Painter(lgfx::LovyanGFX& gfx, int top, int height, int offset)
      : gfx_(gfx), top_(top), bottom_(top + height), offset_(offset) {}

  bool visible(int y, int height) const { return y < bottom_ && y + height > top_; }
  void box(int x, int y, int w, int h, uint32_t rgb) {
    if (w > 0 && h > 0 && visible(y, h)) gfx_.fillRect(x, y - offset_, w, h, rgb);
  }
  void text(const char* text, int x, int y, const lgfx::IFont* font, textdatum_t datum, uint32_t rgb) {
    if (!visible(y - 14, 28)) return;
    gfx_.setFont(font);
    gfx_.setTextDatum(datum);
    gfx_.setTextColor(rgb);
    gfx_.drawString(text, x, y - offset_);
  }

 private:
  lgfx::LovyanGFX& gfx_;
  const int top_, bottom_, offset_;
};

// Draws without flicker: the picture is put together in memory, one horizontal band after
// the other, because there is no room for a whole screen.
namespace band {

// Draws the rows from top to bottom (exclusive). The painter is called once per band.
void render(lgfx::LovyanGFX& gfx, int top, int bottom, const std::function<void(Painter&)>& paint);
// Gives the memory back when no animated page is on screen.
void release();

}  // namespace band
