#include "screens/clock_screen.h"

#include <Arduino.h>

#include "display/umlaut_font.h"

namespace {

constexpr int kTimersY = 14;
constexpr int kTimeY = 66;
constexpr int kDateY = 126;
constexpr int kInfoY = 154;
constexpr time_t kWeatherMaxAge = 2 * 60 * 60;  // an older temperature is no longer "now"
constexpr const char* kWeekdays[] = {"Sonntag",    "Montag",  "Dienstag", "Mittwoch",
                                     "Donnerstag", "Freitag", "Samstag"};

bool showsWeather(const PageContext& c) {
  return c.timeValid && c.weather.valid && c.timestamp - c.weather.fetchedAt < kWeatherMaxAge;
}

uint32_t baseRevision(const PageContext& c) {
  // Every minute, date, daylight saving switch, WLAN state and new weather.
  const uint32_t minute =
      c.timeValid ? 1 + ((c.now.tm_year * 366 + c.now.tm_yday) * 24 + c.now.tm_hour) * 60 + c.now.tm_min : 0;
  return (minute * 2 + (c.wifiLost ? 1 : 0)) * 31 + c.weather.revision;
}

bool counts(timers::State state) { return state == timers::State::kRunning || state == timers::State::kPaused; }

// Stopwatch and countdown while they run in the background
void drawTimers(lgfx::LovyanGFX& gfx, const PageContext& c, int y, uint32_t countdownColor, uint32_t stopwatchColor) {
  const int width = gfx.width();
  const bool countdown = counts(c.timers.countdown), stopwatch = counts(c.timers.stopwatch);
  char left[24] = "", passed[24] = "", time[16];
  if (countdown) {
    timers::format(time, sizeof(time), timers::secondsLeft(c.timers.countdownMs), false);
    snprintf(left, sizeof(left), "Timer %s", time);
  }
  if (stopwatch) {
    timers::format(time, sizeof(time), c.timers.stopwatchMs / 1000, true);
    snprintf(passed, sizeof(passed), "Stoppuhr %s", time);
  }
  gfx.setTextDatum(textdatum_t::middle_center);
  gfx.setFont(&text_fonts::kSmallBold);
  if (countdown && stopwatch) {
    gfx.setTextPadding(width / 2);
    gfx.setTextColor(countdownColor, 0x000000U);
    gfx.drawString(left, width / 4, y);
    gfx.setTextColor(stopwatchColor, 0x000000U);
    gfx.drawString(passed, width * 3 / 4, y);
  } else {
    gfx.setTextPadding(width);
    gfx.setTextColor(countdown ? countdownColor : stopwatchColor, 0x000000U);
    gfx.drawString(countdown ? left : passed, width / 2, y);
  }
  gfx.setTextPadding(0);
}

// The large digits are only drawn again when they change, not with every second of a timer.
bool baseChanged(const PageContext& c, uint32_t& last, bool fullRedraw) {
  const uint32_t revision = baseRevision(c);
  const bool changed = fullRedraw || revision != last;
  last = revision;
  return changed;
}

}  // namespace

namespace clock_screen {

uint32_t revision(const PageContext& c) {
  const uint32_t countdown = counts(c.timers.countdown) ? 1 + timers::secondsLeft(c.timers.countdownMs) : 0;
  const uint32_t stopwatch = counts(c.timers.stopwatch) ? 1 + c.timers.stopwatchMs / 1000 : 0;
  return (baseRevision(c) * 31 + countdown) * 31 + stopwatch;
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

  static uint32_t last = 0;
  const bool base = baseChanged(c, last, fullRedraw);
  if (fullRedraw) gfx.fillScreen(TFT_BLACK);
  drawTimers(gfx, c, kTimersY, 0xff9100U, 0x3ccf6eU);
  if (!base) return;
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
  static uint32_t last = 0;
  const bool base = baseChanged(c, last, fullRedraw);
  if (fullRedraw) gfx.fillScreen(TFT_BLACK);
  drawTimers(gfx, c, 150, 0xffa500U, 0xffa500U);
  if (!base) return;
  gfx.setTextDatum(textdatum_t::middle_center);
  gfx.setFont(&fonts::Font8);
  gfx.setTextColor(TFT_ORANGE, TFT_BLACK);
  gfx.drawString(text, gfx.width() / 2, gfx.height() / 2);
}

}  // namespace clock_screen
