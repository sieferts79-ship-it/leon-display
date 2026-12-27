#ifdef DEV_CONSOLE

#include "dev/console.h"

#include <Arduino.h>
#include <esp_wifi.h>
#include <sys/time.h>

#include "display/night_mode.h"
#include "display/umlaut_font.h"
#include "input/button.h"
#include "net/clock.h"
#include "net/ota.h"
#include "net/version.h"
#include "net/weather.h"
#include "net/wifi_prov.h"
#include "screens/clock_screen.h"
#include "screens/page.h"
#include "screens/rocket_screen.h"
#include "screens/weather_icon.h"
#include "settings/settings.h"
#include "timer/timers.h"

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

void testNightWindow() {
  struct Case {
    int minute, from, to;
    bool night;
  };
  static const Case cases[] = {
      {1259, 1260, 390, false}, {1260, 1260, 390, true}, {0, 1260, 390, true},     {389, 1260, 390, true},
      {390, 1260, 390, false},  {720, 1260, 390, false}, {60, 30, 90, true},       {90, 30, 90, false},
      {20, 30, 90, false},      {600, 600, 600, false},
  };
  int failed = 0;
  for (const Case& c : cases) failed += night_mode::inWindow(c.minute, c.from, c.to) != c.night;
  Serial.printf("[DEV] night window tests: %d of %u failed\n", failed, sizeof(cases) / sizeof(cases[0]));
}

void drawAllIcons(lgfx::LovyanGFX& gfx) {
  static const uint8_t codes[] = {0, 2, 3, 45, 61, 73, 95};
  gfx.fillScreen(TFT_BLACK);
  int i = 0;
  for (uint8_t code : codes) {
    weather_icon::draw(gfx, code, true, 30 + (i % 5) * 62, 30 + (i / 5) * 60, 50);
    ++i;
  }
  for (uint8_t code : {0, 2}) {
    weather_icon::draw(gfx, code, false, 30 + (i % 5) * 62, 30 + (i / 5) * 60, 50);
    ++i;
  }
  gfx.setTextDatum(textdatum_t::middle_center);
  gfx.setTextColor(TFT_WHITE);
  gfx.setFont(&text_fonts::kSmall);
  gfx.drawString("Äpfel Öl Übung äöü Straße -7° Café", 160, 130);
  gfx.setFont(&text_fonts::kSmallBold);
  gfx.drawString("Köln München ÄÖÜ äöüß -12 °C", 160, 155);
}

// A page as hex dump, because the panel cannot be read back. Each line of pixels is a list of
// runs: length minus one and RGB332 colour, one byte each.
void screenshot(const String& name) {
  LGFX_Sprite canvas;
  canvas.setColorDepth(8);
  if (!canvas.createSprite(320, 170)) {
    Serial.println("[DEV] not enough memory for the screenshot");
    return;
  }
  bool found = name == "icons";
  if (found) drawAllIcons(canvas);
  if (name == "night") {
    clock_screen::drawNight(canvas, pages::context(), true);
    found = true;
  }
  if (name == "finale") {
    rocket_screen::drawFinale(canvas, pages::context());
    found = true;
  }
  for (int i = 0; i < pages::count(); ++i) {
    if (name != pages::at(i).name) continue;
    pages::at(i).draw(canvas, pages::context(), true);
    found = true;
  }
  if (!found) {
    Serial.println("[DEV] unknown page");
    return;
  }
  const auto* pixels = static_cast<const uint8_t*>(canvas.getBuffer());
  for (int y = 0; y < 170; ++y) {
    String line = "[SHOT] ";
    const uint8_t* row = pixels + y * 320;
    char hex[5];
    for (int x = 0, run; x < 320; x += run) {
      for (run = 1; run < 256 && x + run < 320 && row[x + run] == row[x];) ++run;
      snprintf(hex, sizeof(hex), "%02x%02x", run - 1, row[x]);
      line += hex;
    }
    Serial.println(line);
    feedLoopWDT();
  }
}

uint32_t frames = 0, frameMicros = 0, slowestFrame = 0, framesSince = 0;

// Since the last call of this command
void printFrames() {
  const uint32_t now = millis();
  Serial.printf("[DEV] %lu frames in %lu ms, average %lu us, slowest %lu us\n", frames, now - framesSince,
                frames ? frameMicros / frames : 0, slowestFrame);
  frames = frameMicros = slowestFrame = 0;
  framesSince = now;
}

void printTimers() {
  const auto t = timers::status();
  Serial.printf("[DEV] stopwatch %d %lu ms, countdown %d %lu of %lu ms, done %lu ms, busy %d\n",
                static_cast<int>(t.stopwatch), t.stopwatchMs, static_cast<int>(t.countdown), t.countdownMs, t.totalMs,
                t.doneMs, timers::busy());
}

// "52.52 13.41 Berlin"
void setPlace(const String& text) {
  Settings next = settings::get();
  if (sscanf(text.c_str(), "%f %f %39[^\n]", &next.latitude, &next.longitude, next.place) == 3) settings::set(next);
}

void execute(const String& command, Button& button) {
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
  } else if (command == "restart") {
    esp_restart();  // keeps the time, like after an update
  } else if (command == "press") {
    button.simulateHold(100);
  } else if (command.startsWith("hold ")) {
    button.simulateHold(command.substring(5).toInt());
  } else if (command == "frames") {
    printFrames();
  } else if (command == "timers") {
    printTimers();
  } else if (command.startsWith("countdown ")) {
    timers::startCountdown(command.substring(10).toInt());
  } else if (command.startsWith("stopwatch-from ")) {
    timers::resetStopwatch();
    timers::toggleStopwatch(command.substring(15).toInt() * 1000);
  } else if (command.startsWith("page ")) {
    pages::request(command.substring(5).c_str());
  } else if (command == "test-night") {
    testNightWindow();
  } else if (command == "test-timezone") {
    testTimezone();
  } else if (command.startsWith("set-time ")) {
    // UTC seconds, until the next NTP answer
    const timeval tv = {static_cast<time_t>(command.substring(9).toInt()), 0};
    settimeofday(&tv, nullptr);
  } else if (command.startsWith("screenshot ")) {
    screenshot(command.substring(11));
  } else if (command.startsWith("place ")) {
    setPlace(command.substring(6));
  } else if (command.startsWith("weather-fail ")) {
    weather::simulateFailure(command.endsWith("on"));
  } else if (command.startsWith("channel ")) {
    Settings next = settings::get();
    next.betaChannel = command.endsWith("beta");
    settings::set(next);
    Serial.printf("[DEV] channel %s\n", next.betaChannel ? "beta" : "stable");
  } else {
    Serial.println("[DEV] commands: status, wifi-reset, outage <seconds>, wifi-drop, ota-check, channel beta|stable, boot-other, test-version, "
                   "test-timezone, test-night, restart, press, hold <ms>, timers, frames, countdown <seconds>, stopwatch-from <seconds>, page <name>, set-time <utc seconds>, "
                   "screenshot <page>|icons|night|finale, place <lat> <lon> <name>, weather-fail on|off");
  }
}

}  // namespace

namespace dev_console {

void countFrame(uint32_t micros) {
  ++frames;
  frameMicros += micros;
  slowestFrame = max(slowestFrame, micros);
}

void update(Button& button) {
  static String input;
  while (Serial.available()) {
    const char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (input.length()) execute(input, button);
      input = "";
    } else if (input.length() < 80) {
      input += c;
    }
  }
}

}  // namespace dev_console

#endif
