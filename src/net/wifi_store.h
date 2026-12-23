#pragma once

// The last WLAN that worked, kept in our own NVS namespace. Espressif's provisioning
// overwrites the driver's copy before it knows whether new credentials work, so a
// mistyped password would otherwise lose the old network.
struct WifiCredentials {
  char ssid[33];
  char password[65];
};

namespace wifi_store {

bool load(WifiCredentials& out);
bool save(const WifiCredentials& credentials);
void clear();

}  // namespace wifi_store
