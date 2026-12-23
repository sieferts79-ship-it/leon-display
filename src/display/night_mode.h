#pragma once

#include <time.h>

// Decides when the display is dimmed: inside the time window of the settings, except for
// a few seconds after wake().
namespace night_mode {

void wake();
// now is nullptr while the time is unknown, which counts as day.
bool dimmed(const struct tm* now);

// Minutes since midnight. The window may cross midnight; equal times mean never.
constexpr bool inWindow(int minute, int from, int to) {
  return from <= to ? minute >= from && minute < to : minute >= from || minute < to;
}

}  // namespace night_mode
