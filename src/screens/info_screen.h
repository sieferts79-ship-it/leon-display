#pragma once

#include "screens/page.h"

namespace info_screen {

uint32_t revision(const PageContext& context);
void draw(lgfx::LovyanGFX& gfx, const PageContext& context, bool fullRedraw);

}  // namespace info_screen
