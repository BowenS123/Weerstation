// Reads the anemometer, wind vane and rain gauge (HD0202 kit).
// Runs fully locally: network problems do not affect the measurements.

#include "sensors.h"
#include "config.h"
#include <Preferences.h>
#include <time.h>
#include <math.h>

// wind vane
// Resistance per direction (0 = N, steps of 22.5 deg), calibrated on this device on 2026-12-17.
// These are the values the ESP32 ADC reports, so its offset is already included; they are not
// the true resistances. WZW, WNW and NNW were interpolated. See docs/kalibratie.md.
// Datasheet (HD0202_all.pdf): 33000, 6570, 8200, 891, 1000, 688, 2200, 1410,
//                             3900, 3140, 16000, 14120, 120000, 42120, 64900, 21880
// Compass labels are Dutch (O = east, Z = south) because they are shown to users.
static const float VANE_OHM[16] = {
  38680, 7130, 8980, 1001, 1116, 787, 2348, 1528,
  4191, 3365, 17980, 15760, 145810, 49190, 75710, 24910};
static const char *DIR_TEXT[16] = {
  "N", "NNO", "NO", "ONO", "O", "OZO", "ZO", "ZZO",
  "Z", "ZZW", "ZW", "WZW", "W", "WNW", "NW", "NNW"};

// pulse counters (ISR)
static portMUX_TYPE isrMux = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t anemoPulses = 0;
static volatile uint32_t anemoLastUs = 0;
static volatile uint32_t rainTipsIsr = 0;
static volatile uint32_t rainLastUs = 0;

static void IRAM_ATTR onAnemometer() {
  uint32_t now = micros();
  portENTER_CRITICAL_ISR(&isrMux);
  if (now - anemoLastUs >= ANEMO_DEBOUNCE_US) {
    anemoPulses++;
    anemoLastUs = now;
  }
  portEXIT_CRITICAL_ISR(&isrMux);
}

static void IRAM_ATTR onRain() {
  uint32_t now = micros();
  portENTER_CRITICAL_ISR(&isrMux);
  if (now - rainLastUs >= RAIN_DEBOUNCE_US) {
    rainTipsIsr++;
    rainLastUs = now;
  }
  portEXIT_CRITICAL_ISR(&isrMux);
}

// state
static Preferences prefs;

static uint16_t windSec[WIND_WINDOW_S];   // pulses per second
static float dirSin[WIND_WINDOW_S], dirCos[WIND_WINDOW_S];
static bool dirValid[WIND_WINDOW_S];
static uint16_t secHead = 0;               // next write position = oldest value
static uint16_t secFilled = 0;
static uint32_t lastSecondMs = 0;

static uint16_t rainMin[RAIN_RATE_WINDOW_MIN];
static uint32_t lastMinuteIdx = 0;

static uint32_t rainTipsSaved = 0;         // last total written to flash
static uint32_t rainDayStartTips = 0;      // total at 00:00
static uint32_t rainDay = 0;               // yyyymmdd of rainDayStartTips
static uint32_t lastDayCheckMs = 0;

static float lastVaneMv = NAN, lastVaneOhm = NAN;

static int readVaneIndex() {
  uint32_t sum = 0;
  for (int i = 0; i < VANE_SAMPLES; i++) sum += analogReadMilliVolts(PIN_VANE);
  float mv = (float)sum / VANE_SAMPLES;
  lastVaneMv = mv;
  if (mv >= VANE_VCC_MV - 30.0f) {  // open circuit: sensor not connected
    lastVaneOhm = INFINITY;
    return -1;
  }
  float ohm = VANE_PULLUP_OHM * mv / (VANE_VCC_MV - mv);
  lastVaneOhm = ohm;
  if (ohm <= 1.0f) return -1;       // short circuit
  int best = -1;
  float bestErr = 1e9;
  for (int i = 0; i < 16; i++) {
    float err = fabsf(logf(ohm / VANE_OHM[i]));
    if (err < bestErr) { bestErr = err; best = i; }
  }
  return bestErr <= VANE_MAX_ERROR ? best : -1;
}

static bool localDay(uint32_t &yyyymmdd) {
  // time() + localtime_r instead of getLocalTime(&t, 0): with a timeout of 0 that can return
  // false when millis() ticks over during the call.
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  if (t.tm_year < (2024 - 1900)) return false;
  yyyymmdd = (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday;
  return true;
}

static uint32_t currentTips() {
  portENTER_CRITICAL(&isrMux);
  uint32_t v = rainTipsIsr;
  portEXIT_CRITICAL(&isrMux);
  return v;
}

void sensorsBegin() {
  // Internal pull-up is enough for the minimal build; an external 10k pull-up
  // (recommended for long cables) can be added in parallel without changes.
  pinMode(PIN_ANEMOMETER, INPUT_PULLUP);
  pinMode(PIN_RAIN, INPUT_PULLUP);
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_VANE, ADC_11db);

  prefs.begin("rain", false);
  rainTipsSaved = prefs.getULong("tips", 0);
  rainDayStartTips = prefs.getULong("dayStart", rainTipsSaved);
  rainDay = prefs.getULong("day", 0);
  rainTipsIsr = rainTipsSaved;

  attachInterrupt(digitalPinToInterrupt(PIN_ANEMOMETER), onAnemometer, FALLING);
  attachInterrupt(digitalPinToInterrupt(PIN_RAIN), onRain, FALLING);
  lastSecondMs = millis();
  lastMinuteIdx = millis() / 60000UL;
}

