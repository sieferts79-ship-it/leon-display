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
  prefs.end();
  xSemaphoreGive(lock);
}

}  // namespace settings
