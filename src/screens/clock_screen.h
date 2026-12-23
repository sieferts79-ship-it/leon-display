#pragma once

#include <time.h>

#include "display/lgfx_board.hpp"

namespace clock_screen {

// now is nullptr until the first NTP answer arrived. With fullRedraw false only the texts
// are painted over, so the minute changes without flicker.
void draw(lgfx::LovyanGFX& gfx, const struct tm* now, bool wifiLost, bool fullRedraw);

}  // namespace clock_screen
