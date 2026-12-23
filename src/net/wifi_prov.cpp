#include "net/wifi_prov.h"

#include <Arduino.h>
#include <Preferences.h>
#include <esp_bt.h>
#include <esp_event.h>
#include <esp_mac.h>
#include <esp_netif.h>
#include <esp_random.h>
#include <esp_wifi.h>
#include <freertos/event_groups.h>
#include <network_provisioning/manager.h>
#include <network_provisioning/scheme_ble.h>
#include <protocomm_ble.h>

#include "net/wifi_store.h"

// The core frees Bluetooth memory at boot unless this says otherwise. We free it
// ourselves as soon as the WLAN is up.
bool btInUse(void) { return true; }

// From NimBLE's host/ble_gap.h, which the Arduino build does not put on the include path.
extern "C" int ble_gap_terminate(uint16_t conn_handle, uint8_t hci_reason);

namespace {

constexpr char kHostname[] = "leon";
constexpr uint32_t kSetupAfterMs = 2 * 60 * 1000;
constexpr uint32_t kAttemptTimeoutMs = 20 * 1000;
constexpr uint32_t kRetryDelayMs = 3 * 1000;
constexpr uint32_t kBackgroundRetryMs = 30 * 1000;
constexpr uint32_t kTestTimeoutMs = 45 * 1000;
constexpr uint32_t kSetupEndTimeoutMs = 40 * 1000;
// The app needs a few seconds to read the failure before we hang up.
constexpr uint32_t kHangUpAfterFailureMs = 10 * 1000;
constexpr uint32_t kPhoneIdleMs = 5 * 60 * 1000;
constexpr uint8_t kRemoteUserTerminated = 0x13;  // HCI reason for a normal hang-up

constexpr EventBits_t kGotIp = BIT0;
constexpr EventBits_t kDisconnected = BIT1;
constexpr EventBits_t kCredentials = BIT2;
constexpr EventBits_t kTestOk = BIT3;
constexpr EventBits_t kTestFailed = BIT4;
constexpr EventBits_t kSetupEnded = BIT5;
constexpr EventBits_t kPhoneOn = BIT6;
constexpr EventBits_t kPhoneOff = BIT7;
constexpr EventBits_t kAllBits = 0xFF;

using wifi_prov::Phase;
using wifi_prov::SetupStep;

EventGroupHandle_t events;
SemaphoreHandle_t statusLock;
wifi_prov::Status shared = {};

// Written by the event loop before it sets the matching bit, read by the task after it.
WifiCredentials received = {};
volatile uint8_t disconnectReason = 0;
volatile uint16_t phoneHandle = 0;
char eventIp[16] = "";

// Owned by the task.
WifiCredentials stored = {};
bool hasStored = false;
bool attemptRunning = false;
uint32_t attemptAt = 0;  // start of the running attempt, or time of the next one
bool phoneConnected = false;
uint32_t hangUpAt = 0;
bool testing = false;
bool setupSucceeded = false;
uint32_t testStartedAt = 0;
uint32_t bootAt = 0;
uint32_t outageUntil = 0;

bool due(uint32_t at) { return static_cast<int32_t>(millis() - at) >= 0; }

template <typename Change>
void updateStatus(Change change) {
  xSemaphoreTake(statusLock, portMAX_DELAY);
  change(shared);
  ++shared.revision;
  xSemaphoreGive(statusLock);
}

Phase phase() { return wifi_prov::status().phase; }

void setStep(SetupStep step) {
  updateStatus([&](wifi_prov::Status& s) { s.step = step; });
}

bool check(esp_err_t err, const char* what) {
  if (err == ESP_OK) return true;
  Serial.printf("[WIFI] %s failed: %s\n", what, esp_err_to_name(err));
  return false;
}

// ------------------------------------------------------------------ events

void onWifiEvent(void*, esp_event_base_t base, int32_t id, void* data) {
  if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    disconnectReason = static_cast<wifi_event_sta_disconnected_t*>(data)->reason;
    xEventGroupSetBits(events, kDisconnected);
  } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    const auto* e = static_cast<ip_event_got_ip_t*>(data);
    snprintf(eventIp, sizeof(eventIp), IPSTR, IP2STR(&e->ip_info.ip));
    xEventGroupSetBits(events, kGotIp);
  }
}

