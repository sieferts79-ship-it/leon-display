#include "display/band.h"

#include <algorithm>

namespace {
constexpr int kHeight = 34;  // a fifth of the screen, 22 KB
LGFX_Sprite sprite;
}  // namespace

namespace band {

void render(lgfx::LovyanGFX& gfx, int top, int bottom, const std::function<void(Painter&)>& paint) {
  if (!sprite.getBuffer()) {
    sprite.setColorDepth(16);
    sprite.createSprite(gfx.width(), kHeight);
  }
  gfx.setClipRect(0, top, gfx.width(), bottom - top);
  if (sprite.getBuffer()) {
    for (int y = top; y < bottom; y += kHeight) {
      Painter painter(sprite, y, std::min(kHeight, bottom - y), y);
      paint(painter);
      sprite.pushSprite(&gfx, 0, y);
    }
  } else {  // out of memory: it flickers, but it works
    Painter painter(gfx, top, bottom - top, 0);
    paint(painter);
  }
  gfx.clearClipRect();
}

void release() {
  if (sprite.getBuffer()) sprite.deleteSprite();
}

}  // namespace band
