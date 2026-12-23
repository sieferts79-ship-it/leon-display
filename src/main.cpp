#include <Arduino.h>

#include "display/lgfx_board.hpp"
#include "input/button.h"
#include "net/clock.h"
#include "net/ota.h"
#include "net/weather.h"
#include "net/wifi_prov.h"
#include "screens/connection_screen.h"
#include "screens/page.h"
#include "screens/update_screen.h"
#include "settings/settings.h"
#ifdef DEV_CONSOLE
#include "dev/console.h"
#endif

namespace {

constexpr uint32_t kResetHintMs = 1000;
constexpr uint32_t kResetHoldMs = 5000;
constexpr uint32_t kConnectedInfoMs = 4000;  // network name and IP before the pages appear

BoardDisplay lcd;
Button button(board::kPinBoot);
int countdown = 0;

enum class Screen { kNone, kReset, kUpdate, kWhatsNew, kConnection, kPage };
Screen shown = Screen::kNone;
uint32_t drawnRevision = 0;
bool pagesStarted = false;
int page = 0;  // switched with a short press

// Holding BOOT for 5 s forgets the WLAN, with a visible countdown to let go in time.
bool handleResetGesture() {
  const auto update = ota::status().phase;
  if (update == ota::Phase::kInstalling || update == ota::Phase::kRestarting) {
    countdown = 0;
    return false;
  }
  const uint32_t held = button.heldMs();
  if (held < kResetHintMs) {
    countdown = 0;
    return false;
  }
  if (held >= kResetHoldMs) wifi_prov::resetAndRestart();
  const int seconds = (kResetHoldMs - held + 999) / 1000;
  if (seconds != countdown) {
    countdown = seconds;
    shown = Screen::kReset;
    connection_screen::drawResetCountdown(lcd, seconds);
  }
  return true;
}

// The pages start shortly after the first connection and then stay, even without WLAN.
bool pagesVisible(wifi_prov::Phase phase) {
  static uint32_t connectedAt = 0;
  static bool connected = false;
  const bool online = phase == wifi_prov::Phase::kConnected;
  if (online && !connected) connectedAt = millis();
  connected = online;
  if (online && millis() - connectedAt >= kConnectedInfoMs) pagesStarted = true;
  return pagesStarted && (online || phase == wifi_prov::Phase::kLost);
}

void handleShortPress() {
  if (shown == Screen::kWhatsNew) {
    ota::dismissWhatsNew();
  } else if (shown == Screen::kPage) {
    page = (page + 1) % pages::count();
    shown = Screen::kNone;  // forces a full redraw
  }
}

void drawCurrentScreen() {
  const auto update = ota::status();
  const auto wifi = wifi_prov::status();
  const bool showPages = pagesVisible(wifi.phase);
  const PageContext context = pages::context();
  Screen next = Screen::kConnection;
  uint32_t revision = wifi.revision;
  if (update.phase == ota::Phase::kInstalling || update.phase == ota::Phase::kRestarting) {
    next = Screen::kUpdate;
    revision = update.revision;
  } else if (update.showWhatsNew) {
    next = Screen::kWhatsNew;
    revision = 0;
  } else if (showPages) {
    next = Screen::kPage;
    revision = pages::at(page).revision(context);
  }
  const bool changed = next != shown;
  if (!changed && revision == drawnRevision) return;
  shown = next;
  drawnRevision = revision;
  switch (next) {
    case Screen::kUpdate:
      update_screen::drawProgress(lcd, update, changed);
      break;
    case Screen::kWhatsNew:
      update_screen::drawWhatsNew(lcd);
      break;
    case Screen::kPage:
      pages::at(page).draw(lcd, context, changed);
      break;
    default:
      connection_screen::draw(lcd, wifi);
      break;
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.printf("\n[SYS] Leon-Display %s, reset reason %d, free heap %u\n", FW_VERSION,
                static_cast<int>(esp_reset_reason()), ESP.getFreeHeap());
  button.begin();
  const bool displayOk = lcd.init();
  if (!displayOk) Serial.println("[SYS] display init failed");
  lcd.setRotation(1);
  lcd.setBrightness(200);
  settings::begin();
  wifi_prov::begin();
  net_clock::begin();
  ota::begin(displayOk);
  weather::begin();
#ifdef TEST_BROKEN_BOOT
  delay(5000);
  abort();  // rollback test only
#endif
  enableLoopWDT();
}

void loop() {
  button.update();
#ifdef DEV_CONSOLE
  dev_console::update();
#endif
  if (!handleResetGesture()) {
    if (button.shortPressed()) handleShortPress();
    drawCurrentScreen();
  }
  delay(10);
}
