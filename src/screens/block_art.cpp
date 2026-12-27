#include "screens/block_art.h"

#include <string.h>

namespace {

using block_art::Tile;

struct TileColors {
  uint32_t body[3];
  uint32_t top[3];  // black = no other top
};

// In the order of Tile
constexpr TileColors kTiles[] = {
    {{0x8a5a34, 0x754a29, 0x9b6a40}, {0x6cc644, 0x58ad34, 0x80d957}},
    {{0x8a5a34, 0x754a29, 0x9b6a40}, {0xffffff, 0xe3eef3, 0xf3f9fb}},
    {{0x8a5a34, 0x754a29, 0x9b6a40}, {}},
    {{0x8c9296, 0x777d81, 0xa0a6aa}, {}},
    {{0xe8d28c, 0xd9c078, 0xf2dfa2}, {}},
    {{0xc9ccd6, 0xb1b5c2, 0xdcdfe7}, {}},
    {{0xff7a1a, 0xe2470f, 0xffc02e}, {}},
    {{0x8f6b3c, 0x7a5930, 0xa37c48}, {}},
    {{0x3f9a34, 0x2f7f28, 0x55b545}, {}},
    {{0x4aa83a, 0x2f8328, 0x63c04f}, {}},
    {{0x5fe3ea, 0x2fbccb, 0xb4f7fa}, {}},
    {{0xffffff, 0xdfeaf0, 0xf1f7fa}, {}},
};

struct RocketColors {
  uint32_t light, dark;
};

// In the order of kRocketNames
constexpr RocketColors kRockets[] = {
    {0xff9100, 0xc96a00}, {0xee3b30, 0xb3211a}, {0x25c6da, 0x1590a3}, {0x5cc23a, 0x3c8d22}, {0xa463f2, 0x7538bd}};

constexpr const char* kShip[] = {
    ".rr...............",  //
    ".rrrr.............",  //
    "..Rwwwwwwwwwr.....",  //
    "rr.wwwwwwbbbrrr...",  //
    "rrrwwwwwwbpbrrrrr.",  //
    "RR.wwwwwwbbbrrR...",  //
    "..RgggggggggR.....",  //
    ".rrrr.............",  //
    ".RR...............",
};
constexpr const char* kLid[] = {"kkkkkkkkkkkk", "khhhhhhhhhhk", "khhhhhhhhhhk"};
constexpr const char* kChest[] = {"kkkkkyykkkkk", "khhhhyyhhhhk", "khhhhhhhhhhk", "khhhhhhhhhhk", "kkkkkkkkkkkk"};

struct Glyph {
  char symbol;
  uint8_t width;
  uint8_t rows[7];
};
constexpr Glyph kGlyphs[] = {
    {'0', 5, {0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110}},
    {'1', 5, {0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110}},
    {'2', 5, {0b01110, 0b10001, 0b00001, 0b00110, 0b01000, 0b10000, 0b11111}},
    {'3', 5, {0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110}},
    {'4', 5, {0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010}},
    {'5', 5, {0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110}},
    {'6', 5, {0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110}},
    {'7', 5, {0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000}},
    {'8', 5, {0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110}},
    {'9', 5, {0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100}},
    {'F', 5, {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000}},
    {'E', 5, {0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111}},
    {'R', 5, {0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001}},
    {'T', 5, {0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100}},
    {'I', 5, {0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110}},
    {'G', 5, {0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01110}},
    {'!', 1, {1, 1, 1, 1, 1, 0, 1}},
    {':', 1, {0, 0, 1, 0, 1, 0, 0}},
};

const Glyph* findGlyph(char symbol) {
  for (const Glyph& g : kGlyphs) {
    if (g.symbol == symbol) return &g;
  }
  return nullptr;
}

uint32_t ink(char c, const RocketColors& rocket) {
  switch (c) {
    case 'r': return rocket.light;
    case 'R': return rocket.dark;
    case 'w': return 0xf4f6f7;
    case 'g': return 0xbcc5ca;
    case 'b': return 0x7fe6f5;
    case 'p': return 0x1d3b45;
    case 'k': return 0x4a2c10;
    case 'h': return 0xb0762f;
    default: return 0xffe14a;  // y
  }
}

// Draws equal neighbours in one go
void pixelRow(Painter& p, const char* row, int x, int y, int unit) {
  for (int i = 0, run; row[i]; i += run) {
    for (run = 1; row[i + run] == row[i];) ++run;
    if (row[i] != '.') p.box(x + i * unit, y, run * unit, unit, ink(row[i], kRockets[0]));
  }
}

}  // namespace

