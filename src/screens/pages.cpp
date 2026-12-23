#include "net/clock.h"
#include "net/wifi_prov.h"
#include "screens/clock_screen.h"
#include "screens/info_screen.h"
#include "screens/page.h"
#include "screens/weather_screen.h"

namespace {
const Page kPages[] = {
    {"clock", clock_screen::revision, clock_screen::draw},
    {"weather", weather_screen::revision, weather_screen::draw},
    {"info", info_screen::revision, info_screen::draw},
};
}  // namespace

namespace pages {

int count() { return sizeof(kPages) / sizeof(kPages[0]); }
const Page& at(int index) { return kPages[index]; }

PageContext context() {
  PageContext c = {};
  c.timeValid = net_clock::now(c.now);
  c.timestamp = time(nullptr);
  c.wifiLost = wifi_prov::status().phase == wifi_prov::Phase::kLost;
  c.weather = weather::status();
  return c;
}

}  // namespace pages
