#pragma once

#include <stdint.h>

// User settings in NVS. Raise kVersion when a stored field changes its meaning.
struct Settings {
  static constexpr uint8_t kVersion = 1;
  bool betaChannel = false;
};

namespace settings {

void begin();
Settings get();
void set(const Settings& next);

}  // namespace settings
