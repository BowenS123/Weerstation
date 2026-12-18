// MQTT discovery for Home Assistant. All sensors appear automatically under one
// device "Weerstation" once the MQTT integration is active in Home Assistant.
// Entity names are Dutch on purpose: they are what end users see.
//
// Topics:
//   weerstation/<id>/status   online/offline (retained, LWT)
//   weerstation/<id>/state    JSON with all measurements
//   homeassistant/<component>/<id>/<object>/config   discovery (retained)

#include "ha_mqtt.h"
#include "config.h"
#include "netmgr.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <math.h>

static WiFiClient net;
static PubSubClient mqtt(net);
static String devId, baseTopic, statusTopic, stateTopic;
static uint32_t lastAttempt = 0;
static bool discoveryPending = true;
static bool wasConnected = false;

struct Entity {
  const char *component, *object, *name, *unit, *devClass, *stateClass, *icon, *tpl;
  bool diagnostic;
};

static const Entity ENTITIES[] = {
  {"sensor", "wind_speed", "Windsnelheid", "km/h", "wind_speed", "measurement", nullptr,
   "{{ value_json.wind_speed }}", false},
  {"sensor", "wind_gust", "Windstoot", "km/h", "wind_speed", "measurement", "mdi:weather-windy",
   "{{ value_json.wind_gust }}", false},
  {"sensor", "wind_direction", "Windrichting", "°", nullptr, "measurement", "mdi:compass-outline",
   "{{ value_json.wind_dir }}", false},
  {"sensor", "wind_direction_text", "Windrichting kompas", nullptr, nullptr, nullptr, "mdi:compass-rose",
   "{{ value_json.wind_dir_text }}", false},
  {"sensor", "rain_today", "Neerslag vandaag", "mm", "precipitation", "total_increasing", nullptr,
   "{{ value_json.rain_today }}", false},
  {"sensor", "rain_total", "Neerslag totaal", "mm", "precipitation", "total_increasing", nullptr,
   "{{ value_json.rain_total }}", false},
  {"sensor", "rain_rate", "Neerslagintensiteit", "mm/h", "precipitation_intensity", "measurement", nullptr,
   "{{ value_json.rain_rate }}", false},
  {"binary_sensor", "internet", "Internet", nullptr, "connectivity", nullptr, nullptr,
   "{{ 'ON' if value_json.internet else 'OFF' }}", true},
  {"binary_sensor", "clock", "Klok gesynchroniseerd", nullptr, nullptr, nullptr, "mdi:clock-check-outline",
   "{{ 'ON' if value_json.time_ok else 'OFF' }}", true},
  {"sensor", "rssi", "Wifi-signaal", "dBm", "signal_strength", "measurement", nullptr,
   "{{ value_json.rssi }}", true},
  {"sensor", "uptime", "Uptime", "s", "duration", nullptr, nullptr, "{{ value_json.uptime }}", true},
  {"sensor", "vane_mv", "Windvaan spanning", "mV", "voltage", "measurement", nullptr,
   "{{ value_json.vane_mv }}", true},
  {"sensor", "vane_ohm", "Windvaan weerstand", "Ω", nullptr, "measurement", "mdi:omega",
   "{{ value_json.vane_ohm }}", true},
  {"sensor", "rain_tips", "Regenmeter kantelingen", nullptr, nullptr, "total_increasing", "mdi:counter",
   "{{ value_json.rain_tips }}", true},
};

static void publishDiscovery() {
  String ip = WiFi.localIP().toString();
  for (const Entity &e : ENTITIES) {
    String topic = String("homeassistant/") + e.component + "/" + devId + "/" + e.object + "/config";
    String p;
    p.reserve(700);
    p += "{\"name\":\"";        p += e.name;
    p += "\",\"uniq_id\":\"";   p += devId + "_" + e.object;
    p += "\",\"stat_t\":\"";    p += stateTopic;
    p += "\",\"val_tpl\":\"";   p += e.tpl;
    p += "\",\"avty_t\":\"";    p += statusTopic;
    p += "\"";
    if (e.unit)       { p += ",\"unit_of_meas\":\""; p += e.unit; p += "\""; }
    if (e.devClass)   { p += ",\"dev_cla\":\"";      p += e.devClass; p += "\""; }
    if (e.stateClass) { p += ",\"stat_cla\":\"";     p += e.stateClass; p += "\""; }
    if (e.icon)       { p += ",\"ic\":\"";           p += e.icon; p += "\""; }
    if (e.diagnostic) { p += ",\"ent_cat\":\"diagnostic\""; }
    p += ",\"dev\":{\"ids\":[\""; p += devId;
    p += "\"],\"name\":\"" DEVICE_NAME "\",\"mf\":\"Eigen ontwerp\",\"mdl\":\"ESP32 + HD0202\",\"sw\":\"" FW_VERSION
         "\",\"cu\":\"http://";
    p += ip;
    p += "\"}}";
    if (!mqtt.publish(topic.c_str(), p.c_str(), true))
      Serial.printf("[ha] discovery failed for %s (%u bytes)\n", e.object, p.length());
  }
  discoveryPending = false;
  Serial.println("[ha] discovery published");
}