void onSetupEvent(void*, esp_event_base_t base, int32_t id, void* data) {
  if (base == PROTOCOMM_TRANSPORT_BLE_EVENT) {
    if (id == PROTOCOMM_TRANSPORT_BLE_CONNECTED) {
      phoneHandle = static_cast<protocomm_ble_event_t*>(data)->conn_handle;
      xEventGroupSetBits(events, kPhoneOn);
    }
    if (id == PROTOCOMM_TRANSPORT_BLE_DISCONNECTED) xEventGroupSetBits(events, kPhoneOff);
    return;
  }
  switch (id) {
    case NETWORK_PROV_WIFI_CRED_RECV: {
      const auto* sta = static_cast<wifi_sta_config_t*>(data);
      // The driver fields are not terminated when they are full.
      memset(&received, 0, sizeof(received));
      memcpy(received.ssid, sta->ssid, sizeof(sta->ssid));
      memcpy(received.password, sta->password, sizeof(sta->password));
      xEventGroupSetBits(events, kCredentials);
      break;
    }
    case NETWORK_PROV_WIFI_CRED_SUCCESS:
      xEventGroupSetBits(events, kTestOk);
      break;
    case NETWORK_PROV_WIFI_CRED_FAIL:
      xEventGroupSetBits(events, kTestFailed);
      break;
    case NETWORK_PROV_END:
      xEventGroupSetBits(events, kSetupEnded);
      break;
    default:
      break;
  }
}

// ------------------------------------------------------------------ connection

void startAttempt() {
  wifi_config_t cfg = {};
  memcpy(cfg.sta.ssid, stored.ssid, sizeof(cfg.sta.ssid));
  memcpy(cfg.sta.password, stored.password, sizeof(cfg.sta.password));
  if (!due(outageUntil)) strlcpy(reinterpret_cast<char*>(cfg.sta.ssid), "leon-test-outage", sizeof(cfg.sta.ssid));
  cfg.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
  cfg.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
  cfg.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
  cfg.sta.pmf_cfg.capable = true;

  xEventGroupClearBits(events, kDisconnected | kGotIp);
  esp_wifi_set_storage(WIFI_STORAGE_RAM);
  attemptRunning = check(esp_wifi_set_config(WIFI_IF_STA, &cfg), "set config") && check(esp_wifi_connect(), "connect");
  attemptAt = attemptRunning ? millis() : millis() + kRetryDelayMs;
}

void stopAttempt(uint32_t retryDelayMs) {
  if (attemptRunning) esp_wifi_disconnect();
  attemptRunning = false;
  attemptAt = millis() + retryDelayMs;
}

// Keeps trying the stored network until it answers.
void driveAttempts(EventBits_t bits, uint32_t retryDelayMs) {
  if (attemptRunning) {
    if (bits & kDisconnected) {
      Serial.printf("[WIFI] stored network not reachable (reason %u)\n", disconnectReason);
      attemptRunning = false;
      attemptAt = millis() + retryDelayMs;
    } else if (millis() - attemptAt > kAttemptTimeoutMs) {
      Serial.println("[WIFI] connection attempt timed out");
      stopAttempt(retryDelayMs);
    }
  } else if (due(attemptAt)) {
    startAttempt();
  }
}

void releaseBluetooth() {
  static bool released = false;
  if (released) return;
  released = true;
  const uint32_t before = ESP.getFreeHeap();
  check(esp_bt_mem_release(ESP_BT_MODE_BTDM), "bluetooth release");
  Serial.printf("[WIFI] bluetooth memory released, free heap %u -> %u\n", before, ESP.getFreeHeap());
}

void enterConnected() {
  attemptRunning = false;
  releaseBluetooth();
  updateStatus([](wifi_prov::Status& s) {
    s.phase = Phase::kConnected;
    s.hasStoredNetwork = true;
    strlcpy(s.ssid, stored.ssid, sizeof(s.ssid));
    strlcpy(s.ip, eventIp, sizeof(s.ip));
  });
  Serial.printf("[WIFI] connected, IP %s, free heap %u\n", eventIp, ESP.getFreeHeap());
}

// ------------------------------------------------------------------ setup

void startSetup() {
  Serial.println("[WIFI] starting bluetooth setup");
  stopAttempt(kBackgroundRetryMs);
  phoneConnected = testing = setupSucceeded = false;

  network_prov_mgr_config_t cfg = {};
  cfg.scheme = network_prov_scheme_ble;
  const auto st = wifi_prov::status();
  bool ok = check(network_prov_mgr_init(cfg), "setup init");
  if (ok) {
    ok = check(network_prov_mgr_start_provisioning(NETWORK_PROV_SECURITY_1, st.pop, st.deviceName, nullptr),
               "setup start");
  }
  if (!ok) {
    // Bluetooth did not come up: a restart is the only clean way to try again.
    Serial.println("[WIFI] restarting in 10 s");
    vTaskDelay(pdMS_TO_TICKS(10000));
    esp_restart();
  }
  xEventGroupClearBits(events, kAllBits);
  updateStatus([](wifi_prov::Status& s) {
    s.phase = Phase::kSetup;
    s.step = SetupStep::kWaiting;
    s.phoneConnected = false;
  });
  Serial.printf("[WIFI] setup active as %s, free heap %u, lowest %u\n", st.deviceName, ESP.getFreeHeap(),
                ESP.getMinFreeHeap());
}

