#include "net/weather.h"

#include <Arduino.h>
#include <ArduinoJson.h>

#include "net/clock.h"
#include "net/http.h"
#include "net/ota.h"
#include "net/wifi_prov.h"
#include "settings/settings.h"

namespace {

constexpr uint32_t kIntervalMs = 30 * 60 * 1000;
constexpr uint32_t kFirstRetryMs = 60 * 1000;
constexpr uint32_t kMaxRetryMs = 15 * 60 * 1000;
constexpr int kDays = sizeof(weather::Status::days) / sizeof(weather::Day);

SemaphoreHandle_t statusLock;
TaskHandle_t task;
weather::Status shared = {};
volatile bool failOnPurpose = false;

template <typename Change>
void updateStatus(Change change) {
  xSemaphoreTake(statusLock, portMAX_DELAY);
  change(shared);
  ++shared.revision;
  xSemaphoreGive(statusLock);
}

bool ready() {
  if (wifi_prov::status().phase != wifi_prov::Phase::kConnected) return false;
  // Two encrypted connections at once would need too much memory during an update.
  const auto update = ota::status().phase;
  if (update == ota::Phase::kInstalling || update == ota::Phase::kRestarting) return false;
  struct tm now;
  return net_clock::now(now);
}

int parseDate(const char* text) {
  int y, m, d;
  return sscanf(text, "%d-%d-%d", &y, &m, &d) == 3 ? y * 10000 + m * 100 + d : 0;
}

bool fetch(const Settings& place, weather::Status& out) {
  char url[360];
  snprintf(url, sizeof(url),
           "https://%s/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,weather_code,is_day"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
           "&timezone=auto&forecast_days=%d",
           failOnPurpose ? "weather.invalid" : "api.open-meteo.com", place.latitude, place.longitude, kDays);
  http::Client client = http::open(url);
  if (!client) return false;
  JsonDocument doc;
  http::BodyReader body(client.get());
  if (const DeserializationError err = deserializeJson(doc, body)) {
    Serial.printf("[WX] answer unreadable: %s\n", err.c_str());
    return false;
  }
  JsonObjectConst current = doc["current"], daily = doc["daily"];
  if (!current["temperature_2m"].is<float>() || !current["weather_code"].is<int>()) {
    Serial.println("[WX] answer incomplete");
    return false;
  }
  out.temperature = lroundf(current["temperature_2m"].as<float>());
  out.code = current["weather_code"];
  out.daylight = (current["is_day"] | 1) != 0;
  for (int i = 0; i < kDays; ++i) {
    weather::Day day;
    if (daily["temperature_2m_max"][i].is<float>() && daily["temperature_2m_min"][i].is<float>()) {
      day.date = parseDate(daily["time"][i] | "");
      day.code = daily["weather_code"][i] | 3;
      day.high = lroundf(daily["temperature_2m_max"][i].as<float>());
      day.low = lroundf(daily["temperature_2m_min"][i].as<float>());
      day.rain = daily["precipitation_probability_max"][i] | -1;
    }
    out.days[i] = day;
  }
  out.valid = true;
  out.failed = false;
  out.fetchedAt = time(nullptr);
  strlcpy(out.place, place.place, sizeof(out.place));
  return true;
}

void run(void*) {
  Settings place;
  bool havePlace = false;
  uint32_t lastTry = 0;
  uint32_t waitMs = 0;
  uint32_t retryMs = kFirstRetryMs;
  while (true) {
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000))) waitMs = 0;
    const Settings wanted = settings::get();
    if (!havePlace || wanted.latitude != place.latitude || wanted.longitude != place.longitude ||
        strcmp(wanted.place, place.place) != 0) {
      place = wanted;
      havePlace = true;
      waitMs = 0;
      retryMs = kFirstRetryMs;
      updateStatus([&](weather::Status& s) {
        s.valid = s.failed = false;
        strlcpy(s.place, place.place, sizeof(s.place));
      });
    }
    if (millis() - lastTry < waitMs || !ready()) continue;
    weather::Status next = {};
    const bool ok = fetch(place, next);
    lastTry = millis();
    if (ok) {
      Serial.printf("[WX] %d degrees, code %d, free heap %u, stack left %u\n", next.temperature, next.code,
                    ESP.getFreeHeap(), uxTaskGetStackHighWaterMark(nullptr));
      waitMs = kIntervalMs;
      retryMs = kFirstRetryMs;
      updateStatus([&](weather::Status& s) {
        next.revision = s.revision;
        s = next;
      });
    } else {
      Serial.printf("[WX] failed, next try in %lu s\n", retryMs / 1000);
      waitMs = retryMs;
      retryMs = min(retryMs * 2, kMaxRetryMs);
      updateStatus([](weather::Status& s) { s.failed = true; });
    }
  }
}

}  // namespace

namespace weather {

void begin() {
  statusLock = xSemaphoreCreateMutex();
  xTaskCreatePinnedToCore(run, "weather", 10240, nullptr, 1, &task, 1);
}

Status status() {
  xSemaphoreTake(statusLock, portMAX_DELAY);
  const Status copy = shared;
  xSemaphoreGive(statusLock);
  return copy;
}

#ifdef DEV_CONSOLE
void simulateFailure(bool on) {
  failOnPurpose = on;
  xTaskNotifyGive(task);
}
#endif

}  // namespace weather
