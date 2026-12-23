#include "screens/info_screen.h"

#include <Arduino.h>
#include <esp_timer.h>
#include <esp_wifi.h>

#include "display/umlaut_font.h"
#include "net/wifi_prov.h"

namespace {

constexpr int kRefreshSeconds = 5;
constexpr int kLabelX = 8;
constexpr int kValueX = 96;

uint32_t uptimeSeconds() { return esp_timer_get_time() / 1000000; }  // millis() starts over after 49 days

const char* describeSignal(int rssi) {
  if (rssi >= -60) return "sehr gut";
  if (rssi >= -70) return "gut";
  if (rssi >= -80) return "schwach";
  return "sehr schwach";
}

void drawRow(lgfx::LovyanGFX& gfx, int y, const char* label, const char* value) {
  gfx.setTextPadding(0);
  gfx.setFont(&text_fonts::kSmall);
  gfx.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  gfx.drawString(label, kLabelX, y);
  gfx.setTextPadding(gfx.width() - kValueX);  // clears what a longer value left behind
  gfx.setFont(&text_fonts::kSmallBold);
  gfx.setTextColor(TFT_WHITE, TFT_BLACK);
  gfx.drawString(value, kValueX, y);
}

}  // namespace

namespace info_screen {

uint32_t revision(const PageContext&) { return uptimeSeconds() / kRefreshSeconds; }

void draw(lgfx::LovyanGFX& gfx, const PageContext&, bool fullRedraw) {
  if (fullRedraw) gfx.fillScreen(TFT_BLACK);
  gfx.setTextDatum(textdatum_t::middle_left);
  drawRow(gfx, 13, "Version", FW_VERSION);
  drawRow(gfx, 36, "Browser", "leon.local");

  const auto wifi = wifi_prov::status();
  const bool online = wifi.phase == wifi_prov::Phase::kConnected;
  drawRow(gfx, 59, "Adresse", online ? wifi.ip : "WLAN weg");

  char text[40] = "--";
  wifi_ap_record_t ap;
  if (online && esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
    snprintf(text, sizeof(text), "%s (%d dBm)", describeSignal(ap.rssi), ap.rssi);
  }
  drawRow(gfx, 82, "Signal", text);

  const uint32_t up = uptimeSeconds();
  if (up >= 86400) {
    snprintf(text, sizeof(text), "%lu T %lu Std %lu Min", up / 86400, up / 3600 % 24, up / 60 % 60);
  } else {
    snprintf(text, sizeof(text), "%lu Std %lu Min", up / 3600, up / 60 % 60);
  }
  drawRow(gfx, 105, "Läuft seit", text);

  snprintf(text, sizeof(text), "%u KB frei", ESP.getFreeHeap() / 1024);
  drawRow(gfx, 128, "Speicher", text);

  gfx.setTextPadding(0);
  gfx.setTextDatum(textdatum_t::middle_center);
  gfx.setTextColor(TFT_CYAN, TFT_BLACK);
  gfx.drawString("Wünsche? Schreib Stefan!", gfx.width() / 2, 156);
}

}  // namespace info_screen
