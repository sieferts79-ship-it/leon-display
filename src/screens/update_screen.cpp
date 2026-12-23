#include "screens/update_screen.h"

#include <Arduino.h>

#include "changelog_short.h"

namespace {
constexpr int kBarX = 30;
constexpr int kBarY = 92;
constexpr int kBarHeight = 22;
}  // namespace

namespace update_screen {

void drawProgress(BoardDisplay& lcd, const ota::Status& status, bool fullRedraw) {
  const int centerX = lcd.width() / 2;
  const int barWidth = lcd.width() - 2 * kBarX;
  if (fullRedraw) {
    lcd.fillScreen(TFT_BLACK);
    lcd.setTextDatum(textdatum_t::middle_center);
    lcd.setFont(&fonts::FreeSansBold12pt7b);
    lcd.setTextColor(TFT_ORANGE);
    lcd.drawString("Update wird installiert", centerX, 32);
    lcd.setFont(&fonts::FreeSans9pt7b);
    lcd.setTextColor(TFT_LIGHTGREY);
    lcd.drawString(status.version, centerX, 64);
    lcd.setTextColor(TFT_WHITE);
    lcd.drawString("Bitte nicht ausstecken", centerX, 142);
    lcd.drawRect(kBarX - 2, kBarY - 2, barWidth + 4, kBarHeight + 4, TFT_WHITE);
  }
  const int percent = status.phase == ota::Phase::kRestarting ? 100 : status.percent;
  lcd.fillRect(kBarX, kBarY, barWidth * percent / 100, kBarHeight, TFT_GREEN);
}

void drawWhatsNew(BoardDisplay& lcd) {
  const int centerX = lcd.width() / 2;
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextDatum(textdatum_t::middle_center);
  lcd.setFont(&fonts::FreeSansBold12pt7b);
  lcd.setTextColor(TFT_GREEN);
  lcd.drawString("Neu in " FW_VERSION, centerX, 24);
  lcd.setFont(&fonts::FreeSans9pt7b);
  lcd.setTextColor(TFT_WHITE);
  int y = 58;
  for (const char* text : kChangelogShort) {
    lcd.drawString(text, centerX, y);
    y += 23;
  }
  lcd.setFont(&fonts::Font2);
  lcd.setTextColor(TFT_LIGHTGREY);
  lcd.drawString("Weiter mit der Taste", centerX, 156);
}

}  // namespace update_screen
