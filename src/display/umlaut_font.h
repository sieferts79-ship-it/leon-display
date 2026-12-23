#pragma once

#include <LovyanGFX.hpp>

// The built-in GFX fonts end at '~'. This wrapper adds the degree sign and German umlauts by
// drawing dots over the plain letter; other accents fall back to the plain letter.
class UmlautFont : public lgfx::IFont {
 public:
  explicit constexpr UmlautFont(const lgfx::GFXfont& base) : base_(base) {}

  void getDefaultMetric(lgfx::FontMetrics* metrics) const override;
  bool updateFontMetric(lgfx::FontMetrics* metrics, uint16_t code) const override;
  size_t drawChar(lgfx::LGFXBase* gfx, int32_t x, int32_t y, uint16_t code, const lgfx::TextStyle* style,
                  lgfx::FontMetrics* metrics, int32_t& filledX) const override;

 private:
  int capHeight() const;
  int dotSize() const;
  int degreeRadius() const;
  const lgfx::GFXglyph& glyph(char c) const { return base_.glyph[c - base_.first]; }

  const lgfx::GFXfont& base_;
};

namespace text_fonts {
extern const UmlautFont kSmall;      // 9 pt
extern const UmlautFont kSmallBold;  // 9 pt
extern const UmlautFont kLargeBold;  // 24 pt
}  // namespace text_fonts
