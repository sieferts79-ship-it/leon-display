#pragma once

#include "display/lgfx_board.hpp"

namespace weather_icon {

// Symbol for a WMO weather code, centred, about size pixels wide and high.
void draw(lgfx::LovyanGFX& gfx, uint8_t code, bool daylight, int centerX, int centerY, int size);

// Short German description for a WMO weather code.
const char* describe(uint8_t code, bool daylight);

bool isSnow(uint8_t code);

}  // namespace weather_icon
