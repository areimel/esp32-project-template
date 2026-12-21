#pragma once
#include "Model.h"

// Open-Meteo current conditions, fetched by a background task on core 0.
// Never starts when weather is disabled or no location is configured.
namespace weather {
void begin();
void requestRefresh();              // wake the task now (ignored while a fetch is running)
void snapshot(WeatherView& out);    // thread-safe copy; fills ageSec from millis()
}  // namespace weather
