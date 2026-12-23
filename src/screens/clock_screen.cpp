#include "screens/clock_screen.h"

#include <Arduino.h>

#include "display/umlaut_font.h"

namespace {

constexpr int kTimeY = 66;
constexpr int kDateY = 126;
constexpr int kInfoY = 154;
constexpr time_t kWeatherMaxAge = 2 * 60 * 60;  // an older temperature is no longer "now"
constexpr const char* kWeekdays[] = {"Sonntag",    "Montag",  "Dienstag", "Mittwoch",
                                     "Donnerstag", "Freitag", "Samstag"};

bool showsWeather(const PageContext& c) {
  return c.timeValid && c.weather.valid && c.timestamp - c.weather.fetchedAt < kWeatherMaxAge;
}

}  // namespace

namespace clock_screen {

uint32_t revision(const PageContext& c) {
  // Every minute, date, daylight saving switch, WLAN state and new weather.
  const uint32_t minute =
      c.timeValid ? 1 + ((c.now.tm_year * 366 + c.now.tm_yday) * 24 + c.now.tm_hour) * 60 + c.now.tm_min : 0;
  return (minute * 2 + (c.wifiLost ? 1 : 0)) * 31 + c.weather.revision;
}

void draw(lgfx::LovyanGFX& gfx, const PageContext& c, bool fullRedraw) {
  const int centerX = gfx.width() / 2;
  char timeText[12] = "--:--";
  char dateText[40] = "Ich hole die Uhrzeit ...";
  char infoText[16] = "";
  if (c.timeValid) {
    snprintf(timeText, sizeof(timeText), "%02d:%02d", c.now.tm_hour, c.now.tm_min);
    snprintf(dateText, sizeof(dateText), "%s, %d.%d.%d", kWeekdays[c.now.tm_wday], c.now.tm_mday, c.now.tm_mon + 1,
             c.now.tm_year + 1900);
  }
  if (c.wifiLost) {
    strlcpy(infoText, "WLAN weg", sizeof(infoText));
  } else if (showsWeather(c)) {
    snprintf(infoText, sizeof(infoText), "%d °C", c.weather.temperature);
  }

  if (fullRedraw) gfx.fillScreen(TFT_BLACK);
  gfx.setTextDatum(textdatum_t::middle_center);
  gfx.setTextPadding(gfx.width());  // clears what a longer text left behind
  gfx.setFont(&fonts::Font8);
  gfx.setTextColor(TFT_WHITE, TFT_BLACK);
  gfx.drawString(timeText, centerX, kTimeY);
  gfx.setFont(&fonts::FreeSansBold12pt7b);
  gfx.setTextColor(TFT_CYAN, TFT_BLACK);
  gfx.drawString(dateText, centerX, kDateY);
  gfx.setFont(&text_fonts::kSmallBold);
  gfx.setTextColor(c.wifiLost ? TFT_ORANGE : TFT_LIGHTGREY, TFT_BLACK);
  gfx.drawString(infoText, centerX, kInfoY);
  gfx.setTextPadding(0);
}

void drawNight(lgfx::LovyanGFX& gfx, const PageContext& c, bool fullRedraw) {
  char text[12];
  snprintf(text, sizeof(text), "%02d:%02d", c.now.tm_hour, c.now.tm_min);
  if (fullRedraw) gfx.fillScreen(TFT_BLACK);
  gfx.setTextDatum(textdatum_t::middle_center);
  gfx.setFont(&fonts::Font8);
  gfx.setTextColor(TFT_ORANGE, TFT_BLACK);
  gfx.drawString(text, gfx.width() / 2, gfx.height() / 2);
}

}  // namespace clock_screen