void sensorsLoop() {
  uint32_t now = millis();

  // every second: wind pulses and direction into the ring buffer
  while (now - lastSecondMs >= 1000UL) {
    lastSecondMs += 1000UL;
    portENTER_CRITICAL(&isrMux);
    uint32_t p = anemoPulses;
    anemoPulses = 0;
    portEXIT_CRITICAL(&isrMux);

    windSec[secHead] = (uint16_t)min<uint32_t>(p, 65535);
    int idx = readVaneIndex();
    dirValid[secHead] = idx >= 0;
    if (idx >= 0) {
      float a = (idx * 22.5f + VANE_OFFSET_DEG) * (float)DEG_TO_RAD;
      dirSin[secHead] = sinf(a);
      dirCos[secHead] = cosf(a);
    }
    secHead = (secHead + 1) % WIND_WINDOW_S;
    if (secFilled < WIND_WINDOW_S) secFilled++;
  }

  // rain: persist new tips to NVS and track them per minute
  uint32_t tips = currentTips();
  uint32_t minuteIdx = now / 60000UL;
  while (lastMinuteIdx != minuteIdx) {
    lastMinuteIdx++;
    rainMin[lastMinuteIdx % RAIN_RATE_WINDOW_MIN] = 0;
  }
  if (tips != rainTipsSaved) {
    rainMin[minuteIdx % RAIN_RATE_WINDOW_MIN] += (uint16_t)(tips - rainTipsSaved);
    rainTipsSaved = tips;
    prefs.putULong("tips", tips);   // NVS wear-levels; a few thousand writes per year is fine
  }

  // reset the daily counter at midnight (only once the clock is set via NTP)
  if (now - lastDayCheckMs >= 5000UL) {
    lastDayCheckMs = now;
    uint32_t today;
    if (localDay(today) && today != rainDay) {
      rainDay = today;
      rainDayStartTips = tips;
      prefs.putULong("day", rainDay);
      prefs.putULong("dayStart", rainDayStartTips);
    }
  }
}

WeatherData sensorsRead() {
  WeatherData d{};
  uint16_t n = secFilled ? secFilled : 1;
  uint16_t oldest = (secFilled < WIND_WINDOW_S) ? 0 : secHead;

  uint32_t total = 0, gustMax = 0;
  float s = 0, c = 0;
  int validDirs = 0;
  for (uint16_t k = 0; k < secFilled; k++) {
    uint16_t i = (oldest + k) % WIND_WINDOW_S;
    total += windSec[i];
    if (dirValid[i]) { s += dirSin[i]; c += dirCos[i]; validDirs++; }
    if (k + GUST_WINDOW_S <= secFilled) {
      uint32_t g = 0;
      for (uint16_t j = 0; j < GUST_WINDOW_S; j++) g += windSec[(i + j) % WIND_WINDOW_S];
      if (g > gustMax) gustMax = g;
    }
  }
  d.windSpeedKmh = (float)total / n * WIND_KMH_PER_HZ;
  d.windGustKmh = (float)gustMax / GUST_WINDOW_S * WIND_KMH_PER_HZ;
  if (d.windGustKmh < d.windSpeedKmh) d.windGustKmh = d.windSpeedKmh;

  if (validDirs > 0 && (s != 0 || c != 0)) {
    float deg = atan2f(s, c) * (float)RAD_TO_DEG;
    if (deg < 0) deg += 360.0f;
    d.windDirDeg = deg;
    d.windDirText = DIR_TEXT[(int)lroundf(deg / 22.5f) % 16];
  } else {
    d.windDirDeg = NAN;
    d.windDirText = "?";
  }
  d.vaneMv = lastVaneMv;
  d.vaneOhm = lastVaneOhm;

  uint32_t tips = currentTips();
  d.rainTips = tips;
  d.rainTotalMm = tips * RAIN_MM_PER_TIP;
  d.rainTodayMm = (tips - rainDayStartTips) * RAIN_MM_PER_TIP;
  uint32_t hourTips = 0;
  for (int i = 0; i < RAIN_RATE_WINDOW_MIN; i++) hourTips += rainMin[i];
  d.rainRateMmH = hourTips * RAIN_MM_PER_TIP * (60.0f / RAIN_RATE_WINDOW_MIN);
  uint32_t dummy;
  d.timeValid = localDay(dummy);
  return d;
}
