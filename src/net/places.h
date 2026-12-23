#pragma once

#include <ArduinoJson.h>

// Search for places by name at Open-Meteo.
namespace places {

// encodedName is percent-encoded. Fills out with [{name, region, lat, lon}].
bool search(const char* encodedName, JsonArray out);

}  // namespace places
