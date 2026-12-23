#pragma once

#include "display/lgfx_board.hpp"
#include "net/ota.h"

namespace update_screen {

// fullRedraw is false when only the progress changed.
void drawProgress(BoardDisplay& lcd, const ota::Status& status, bool fullRedraw);
void drawWhatsNew(BoardDisplay& lcd);

}  // namespace update_screen
