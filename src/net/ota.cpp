#include "net/ota.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>

#include <memory>

#include "net/clock.h"
#include "net/version.h"
#include "net/wifi_prov.h"
#include "settings/settings.h"

// The core would confirm a new version right at boot. We do it after the self-test.
extern "C" bool verifyRollbackLater() { return true; }

namespace {

constexpr char kLatestUrl[] = "https://api.github.com/repos/" OTA_REPOSITORY "/releases/latest";
constexpr char kListUrl[] = "https://api.github.com/repos/" OTA_REPOSITORY "/releases?per_page=10";
constexpr char kFirmwareAsset[] = "firmware.bin";
constexpr char kChecksumAsset[] = "firmware.bin.sha256";

constexpr uint32_t kFirstCheckDelayMs = 60 * 1000;
constexpr uint32_t kCheckIntervalMs = 24UL * 60 * 60 * 1000;
constexpr int kNightlyHour = 3;
constexpr int kNightlyMinute = 30;
constexpr uint32_t kStableMs = 60 * 1000;
constexpr uint32_t kSelfTestLimitMs = 10 * 60 * 1000;
constexpr int kMaxTriesPerVersion = 3;
constexpr int kMaxRedirects = 5;
constexpr int kHttpTimeoutMs = 15 * 1000;
constexpr size_t kChunk = 4096;

using ota::Phase;
using ota::Result;

SemaphoreHandle_t statusLock;
TaskHandle_t task;
ota::Status shared = {};
bool displayWorks = false;
bool pendingVerify = false;

struct Release {
  String version;
  String firmwareUrl;
  String checksumUrl;
  size_t size = 0;
  bool complete() const { return firmwareUrl.length() && checksumUrl.length() && size; }
};

template <typename Change>
void updateStatus(Change change) {
  xSemaphoreTake(statusLock, portMAX_DELAY);
  change(shared);
  ++shared.revision;
  xSemaphoreGive(statusLock);
}

bool online() { return wifi_prov::status().phase == wifi_prov::Phase::kConnected; }

// Measures for how long the WLAN has been up without a break.
class OnlineTimer {
 public:
  // Milliseconds online, 0 while offline or just connected.
  uint32_t update() {
    if (!online()) {
      running_ = false;
      return 0;
    }
    if (!running_) {
      running_ = true;
      since_ = millis();
    }
    return millis() - since_;
  }

 private:
  bool running_ = false;
  uint32_t since_ = 0;
};

// ------------------------------------------------------------------ http

struct ClientCloser {
  void operator()(esp_http_client* client) const { esp_http_client_cleanup(client); }
};
using Client = std::unique_ptr<esp_http_client, ClientCloser>;

// Opens a GET request, follows redirects and leaves the client at the start of the body.
Client openUrl(const char* url) {
  esp_http_client_config_t cfg = {};
  cfg.url = url;
  cfg.user_agent = "leon-display/" FW_VERSION;
  cfg.timeout_ms = kHttpTimeoutMs;
  cfg.crt_bundle_attach = esp_crt_bundle_attach;
  cfg.buffer_size = 4096;
  cfg.buffer_size_tx = 4096;  // GitHub redirects to very long signed addresses
  Client client(esp_http_client_init(&cfg));
  if (!client) return nullptr;

  for (int hop = 0; hop <= kMaxRedirects; ++hop) {
    const esp_err_t err = esp_http_client_open(client.get(), 0);
    if (err != ESP_OK) {
      Serial.printf("[OTA] connection failed: %s\n", esp_err_to_name(err));
      return nullptr;
    }
    if (esp_http_client_fetch_headers(client.get()) < 0) return nullptr;
    const int code = esp_http_client_get_status_code(client.get());
    if (code == 200) return client;
    if (code < 301 || code > 308 || esp_http_client_set_redirection(client.get()) != ESP_OK) {
      Serial.printf("[OTA] HTTP %d\n", code);
      return nullptr;
    }
    esp_http_client_close(client.get());
    std::unique_ptr<char[]> target(new char[4096]);
    if (esp_http_client_get_url(client.get(), target.get(), 4096) != ESP_OK ||
        strncmp(target.get(), "https://", 8) != 0) {
      Serial.println("[OTA] redirect refused");
      return nullptr;
    }
  }
  Serial.println("[OTA] too many redirects");
  return nullptr;
}

// Lets ArduinoJson parse the response while it arrives.
class BodyReader {
 public:
  explicit BodyReader(esp_http_client* client) : client_(client) {}
  int read() {
    if (pos_ == len_) {
      len_ = esp_http_client_read(client_, buffer_, sizeof(buffer_));
      pos_ = 0;
      if (len_ <= 0) {
        len_ = 0;
        return -1;
      }
    }
    return static_cast<uint8_t>(buffer_[pos_++]);
  }
  size_t readBytes(char* out, size_t length) {
    size_t n = 0;
    for (int c; n < length && (c = read()) >= 0; ++n) out[n] = static_cast<char>(c);
    return n;
  }

