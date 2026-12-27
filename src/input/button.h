#pragma once

#include <stdint.h>

// Debounced BOOT button. Call update() from the main loop.
class Button {
 public:
  explicit Button(int pin) : pin_(pin) {}
  void begin();
  void update();

  // How long the button has been held, 0 when released.
  uint32_t heldMs() const;
  // Once after each release: how long that press took, otherwise 0.
  uint32_t takeRelease();
#ifdef DEV_CONSOLE
  // Behaves like a finger on the button for that long.
  void simulateHold(uint32_t ms);
#endif

 private:
  static constexpr uint32_t kDebounceMs = 30;

  bool read() const;

  int pin_;
  bool raw_ = false;
  bool pressed_ = false;
  uint32_t releasedAfter_ = 0;
  uint32_t rawChangedAt_ = 0;
  uint32_t pressedAt_ = 0;
#ifdef DEV_CONSOLE
  uint32_t simulatedAt_ = 0;
  uint32_t simulatedMs_ = 0;
#endif
};
