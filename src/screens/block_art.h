#pragma once

#include "display/band.h"

// Pictures made of blocks for the timer pages. All drawn for this project.
namespace block_art {

constexpr int kTile = 12;  // pixels

enum class Tile : uint8_t { kGrass, kFrost, kSoil, kStone, kSand, kMoon, kLava, kWood, kLeaves, kCactus, kCrystal, kSnow };

constexpr const char* kRocketNames[] = {"Orange", "Rot", "Türkis", "Grün", "Lila"};
constexpr int kRocketCount = sizeof(kRocketNames) / sizeof(kRocketNames[0]);

constexpr int kShipLength = 18;  // in units
constexpr int kShipWidth = 9;

void tile(Painter& p, Tile kind, int x, int y);
void tree(Painter& p, int x, int groundY);
// flame: -1 = engine off, otherwise 0 to 3
void ship(Painter& p, int x, int y, int unit, int flame, int color, bool noseUp = false);
void chest(Painter& p, int x, int y, int unit, bool open);
void stars(Painter& p, float shift);
// Digits, ':' and the letters of "FERTIG!" with a shadow, centred at centerX.
void word(Painter& p, const char* text, int centerX, int y, int unit, uint32_t color, uint32_t shadow);

}  // namespace block_art
