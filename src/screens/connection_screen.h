#pragma once

#include "display/lgfx_board.hpp"
#include "net/wifi_prov.h"

namespace connection_screen {

void draw(BoardDisplay& lcd, const wifi_prov::Status& status);
void drawResetCountdown(BoardDisplay& lcd, int seconds);

}  // namespace connection_screen