static void onMessage(char *topic, byte *payload, unsigned int len) {
  // Home Assistant restarted -> resend discovery.
  if (strcmp(topic, "homeassistant/status") == 0 && len >= 6 && memcmp(payload, "online", 6) == 0)
    discoveryPending = true;
}

static void tryConnect() {
  const MqttSettings &s = netMqttSettings();
  if (s.host.isEmpty()) return;
  mqtt.setServer(s.host.c_str(), s.port);
  Serial.printf("[ha] connecting to MQTT %s:%u...\n", s.host.c_str(), s.port);
  bool ok = mqtt.connect(devId.c_str(), s.user.isEmpty() ? nullptr : s.user.c_str(),
                         s.pass.isEmpty() ? nullptr : s.pass.c_str(), statusTopic.c_str(), 1, true,
                         "offline");
  if (ok) {
    mqtt.publish(statusTopic.c_str(), "online", true);
    mqtt.subscribe("homeassistant/status");
    discoveryPending = true;
  } else {
    Serial.printf("[ha] MQTT error %d\n", mqtt.state());
  }
}

void haBegin(const String &deviceId) {
  devId = deviceId;
  baseTopic = "weerstation/" + devId;
  statusTopic = baseTopic + "/status";
  stateTopic = baseTopic + "/state";
  mqtt.setBufferSize(1024);
  mqtt.setKeepAlive(30);
  mqtt.setSocketTimeout(5);
  mqtt.setCallback(onMessage);
}

void haLoop() {
  if (netMqttSettingsChanged() && mqtt.connected()) mqtt.disconnect();

  if (!netWifiConnected()) {
    if (wasConnected) Serial.println("[ha] MQTT disconnected (no WiFi)");
    wasConnected = false;
    return;
  }
  if (!mqtt.connected()) {
    if (wasConnected) Serial.println("[ha] MQTT disconnected");
    wasConnected = false;
    uint32_t now = millis();
    if (now - lastAttempt >= MQTT_RETRY_INTERVAL_MS || lastAttempt == 0) {
      lastAttempt = now;
      tryConnect();
    }
    return;
  }
  if (!wasConnected) Serial.println("[ha] MQTT connected");
  wasConnected = true;
  mqtt.loop();
  if (discoveryPending) publishDiscovery();
}

bool haConnected() { return mqtt.connected(); }

static void addNum(String &s, const char *key, float v, int decimals) {
  s += "\""; s += key; s += "\":";
  if (isnan(v) || isinf(v)) s += "null";
  else s += String(v, decimals);
  s += ",";
}

void haPublish(const WeatherData &d) {
  if (!mqtt.connected()) return;
  String s = "{";
  addNum(s, "wind_speed", d.windSpeedKmh, 1);
  addNum(s, "wind_gust", d.windGustKmh, 1);
  addNum(s, "wind_dir", d.windDirDeg, 0);
  s += "\"wind_dir_text\":\""; s += d.windDirText; s += "\",";
  addNum(s, "rain_today", d.rainTodayMm, 2);
  addNum(s, "rain_total", d.rainTotalMm, 2);
  addNum(s, "rain_rate", d.rainRateMmH, 2);
  s += "\"rain_tips\":"; s += d.rainTips; s += ",";
  addNum(s, "vane_mv", d.vaneMv, 0);
  addNum(s, "vane_ohm", d.vaneOhm, 0);
  s += "\"rssi\":"; s += WiFi.RSSI(); s += ",";
  s += "\"uptime\":"; s += millis() / 1000; s += ",";
  s += "\"internet\":"; s += netInternetOk() ? "true" : "false"; s += ",";
  s += "\"time_ok\":"; s += d.timeValid ? "true" : "false";
  s += "}";
  mqtt.publish(stateTopic.c_str(), s.c_str(), false);
}
