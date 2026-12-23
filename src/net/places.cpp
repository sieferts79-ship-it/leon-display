#include "net/places.h"

#include <Arduino.h>

#include "net/http.h"

namespace places {

bool search(const char* encodedName, JsonArray out) {
  char url[320];
  const int length =
      snprintf(url, sizeof(url),
               "https://geocoding-api.open-meteo.com/v1/search?name=%s&count=6&language=de&format=json", encodedName);
  if (length >= static_cast<int>(sizeof(url))) return false;
  http::Client client = http::open(url);
  if (!client) return false;

  JsonDocument filter, doc;
  JsonObject wanted = filter["results"][0].to<JsonObject>();
  for (const char* key : {"name", "latitude", "longitude", "country", "admin1"}) wanted[key] = true;
  http::BodyReader body(client.get());
  if (const DeserializationError err = deserializeJson(doc, body, DeserializationOption::Filter(filter))) {
    Serial.printf("[WX] place search unreadable: %s\n", err.c_str());
    return false;
  }
  for (JsonObjectConst hit : doc["results"].as<JsonArrayConst>()) {
    if (!hit["latitude"].is<float>() || !hit["longitude"].is<float>()) continue;
    JsonObject place = out.add<JsonObject>();
    place["name"] = hit["name"];
    String region = hit["admin1"] | "";
    const char* country = hit["country"] | "";
    if (region.length() && *country) region += ", ";
    place["region"] = region + country;
    place["lat"] = hit["latitude"];
    place["lon"] = hit["longitude"];
  }
  return true;
}

}  // namespace places
