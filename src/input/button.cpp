#include "input/button.h"

#include <Arduino.h>

void Button::begin() { pinMode(pin_, INPUT_PULLUP); }

void Button::update() {
  const uint32_t now = millis();
  const bool raw = digitalRead(pin_) == LOW;
  if (raw != raw_) {
    raw_ = raw;
    rawChangedAt_ = now;
  }
  if (raw_ == pressed_ || now - rawChangedAt_ < kDebounceMs) return;
  pressed_ = raw_;
  if (pressed_) {
    pressedAt_ = now;
  } else if (now - pressedAt_ < kShortMaxMs) {
    short_ = true;
  }
}

bool Button::shortPressed() {
  const bool result = short_;
  short_ = false;
  return result;
}

uint32_t Button::heldMs() const { return pressed_ ? millis() - pressedAt_ : 0; }
