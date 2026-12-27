#include "timer/timers.h"

#include <Arduino.h>
#include <Preferences.h>
#include <esp_timer.h>
#include <sys/time.h>

#include "net/clock.h"

namespace {

using timers::State;

constexpr int64_t kStopwatchMaxMs = 10LL * 60 * 60 * 1000 - 1;  // the display has one digit for hours
constexpr int64_t kDoneShownMs = 30LL * 60 * 1000;               // then the clock comes back
constexpr int64_t kMissedMs = 10LL * 60 * 1000;                  // an end missed while switched off is still shown
constexpr uint8_t kStoredVersion = 1;

// Running times are kept as time of day in NVS, because the uptime starts again at zero.
struct Stored {
  uint8_t version;
  State stopwatch;
  State countdown;
  uint32_t stopwatchMs;
  uint32_t leftMs;
  uint32_t totalMs;
  int64_t stopwatchStart;  // ms since 1970, 0 = time of day was unknown
  int64_t countdownEnd;
};

SemaphoreHandle_t lock;
Stored stored = {};

State stopwatch = State::kIdle;
int64_t stopwatchStart = 0;  // uptime; moved forward by every pause
int64_t stopwatchMs = 0;     // while paused
State countdown = State::kIdle;
int64_t countdownEnd = 0;    // uptime
int64_t leftMs = 0;          // while paused
int64_t totalMs = 0;

bool restoreStopwatch = false;  // was running before the restart, waits for the time of day
bool restoreCountdown = false;
bool saveAgain = false;         // saved without time of day

class Guard {
 public:
  Guard() { xSemaphoreTake(lock, portMAX_DELAY); }
  ~Guard() { xSemaphoreGive(lock); }
};

int64_t uptime() { return esp_timer_get_time() / 1000; }

// 0 while unknown
int64_t timeOfDay() {
  struct tm t;
  if (!net_clock::now(t)) return 0;
  timeval tv;
  gettimeofday(&tv, nullptr);
  return tv.tv_sec * 1000LL + tv.tv_usec / 1000;
}

void save() {
  const int64_t now = uptime(), day = timeOfDay();
  saveAgain = !day && (stopwatch == State::kRunning || countdown == State::kRunning);
  stored.version = kStoredVersion;
  if (!restoreStopwatch) {
    stored.stopwatch = stopwatch;
    stored.stopwatchMs = stopwatchMs;
    stored.stopwatchStart = day ? day - (now - stopwatchStart) : 0;
  }
  if (!restoreCountdown) {
    stored.countdown = countdown;
    stored.leftMs = leftMs;
    stored.totalMs = totalMs;
    stored.countdownEnd = day ? day + (countdownEnd - now) : 0;
  }
  Preferences prefs;
  prefs.begin("timers", false);
  if (prefs.putBytes("state", &stored, sizeof(stored)) != sizeof(stored)) Serial.println("[TIMER] saving failed");
  prefs.end();
}

void restoreRunning(int64_t day) {
  const int64_t now = uptime();
  if (restoreStopwatch) {
    restoreStopwatch = false;
    const int64_t elapsed = day - stored.stopwatchStart;
    if (stored.stopwatchStart && elapsed >= 0 && elapsed < kStopwatchMaxMs) {
      stopwatch = State::kRunning;
      stopwatchStart = now - elapsed;
    }
  }
  if (restoreCountdown) {
    restoreCountdown = false;
    const int64_t left = stored.countdownEnd - day;
    if (stored.countdownEnd && left > -kMissedMs && left <= stored.totalMs) {
      countdown = left > 0 ? State::kRunning : State::kDone;
      countdownEnd = now + left;
      totalMs = stored.totalMs;
    }
  }
  Serial.printf("[TIMER] restored, stopwatch %d, countdown %d\n", static_cast<int>(stopwatch),
                static_cast<int>(countdown));
}

}  // namespace

