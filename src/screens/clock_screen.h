#pragma once

#include "screens/page.h"

namespace clock_screen {

uint32_t revision(const PageContext& context);
void draw(lgfx::LovyanGFX& gfx, const PageContext& context, bool fullRedraw);

// Night version: only the time, in a colour that does not dazzle.
void drawNight(lgfx::LovyanGFX& gfx, const PageContext& context, bool fullRedraw);

}  // namespace clock_screen
