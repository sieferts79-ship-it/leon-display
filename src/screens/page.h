#pragma once

#include <stdint.h>
#include <time.h>

#include "display/lgfx_board.hpp"
#include "net/weather.h"

// What the pages show. Collected once per loop, so a page never sees half-updated data.
struct PageContext {
  bool timeValid;
  struct tm now;
  time_t timestamp;
  bool wifiLost;
  weather::Status weather;
};

// Common interface of the screens the button switches through. A new screen is one module
// with these two functions and one line in pages.cpp.
struct Page {
  const char* name;
  // Changes whenever the page has to be drawn again.
  uint32_t (*revision)(const PageContext& context);
  // With fullRedraw false the same page is already on screen and only its content changed.
  void (*draw)(lgfx::LovyanGFX& gfx, const PageContext& context, bool fullRedraw);
};

namespace pages {

int count();
const Page& at(int index);
PageContext context();

}  // namespace pages
