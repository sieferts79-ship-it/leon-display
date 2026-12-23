#pragma once

#include <stdint.h>

// WLAN connection and Bluetooth setup. Runs in its own task, the UI only reads status().
namespace wifi_prov {

enum class Phase : uint8_t {
  kConnecting,  // trying the stored network after boot
  kSetup,       // Bluetooth setup active, QR code on screen
  kConnected,
  kLost,  // was connected in this session, reconnecting
};

enum class SetupStep : uint8_t {
  kWaiting,        // nobody connected yet
  kPhoneConnected,
  kTesting,        // credentials received, connecting
  kWrongPassword,
  kNotFound,
  kFailed,
  kDone,
};

struct Status {
  Phase phase;
  SetupStep step;
  bool hasStoredNetwork;
  bool phoneConnected;  // the QR code works only while no phone is connected
  char ssid[33];
  char ip[16];
  char deviceName[12];  // "LEON_xxxx"
  char pop[9];
  uint32_t revision;  // changes with every update
};

void begin();
Status status();

// Forget the WLAN and restart into setup.
void resetAndRestart();

#ifdef DEV_CONSOLE
// Pretend the stored WLAN is unreachable for the first seconds after boot.
void simulateOutage(uint32_t seconds);
#endif

}  // namespace wifi_prov
