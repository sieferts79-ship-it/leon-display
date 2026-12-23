#include "display/night_mode.h"

#include <Arduino.h>

#include "settings/settings.h"

namespace {
constexpr uint32_t kAwakeMs = 15 * 1000;
bool awake = false;
uint32_t awakeSince = 0;
}  // namespace

namespace night_mode {

void wake() {
  awake = true;
  awakeSince = millis();
}

bool dimmed(const struct tm* now) {
  if (awake && millis() - awakeSince >= kAwakeMs) awake = false;
  if (awake || !now) return false;
  const Settings s = settings::get();
  return s.nightMode && inWindow(now->tm_hour * 60 + now->tm_min, s.nightFrom, s.nightTo);
}

}  // namespace night_mode
