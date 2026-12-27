#include "input/button.h"

#include <Arduino.h>

void Button::begin() { pinMode(pin_, INPUT_PULLUP); }

bool Button::read() const {
#ifdef DEV_CONSOLE
  if (simulatedMs_ && millis() - simulatedAt_ < simulatedMs_) return true;
#endif
  return digitalRead(pin_) == LOW;
}

void Button::update() {
  const uint32_t now = millis();
  const bool raw = read();
  if (raw != raw_) {
    raw_ = raw;
    rawChangedAt_ = now;
  }
  if (raw_ == pressed_ || now - rawChangedAt_ < kDebounceMs) return;
  pressed_ = raw_;
  if (pressed_) {
    pressedAt_ = now;
  } else {
    releasedAfter_ = max<uint32_t>(1, now - pressedAt_);
  }
}

uint32_t Button::heldMs() const { return pressed_ ? max<uint32_t>(1, millis() - pressedAt_) : 0; }

uint32_t Button::takeRelease() {
  const uint32_t result = releasedAfter_;
  releasedAfter_ = 0;
  return result;
}

#ifdef DEV_CONSOLE
void Button::simulateHold(uint32_t ms) {
  simulatedAt_ = millis();
  simulatedMs_ = ms;
}
#endif