void finishSetup() {
  network_prov_mgr_deinit();
  esp_wifi_set_storage(WIFI_STORAGE_RAM);
  Serial.println("[WIFI] setup finished");
  wifi_ap_record_t ap;
  if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK) {
    enterConnected();
  } else {
    // The link dropped while setup was closing: carry on like after a lost connection.
    releaseBluetooth();
    attemptRunning = false;
    attemptAt = millis();
    updateStatus([](wifi_prov::Status& s) { s.phase = Phase::kLost; });
  }
}

void failTest(SetupStep step) {
  if (network_prov_mgr_reset_wifi_sm_state_on_failure() != ESP_OK) return;
  testing = false;
  hangUpAt = millis() + kHangUpAfterFailureMs;
  attemptAt = millis() + kBackgroundRetryMs;
  Serial.printf("[WIFI] new network failed (reason %u)\n", disconnectReason);
  setStep(step);
}

SetupStep failureStep() {
  switch (disconnectReason) {
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_MIC_FAILURE:
      return SetupStep::kWrongPassword;
    case WIFI_REASON_NO_AP_FOUND:
      return SetupStep::kNotFound;
    default:
      return SetupStep::kFailed;
  }
}

void runSetup(EventBits_t bits) {
  if (bits & kPhoneOn) {
    // A background attempt would block the phone's network scan, and its late failure
    // would be mistaken for a failure of the new credentials.
    phoneConnected = true;
    hangUpAt = millis() + kPhoneIdleMs;
    updateStatus([](wifi_prov::Status& s) { s.phoneConnected = true; });
    if (attemptRunning) stopAttempt(kBackgroundRetryMs);
    if (!testing && !setupSucceeded) setStep(SetupStep::kPhoneConnected);
    Serial.printf("[WIFI] phone connected, free heap %u\n", ESP.getFreeHeap());
  }
  if (bits & kCredentials) {
    Serial.println("[WIFI] credentials received, testing");
    testing = true;
    testStartedAt = millis();
    setStep(SetupStep::kTesting);
  }
  if (bits & kTestOk) {
    testing = false;
    setupSucceeded = true;
    testStartedAt = millis();
    stored = received;
    hasStored = true;
    if (!wifi_store::save(stored)) Serial.println("[WIFI] could not store the network");
    Serial.println("[WIFI] new network works and is stored");
    setStep(SetupStep::kDone);
  } else if (testing && (bits & kTestFailed)) {
    failTest(failureStep());
  } else if (testing && millis() - testStartedAt > kTestTimeoutMs) {
    testStartedAt = millis();
    failTest(SetupStep::kFailed);
  }
  if (bits & kPhoneOff) {
    phoneConnected = false;
    updateStatus([](wifi_prov::Status& s) { s.phoneConnected = false; });
    attemptAt = millis() + kRetryDelayMs;
    if (wifi_prov::status().step == SetupStep::kPhoneConnected) setStep(SetupStep::kWaiting);
    Serial.println("[WIFI] phone disconnected");
  }

  if (setupSucceeded) {
    // The app reads the result first, then the manager ends setup by itself.
    if ((bits & kSetupEnded) || millis() - testStartedAt > kSetupEndTimeoutMs) finishSetup();
    return;
  }
  if (testing) return;
  if (phoneConnected && due(hangUpAt)) {
    // Phones often keep the link open after a failure or in the background. We accept
    // one connection only, so nobody could scan the code again until it is closed.
    hangUpAt = millis() + kHangUpAfterFailureMs;
    const int rc = ble_gap_terminate(phoneHandle, kRemoteUserTerminated);
    Serial.printf("[WIFI] hanging up on the phone (%d)\n", rc);
  }
  if (attemptRunning && (bits & kGotIp)) {
    Serial.println("[WIFI] stored network is back");
    finishSetup();
    return;
  }
  if (hasStored && !phoneConnected) driveAttempts(bits, kBackgroundRetryMs);
}

// ------------------------------------------------------------------ task

