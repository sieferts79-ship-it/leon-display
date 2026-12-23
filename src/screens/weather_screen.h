#pragma once

#include "screens/page.h"

namespace weather_screen {

uint32_t revision(const PageContext& context);
void draw(lgfx::LovyanGFX& gfx, const PageContext& context, bool fullRedraw);

}  // namespace weather_screen
