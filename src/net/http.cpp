#include "net/http.h"

#include <esp_crt_bundle.h>

namespace {
constexpr int kMaxRedirects = 5;
constexpr int kTimeoutMs = 15 * 1000;
constexpr int kQueueMs = 20 * 1000;

SemaphoreHandle_t connectionLock() {
  static const SemaphoreHandle_t lock = xSemaphoreCreateMutex();
  return lock;
}
}  // namespace

namespace http {

void ClientCloser::operator()(esp_http_client* client) const {
  esp_http_client_cleanup(client);
  xSemaphoreGive(connectionLock());
}

Client open(const char* url) {
  esp_http_client_config_t cfg = {};
  cfg.url = url;
  cfg.user_agent = "leon-display/" FW_VERSION;
  cfg.timeout_ms = kTimeoutMs;
  cfg.crt_bundle_attach = esp_crt_bundle_attach;
  cfg.buffer_size = 4096;
  cfg.buffer_size_tx = 4096;  // GitHub redirects to very long signed addresses
  if (xSemaphoreTake(connectionLock(), pdMS_TO_TICKS(kQueueMs)) != pdTRUE) {
    Serial.println("[HTTP] another download is running");
    return nullptr;
  }
  Client client(esp_http_client_init(&cfg));
  if (!client) {
    xSemaphoreGive(connectionLock());
    return nullptr;
  }

  for (int hop = 0; hop <= kMaxRedirects; ++hop) {
    const esp_err_t err = esp_http_client_open(client.get(), 0);
    if (err != ESP_OK) {
      Serial.printf("[HTTP] connection failed: %s\n", esp_err_to_name(err));
      return nullptr;
    }
    if (esp_http_client_fetch_headers(client.get()) < 0) return nullptr;
    const int code = esp_http_client_get_status_code(client.get());
    if (code == 200) return client;
    if (code < 301 || code > 308 || esp_http_client_set_redirection(client.get()) != ESP_OK) {
      Serial.printf("[HTTP] HTTP %d\n", code);
      return nullptr;
    }
    esp_http_client_close(client.get());
    std::unique_ptr<char[]> target(new char[4096]);
    if (esp_http_client_get_url(client.get(), target.get(), 4096) != ESP_OK ||
        strncmp(target.get(), "https://", 8) != 0) {
      Serial.println("[HTTP] redirect refused");
      return nullptr;
    }
  }
  Serial.println("[HTTP] too many redirects");
  return nullptr;
}

}  // namespace http
