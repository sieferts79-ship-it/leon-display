// Display and backlight test. Four numbered pages change every 8 s,
// a short press on BOOT jumps to the next one.
#include <Arduino.h>

#include "display/lgfx_board.hpp"

namespace {

constexpr uint32_t kPageMs = 8000;
constexpr uint32_t kDebounceMs = 30;
constexpr uint8_t kFullBrightness = 255;
constexpr int kPageCount = 4;

BoardDisplay lcd;
int page = 0;
uint32_t pageStart = 0;
int lastDimStep = -1;

void drawFramePage() {
  const int w = lcd.width();
  const int h = lcd.height();
  lcd.fillScreen(TFT_BLACK);
  // A 1 px frame on the outermost pixels reveals wrong offsets immediately.
  lcd.drawRect(0, 0, w, h, TFT_WHITE);
  lcd.fillRect(1, 1, 16, 16, TFT_RED);
  lcd.fillRect(w - 17, 1, 16, 16, TFT_GREEN);
  lcd.fillRect(1, h - 17, 16, 16, TFT_BLUE);
  lcd.fillRect(w - 17, h - 17, 16, 16, TFT_YELLOW);
  lcd.setTextColor(TFT_WHITE);
  lcd.setTextDatum(textdatum_t::middle_center);
  lcd.setFont(&fonts::FreeSansBold18pt7b);
  lcd.drawString("1  Rahmen", w / 2, h / 2 - 16);
  lcd.setFont(&fonts::FreeSans12pt7b);
  lcd.drawString(String(w) + " x " + String(h), w / 2, h / 2 + 24);
}

void drawColorPage() {
  struct Bar {
    const char* name;
    // LovyanGFX reads uint16_t as RGB565 but uint32_t as RGB888; TFT_* are RGB565.
    uint16_t color;
    uint16_t text;
  };
  static const Bar bars[] = {
      {"2  ROT", TFT_RED, TFT_WHITE},     {"GRUEN", TFT_GREEN, TFT_BLACK},
      {"BLAU", TFT_BLUE, TFT_WHITE},      {"GELB", TFT_YELLOW, TFT_BLACK},
      {"WEISS", TFT_WHITE, TFT_BLACK},    {"SCHWARZ", TFT_BLACK, TFT_WHITE},
  };
  const int cellW = lcd.width() / 2;
  const int cellH = lcd.height() / 3;
  lcd.fillScreen(TFT_BLACK);
  lcd.setFont(&fonts::FreeSansBold12pt7b);
  lcd.setTextDatum(textdatum_t::middle_center);
  for (int i = 0; i < 6; ++i) {
    const int x = (i % 2) * cellW;
    const int y = (i / 2) * cellH;
    lcd.fillRect(x, y, cellW, cellH, bars[i].color);
    lcd.setTextColor(bars[i].text);
    lcd.drawString(bars[i].name, x + cellW / 2, y + cellH / 2);
  }
}

void drawClockPage() {
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextDatum(textdatum_t::middle_center);
  lcd.setTextColor(TFT_WHITE);
  lcd.setFont(&fonts::Font8);
  lcd.drawString("12:34", lcd.width() / 2, 72);
  lcd.setTextColor(TFT_CYAN);
  lcd.setFont(&fonts::FreeSans12pt7b);
  lcd.drawString("3  Lesbar aus 2 Metern?", lcd.width() / 2, 142);
}

void updateDimPage(uint32_t elapsed) {
  static const uint8_t percent[] = {100, 50, 25, 10, 5, 1};
  constexpr int steps = sizeof(percent);
  const int step = min<int>(elapsed * steps / kPageMs, steps - 1);
  if (step == lastDimStep) return;
  lastDimStep = step;
  const uint8_t level = max(1, percent[step] * 255 / 100);
  lcd.fillScreen(TFT_BLACK);
  lcd.setTextDatum(textdatum_t::middle_center);
  lcd.setTextColor(TFT_WHITE);
  lcd.setFont(&fonts::FreeSansBold24pt7b);
  lcd.drawString(String(percent[step]) + " %", lcd.width() / 2, 70);
  lcd.setFont(&fonts::FreeSans12pt7b);
  lcd.drawString("4  Helligkeit", lcd.width() / 2, 130);
  lcd.setBrightness(level);
  Serial.printf("[TEST] backlight %u %% (duty %u)\n", percent[step], level);
}

void showPage(int next) {
  page = next % kPageCount;
  pageStart = millis();
  lastDimStep = -1;
  lcd.setBrightness(kFullBrightness);
  Serial.printf("[TEST] page %d\n", page + 1);
  switch (page) {
    case 0: drawFramePage(); break;
    case 1: drawColorPage(); break;
    case 2: drawClockPage(); break;
    default: updateDimPage(0); break;
  }
}

bool bootPressed() {
  static bool stable = false;
  static bool last = false;
  static uint32_t changedAt = 0;
  const bool now = digitalRead(board::kPinBoot) == LOW;
  if (now != last) {
    last = now;
    changedAt = millis();
  }
  if (now == stable || millis() - changedAt < kDebounceMs) return false;
  stable = now;
  return stable;
}

}  // namespace

void setup() {
  Serial.begin(115200);
  pinMode(board::kPinBoot, INPUT_PULLUP);
  Serial.printf("\n[TEST] %s rev %d, flash %u KB, PSRAM %u KB, reset reason %d\n", ESP.getChipModel(),
                ESP.getChipRevision(), ESP.getFlashChipSize() / 1024, ESP.getPsramSize() / 1024,
                static_cast<int>(esp_reset_reason()));
  const bool ok = lcd.init();
  lcd.setRotation(1);
  Serial.printf("[TEST] display init %s, %d x %d, free heap %u\n", ok ? "ok" : "FAILED",
                static_cast<int>(lcd.width()), static_cast<int>(lcd.height()), ESP.getFreeHeap());
  showPage(0);
}

void loop() {
  if (bootPressed()) {
    Serial.println("[TEST] BOOT pressed");
    showPage(page + 1);
  }
  const uint32_t elapsed = millis() - pageStart;
  if (elapsed >= kPageMs) {
    showPage(page + 1);
  } else if (page == 3) {
    updateDimPage(elapsed);
  }
  delay(5);
}
