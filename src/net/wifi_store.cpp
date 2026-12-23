#include "net/wifi_store.h"

#include <Preferences.h>

namespace {
constexpr char kNamespace[] = "wifi";
constexpr char kKey[] = "network";
}  // namespace

namespace wifi_store {

bool load(WifiCredentials& out) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, true)) return false;
  const bool ok = prefs.getBytesLength(kKey) == sizeof(out) && prefs.getBytes(kKey, &out, sizeof(out)) == sizeof(out);
  prefs.end();
  if (!ok) return false;
  out.ssid[sizeof(out.ssid) - 1] = '\0';
  out.password[sizeof(out.password) - 1] = '\0';
  return out.ssid[0] != '\0';
}

bool save(const WifiCredentials& credentials) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return false;
  const bool ok = prefs.putBytes(kKey, &credentials, sizeof(credentials)) == sizeof(credentials);
  prefs.end();
  return ok;
}

void clear() {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return;
  prefs.remove(kKey);
  prefs.end();
}

}  // namespace wifi_store
