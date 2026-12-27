#include "screens/rocket_screen.h"

#include <Arduino.h>

#include "display/band.h"
#include "display/umlaut_font.h"
#include "screens/block_art.h"
#include "settings/settings.h"
#include "timer/timers.h"

namespace {

using block_art::kTile;
using block_art::Tile;
using timers::State;

constexpr uint32_t kFrameMs = 80;
constexpr uint32_t kActMs = 600;     // held this long: start, stop, go on
constexpr uint32_t kResetMs = 2000;  // held this long: back to zero
constexpr uint32_t kShowHintMs = 180;
constexpr uint32_t kShowMs = 60 * 1000;  // the fireworks, then a still picture

constexpr uint32_t kWhite = 0xffffff, kNight = 0x070b1c, kBar = 0x05070f, kOrange = 0xffb14a, kDigitShadow = 0x1b2434;

int preset = 0;       // selected entry among the enabled times
uint32_t heldFor = 0;  // of the running press, 0 when it no longer matters

float wave(float speed) { return sinf(millis() % 628319 / 1000.0f * speed); }
int flame() { return lroundf(1.5f + 1.5f * wave(20)); }

int presetCount() { return max(1, __builtin_popcount(settings::get().presets & ((1 << kPresetCount) - 1))); }

int presetMinutes(int index) {
  const uint16_t mask = settings::get().presets;
  for (int i = 0; i < kPresetCount; ++i) {
    if (mask >> i & 1 && index-- == 0) return kPresetMinutes[i];
  }
  return kPresetMinutes[2];
}

// ------------------------------------------------------------------ bottom line

void bottomText(Painter& p, const char* text, uint32_t color) {
  p.box(0, 153, 320, 17, kBar);
  p.text(text, 160, 161, &text_fonts::kSmallBold, textdatum_t::middle_center, color);
}

// While the button is held: what happens when it is released now or later.
void holdHint(Painter& p, const char* now, const char* later) {
  if (heldFor < kShowHintMs) return;
  p.box(0, 134, 320, 36, 0x000000);
  float progress;
  uint32_t color = 0x00ffff;
  if (heldFor < kActMs || !later) {
    progress = static_cast<float>(heldFor) / kActMs;
    p.text("Halten ...", 160, 146, &text_fonts::kSmallBold, textdatum_t::middle_center, kWhite);
  } else {
    progress = static_cast<float>(heldFor - kActMs) / (kResetMs - kActMs);
    color = 0xff9100;
    p.text(now, 8, 146, &text_fonts::kSmallBold, textdatum_t::middle_left, kWhite);
    p.text(later, 312, 146, &text_fonts::kSmallBold, textdatum_t::middle_right, kWhite);
  }
  p.box(8, 160, 304, 6, 0x2b3336);
  p.box(8, 160, lroundf(304 * min(1.0f, progress)), 6, color);
}

// ------------------------------------------------------------------ countdown: from the meadow to the moon

void sky(Painter& p) {
  constexpr int kDay[] = {62, 118, 214}, kSpace[] = {7, 11, 28};
  for (int i = 0; i < 20; ++i) {
    const int f = min(i, 13);
    uint32_t rgb = 0;
    for (int c = 0; c < 3; ++c) rgb = rgb << 8 | (kDay[c] + (kSpace[c] - kDay[c]) * f / 13);
    p.box(i * 16, 0, 16, 170, rgb);
  }
  for (int i = 0; i < 34; ++i) {
    const int x = (i * 97 + 31) % 320, layer = i % 3, size = layer > 1 ? 3 : 2;
    if (x > 130) p.box(x, (i * 53 + 17) % 170, size, size, layer ? 0xc5d3e8 : 0x6d7f9d);
  }
}

template <int N>
void hill(Painter& p, int x, const uint8_t (&heights)[N], Tile top, Tile below) {
  for (int i = 0; i < N; ++i) {
    for (int j = 0; j < heights[i]; ++j) {
      block_art::tile(p, j == heights[i] - 1 ? top : below, x + i * kTile, 156 - (j + 1) * kTile);
    }
  }
}

void paintCountdown(Painter& p, const timers::Status& t, const char* text, float progress, int color) {
  static constexpr uint8_t kMeadow[] = {3, 3, 3, 3, 3, 3, 2, 1}, kMoon[] = {1, 2, 3, 3, 3, 3};
  const bool running = t.countdown == State::kRunning;
  sky(p);
  hill(p, 0, kMeadow, Tile::kGrass, Tile::kSoil);
  block_art::tree(p, 0, 120);
  hill(p, 248, kMoon, Tile::kMoon, Tile::kMoon);
  block_art::chest(p, 292, 104, 2, false);

  const int x = 26 + lroundf(progress * 208);
  const int y = 93 - lroundf(sinf(PI * progress) * 14 - (running ? wave(3) : 0));
  if (running) {
    static constexpr uint32_t kSmoke[] = {0xffffff, 0xd3dbe2, 0xa9b5c0, 0x7f8c99};
    for (int i = 0; i < 4; ++i) {
      const float age = fmodf(millis() % 2000 / 500.0f + i, 4);
      const int size = 8 - static_cast<int>(age * 1.6f), left = x - 14 - static_cast<int>(age * 9);
      if (left > 18) p.box(left, y + 13 - size / 2 + (i % 2 ? 3 : -3), size, size, kSmoke[static_cast<int>(age) & 3]);
    }
  }
  block_art::ship(p, x, y, 3, running ? flame() : -1, color);

  if (t.countdown == State::kIdle) {
    bottomText(p, "Halten = Start", kWhite);
  } else if (t.countdown == State::kPaused) {
    bottomText(p, "Pause", kOrange);
  } else {
    p.box(0, 156, 320, 14, kBar);
    for (int i = 0; i < 19; ++i) {
      p.box(8 + i * 16, 159, 15, 8, 0x24331c);
      p.box(8 + i * 16, 159, lroundf(15 * constrain(progress * 19 - i, 0.0f, 1.0f)), 8, 0x7dea2f);
    }
  }
  const bool isLong = strlen(text) > 5;
  block_art::word(p, text, 158, isLong ? 8 : 7, isLong ? 8 : 9, kWhite, kDigitShadow);
  if (t.countdown == State::kIdle) {
    holdHint(p, "", nullptr);
  } else {
    holdHint(p, running ? "Loslassen: Pause" : "Loslassen: Weiter", "Halten: Abbruch");
  }
}

// ------------------------------------------------------------------ stopwatch: an island every minute

struct Island {
  Tile top, below;
};
constexpr Island kIslands[] = {{Tile::kGrass, Tile::kSoil},
                               {Tile::kSand, Tile::kSand},
                               {Tile::kFrost, Tile::kStone},
                               {Tile::kLava, Tile::kStone},
                               {Tile::kCrystal, Tile::kStone}};

void island(Painter& p, int kind, int x, int y) {
  using block_art::tile;
  switch (kind) {
    case 0:
      block_art::tree(p, x + 24, y);
      break;
    case 1:
      tile(p, Tile::kCactus, x + 24, y - 12);
      tile(p, Tile::kCactus, x + 24, y - 24);
      break;
    case 2:  // snowman
      tile(p, Tile::kSnow, x + 18, y - 12);
      tile(p, Tile::kSnow, x + 18, y - 24);
      p.box(x + 21, y - 20, 3, 3, 0x1d3b45);
      p.box(x + 27, y - 20, 3, 3, 0x1d3b45);
      break;
    case 3:
      tile(p, Tile::kStone, x, y - 12);
      tile(p, Tile::kStone, x + 48, y - 12);
      break;
    default:
      tile(p, Tile::kCrystal, x + 24, y - 12);
      tile(p, Tile::kCrystal, x + 24, y - 24);
      tile(p, Tile::kCrystal, x + 36, y - 12);
      break;
  }
  for (int i = 0; i < 5; ++i) tile(p, kIslands[kind].top, x + i * kTile, y);
  for (int i = 1; i < 4; ++i) tile(p, kIslands[kind].below, x + i * kTile, y + kTile);
}

// One block for every full minute. A golden frame marks a slot that was filled again.
void collection(Painter& p, int minutes) {
  for (int i = 0; i < 9; ++i) {
    const int count = minutes / 9 + (i < minutes % 9 ? 1 : 0), x = 8 + i * 17;
    p.box(x, 152, 16, 16, count > 1 ? 0xffe14a : 0x8a939b);
    p.box(x + 2, 154, 12, 12, 0x262d38);
    if (count) block_art::tile(p, kIslands[(i + 9 * (count - 1)) % 5].top, x + 2, 154);
  }
  char text[20];
  snprintf(text, sizeof(text), "%d %s", minutes, minutes == 1 ? "Block" : "Blöcke");
  p.text(text, 312, 160, &text_fonts::kSmallBold, textdatum_t::middle_right, kWhite);
}

void paintStopwatch(Painter& p, const timers::Status& t, const char* text, int color) {
  const bool running = t.stopwatch == State::kRunning;
  const int minutes = t.stopwatchMs / 60000;
  p.box(0, 0, 320, 170, kNight);
  block_art::stars(p, t.stopwatchMs / 200.0f);
  island(p, minutes % 5, 330 - static_cast<int>(t.stopwatchMs % 60000 / 150), 127);
  block_art::ship(p, 92, 71 + (running ? lroundf(wave(3)) : 0), 3, running ? flame() : -1, color);
  if (running) {
    collection(p, minutes);
  } else {
    t.stopwatch == State::kPaused ? bottomText(p, "Angehalten", kOrange) : bottomText(p, "Halten = Start", kWhite);
  }
  block_art::word(p, text, 158, 8, 8, kWhite, kDigitShadow);
  if (t.stopwatch == State::kIdle) {
    holdHint(p, "", nullptr);
  } else {
    holdHint(p, running ? "Loslassen: Stopp" : "Loslassen: Weiter", "Halten: auf null");
  }
}

// ------------------------------------------------------------------ redrawing

// Even while nothing moves, odd for every animation frame.
uint32_t revisionOf(State state, uint32_t shownMs) {
  if (state == State::kRunning || heldFor) return millis() / kFrameMs * 2 + 1;
  const Settings s = settings::get();
  return (((shownMs * 31 + static_cast<uint32_t>(state)) * 31 + preset) * 31 + s.presets * 8 + s.rocket) * 2;
}

// Most frames move only the picture in the middle. The rest follows once per second.
class Redraw {
 public:
  bool all(bool force, uint32_t seconds, State state) {
    const bool result = force || seconds != seconds_ || state != state_ || heldFor || held_;
    seconds_ = seconds;
    state_ = state;
    held_ = heldFor;
    return result;
  }

