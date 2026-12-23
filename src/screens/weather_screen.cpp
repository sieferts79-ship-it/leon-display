#include "screens/weather_screen.h"

#include <Arduino.h>

#include "display/umlaut_font.h"
#include "screens/weather_icon.h"

namespace {

constexpr time_t kOldAfter = 60 * 60;  // two missed updates

int dateKey(const struct tm& t) { return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; }

const weather::Day* findDay(const weather::Status& w, int date) {
  for (const weather::Day& day : w.days) {
    if (day.date == date) return &day;
  }
  return nullptr;
}

int tomorrow(struct tm t) {
  t.tm_mday += 1;
  t.tm_hour = 12;  // away from daylight saving switches
  t.tm_isdst = -1;
  mktime(&t);
  return dateKey(t);
}

void drawFetchTime(lgfx::LovyanGFX& gfx, const PageContext& c) {
  struct tm t;
  localtime_r(&c.weather.fetchedAt, &t);
  char text[32];
  if (dateKey(t) == dateKey(c.now)) {
    snprintf(text, sizeof(text), "Stand %02d:%02d", t.tm_hour, t.tm_min);
  } else {
    snprintf(text, sizeof(text), "Stand %d.%d. %02d:%02d", t.tm_mday, t.tm_mon + 1, t.tm_hour, t.tm_min);
  }
  gfx.setFont(&fonts::Font2);
  gfx.setTextDatum(textdatum_t::middle_right);
  gfx.setTextColor(c.timestamp - c.weather.fetchedAt > kOldAfter ? TFT_ORANGE : TFT_LIGHTGREY);
  gfx.drawString(text, gfx.width() - 6, 13);
}

void drawDay(lgfx::LovyanGFX& gfx, const char* title, const weather::Day* day, int x) {
  constexpr int kTextOffset = 58;
  gfx.setTextDatum(textdatum_t::middle_left);
  gfx.setFont(&text_fonts::kSmallBold);
  gfx.setTextColor(TFT_CYAN);
  gfx.drawString(title, x + kTextOffset, 112);
  gfx.setTextColor(TFT_WHITE);
  if (!day) {
    gfx.drawString("--", x + kTextOffset, 134);
    return;
  }
  weather_icon::draw(gfx, day->code, true, x + 30, 132, 46);
  char text[24];
  snprintf(text, sizeof(text), "%d° / %d°", day->high, day->low);
  gfx.drawString(text, x + kTextOffset, 134);
  if (day->rain >= 0) {
    snprintf(text, sizeof(text), "%s %d %%", weather_icon::isSnow(day->code) ? "Schnee" : "Regen", day->rain);
    gfx.setFont(&fonts::Font2);
    gfx.setTextColor(TFT_SKYBLUE);
    gfx.drawString(text, x + kTextOffset, 156);
  }
}

void drawMessage(lgfx::LovyanGFX& gfx, const PageContext& c) {
  gfx.setTextDatum(textdatum_t::middle_center);
  gfx.setFont(&text_fonts::kSmallBold);
  gfx.setTextColor(TFT_ORANGE);
  const bool problem = c.wifiLost || c.weather.failed;
  gfx.drawString(problem ? "Kein Wetter" : "Ich hole das Wetter ...", gfx.width() / 2, 76);
  if (!problem) return;
  gfx.setFont(&text_fonts::kSmall);
  gfx.setTextColor(TFT_LIGHTGREY);
  gfx.drawString(c.wifiLost ? "Das WLAN ist weg" : "Ich versuche es gleich noch mal", gfx.width() / 2, 104);
}

}  // namespace

namespace weather_screen {

uint32_t revision(const PageContext& c) {
  // New data, a new day, data getting old or a changed WLAN state while there is no data.
  const bool old = c.weather.valid && c.timestamp - c.weather.fetchedAt > kOldAfter;
  const uint32_t day = c.timeValid ? dateKey(c.now) : 0;
  return (day * 4 + (old ? 2 : 0) + (!c.weather.valid && c.wifiLost ? 1 : 0)) * 31 + c.weather.revision;
}

void draw(lgfx::LovyanGFX& gfx, const PageContext& c, bool) {
  gfx.fillScreen(TFT_BLACK);
  gfx.setFont(&text_fonts::kSmallBold);
  gfx.setTextDatum(textdatum_t::middle_left);
  gfx.setTextColor(TFT_CYAN);
  gfx.setClipRect(0, 0, 200, gfx.height());  // long place names must not reach the time
  gfx.drawString(c.weather.place, 8, 13);
  gfx.clearClipRect();
  if (!c.weather.valid || !c.timeValid) {
    drawMessage(gfx, c);
    return;
  }

  drawFetchTime(gfx, c);
  weather_icon::draw(gfx, c.weather.code, c.weather.daylight, 48, 61, 66);
  char text[12];
  snprintf(text, sizeof(text), "%d°", c.weather.temperature);
  gfx.setTextDatum(textdatum_t::middle_left);
  gfx.setFont(&text_fonts::kLargeBold);
  gfx.setTextColor(TFT_WHITE);
  const int x = 98;
  const int width = gfx.drawString(text, x, 64);
  gfx.setFont(&text_fonts::kSmall);
  gfx.drawString(weather_icon::describe(c.weather.code, c.weather.daylight), x + width + 12, 62);

  gfx.drawFastHLine(8, 98, gfx.width() - 16, TFT_DARKGREY);
  gfx.drawFastVLine(gfx.width() / 2, 106, 56, TFT_DARKGREY);
  drawDay(gfx, "Heute", findDay(c.weather, dateKey(c.now)), 0);
  drawDay(gfx, "Morgen", findDay(c.weather, tomorrow(c.now)), gfx.width() / 2);
}

}  // namespace weather_screen
