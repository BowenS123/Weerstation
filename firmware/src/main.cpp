// Smart weather station – ESP32 + HD0202 (anemometer, wind vane, rain gauge) -> Home Assistant
#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "sensors.h"
#include "netmgr.h"
#include "ha_mqtt.h"

static String deviceId;
static uint32_t lastPublish = 0;

static String makeDeviceId() {
  uint8_t mac[6];
  WiFi.macAddress(mac);
  char buf[24];
  snprintf(buf, sizeof(buf), "weerstation-%02x%02x%02x", mac[3], mac[4], mac[5]);
  return String(buf);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  WiFi.mode(WIFI_STA);  // needed to read the MAC address
  deviceId = makeDeviceId();
  Serial.printf("\n%s %s (%s)\n", DEVICE_NAME, FW_VERSION, deviceId.c_str());

  sensorsBegin();
  netBegin(deviceId);
  haBegin(deviceId);
}

void loop() {
  sensorsLoop();  // measurements always keep running, even without network
  netLoop();
  haLoop();

  uint32_t now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL_MS) {
    lastPublish = now;
    WeatherData d = sensorsRead();
    Serial.printf("wind %.1f km/h (gust %.1f) | dir %s %.0f deg (%.0f mV, %.0f ohm) | "
                  "rain today %.2f mm, total %.2f mm, %.2f mm/h | net=%s wifi=%d internet=%d ha=%d\n",
                  d.windSpeedKmh, d.windGustKmh, d.windDirText, d.windDirDeg, d.vaneMv, d.vaneOhm,
                  d.rainTodayMm, d.rainTotalMm, d.rainRateMmH, netStateText(), netWifiConnected(),
                  netInternetOk(), haConnected());
    haPublish(d);
  }
  delay(5);
}
