#include <Arduino.h>

#include "display/band.h"
#include "display/lgfx_board.hpp"
#include "display/night_mode.h"
#include "input/button.h"
#include "net/clock.h"
#include "net/ota.h"
#include "net/weather.h"
#include "net/wifi_prov.h"
#include "screens/clock_screen.h"
#include "screens/connection_screen.h"
#include "screens/page.h"
#include "screens/rocket_screen.h"
#include "screens/update_screen.h"
#include "settings/settings.h"
#include "timer/timers.h"
#include "web/server.h"
#ifdef DEV_CONSOLE
#include "dev/console.h"
#endif

namespace {

constexpr uint32_t kResetHintMs = 1000;
constexpr uint32_t kResetHoldMs = 5000;
constexpr uint32_t kConnectedInfoMs = 4000;  // network name and IP before the pages appear
constexpr uint8_t kDayBrightness = 200;
constexpr uint8_t kNightBrightness = 6;
constexpr uint8_t kNightFinaleBrightness = 25;  // the end of a timer should be noticed, but not wake anybody
constexpr uint32_t kShortPressMs = 1000;

BoardDisplay lcd;
Button button(board::kPinBoot);
int countdown = 0;

enum class Screen { kNone, kReset, kUpdate, kWhatsNew, kConnection, kPage, kNight, kFinale };
Screen shown = Screen::kNone;
uint32_t drawnRevision = 0;
bool pagesStarted = false;
int page = 0;  // switched with a short press
uint8_t brightness = kDayBrightness;

void setBrightness(uint8_t value) {
  if (value == brightness) return;
  brightness = value;
  lcd.setBrightness(value);
  Serial.printf("[SYS] brightness %u\n", value);
}

// Who gets the running press. Decided when it begins, so a page change cannot turn holding
// the button on a timer page into the WLAN reset.
enum class Press { kNone, kGeneral, kPage, kIgnored };
Press press = Press::kNone;

void showPage(int next) {
  page = next;
  shown = Screen::kNone;  // forces a full redraw
}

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
    setBrightness(kDayBrightness);
    connection_screen::drawResetCountdown(lcd, seconds);
  }
  return true;
}

// The pages start shortly after the first connection and then stay, even without WLAN.
bool pagesVisible(wifi_prov::Phase phase) {
  static uint32_t connectedAt = 0;
  static bool connected = false;
  static bool wasSetup = false;
  const bool online = phase == wifi_prov::Phase::kConnected;
  if (online && !connected) connectedAt = millis();
  connected = online;
  if (phase == wifi_prov::Phase::kSetup) wasSetup = true;
  if (!pagesStarted && online && millis() - connectedAt >= kConnectedInfoMs) {
    pagesStarted = true;
    // Somebody just plugged it in or set it up. After an update at night it stays dark.
    if (wasSetup || esp_reset_reason() == ESP_RST_POWERON) night_mode::wake();
  }
  return pagesStarted && (online || phase == wifi_prov::Phase::kLost);
}

void handleShortPress() {
  const bool wasDark = shown == Screen::kNight;
  night_mode::wake();
  if (wasDark) return;  // the first press at night only makes it bright
  if (shown == Screen::kWhatsNew) {
    ota::dismissWhatsNew();
  } else if (shown == Screen::kPage) {
    showPage(pages::after(page));
  }
}

// Returns true while the reset countdown is on screen.
bool handleButton() {
  const uint32_t held = button.heldMs(), released = button.takeRelease();
  if (held && press == Press::kNone) {
    if (shown == Screen::kFinale) {
      timers::cancelCountdown();
      press = Press::kIgnored;
    } else {
      press = shown == Screen::kPage && pages::at(page).hold ? Press::kPage : Press::kGeneral;
    }
  }
  if (held && press == Press::kPage && pages::at(page).hold(held)) press = Press::kIgnored;
  if (press == Press::kPage) night_mode::wake();
  if (press != Press::kPage && press != Press::kIgnored && handleResetGesture()) return true;
  if (released) {
    if (press == Press::kPage && pages::at(page).release(released)) showPage(pages::after(page));
    if (press == Press::kGeneral && released < kShortPressMs) handleShortPress();
  }
  if (!held) press = Press::kNone;
  return false;
}

void drawCurrentScreen() {
  const auto update = ota::status();
  const auto wifi = wifi_prov::status();
  const bool showPages = pagesVisible(wifi.phase);
  const PageContext context = pages::context();
  if (const int wanted = pages::takeRequest(); wanted >= 0 && pages::isEnabled(wanted)) {
    showPage(wanted);
    night_mode::wake();
  }
  if (!pages::isEnabled(page)) showPage(0);
  // The setup needs a bright QR code, even in the evening.
  const bool dark =
      wifi.phase != wifi_prov::Phase::kSetup && night_mode::dimmed(context.timeValid ? &context.now : nullptr);
  Screen next = Screen::kConnection;
  uint32_t revision = wifi.revision;
  if (update.phase == ota::Phase::kInstalling || update.phase == ota::Phase::kRestarting) {
    next = Screen::kUpdate;
    revision = update.revision;
  } else if (showPages && context.timers.countdown == timers::State::kDone) {
    next = Screen::kFinale;
    revision = rocket_screen::finaleRevision(context);
  } else if (dark && showPages) {
    next = Screen::kNight;  // "what's new" waits for the morning
    revision = clock_screen::revision(context);
    if (!timers::busy()) page = 0;
  } else if (update.showWhatsNew) {
    next = Screen::kWhatsNew;
    revision = 0;
  } else if (showPages) {
    next = Screen::kPage;
    revision = pages::at(page).revision(context);
  }
  const bool changed = next != shown;
  const uint8_t wanted = !dark ? kDayBrightness : next == Screen::kFinale ? kNightFinaleBrightness : kNightBrightness;
  if (!changed && revision == drawnRevision) {
    setBrightness(wanted);
    return;
  }
  if (changed) band::release();
  shown = next;
  drawnRevision = revision;
#ifdef DEV_CONSOLE
  const uint32_t startedAt = micros();
#endif
  switch (next) {
    case Screen::kUpdate:
      update_screen::drawProgress(lcd, update, changed);
      break;
    case Screen::kWhatsNew:
      update_screen::drawWhatsNew(lcd);
      break;
    case Screen::kNight:
      clock_screen::drawNight(lcd, context, changed);
      break;
    case Screen::kPage:
      pages::at(page).draw(lcd, context, changed);
      break;
    case Screen::kFinale:
      rocket_screen::drawFinale(lcd, context);
      break;
    default:
      connection_screen::draw(lcd, wifi);
      break;
  }
#ifdef DEV_CONSOLE
  dev_console::countFrame(micros() - startedAt);
#endif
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
  lcd.setBrightness(kDayBrightness);
  settings::begin();
  timers::begin();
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
  timers::update();
  web_server::update();
#ifdef DEV_CONSOLE
  dev_console::update(button);
#endif
  if (!handleButton()) drawCurrentScreen();
  delay(10);
}
