#pragma once

#include <stdint.h>

// Serial test commands for the development board. Compiled only with DEV_CONSOLE.
class Button;

namespace dev_console {
void update(Button& button);
// Time one redraw took, for the command "frames"
void countFrame(uint32_t micros);
}
