#include "screens/weather_icon.h"

#include <math.h>

namespace {

enum class Sky : uint8_t { kClear, kPartlyCloudy, kCloudy, kFog, kRain, kSnow, kThunder };

struct Entry {
  uint8_t code;
  Sky sky;
  const char* text;
};

// All codes Open-Meteo uses
constexpr Entry kEntries[] = {
    {0, Sky::kClear, "Klar"},
    {1, Sky::kPartlyCloudy, "Heiter"},
    {2, Sky::kPartlyCloudy, "Wolkig"},
    {3, Sky::kCloudy, "Bedeckt"},
    {45, Sky::kFog, "Nebel"},
    {48, Sky::kFog, "Nebel mit Reif"},
    {51, Sky::kRain, "Nieselregen"},
    {53, Sky::kRain, "Nieselregen"},
    {55, Sky::kRain, "Nieselregen"},
    {56, Sky::kRain, "Eisregen"},
    {57, Sky::kRain, "Eisregen"},
    {61, Sky::kRain, "Leichter Regen"},
    {63, Sky::kRain, "Regen"},
    {65, Sky::kRain, "Starker Regen"},
    {66, Sky::kRain, "Eisregen"},
    {67, Sky::kRain, "Eisregen"},
    {71, Sky::kSnow, "Leichter Schnee"},
    {73, Sky::kSnow, "Schnee"},
    {75, Sky::kSnow, "Starker Schnee"},
    {77, Sky::kSnow, "Schneegriesel"},
    {80, Sky::kRain, "Schauer"},
    {81, Sky::kRain, "Schauer"},
    {82, Sky::kRain, "Starke Schauer"},
    {85, Sky::kSnow, "Schneeschauer"},
    {86, Sky::kSnow, "Schneeschauer"},
    {95, Sky::kThunder, "Gewitter"},
    {96, Sky::kThunder, "Gewitter, Hagel"},
    {99, Sky::kThunder, "Gewitter, Hagel"},
};

const Entry& lookup(uint8_t code) {
  for (const Entry& e : kEntries) {
    if (e.code == code) return e;
  }
  static constexpr Entry unknown = {0, Sky::kCloudy, "Unbekannt"};
  return unknown;
}

void drawSun(lgfx::LovyanGFX& gfx, float x, float y, float s) {
  const float radius = 0.24f * s;
  gfx.fillCircle(x, y, radius, TFT_YELLOW);
  for (int i = 0; i < 8; ++i) {
    const float a = i * PI / 4, dx = cosf(a), dy = sinf(a);
    const float in = radius + 0.07f * s, out = 0.5f * s, half = 0.05f * s;
    gfx.fillTriangle(lroundf(x + dx * in - dy * half), lroundf(y + dy * in + dx * half),
                     lroundf(x + dx * in + dy * half), lroundf(y + dy * in - dx * half), lroundf(x + dx * out),
                     lroundf(y + dy * out), TFT_YELLOW);
  }
}

void drawMoon(lgfx::LovyanGFX& gfx, float x, float y, float s) {
  gfx.fillCircle(x, y, 0.34f * s, TFT_YELLOW);
  gfx.fillCircle(x + 0.17f * s, y - 0.1f * s, 0.3f * s, TFT_BLACK);
}

void drawCloud(lgfx::LovyanGFX& gfx, float x, float y, float s, int color) {
  gfx.fillCircle(x - 0.26f * s, y + 0.06f * s, 0.16f * s, color);
  gfx.fillCircle(x - 0.04f * s, y - 0.08f * s, 0.24f * s, color);
  gfx.fillCircle(x + 0.25f * s, y + 0.03f * s, 0.19f * s, color);
  gfx.fillRect(x - 0.26f * s, y + 0.02f * s, 0.52f * s, 0.21f * s, color);
}

void drawDrops(lgfx::LovyanGFX& gfx, float x, float y, float s) {
  for (int i = -1; i <= 1; ++i) {
    const int top = x + i * 0.22f * s + 0.04f * s;
    const int dx = 0.09f * s, dy = 0.2f * s, width = max(2, static_cast<int>(0.05f * s));
    for (int w = 0; w < width; ++w) gfx.drawLine(top + w, y, top - dx + w, y + dy, TFT_SKYBLUE);
  }
}

void drawFlakes(lgfx::LovyanGFX& gfx, float x, float y, float s) {
  const int r = max(1, static_cast<int>(0.05f * s));
  for (int i = -1; i <= 1; ++i) gfx.fillCircle(x + i * 0.22f * s, y + (i ? 0.04f : 0.15f) * s, r, TFT_WHITE);
}

void drawBolt(lgfx::LovyanGFX& gfx, float x, float y, float s) {
  gfx.fillTriangle(x + 0.06f * s, y - 0.06f * s, x - 0.13f * s, y + 0.13f * s, x + 0.03f * s, y + 0.13f * s,
                   TFT_YELLOW);
  gfx.fillTriangle(x - 0.03f * s, y + 0.1f * s, x + 0.13f * s, y + 0.1f * s, x - 0.07f * s, y + 0.3f * s, TFT_YELLOW);
}

void drawFog(lgfx::LovyanGFX& gfx, float x, float y, float s) {
  const int height = max(2, static_cast<int>(0.09f * s));
  for (int i = 0; i < 4; ++i) {
    const float shift = (i % 2 ? 0.07f : -0.07f) * s;
    gfx.fillRoundRect(x - 0.38f * s + shift, y - 0.32f * s + i * 0.19f * s, 0.76f * s, height, height / 2,
                      TFT_LIGHTGREY);
  }
}

}  // namespace

namespace weather_icon {

void draw(lgfx::LovyanGFX& gfx, uint8_t code, bool daylight, int x, int y, int size) {
  const float s = size;
  const Sky sky = lookup(code).sky;
  switch (sky) {
    case Sky::kClear:
      daylight ? drawSun(gfx, x, y, s) : drawMoon(gfx, x, y, s);
      break;
    case Sky::kPartlyCloudy:
      daylight ? drawSun(gfx, x + 0.14f * s, y - 0.14f * s, 0.72f * s)
               : drawMoon(gfx, x + 0.16f * s, y - 0.18f * s, 0.75f * s);
      drawCloud(gfx, x - 0.06f * s, y + 0.16f * s, 0.85f * s, TFT_WHITE);
      break;
    case Sky::kCloudy:
      drawCloud(gfx, x + 0.12f * s, y - 0.1f * s, 0.8f * s, TFT_DARKGREY);
      drawCloud(gfx, x - 0.04f * s, y + 0.08f * s, 0.9f * s, TFT_LIGHTGREY);
      break;
    case Sky::kFog:
      drawFog(gfx, x, y, s);
      break;
    default:
      drawCloud(gfx, x, y - 0.12f * s, 0.95f * s, TFT_LIGHTGREY);
      if (sky == Sky::kRain) drawDrops(gfx, x, y + 0.17f * s, s);
      if (sky == Sky::kSnow) drawFlakes(gfx, x, y + 0.23f * s, s);
      if (sky == Sky::kThunder) drawBolt(gfx, x, y + 0.14f * s, s);
      break;
  }
}

bool isSnow(uint8_t code) { return lookup(code).sky == Sky::kSnow; }

const char* describe(uint8_t code, bool daylight) {
  return code == 0 && daylight ? "Sonnig" : lookup(code).text;
}

}  // namespace weather_icon
