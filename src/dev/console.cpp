#ifdef DEV_CONSOLE

#include "dev/console.h"

#include <Arduino.h>
#include <esp_wifi.h>
#include <sys/time.h>

#include "net/clock.h"
#include "net/ota.h"
#include "net/version.h"
#include "net/wifi_prov.h"
#include "screens/clock_screen.h"
#include "settings/settings.h"

namespace {

void testVersions() {
  struct Case {
    const char* candidate;
    const char* installed;
    bool newer;
  };
  static const Case cases[] = {
      {"v0.1.1", "v0.1.0", true},          {"v0.1.0", "v0.1.0", false},         {"v0.1.0", "v0.1.1", false},
      {"v0.10.0", "v0.9.9", true},         {"v1.0.0", "v0.99.99", true},        {"v0.2.0-beta.1", "v0.1.0", true},
      {"v0.2.0-beta.1", "v0.2.0", false},  {"v0.2.0", "v0.2.0-beta.3", true},   {"v0.2.0-beta.10", "v0.2.0-beta.9", true},
      {"v0.2.0-beta.2", "v0.2.0-beta.2", false}, {"v0.1.0", "18db114", true},   {"nonsense", "v0.1.0", false},
      {"", "v0.1.0", false},               {"v1.2", "v0.1.0", false},           {"v1.2.3x", "v0.1.0", false},
  };
  int failed = 0;
  for (const Case& c : cases) {
    if (version::isNewer(c.candidate, c.installed) == c.newer) continue;
    ++failed;
    Serial.printf("[DEV] version test failed: %s over %s\n", c.candidate, c.installed);
  }
  Serial.printf("[DEV] version tests: %d failed\n", failed);
}

// Both daylight saving switches of 2026 and 2027, and a new year.
void testTimezone() {
  struct Case {
    time_t utc;
    int hour, minute, dst;
  };
  static const Case cases[] = {
      {1774745999, 1, 59, 0},
      {1774746000, 3, 0, 1},
      {1792889999, 2, 59, 1},
      {1792890000, 2, 0, 0},
      {1806195599, 1, 59, 0},
      {1806195600, 3, 0, 1},
      {1824944399, 2, 59, 1},
      {1824944400, 2, 0, 0},
      {1798758000, 0, 0, 0},
  };
  int failed = 0;
  for (const Case& c : cases) {
    struct tm t;
    localtime_r(&c.utc, &t);
    if (t.tm_hour == c.hour && t.tm_min == c.minute && t.tm_isdst == c.dst) continue;
    ++failed;
    Serial.printf("[DEV] timezone test failed: %lld gives %02d:%02d\n", static_cast<long long>(c.utc), t.tm_hour,
                  t.tm_min);
  }
  Serial.printf("[DEV] timezone tests: %d of %u failed\n", failed, sizeof(cases) / sizeof(cases[0]));
}

// The clock screen as hex dump, one RGB332 byte per pixel, because the panel cannot be read back.
void dumpClock() {
  LGFX_Sprite canvas;
  canvas.setColorDepth(8);
  if (!canvas.createSprite(320, 170)) {
    Serial.println("[DEV] not enough memory for the screenshot");
    return;
  }
  struct tm t;
  const bool valid = net_clock::now(t);
  clock_screen::draw(canvas, valid ? &t : nullptr, wifi_prov::status().phase == wifi_prov::Phase::kLost, true);
  const auto* pixels = static_cast<const uint8_t*>(canvas.getBuffer());
  for (int y = 0; y < 170; ++y) {
    Serial.print("[SHOT] ");
    for (int x = 0; x < 320; ++x) Serial.printf("%02x", pixels[y * 320 + x]);
    Serial.println();
    feedLoopWDT();
  }
}

void execute(const String& command) {
  if (command == "status") {
    const auto s = wifi_prov::status();
    Serial.printf("[DEV] phase %d, step %d, stored %d, ip %s, uptime %lu s, heap %u, lowest %u, largest %u\n",
                  static_cast<int>(s.phase), static_cast<int>(s.step), s.hasStoredNetwork, s.ip[0] ? s.ip : "-",
                  millis() / 1000, ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap());
    struct tm t;
    if (net_clock::now(t)) Serial.printf("[DEV] local time %02d:%02d:%02d\n", t.tm_hour, t.tm_min, t.tm_sec);
  } else if (command == "wifi-reset") {
    wifi_prov::resetAndRestart();
  } else if (command.startsWith("outage ")) {
    wifi_prov::simulateOutage(command.substring(7).toInt());
  } else if (command == "wifi-drop") {
    esp_wifi_disconnect();  // the WLAN module reconnects by itself
  } else if (command == "ota-check") {
    ota::requestCheck();
  } else if (command == "boot-other") {
    ota::bootOtherSlot();
  } else if (command == "test-version") {
    testVersions();
  } else if (command == "test-timezone") {
    testTimezone();
  } else if (command.startsWith("set-time ")) {
    // UTC seconds, until the next NTP answer
    const timeval tv = {static_cast<time_t>(command.substring(9).toInt()), 0};
    settimeofday(&tv, nullptr);
  } else if (command == "screenshot") {
    dumpClock();
  } else if (command.startsWith("channel ")) {
    Settings next = settings::get();
    next.betaChannel = command.endsWith("beta");
    settings::set(next);
    Serial.printf("[DEV] channel %s\n", next.betaChannel ? "beta" : "stable");
  } else {
    Serial.println("[DEV] commands: status, wifi-reset, outage <seconds>, wifi-drop, ota-check, channel beta|stable, boot-other, test-version, "
                   "test-timezone, set-time <utc seconds>, screenshot");
  }
}

}  // namespace

namespace dev_console {

void update() {
  static String input;
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (input.length()) execute(input);
      input = "";
    } else if (input.length() < 40) {
      input += c;
    }
  }
}

}  // namespace dev_console

#endif
