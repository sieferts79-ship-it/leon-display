#pragma once

#include <stdint.h>
#include <time.h>

#include "display/lgfx_board.hpp"
#include "net/weather.h"
#include "timer/timers.h"

// What the pages show. Collected once per loop, so a page never sees half-updated data.
struct PageContext {
  bool timeValid;
  struct tm now;
  time_t timestamp;
  bool wifiLost;
  weather::Status weather;
  timers::Status timers;
};

// Common interface of the screens the button switches through. A new screen is one module
// with "revision" and "draw" and one line in pages.cpp. The rest is optional.
struct Page {
  const char* name;
  // Changes whenever the page has to be drawn again.
  uint32_t (*revision)(const PageContext& context);
  // With fullRedraw false the same page is already on screen and only its content changed.
  void (*draw)(lgfx::LovyanGFX& gfx, const PageContext& context, bool fullRedraw);

  // Pages that can be switched off. Missing means always on.
  bool (*enabled)();
  // Pages that use the button themselves. Without them a tap means "next page" and holding
  // the button resets the WLAN.
  // While the button is down. True: something happened, the rest of this press is ignored.
  bool (*hold)(uint32_t heldMs);
  // When it is released. True: go to the next page.
  bool (*release)(uint32_t heldMs);
};

namespace pages {

int count();
const Page& at(int index);
// The next page that is switched on.
int after(int index);
bool isEnabled(int index);
// Brings a page to the screen, for example when the settings page starts a timer. Callable
// from any task; the main loop picks it up.
void request(const char* name);
int takeRequest();  // -1 = none
PageContext context();

}  // namespace pages
