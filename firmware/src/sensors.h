#pragma once
#include <Arduino.h>

struct WeatherData {
  float windSpeedKmh;      // average over WIND_WINDOW_S
  float windGustKmh;       // highest GUST_WINDOW_S average within WIND_WINDOW_S
  float windDirDeg;        // vector average, 0 = N, 90 = E; NAN if invalid
  const char *windDirText; // "N", "NNO", ... (Dutch compass points) or "?"
  float vaneMv;            // last raw wind vane voltage (diagnostics/calibration)
  float vaneOhm;           // computed wind vane resistance (diagnostics/calibration)
  float rainTotalMm;       // since commissioning, persisted across reboots
  float rainTodayMm;       // since 00:00 local time, persisted across reboots
  float rainRateMmH;       // last RAIN_RATE_WINDOW_MIN minutes (RAM only)
  uint32_t rainTips;       // raw counter
  bool timeValid;
};

void sensorsBegin();
void sensorsLoop();          // call as often as possible
WeatherData sensorsRead();
