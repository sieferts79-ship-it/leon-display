#pragma once

#include <time.h>

// Local time (Germany) from NTP.
namespace net_clock {

void begin();
// False until the first NTP answer arrived.
bool now(struct tm& out);

}  // namespace net_clock
