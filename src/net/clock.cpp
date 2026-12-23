#include "net/clock.h"

#include <Arduino.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <esp_sntp.h>

namespace {
constexpr char kTimezone[] = "CET-1CEST,M3.5.0,M10.5.0/3";
constexpr time_t kPlausible = 1767225600;  // 2026-01-01, the clock starts at 1970

// A request sent before the WLAN is up is lost, and the retries come ever more slowly.
void onGotIp(void*, esp_event_base_t, int32_t, void*) { esp_sntp_restart(); }

void onSynced(struct timeval*) { Serial.printf("[TIME] synchronised, uptime %lu s\n", millis() / 1000); }

}  // namespace

namespace net_clock {

void begin() {
  sntp_set_time_sync_notification_cb(onSynced);
  configTzTime(kTimezone, "de.pool.ntp.org", "pool.ntp.org");
  const esp_err_t err = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, onGotIp, nullptr);
  if (err != ESP_OK) Serial.printf("[TIME] event handler failed: %s\n", esp_err_to_name(err));
}

bool now(struct tm& out) {
  const time_t t = time(nullptr);
  if (t < kPlausible) return false;
  localtime_r(&t, &out);
  return true;
}

}  // namespace net_clock
