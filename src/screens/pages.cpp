#include <string.h>

#include <atomic>

#include "net/clock.h"
#include "net/wifi_prov.h"
#include "screens/clock_screen.h"
#include "screens/info_screen.h"
#include "screens/page.h"
#include "screens/rocket_screen.h"
#include "screens/weather_screen.h"

namespace {
const Page kPages[] = {
    {"clock", clock_screen::revision, clock_screen::draw},
    {"stopwatch", rocket_screen::stopwatchRevision, rocket_screen::drawStopwatch, rocket_screen::enabled,
     rocket_screen::stopwatchHold, rocket_screen::stopwatchRelease},
    {"countdown", rocket_screen::countdownRevision, rocket_screen::drawCountdown, rocket_screen::enabled,
     rocket_screen::countdownHold, rocket_screen::countdownRelease},
    {"weather", weather_screen::revision, weather_screen::draw},
    {"info", info_screen::revision, info_screen::draw},
};
std::atomic<int> requested{-1};
}  // namespace

namespace pages {

int count() { return sizeof(kPages) / sizeof(kPages[0]); }
const Page& at(int index) { return kPages[index]; }
bool isEnabled(int index) { return !kPages[index].enabled || kPages[index].enabled(); }

int after(int index) {
  do {
    index = (index + 1) % count();
  } while (!isEnabled(index));  // the clock is always on
  return index;
}

void request(const char* name) {
  for (int i = 0; i < count(); ++i) {
    if (!strcmp(kPages[i].name, name)) requested = i;
  }
}

int takeRequest() { return requested.exchange(-1); }

PageContext context() {
  PageContext c = {};
  c.timeValid = net_clock::now(c.now);
  c.timestamp = time(nullptr);
  c.wifiLost = wifi_prov::status().phase == wifi_prov::Phase::kLost;
  c.weather = weather::status();
  c.timers = timers::status();
  return c;
}

}  // namespace pages
