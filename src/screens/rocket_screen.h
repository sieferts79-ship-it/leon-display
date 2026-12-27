#pragma once

#include "screens/page.h"

// Stopwatch and countdown as a flight of the block rocket, and the show at the end.
// On both pages a tap means "next" and holding the button means "do it".
namespace rocket_screen {

bool enabled();

uint32_t stopwatchRevision(const PageContext& context);
void drawStopwatch(lgfx::LovyanGFX& gfx, const PageContext& context, bool fullRedraw);
bool stopwatchHold(uint32_t heldMs);
bool stopwatchRelease(uint32_t heldMs);

uint32_t countdownRevision(const PageContext& context);
void drawCountdown(lgfx::LovyanGFX& gfx, const PageContext& context, bool fullRedraw);
bool countdownHold(uint32_t heldMs);
bool countdownRelease(uint32_t heldMs);

uint32_t finaleRevision(const PageContext& context);
void drawFinale(lgfx::LovyanGFX& gfx, const PageContext& context);

}  // namespace rocket_screen
