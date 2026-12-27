#include "settings/settings.h"

#include <Arduino.h>
#include <Preferences.h>

namespace {

constexpr char kNamespace[] = "settings";
SemaphoreHandle_t lock;
Settings current;

}  // namespace

namespace settings {

void begin() {
  lock = xSemaphoreCreateMutex();
  Preferences prefs;
  prefs.begin(kNamespace, false);  // read-write creates the namespace on first use
  if (!prefs.isKey("version")) prefs.putUChar("version", Settings::kVersion);
  if (prefs.isKey("beta")) current.betaChannel = prefs.getBool("beta");
  if (prefs.isKey("place") && prefs.isKey("lat") && prefs.isKey("lon")) {
    prefs.getString("place", current.place, sizeof(current.place));
    current.latitude = prefs.getFloat("lat");
    current.longitude = prefs.getFloat("lon");
  }
  if (prefs.isKey("night")) current.nightMode = prefs.getBool("night");
  if (prefs.isKey("nightFrom")) current.nightFrom = prefs.getUShort("nightFrom");
  if (prefs.isKey("nightTo")) current.nightTo = prefs.getUShort("nightTo");
  if (prefs.isKey("timers")) current.timers = prefs.getBool("timers");
  if (prefs.isKey("presets")) current.presets = prefs.getUShort("presets");
  if (prefs.isKey("rocket")) current.rocket = prefs.getUChar("rocket");
  prefs.end();
}

Settings get() {
  xSemaphoreTake(lock, portMAX_DELAY);
  const Settings copy = current;
  xSemaphoreGive(lock);
  return copy;
}

void set(const Settings& next) {
  xSemaphoreTake(lock, portMAX_DELAY);
  current = next;
  Preferences prefs;
  prefs.begin(kNamespace, false);
  prefs.putBool("beta", next.betaChannel);
  prefs.putString("place", next.place);
  prefs.putFloat("lat", next.latitude);
  prefs.putFloat("lon", next.longitude);
  prefs.putBool("night", next.nightMode);
  prefs.putUShort("nightFrom", next.nightFrom);
  prefs.putUShort("nightTo", next.nightTo);
  prefs.putBool("timers", next.timers);
  prefs.putUShort("presets", next.presets);
  prefs.putUChar("rocket", next.rocket);
  prefs.end();
  xSemaphoreGive(lock);
}

}  // namespace settings
