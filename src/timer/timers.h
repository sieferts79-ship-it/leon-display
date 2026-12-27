#pragma once

#include <stddef.h>
#include <stdint.h>

// Stopwatch and countdown. Both keep running in the background and survive a restart or a
// power cut, as soon as the time of day is known again. Safe to call from any task.
namespace timers {

enum class State : uint8_t { kIdle, kRunning, kPaused, kDone };  // kDone: countdown only

struct Status {
  State stopwatch;
  uint32_t stopwatchMs;
  State countdown;
  uint32_t countdownMs;  // left
  uint32_t totalMs;
  uint32_t doneMs;       // since the countdown ended
};

constexpr uint32_t kMaxMinutes = 180;

void begin();
// Detects the end of the countdown. Call from the main loop.
void update();
Status status();
// Something is counting right now, so this is no time for an automatic update.
bool busy();

// agoMs: how long ago the button went down. Time counts from there, not from its release.
void toggleStopwatch(uint32_t agoMs = 0);
void resetStopwatch();
void startCountdown(uint32_t seconds, uint32_t agoMs = 0);
void toggleCountdown(uint32_t agoMs = 0);
// Stops a countdown and also ends the show after it.
void cancelCountdown();

// "5:00", from one hour on "1:05:00"; the stopwatch always shows hours.
void format(char* out, size_t size, uint32_t seconds, bool hours);
// A started second counts as left, so 5 minutes begin with "5:00" and end with "0:01".
constexpr uint32_t secondsLeft(uint32_t ms) { return (ms + 999) / 1000; }

}  // namespace timers
