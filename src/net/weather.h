#pragma once

#include <stdint.h>
#include <time.h>

// Weather from Open-Meteo for the place in the settings. Runs in its own task.
namespace weather {

struct Day {
  int date = 0;  // 20261224, local date at the place
  uint8_t code = 0;
  int8_t high = 0;
  int8_t low = 0;
  int8_t rain = -1;  // probability in percent, -1 when unknown
};

struct Status {
  bool valid;          // false until the first answer for this place arrived
  bool failed;         // the last request failed, the data is older
  time_t fetchedAt;
  char place[40];
  int8_t temperature;
  uint8_t code;        // WMO weather code
  bool daylight;
  Day days[4];         // several, so "tomorrow" survives midnight and an outage
  uint32_t revision;
};

void begin();
Status status();

#ifdef DEV_CONSOLE
// Pretend Open-Meteo is unreachable and request again at once.
void simulateFailure(bool on);
#endif

}  // namespace weather
