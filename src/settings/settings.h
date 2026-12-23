#pragma once

#include <stdint.h>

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
};

namespace settings {

void begin();
Settings get();
void set(const Settings& next);

}  // namespace settings
