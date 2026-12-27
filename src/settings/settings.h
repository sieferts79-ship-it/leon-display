#pragma once

#include <stdint.h>

// Times the button offers for the countdown, chosen on the settings page.
constexpr uint8_t kPresetMinutes[] = {1, 3, 5, 10, 15, 20, 30, 45, 60, 90};
constexpr int kPresetCount = sizeof(kPresetMinutes);

// User settings in NVS. Raise kVersion when a stored field changes its meaning.
struct Settings {
  static constexpr uint8_t kVersion = 1;
  bool betaChannel = false;
  char place[40] = "Berlin";  // UTF-8
  float latitude = 52.52f;
  float longitude = 13.41f;
  bool nightMode = true;
  uint16_t nightFrom = 21 * 60;  // minutes since midnight
  uint16_t nightTo = 6 * 60 + 30;
  bool timers = true;             // show stopwatch and countdown
  uint16_t presets = 0b0011111100;  // one bit per entry of kPresetMinutes
  uint8_t rocket = 4;             // index into block_art::kRocketNames
};

namespace settings {

void begin();
Settings get();
void set(const Settings& next);

}  // namespace settings