void run(void*) {
  if (hasStored) {
    startAttempt();
  } else {
    startSetup();
  }
  while (true) {
    const EventBits_t bits = xEventGroupWaitBits(events, kAllBits, pdTRUE, pdFALSE, pdMS_TO_TICKS(250));
    switch (phase()) {
      case Phase::kConnecting:
        if (bits & kGotIp) {
          enterConnected();
        } else if (millis() - bootAt > kSetupAfterMs) {
          startSetup();
        } else {
          driveAttempts(bits, kRetryDelayMs);
        }
        break;
      case Phase::kSetup:
        runSetup(bits);
        break;
      case Phase::kConnected:
        if (bits & kDisconnected) {
          Serial.printf("[WIFI] connection lost (reason %u)\n", disconnectReason);
          attemptRunning = false;
          attemptAt = millis() + 1000;
          updateStatus([](wifi_prov::Status& s) { s.phase = Phase::kLost; });
        } else if (bits & kGotIp) {
          enterConnected();  // new address
        }
        break;
      case Phase::kLost:
        if (bits & kGotIp) {
          enterConnected();
        } else {
          driveAttempts(bits, kRetryDelayMs);
        }
        break;
    }
  }
}

// ------------------------------------------------------------------ start

void loadIdentity() {
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  snprintf(shared.deviceName, sizeof(shared.deviceName), "LEON_%02X%02X", mac[4], mac[5]);

  Preferences prefs;
  prefs.begin("device", false);
  String pop = prefs.getString("pop", "");
  if (pop.length() != 8) {
    static const char alphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";  // no 0/o, 1/l/i
    pop = "";
    for (int i = 0; i < 8; ++i) pop += alphabet[esp_random() % (sizeof(alphabet) - 1)];
    prefs.putString("pop", pop);
    Serial.println("[WIFI] new setup code generated");
  }
  strlcpy(shared.pop, pop.c_str(), sizeof(shared.pop));
#ifdef DEV_CONSOLE
  outageUntil = millis() + (prefs.isKey("outage") ? prefs.getUInt("outage") : 0) * 1000;
  if (outageUntil > millis()) prefs.remove("outage");
#endif
  prefs.end();
}

bool startDriver() {
  if (!check(esp_netif_init(), "netif")) return false;
  const esp_err_t loop = esp_event_loop_create_default();
  if (loop != ESP_ERR_INVALID_STATE && !check(loop, "event loop")) return false;
  esp_netif_set_hostname(esp_netif_create_default_wifi_sta(), kHostname);
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  return check(esp_wifi_init(&cfg), "driver init") && check(esp_wifi_set_storage(WIFI_STORAGE_RAM), "storage") &&
         check(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, onWifiEvent, nullptr), "handler") &&
         check(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, onWifiEvent, nullptr), "handler") &&
         check(esp_event_handler_register(NETWORK_PROV_EVENT, ESP_EVENT_ANY_ID, onSetupEvent, nullptr), "handler") &&
         check(esp_event_handler_register(PROTOCOMM_TRANSPORT_BLE_EVENT, ESP_EVENT_ANY_ID, onSetupEvent, nullptr),
               "handler") &&
         check(esp_wifi_set_mode(WIFI_MODE_STA), "mode") && check(esp_wifi_start(), "start");
}

}  // namespace

namespace wifi_prov {

void begin() {
  events = xEventGroupCreate();
  statusLock = xSemaphoreCreateMutex();
  loadIdentity();
  hasStored = wifi_store::load(stored);
  shared.phase = hasStored ? Phase::kConnecting : Phase::kSetup;
  shared.hasStoredNetwork = hasStored;
  strlcpy(shared.ssid, stored.ssid, sizeof(shared.ssid));
  bootAt = millis();
  Serial.printf("[WIFI] %s\n", hasStored ? "network stored, connecting" : "no network stored");
  if (!startDriver()) return;
  xTaskCreate(run, "wifi", 6144, nullptr, 3, nullptr);
}

Status status() {
  xSemaphoreTake(statusLock, portMAX_DELAY);
  const Status copy = shared;
  xSemaphoreGive(statusLock);
  return copy;
}

void resetAndRestart() {
  Serial.println("[WIFI] forgetting the network, restarting");
  wifi_store::clear();
  esp_wifi_restore();  // the copy the setup manager left in the driver
  esp_restart();
}

#ifdef DEV_CONSOLE
void simulateOutage(uint32_t seconds) {
  Preferences prefs;
  prefs.begin("device", false);
  prefs.putUInt("outage", seconds);
  prefs.end();
  esp_restart();
}
#endif

}  // namespace wifi_prov
