#ifdef DEV_CONSOLE

#include "dev/console.h"

#include <Arduino.h>

#include "net/wifi_prov.h"

namespace {

void execute(const String& command) {
  if (command == "status") {
    const auto s = wifi_prov::status();
    Serial.printf("[DEV] phase %d, step %d, stored %d, ip %s, uptime %lu s, heap %u, lowest %u, largest %u\n",
                  static_cast<int>(s.phase), static_cast<int>(s.step), s.hasStoredNetwork, s.ip[0] ? s.ip : "-",
                  millis() / 1000, ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap());
  } else if (command == "wifi-reset") {
    wifi_prov::resetAndRestart();
  } else if (command.startsWith("outage ")) {
    wifi_prov::simulateOutage(command.substring(7).toInt());
  } else {
    Serial.println("[DEV] commands: status, wifi-reset, outage <seconds>");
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
