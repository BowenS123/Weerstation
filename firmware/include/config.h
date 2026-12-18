#pragma once
// Central configuration: pins, calibration, measurement intervals and network timers.
// All values are explained in docs/ (Dutch).

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#warning "include/secrets.h missing: using default hotspot password from secrets.example.h"
#endif

#define FW_VERSION "1.0.0"
#define DEVICE_NAME "Weerstation"

// pins
// See docs/bedrading.md. The wind vane MUST be on an ADC1 pin (ADC2 is unusable while WiFi is on).
#define PIN_ANEMOMETER    22   // reed switch to GND, internal pull-up (optional external 10k + 100nF)
#define PIN_RAIN          23   // reed switch to GND, internal pull-up (optional external 10k + 100nF)
#define PIN_VANE          34   // ADC1_CH6, voltage divider with 10k to 3V3
#define PIN_CONFIG_BUTTON 0    // BOOT button: hold 3 s = open hotspot
#define PIN_STATUS_LED    2    // on-board LED on most dev kits

// calibration
// HD0202 datasheet: English text = 2.4 km/h per Hz and 0.2794 mm per tip,
// Chinese text = 0.33 m/s per pulse and 0.3 mm per tip. Verify with
// docs/kalibratie.md and adjust for the actual device.
#define WIND_KMH_PER_HZ   2.4f
#define RAIN_MM_PER_TIP   0.2794f

#define VANE_PULLUP_OHM   10000.0f
#define VANE_VCC_MV       3300.0f
#define VANE_OFFSET_DEG   0.0f    // correction if the vane's "N" mark does not point north
#define VANE_MAX_ERROR    0.25f   // max. deviation (log ratio) from the closest table value
#define VANE_SAMPLES      64      // ADC samples averaged per reading (Espressif suggests multisampling, e.g. 64)

// debounce
#define ANEMO_DEBOUNCE_US 5000UL    // 5 ms  -> max. 200 Hz = 480 km/h
#define RAIN_DEBOUNCE_US  150000UL  // 150 ms -> a bucket tip takes much longer

// measurement intervals
#define WIND_WINDOW_S        60      // average wind speed and direction over 60 s
#define GUST_WINDOW_S        3       // gust = highest 3 s average within WIND_WINDOW_S
#define RAIN_RATE_WINDOW_MIN 60      // rain rate over the last hour
#define PUBLISH_INTERVAL_MS  15000UL // to Home Assistant and the serial port

// network
#define WIFI_CONNECT_TIMEOUT_MS    30000UL          // first connection after boot
#define WIFI_LOSS_PORTAL_MS        (2UL * 60000UL)  // WiFi lost longer than this -> hotspot
#define INTERNET_CHECK_INTERVAL_MS 60000UL
#define INTERNET_LOSS_PORTAL_MS    (15UL * 60000UL) // internet lost longer than this -> hotspot
#define PORTAL_RETRY_INTERVAL_MS   (5UL * 60000UL)  // in hotspot mode: retry the saved WiFi
#define PORTAL_RETRY_TIMEOUT_MS    20000UL
#define MQTT_RETRY_INTERVAL_MS     10000UL
#define CONFIG_BUTTON_HOLD_MS      3000UL
#define MANUAL_PORTAL_MS           (10UL * 60000UL) // button-opened hotspot closes after 10 min (if WiFi works)

#define TZ_INFO    "CET-1CEST,M3.5.0,M10.5.0/3"   // Europe/Brussels
// Three servers: if one cannot be reached, the next one is tried. Servers 2 and 3 are IP addresses
// (time.google.com and time.cloudflare.com), so the clock can also be set when DNS does not work:
// on 2026-12-18 a Windows laptop hotspot gave internet access but no working DNS.
#define NTP_SERVER  "pool.ntp.org"
#define NTP_SERVER2 "216.239.35.0"
#define NTP_SERVER3 "162.159.200.1"
#define NTP_RESTART_MS (5UL * 60000UL)  // clock still not set after this long online -> restart SNTP