 private:
  uint32_t seconds_ = 0;
  State state_ = State::kIdle;
  bool held_ = false;
};

}  // namespace

namespace rocket_screen {

bool enabled() { return settings::get().timers; }

// ------------------------------------------------------------------ stopwatch

uint32_t stopwatchRevision(const PageContext& c) { return revisionOf(c.timers.stopwatch, c.timers.stopwatchMs); }

void drawStopwatch(lgfx::LovyanGFX& gfx, const PageContext& c, bool fullRedraw) {
  static Redraw redraw;
  const uint32_t seconds = c.timers.stopwatchMs / 1000;
  const bool all = redraw.all(fullRedraw || c.timers.stopwatch != State::kRunning, seconds, c.timers.stopwatch);
  char text[16];
  timers::format(text, sizeof(text), seconds, true);
  const int color = settings::get().rocket;
  band::render(gfx, all ? 0 : 68, all ? 170 : 152,
               [&](Painter& p) { paintStopwatch(p, c.timers, text, color); });
}

bool stopwatchHold(uint32_t held) {
  const bool idle = timers::status().stopwatch == State::kIdle;
  heldFor = held;
  if (held < (idle ? kActMs : kResetMs)) return false;
  idle ? timers::toggleStopwatch(held) : timers::resetStopwatch();
  heldFor = 0;
  return true;
}

bool stopwatchRelease(uint32_t held) {
  heldFor = 0;
  if (held < kActMs) return true;
  timers::toggleStopwatch(held);
  return false;
}

// ------------------------------------------------------------------ countdown

uint32_t countdownRevision(const PageContext& c) { return revisionOf(c.timers.countdown, c.timers.countdownMs); }

void drawCountdown(lgfx::LovyanGFX& gfx, const PageContext& c, bool fullRedraw) {
  static Redraw redraw;
  const bool idle = c.timers.countdown == State::kIdle;
  if (preset >= presetCount()) preset = 0;
  const uint32_t seconds = idle ? presetMinutes(preset) * 60 : timers::secondsLeft(c.timers.countdownMs);
  const float progress = idle || !c.timers.totalMs ? 0 : 1 - static_cast<float>(c.timers.countdownMs) / c.timers.totalMs;
  const bool all = redraw.all(fullRedraw || c.timers.countdown != State::kRunning, seconds, c.timers.countdown);
  char text[16];
  timers::format(text, sizeof(text), seconds, false);
  const int color = settings::get().rocket;
  band::render(gfx, all ? 0 : 74, all ? 170 : 124,
               [&](Painter& p) { paintCountdown(p, c.timers, text, progress, color); });
}

bool countdownHold(uint32_t held) {
  const bool idle = timers::status().countdown == State::kIdle;
  heldFor = held;
  if (held < (idle ? kActMs : kResetMs)) return false;
  idle ? timers::startCountdown(presetMinutes(preset) * 60, held) : timers::cancelCountdown();
  heldFor = 0;
  return true;
}

bool countdownRelease(uint32_t held) {
  heldFor = 0;
  if (held >= kActMs) {
    timers::toggleCountdown(held);
    return false;
  }
  if (timers::status().countdown != State::kIdle) return true;
  if (++preset < presetCount()) return false;
  preset = 0;  // after the last time comes the next page
  return true;
}

// ------------------------------------------------------------------ the end

uint32_t finaleRevision(const PageContext& c) {
  return c.timers.doneMs < kShowMs ? c.timers.doneMs / kFrameMs * 2 + 1 : c.timers.doneMs / 60000 * 2;
}

void drawFinale(lgfx::LovyanGFX& gfx, const PageContext& c) {
  static constexpr uint8_t kShapes[][7] = {
      {0b0110110, 0b1111111, 0b1111111, 0b1111111, 0b0111110, 0b0011100, 0b0001000},   // heart
      {0b0001000, 0b0011100, 0b0111110, 0b1111111, 0b0111110, 0b0011100, 0b0001000},   // diamond
      {0b0001000, 0b0001000, 0b1111111, 0b0111110, 0b0011100, 0b0110110, 0b1100011}};  // star
  static constexpr uint32_t kGlow[][2] = {{0xff5a7a, 0xffd0d8}, {0x5fe3ea, 0xe6fdff}, {0xffe14a, 0xfff8d0}};
  const bool show = c.timers.doneMs < kShowMs;
  const float t = c.timers.doneMs / 1000.0f;
  const bool open = t > 0.7f;
  const int color = settings::get().rocket;
  char since[24];
  snprintf(since, sizeof(since), "seit %lu min", static_cast<unsigned long>(c.timers.doneMs / 60000));

  band::render(gfx, 0, 170, [&](Painter& p) {
    p.box(0, 0, 320, 170, kNight);
    block_art::stars(p, 0);
    for (int x = 0; x < 320; x += kTile) {
      block_art::tile(p, Tile::kMoon, x, 146);
      block_art::tile(p, Tile::kMoon, x, 158);
    }
    block_art::chest(p, 136 + (open ? 0 : lroundf(sinf(t * 40)) * 2), 114, 4, open);
    for (int side = 0; show && side < 2; ++side) {
      const float flying = t - 0.7f - side * 1.2f;
      if (flying < 0) continue;
      const int x = side ? 268 : 52, round = flying / 2.4f;
      const float phase = flying - round * 2.4f;
      if (phase < 0.9f) {
        block_art::ship(p, x - 9, 130 - static_cast<int>(phase * 85), 2, flame(), color, true);
        continue;
      }
      const float age = phase - 0.9f, spread = 3 + 8 * (1 - expf(-age * 5));
      const int size = max(0, static_cast<int>(7 - age * 3.6f)), shape = (round + side) % 3;
      for (int j = 0; j < 7; ++j) {
        for (int i = 0; i < 7; ++i) {
          if (!(kShapes[shape][j] >> (6 - i) & 1)) continue;
          p.box(lroundf(x + (i - 3) * spread - size / 2.0f), lroundf(88 + (j - 3) * spread + age * age * 8 - size / 2.0f),
                size, size, kGlow[shape][(i + j) % 2]);
        }
      }
    }
    const bool white = show && static_cast<int>(t * 1.5f) % 2;
    block_art::word(p, "FERTIG!", 158, 10, 5, white ? kWhite : 0xffe14a, 0x6b4a00);
    if (!show) p.text(since, 160, 72, &text_fonts::kSmallBold, textdatum_t::middle_center, kWhite);
  });
}

}  // namespace rocket_screen