namespace timers {

void begin() {
  lock = xSemaphoreCreateMutex();
  Preferences prefs;
  prefs.begin("timers", false);
  const bool valid = prefs.isKey("state") && prefs.getBytesLength("state") == sizeof(stored) &&
                     prefs.getBytes("state", &stored, sizeof(stored)) == sizeof(stored) &&
                     stored.version == kStoredVersion;
  prefs.end();
  if (!valid) {
    stored = {};
    return;
  }
  if (stored.stopwatch == State::kPaused) {
    stopwatch = State::kPaused;
    stopwatchMs = stored.stopwatchMs;
  }
  if (stored.countdown == State::kPaused) {
    countdown = State::kPaused;
    leftMs = stored.leftMs;
    totalMs = stored.totalMs;
  }
  restoreStopwatch = stored.stopwatch == State::kRunning;
  restoreCountdown = stored.countdown == State::kRunning;
}

void update() {
  Guard guard;
  const int64_t now = uptime();
  if (restoreStopwatch || restoreCountdown || saveAgain) {
    if (const int64_t day = timeOfDay()) {
      if (restoreStopwatch || restoreCountdown) restoreRunning(day);
      if (saveAgain) save();
    }
  }
  if (stopwatch == State::kRunning && now - stopwatchStart > kStopwatchMaxMs) {
    stopwatch = State::kPaused;
    stopwatchMs = kStopwatchMaxMs;
    save();
  }
  if (countdown == State::kRunning && now >= countdownEnd) {
    countdown = State::kDone;
    Serial.println("[TIMER] countdown finished");
  }
  if (countdown == State::kDone && now - countdownEnd > kDoneShownMs) {
    countdown = State::kIdle;
    save();
  }
}

Status status() {
  Guard guard;
  const int64_t now = uptime();
  Status s = {};
  s.stopwatch = stopwatch;
  if (stopwatch == State::kRunning) s.stopwatchMs = now - stopwatchStart;
  if (stopwatch == State::kPaused) s.stopwatchMs = stopwatchMs;
  s.countdown = countdown;
  s.totalMs = totalMs;
  if (countdown == State::kRunning) s.countdownMs = max<int64_t>(0, countdownEnd - now);
  if (countdown == State::kPaused) s.countdownMs = leftMs;
  if (countdown == State::kDone) s.doneMs = now - countdownEnd;
  return s;
}

bool busy() {
  Guard guard;
  return stopwatch == State::kRunning || countdown == State::kRunning || restoreStopwatch || restoreCountdown;
}

void toggleStopwatch(uint32_t agoMs) {
  Guard guard;
  restoreStopwatch = false;
  const int64_t at = uptime() - agoMs;
  if (stopwatch == State::kRunning) {
    stopwatchMs = max<int64_t>(0, at - stopwatchStart);
    stopwatch = State::kPaused;
  } else {
    stopwatchStart = at - (stopwatch == State::kPaused ? stopwatchMs : 0);
    stopwatch = State::kRunning;
  }
  save();
}

void resetStopwatch() {
  Guard guard;
  restoreStopwatch = false;
  stopwatch = State::kIdle;
  stopwatchMs = 0;
  save();
}

void startCountdown(uint32_t seconds, uint32_t agoMs) {
  Guard guard;
  restoreCountdown = false;
  totalMs = seconds * 1000LL;
  countdownEnd = uptime() - agoMs + totalMs;
  countdown = State::kRunning;
  save();
}

void toggleCountdown(uint32_t agoMs) {
  Guard guard;
  const int64_t at = uptime() - agoMs;
  if (countdown == State::kRunning) {
    leftMs = min(totalMs, countdownEnd - at);
    countdown = State::kPaused;
  } else if (countdown == State::kPaused) {
    countdownEnd = at + leftMs;
    countdown = State::kRunning;
  } else {
    return;
  }
  save();
}

void cancelCountdown() {
  Guard guard;
  restoreCountdown = false;
  countdown = State::kIdle;
  save();
}

void format(char* out, size_t size, uint32_t seconds, bool hours) {
  const unsigned h = seconds / 3600, m = seconds / 60 % 60, s = seconds % 60;
  if (h || hours) {
    snprintf(out, size, "%u:%02u:%02u", h, m, s);
  } else {
    snprintf(out, size, "%u:%02u", m, s);
  }
}

}  // namespace timers
