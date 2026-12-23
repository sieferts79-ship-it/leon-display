#ifdef DEV_CONSOLE

#include "dev/console.h"

#include <Arduino.h>

#include "net/clock.h"
#include "net/ota.h"
#include "net/version.h"
#include "net/wifi_prov.h"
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
  } else if (command == "ota-check") {
    ota::requestCheck();
  } else if (command == "boot-other") {
    ota::bootOtherSlot();
  } else if (command == "test-version") {
    testVersions();
  } else if (command.startsWith("channel ")) {
    Settings next = settings::get();
    next.betaChannel = command.endsWith("beta");
    settings::set(next);
    Serial.printf("[DEV] channel %s\n", next.betaChannel ? "beta" : "stable");
  } else {
    Serial.println("[DEV] commands: status, wifi-reset, outage <seconds>, ota-check, channel beta|stable, boot-other, test-version");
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