 private:
  esp_http_client* client_;
  char buffer_[512];
  int pos_ = 0;
  int len_ = 0;
};

// ------------------------------------------------------------------ release lookup

void describeFilter(JsonObject f) {
  f["tag_name"] = true;
  f["draft"] = true;
  f["assets"][0]["name"] = true;
  f["assets"][0]["size"] = true;
  f["assets"][0]["browser_download_url"] = true;
}

Release readRelease(JsonObjectConst json) {
  Release r;
  if (json["draft"] | false) return r;
  r.version = json["tag_name"] | "";
  for (JsonObjectConst asset : json["assets"].as<JsonArrayConst>()) {
    const char* name = asset["name"] | "";
    if (!strcmp(name, kFirmwareAsset)) {
      r.firmwareUrl = asset["browser_download_url"] | "";
      r.size = asset["size"] | 0;
    } else if (!strcmp(name, kChecksumAsset)) {
      r.checksumUrl = asset["browser_download_url"] | "";
    }
  }
  return r;
}

bool fetchRelease(bool beta, Release& out) {
  Client client = openUrl(beta ? kListUrl : kLatestUrl);
  if (!client) return false;
  JsonDocument filter, doc;
  if (beta) {
    describeFilter(filter.add<JsonObject>());
  } else {
    describeFilter(filter.to<JsonObject>());
  }
  BodyReader body(client.get());
  const DeserializationError err = deserializeJson(doc, body, DeserializationOption::Filter(filter));
  if (err) {
    Serial.printf("[OTA] release info unreadable: %s\n", err.c_str());
    return false;
  }
  if (!beta) {
    out = readRelease(doc.as<JsonObjectConst>());
    return true;
  }
  for (JsonObjectConst entry : doc.as<JsonArrayConst>()) {
    Release r = readRelease(entry);
    if (r.complete() && (!out.version.length() || version::isNewer(r.version.c_str(), out.version.c_str()))) out = r;
  }
  return true;
}

// ------------------------------------------------------------------ install

bool fetchChecksum(const char* url, uint8_t (&out)[32]) {
  Client client = openUrl(url);
  if (!client) return false;
  char hex[65] = {};
  BodyReader body(client.get());
  if (body.readBytes(hex, 64) != 64) return false;
  for (int i = 0; i < 32; ++i) {
    if (!isxdigit(hex[2 * i]) || !isxdigit(hex[2 * i + 1])) return false;
    const char byte[3] = {hex[2 * i], hex[2 * i + 1], '\0'};
    out[i] = strtoul(byte, nullptr, 16);
  }
  return true;
}

bool writeImage(esp_http_client* client, size_t size, esp_ota_handle_t handle, uint8_t (&digest)[32]) {
  std::unique_ptr<char[]> buffer(new char[kChunk]);
  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts(&sha, 0);
  size_t done = 0;
  int shownPercent = -1;
  while (done < size) {
    const int n = esp_http_client_read(client, buffer.get(), kChunk);
    if (n <= 0 || done + n > size) break;
    if (esp_ota_write(handle, buffer.get(), n) != ESP_OK) break;
    mbedtls_sha256_update(&sha, reinterpret_cast<uint8_t*>(buffer.get()), n);
    done += n;
    const int percent = done * 100ULL / size;
    if (percent != shownPercent) {
      shownPercent = percent;
      updateStatus([&](ota::Status& s) { s.percent = percent; });
      if (percent % 20 == 0) Serial.printf("[OTA] %d %%, free heap %u\n", percent, ESP.getFreeHeap());
    }
  }
  mbedtls_sha256_finish(&sha, digest);
  mbedtls_sha256_free(&sha);
  if (done != size) Serial.printf("[OTA] download stopped at %u of %u bytes\n", done, size);
  return done == size;
}

bool install(const Release& release) {
  const esp_partition_t* slot = esp_ota_get_next_update_partition(nullptr);
  if (!slot || release.size > slot->size) {
    Serial.println("[OTA] firmware does not fit");
    return false;
  }
  uint8_t expected[32], actual[32];
  if (!fetchChecksum(release.checksumUrl.c_str(), expected)) {
    Serial.println("[OTA] no valid checksum");
    return false;
  }
  Client client = openUrl(release.firmwareUrl.c_str());
  if (!client) return false;
  if (esp_http_client_get_content_length(client.get()) != static_cast<int64_t>(release.size)) {
    Serial.println("[OTA] unexpected size");
    return false;
  }
  esp_ota_handle_t handle;
  esp_err_t err = esp_ota_begin(slot, OTA_WITH_SEQUENTIAL_WRITES, &handle);
  if (err != ESP_OK) {
    Serial.printf("[OTA] cannot start: %s\n", esp_err_to_name(err));
    return false;
  }
  if (!writeImage(client.get(), release.size, handle, actual)) {
    esp_ota_abort(handle);
    return false;
  }
  if (memcmp(expected, actual, sizeof(expected)) != 0) {
    Serial.println("[OTA] checksum mismatch");
    esp_ota_abort(handle);
    return false;
  }
  err = esp_ota_end(handle);  // checks the image format once more
  if (err == ESP_OK) err = esp_ota_set_boot_partition(slot);
  if (err != ESP_OK) Serial.printf("[OTA] image rejected: %s\n", esp_err_to_name(err));
  return err == ESP_OK;
}

// ------------------------------------------------------------------ tries per version

// A version that keeps failing its self-test must not be installed every night forever.
int triesOf(const String& version) {
  Preferences prefs;
  prefs.begin("ota", false);
  const int tries = prefs.isKey("tried") && prefs.getString("tried") == version ? prefs.getInt("tries", 0) : 0;
  prefs.end();
  return tries;
}

void countTry(const String& version) {
  const int tries = triesOf(version) + 1;
  Preferences prefs;
  prefs.begin("ota", false);
  prefs.putString("tried", version);
  prefs.putInt("tries", tries);
  prefs.end();
}

// ------------------------------------------------------------------ check

void finishCheck(Result result) {
  updateStatus([&](ota::Status& s) {
    s.phase = Phase::kIdle;
    s.result = result;
  });
}

void check() {
  const bool beta = settings::get().betaChannel;
  Serial.printf("[OTA] checking, installed %s, channel %s\n", FW_VERSION, beta ? "beta" : "stable");
  updateStatus([](ota::Status& s) { s.phase = Phase::kChecking; });

  Release release;
  if (!fetchRelease(beta, release)) return finishCheck(Result::kFailed);
  if (!version::isNewer(release.version.c_str(), FW_VERSION)) {
    Serial.printf("[OTA] up to date, newest is %s\n", release.version.length() ? release.version.c_str() : "none");
    return finishCheck(Result::kUpToDate);
  }
  if (!release.complete()) {
    Serial.println("[OTA] release has no firmware yet");
    return finishCheck(Result::kFailed);
  }
  if (triesOf(release.version) >= kMaxTriesPerVersion) {
    Serial.printf("[OTA] %s failed too often, waiting for a newer one\n", release.version.c_str());
    return finishCheck(Result::kFailed);
  }

  Serial.printf("[OTA] installing %s, %u bytes\n", release.version.c_str(), release.size);
  updateStatus([&](ota::Status& s) {
    s.phase = Phase::kInstalling;
    s.percent = 0;
    strlcpy(s.version, release.version.c_str(), sizeof(s.version));
  });
  if (!install(release)) return finishCheck(Result::kFailed);
  countTry(release.version);
  updateStatus([](ota::Status& s) { s.phase = Phase::kRestarting; });
  Serial.println("[OTA] installed, restarting");
  vTaskDelay(pdMS_TO_TICKS(2000));
  esp_restart();
}

// ------------------------------------------------------------------ self-test

void checkWhatsNew() {
  Preferences prefs;
  prefs.begin("ota", false);
  const bool firstEver = !prefs.isKey("seen");
  const bool changed = !firstEver && prefs.getString("seen") != FW_VERSION;
  if (firstEver) prefs.putString("seen", FW_VERSION);
  prefs.end();
  if (changed) updateStatus([](ota::Status& s) { s.showWhatsNew = true; });
}

// A new version has to show a picture and hold the WLAN for a minute. A crash or power
// cut before that makes the bootloader return to the old version by itself.
void runSelfTest() {
  static OnlineTimer timer;
  if (displayWorks && timer.update() >= kStableMs) {
    esp_ota_mark_app_valid_cancel_rollback();
    pendingVerify = false;
    Serial.println("[OTA] self-test passed, version confirmed");
    checkWhatsNew();
  } else if (millis() > kSelfTestLimitMs) {
    Serial.println("[OTA] self-test failed, returning to the old version");
    esp_ota_mark_app_invalid_rollback_and_reboot();
    pendingVerify = false;  // only reached when there is nothing to return to
  }
}

// ------------------------------------------------------------------ task

bool nightlyDue() {
  static int lastDay = -1;
  struct tm t;
  if (!net_clock::now(t) || t.tm_hour != kNightlyHour || t.tm_min < kNightlyMinute || t.tm_yday == lastDay) return false;
  lastDay = t.tm_yday;
  return true;
}

void run(void*) {
  OnlineTimer timer;
  uint32_t lastCheck = 0;
  bool checkedOnce = false;
  while (true) {
    const bool requested = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
    if (pendingVerify) {
      runSelfTest();
      continue;
    }
    const uint32_t onlineMs = timer.update();
    if (!online()) {
      if (requested) finishCheck(Result::kFailed);
      continue;
    }
#ifdef DEV_CONSOLE
    const bool automatic = false;  // a local build must not be replaced by a release
#else
    const bool first = !checkedOnce && onlineMs > kFirstCheckDelayMs;
    const bool automatic = first || nightlyDue() || (checkedOnce && millis() - lastCheck > kCheckIntervalMs);
#endif
    if (!requested && !automatic) continue;
    checkedOnce = true;
    lastCheck = millis();
    check();
  }
}

}  // namespace

