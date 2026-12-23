#pragma once

#include <Arduino.h>  // before lwip, both define INADDR_NONE
#include <esp_http_client.h>
#include <stddef.h>
#include <stdint.h>

#include <memory>

// HTTPS downloads with timeout and checked certificates.
namespace http {

struct ClientCloser {
  void operator()(esp_http_client* client) const;
};
using Client = std::unique_ptr<esp_http_client, ClientCloser>;

// Opens a GET request, follows redirects and leaves the client at the start of the body.
// Only one client exists at a time, because each encrypted connection needs about 45 KB of
// memory. Others wait until it is destroyed, so never hold two in one task.
Client open(const char* url);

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

}  // namespace http
