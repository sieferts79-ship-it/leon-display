#include "screens/clock_screen.h"

#include <Arduino.h>

namespace {
constexpr int kTimeY = 66;
constexpr int kDateY = 128;
constexpr int kHintY = 158;
// Numeric dates, because the built-in fonts have no umlauts (Maerz).
constexpr const char* kWeekdays[] = {"Sonntag",    "Montag",  "Dienstag", "Mittwoch",
                                     "Donnerstag", "Freitag", "Samstag"};
}  // namespace

namespace clock_screen {

void draw(lgfx::LovyanGFX& gfx, const struct tm* now, bool wifiLost, bool fullRedraw) {
  const int centerX = gfx.width() / 2;
  char timeText[12] = "--:--";
  char dateText[40] = "Ich hole die Uhrzeit ...";
  if (now) {
    snprintf(timeText, sizeof(timeText), "%02d:%02d", now->tm_hour, now->tm_min);
    snprintf(dateText, sizeof(dateText), "%s, %d.%d.%d", kWeekdays[now->tm_wday], now->tm_mday, now->tm_mon + 1,
             now->tm_year + 1900);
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
  gfx.setFont(&fonts::Font2);
  gfx.setTextColor(TFT_ORANGE, TFT_BLACK);
  gfx.drawString(wifiLost ? "WLAN weg" : "", centerX, kHintY);
  gfx.setTextPadding(0);
}

}  // namespace clock_screen
