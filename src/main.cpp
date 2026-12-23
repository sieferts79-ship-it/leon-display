#include <Arduino.h>

#include "display/lgfx_board.hpp"
#include "input/button.h"
#include "net/wifi_prov.h"
#include "screens/connection_screen.h"
#ifdef DEV_CONSOLE
#include "dev/console.h"
#endif

namespace {

constexpr uint32_t kResetHintMs = 1000;
constexpr uint32_t kResetHoldMs = 5000;

BoardDisplay lcd;
Button button(board::kPinBoot);
uint32_t drawnRevision = UINT32_MAX;
int countdown = 0;

// Holding BOOT for 5 s forgets the WLAN, with a visible countdown to let go in time.
bool handleResetGesture() {
  const uint32_t held = button.heldMs();
  if (held < kResetHintMs) {
    if (countdown) drawnRevision = UINT32_MAX;  // cancelled: bring the screen back
    countdown = 0;
    return false;
  }
  if (held >= kResetHoldMs) wifi_prov::resetAndRestart();
  const int seconds = (kResetHoldMs - held + 999) / 1000;
  if (seconds != countdown) {
    countdown = seconds;
    connection_screen::drawResetCountdown(lcd, seconds);
  }
  return true;
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.printf("\n[SYS] Leon-Display %s, reset reason %d, free heap %u\n", FW_VERSION,
                static_cast<int>(esp_reset_reason()), ESP.getFreeHeap());
  button.begin();
  if (!lcd.init()) Serial.println("[SYS] display init failed");
  lcd.setRotation(1);
  lcd.setBrightness(200);
  wifi_prov::begin();
  enableLoopWDT();
}

void loop() {
  button.update();
#ifdef DEV_CONSOLE
  dev_console::update();
#endif
  if (!handleResetGesture()) {
    const auto status = wifi_prov::status();
    if (status.revision != drawnRevision) {
      drawnRevision = status.revision;
      connection_screen::draw(lcd, status);
    }
  }
  delay(10);
}