namespace ota {

void begin(bool displayOk) {
  statusLock = xSemaphoreCreateMutex();
  displayWorks = displayOk;
  const esp_partition_t* running = esp_ota_get_running_partition();
  esp_ota_img_states_t state;
  pendingVerify = esp_ota_get_state_partition(running, &state) == ESP_OK && state == ESP_OTA_IMG_PENDING_VERIFY;
  Serial.printf("[OTA] running from %s%s\n", running->label, pendingVerify ? ", waiting for self-test" : "");
  if (const esp_partition_t* bad = esp_ota_get_last_invalid_partition()) {
    Serial.printf("[OTA] the version in %s was rejected\n", bad->label);
  }
  if (!pendingVerify) checkWhatsNew();
  // Core 1: certificate checks take a while and core 0 is watched by the watchdog.
  xTaskCreatePinnedToCore(run, "ota", 10240, nullptr, 1, &task, 1);
}

Status status() {
  xSemaphoreTake(statusLock, portMAX_DELAY);
  const Status copy = shared;
  xSemaphoreGive(statusLock);
  return copy;
}

void requestCheck() { xTaskNotifyGive(task); }

void dismissWhatsNew() {
  Preferences prefs;
  prefs.begin("ota", false);
  prefs.putString("seen", FW_VERSION);
  prefs.end();
  updateStatus([](Status& s) { s.showWhatsNew = false; });
}

#ifdef DEV_CONSOLE
void bootOtherSlot() {
  const esp_err_t err = esp_ota_set_boot_partition(esp_ota_get_next_update_partition(nullptr));
  Serial.printf("[DEV] switching slot: %s\n", esp_err_to_name(err));
  if (err == ESP_OK) esp_restart();
}
#endif

}  // namespace ota
