#pragma once

#include <stdint.h>

// Debounced BOOT button. Call update() from the main loop.
class Button {
 public:
  explicit Button(int pin) : pin_(pin) {}
  void begin();
  void update();

  // True once after a press shorter than kShortMaxMs was released.
  bool shortPressed();
  // How long the button has been held, 0 when released.
  uint32_t heldMs() const;
#ifdef DEV_CONSOLE
  void simulatePress() { short_ = true; }
#endif

 private:
  static constexpr uint32_t kDebounceMs = 30;
  static constexpr uint32_t kShortMaxMs = 1000;

  int pin_;
  bool raw_ = false;
  bool pressed_ = false;
  bool short_ = false;
  uint32_t rawChangedAt_ = 0;
  uint32_t pressedAt_ = 0;
};