namespace block_art {

void tile(Painter& p, Tile kind, int x, int y) {
  if (!p.visible(y, kTile)) return;
  static constexpr uint8_t kShade[] = {0, 0, 2, 1, 0, 2, 0, 1, 1, 0, 2, 0, 2, 0, 0, 1};
  const TileColors& colors = kTiles[static_cast<int>(kind)];
  const int shift = static_cast<int>(kind) * 5;
  for (int j = 0; j < 4; ++j) {
    for (int i = 0; i < 4; ++i) {
      const int noise = kShade[(i + j * 4 + shift) % 16];
      const bool top = colors.top[0] && (j == 0 || (j == 1 && noise));
      p.box(x + i * 3, y + j * 3, 3, 3, (top ? colors.top : colors.body)[noise]);
    }
  }
}

void tree(Painter& p, int x, int groundY) {
  tile(p, Tile::kWood, x + 6, groundY - kTile);
  for (int row = 2; row <= 3; ++row) {
    tile(p, Tile::kLeaves, x, groundY - row * kTile);
    tile(p, Tile::kLeaves, x + kTile, groundY - row * kTile);
  }
}

void ship(Painter& p, int x, int y, int u, int flame, int color, bool noseUp) {
  const RocketColors& rocket = kRockets[color >= 0 && color < kRocketCount ? color : 0];
  const auto dot = [&](int along, int across, uint32_t rgb) {
    if (noseUp) {
      p.box(x + across * u, y + (kShipLength - 1 - along) * u, u, u, rgb);
    } else {
      p.box(x + along * u, y + across * u, u, u, rgb);
    }
  };
  for (int j = 0; j < kShipWidth; ++j) {
    for (int i = 0; i < kShipLength; ++i) {
      if (kShip[j][i] != '.') dot(i, j, ink(kShip[j][i], rocket));
    }
  }
  if (flame < 0) return;
  for (int i = 1; i <= 1 + flame; ++i) {
    const int thinner = i > 2 ? 1 : 0;
    const uint32_t rgb = i < 2 ? 0xfff3b0 : i < 3 ? 0xffe14a : 0xff9100;
    for (int j = 3 + thinner; j < 6 - thinner; ++j) dot(-i, j, rgb);
  }
}

void chest(Painter& p, int x, int y, int u, bool open) {
  if (open) {
    p.box(x + u, y - u, 10 * u, 4 * u, 0xfff3b0);
    p.box(x + 2 * u, y, 3 * u, 3 * u, 0x5fe3ea);
    p.box(x + 6 * u, y + u, 3 * u, 2 * u, 0xffc02e);
  }
  int row = open ? -3 : 0;
  for (const char* line : kLid) pixelRow(p, line, x, y + row++ * u, u);
  row = 3;
  for (const char* line : kChest) pixelRow(p, line, x, y + row++ * u, u);
}

void stars(Painter& p, float shift) {
  for (int i = 0; i < 34; ++i) {
    const int layer = i % 3;
    const int size = layer > 1 ? 2 : 1;
    const int x = ((i * 97 + 31 - static_cast<int>(shift * (layer + 1))) % 320 + 320) % 320;
    p.box(x, (i * 53 + 17) % 170, size, size, layer ? 0x8fa3ad : 0x54656e);
  }
}

void word(Painter& p, const char* text, int centerX, int y, int u, uint32_t color, uint32_t shadow) {
  int width = -1;
  for (const char* c = text; *c; ++c) {
    if (const Glyph* g = findGlyph(*c)) width += g->width + 1;
  }
  const int depth = (u + 1) / 2;
  for (int pass = 0; pass < 2; ++pass) {
    const int offset = pass ? 0 : depth;
    int x = centerX - width * u / 2 + offset;
    for (const char* c = text; *c; ++c) {
      const Glyph* g = findGlyph(*c);
      if (!g) continue;
      for (int j = 0; j < 7; ++j) {
        for (int i = 0; i < g->width; ++i) {
          if (g->rows[j] >> (g->width - 1 - i) & 1) {
            p.box(x + i * u, y + offset + j * u, u, u, pass ? color : shadow);
          }
        }
      }
      x += (g->width + 1) * u;
    }
  }
}

}  // namespace block_art
