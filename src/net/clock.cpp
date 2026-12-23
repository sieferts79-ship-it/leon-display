#include "net/clock.h"

#include <Arduino.h>

namespace {
constexpr char kTimezone[] = "CET-1CEST,M3.5.0,M10.5.0/3";
constexpr time_t kPlausible = 1767225600;  // 2026-01-01, the clock starts at 1970
}  // namespace

namespace net_clock {

void begin() { configTzTime(kTimezone, "de.pool.ntp.org", "pool.ntp.org"); }

bool now(struct tm& out) {
  const time_t t = time(nullptr);
  if (t < kPlausible) return false;
  localtime_r(&t, &out);
  return true;
}

}  // namespace net_clock
