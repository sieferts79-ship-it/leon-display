#include "display/umlaut_font.h"

#include <algorithm>

namespace {

constexpr uint16_t kDegree = 0xB0;
constexpr uint16_t kSharpS = 0xDF;

bool hasDots(uint16_t code) {
  return code == 0xC4 || code == 0xD6 || code == 0xDC || code == 0xE4 || code == 0xF6 || code == 0xFC;
}

char plainLetter(uint16_t code) {
  static const char latin1[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo-ouuuuypy";  // 0xC0 to 0xFF
  if (code >= 0x20 && code < 0x7F) return static_cast<char>(code);
  if (code >= 0xC0 && code <= 0xFF) return latin1[code - 0xC0];
  return '?';
}

}  // namespace

int UmlautFont::capHeight() const { return glyph('H').height; }
int UmlautFont::dotSize() const { return std::max(2, capHeight() / 7); }
int UmlautFont::degreeRadius() const { return std::max(2, capHeight() / 6); }

void UmlautFont::getDefaultMetric(lgfx::FontMetrics* metrics) const {
  base_.getDefaultMetric(metrics);
  // Room for the dots over capital letters
  const int extra = std::max(0, capHeight() + 1 + dotSize() - metrics->baseline);
  metrics->baseline += extra;
  metrics->y_offset -= extra;
  metrics->height += extra;
}

bool UmlautFont::updateFontMetric(lgfx::FontMetrics* metrics, uint16_t code) const {
  if (code == kDegree) {
    metrics->x_offset = 1;
    metrics->width = 2 * degreeRadius() + 1;
    metrics->x_advance = metrics->width + 2;
    return true;
  }
  base_.updateFontMetric(metrics, plainLetter(code));
  if (code == kSharpS) {  // written as "ss"
    metrics->width += metrics->x_advance;
    metrics->x_advance *= 2;
  }
  return true;
}

size_t UmlautFont::drawChar(lgfx::LGFXBase* gfx, int32_t x, int32_t y, uint16_t code, const lgfx::TextStyle* style,
                            lgfx::FontMetrics* metrics, int32_t& filledX) const {
  if (code == kDegree) {
    const int r = degreeRadius();
    const int advance = 2 * r + 3;
    if (style->fore_rgb888 != style->back_rgb888) {
      const int left = std::max<int>(filledX, x);
      gfx->fillRect(left, y + metrics->y_offset, x + advance - left, metrics->height, style->back_rgb888);
      filledX = x + advance;
    }
    const int centerY = y - capHeight() + r;
    gfx->fillArc(x + 1 + r, centerY, r, r - capHeight() / 20, 0, 360, style->fore_rgb888);
    return advance;
  }
  const char letter = plainLetter(code);
  size_t advance = base_.drawChar(gfx, x, y, letter, style, metrics, filledX);
  if (code == kSharpS) advance += base_.drawChar(gfx, x + advance, y, letter, style, metrics, filledX);
  if (hasDots(code)) {
    const auto& g = glyph(letter);
    const int size = dotSize();
    const int gap = std::max(2, g.width / 4);
    const int left = x + g.xOffset + (g.width - 2 * size - gap) / 2;
    const int top = y + g.yOffset - 1 - size;
    gfx->fillRect(left, top, size, size, style->fore_rgb888);
    gfx->fillRect(left + size + gap, top, size, size, style->fore_rgb888);
  }
  return advance;
}

namespace text_fonts {
const UmlautFont kSmall(fonts::FreeSans9pt7b);
const UmlautFont kSmallBold(fonts::FreeSansBold9pt7b);
const UmlautFont kLargeBold(fonts::FreeSansBold24pt7b);
}  // namespace text_fonts
