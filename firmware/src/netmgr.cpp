// State machine for WiFi + configuration hotspot. See docs/netwerk-en-hotspot.md.
//
//  [Connecting] --connected--> [Online]
//       |  no credentials or timeout                  | WiFi lost > 2 min, or
//       v                                             | internet lost > 15 min, or
//  [Portal] <-----------------------------------------+ button held 3 s
//    | valid settings saved -> [Online]
//    | internet back (STA stayed connected) -> [Online]
//    | every 5 min, if nobody is on the hotspot -> [PortalRetry]
//  [PortalRetry] --connected--> [Online] / --timeout--> [Portal]

#include "netmgr.h"
#include "config.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include <Preferences.h>
#include <time.h>

static WiFiManager wm;
static Preferences prefs;
static NetState state = NetState::Connecting;
static String apName, hostName;
static MqttSettings mqtt;
static bool mqttChanged = false;

static uint32_t stateSince = 0;
static uint32_t wifiLostSince = 0;     // 0 = WiFi OK
static uint32_t internetLostSince = 0; // 0 = internet OK
static uint32_t lastInternetCheck = 0;
static uint32_t lastPortalRetry = 0;
static bool internetOk = false;
static bool ntpStarted = false;
static uint32_t ntpStartedAt = 0;
static uint32_t buttonDownSince = 0;
static bool portalManual = false;     // opened by button: do not auto-close on internet OK

static char portBuf[6];
static WiFiManagerParameter pHeader("<hr><h3>MQTT / Home Assistant</h3>");
static WiFiManagerParameter pHost("mqtt_host", "MQTT-broker (IP of hostnaam)", "", 64);
static WiFiManagerParameter pPort("mqtt_port", "MQTT-poort", "1883", 5);
static WiFiManagerParameter pUser("mqtt_user", "MQTT-gebruiker", "", 32);
static WiFiManagerParameter pPass("mqtt_pass", "MQTT-wachtwoord (leeg = ongewijzigd)", "", 64,
                                  "type='password'");

static void setState(NetState s) {
  if (s == state) return;
  state = s;
  stateSince = millis();
  Serial.printf("[net] state -> %s\n", netStateText());
}

// The ESP32 has one radio: while it keeps searching for a lost network in the background it
// hops channels, and phones can see the hotspot but cannot join it. So stop searching as long
// as the hotspot is open; PortalRetry does the periodic retries.
static void stopBackgroundReconnect() {
  if (!WiFi.getAutoReconnect()) return;
  WiFi.setAutoReconnect(false);
  delay(50);          // let a reconnect that is already being handled finish first
  WiFi.disconnect();  // stop the current attempt; saved credentials are kept
}

static void onSaveParams() {
  WiFi.setAutoReconnect(true);  // allow retries while the new network is being tried
  mqtt.host = pHost.getValue();
  mqtt.host.trim();
  long port = atol(pPort.getValue());
  mqtt.port = (port > 0 && port < 65536) ? (uint16_t)port : 1883;
  mqtt.user = pUser.getValue();
  if (strlen(pPass.getValue()) > 0) mqtt.pass = pPass.getValue();
  prefs.putString("host", mqtt.host);
  prefs.putUShort("port", mqtt.port);
  prefs.putString("user", mqtt.user);
  prefs.putString("pass", mqtt.pass);
  mqttChanged = true;
  Serial.printf("[net] MQTT settings saved: %s:%u\n", mqtt.host.c_str(), mqtt.port);
}

static bool checkInternet() {
  // TCP connection to two independent DNS servers. One success is enough.
  static const IPAddress targets[] = {IPAddress(1, 1, 1, 1), IPAddress(8, 8, 8, 8)};
  for (const IPAddress &ip : targets) {
    WiFiClient c;
    if (c.connect(ip, 53, 3000)) {
      c.stop();
      return true;
    }
  }
  return false;
}

static void startNtp() {
  configTzTime(TZ_INFO, NTP_SERVER, NTP_SERVER2, NTP_SERVER3);
  ntpStarted = true;
  ntpStartedAt = millis();
}

static void startNtpOnce() {
  if (!ntpStarted) startNtp();
}

// SNTP normally keeps retrying by itself. On 2026-12-18 the clock stayed unset for hours after a
// boot (the daily rain total did not reset), so restart SNTP if the clock is still not set.
static void checkNtp(uint32_t now) {
  if (!ntpStarted || netTimeValid() || now - ntpStartedAt < NTP_RESTART_MS) return;
  IPAddress ip;
  bool dnsOk = WiFi.hostByName(NTP_SERVER, ip) == 1;
  Serial.printf("[net] clock still not set, restarting NTP (DNS %s)\n", dnsOk ? "OK" : "FAILED");
  startNtp();
}

void netOpenPortal(const char *reason) {
  if (wm.getConfigPortalActive()) return;
  Serial.printf("[net] opening hotspot '%s' (%s)\n", apName.c_str(), reason);
  // Pre-fill the fields with the current values (never show the password).
  snprintf(portBuf, sizeof(portBuf), "%u", mqtt.port);
  pHost.setValue(mqtt.host.c_str(), 64);
  pPort.setValue(portBuf, 5);
  pUser.setValue(mqtt.user.c_str(), 32);
  if (!WiFi.isConnected()) stopBackgroundReconnect();
  wm.startConfigPortal(apName.c_str(), AP_PASSWORD);
  portalManual = false;
  lastPortalRetry = millis();
  setState(NetState::Portal);
}

static void enterOnline() {
  WiFi.setAutoReconnect(true);
  wifiLostSince = 0;
  internetLostSince = 0;
  lastInternetCheck = millis() - INTERNET_CHECK_INTERVAL_MS + 2000; // check within 2 s
  startNtpOnce();
  setState(NetState::Online);
  Serial.printf("[net] connected to '%s', IP %s, RSSI %d dBm\n", WiFi.SSID().c_str(),
                WiFi.localIP().toString().c_str(), WiFi.RSSI());
}

static void updateInternet(uint32_t now) {
  if (now - lastInternetCheck < INTERNET_CHECK_INTERVAL_MS) return;
  lastInternetCheck = now;
  bool ok = WiFi.isConnected() && checkInternet();
  if (ok != internetOk) Serial.printf("[net] internet %s\n", ok ? "reachable" : "NOT reachable");
  internetOk = ok;
  if (ok) internetLostSince = 0;
  else if (internetLostSince == 0) internetLostSince = now ? now : 1;
}

static void handleButton(uint32_t now) {
  static bool handled = false;  // one action per press: wait until released
  if (digitalRead(PIN_CONFIG_BUTTON) == LOW) {
    if (buttonDownSince == 0) buttonDownSince = now ? now : 1;
    else if (!handled && now - buttonDownSince >= CONFIG_BUTTON_HOLD_MS) {
      handled = true;
      netOpenPortal("config button");
      portalManual = true;
      stateSince = millis();  // full MANUAL_PORTAL_MS, also if the hotspot was already open
    }
  } else {
    buttonDownSince = 0;
    handled = false;
  }
}

static void updateLed(uint32_t now) {
  bool on;
  switch (state) {
    case NetState::Online:  on = internetOk || (now / 1000) % 4 != 0; break; // on; briefly off without internet
    case NetState::Portal:  on = (now / 150) % 2; break;                     // fast blink
    default:                on = (now / 600) % 2; break;                     // slow blink
  }
  digitalWrite(PIN_STATUS_LED, on);
}

void netBegin(const String &deviceId) {
  pinMode(PIN_CONFIG_BUTTON, INPUT_PULLUP);
  pinMode(PIN_STATUS_LED, OUTPUT);

  String suffix = deviceId.substring(deviceId.length() - 6);
  suffix.toUpperCase();
  apName = String("Weerstation-") + suffix;
  hostName = deviceId;

  prefs.begin("mqtt", false);
  mqtt.host = prefs.getString("host", "");
  mqtt.port = prefs.getUShort("port", 1883);
  mqtt.user = prefs.getString("user", "");
  mqtt.pass = prefs.getString("pass", "");

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(hostName.c_str());
  WiFi.setAutoReconnect(true);   // the ESP32 recovers short outages itself

  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(0);  // hotspot stays open until reconfigured or recovered
  wm.setConnectTimeout(20);
  wm.setBreakAfterConfig(false); // failed attempt -> hotspot stays available
  wm.setHostname(hostName.c_str());
  wm.setTitle(DEVICE_NAME);
  wm.setShowInfoUpdate(false);   // no firmware upload through the hotspot
  std::vector<const char *> menu = {"wifi", "info", "restart"};
  wm.setMenu(menu);
  wm.addParameter(&pHeader);
  wm.addParameter(&pHost);
  wm.addParameter(&pPort);
  wm.addParameter(&pUser);
  wm.addParameter(&pPass);
  wm.setSaveParamsCallback(onSaveParams);

  stateSince = millis();
  if (wm.getWiFiIsSaved()) {
    Serial.println("[net] connecting to saved WiFi...");
    WiFi.begin();
    setState(NetState::Connecting);
  } else {
    netOpenPortal("no WiFi credentials");
  }
}

void netLoop() {
  uint32_t now = millis();
  handleButton(now);
  updateLed(now);

  if (wm.getConfigPortalActive()) {
    if (wm.process()) {  // new settings worked
      if (wm.getConfigPortalActive()) wm.stopConfigPortal();
      enterOnline();
      return;
    }
  }

  // Refresh: the button or the portal may have set stateSince/lastPortalRetry after 'now' was
  // read. An older 'now' would make "now - stateSince" underflow and close the hotspot at once.
  now = millis();

  switch (state) {
    case NetState::Connecting:
      if (WiFi.isConnected()) enterOnline();
      else if (now - stateSince >= WIFI_CONNECT_TIMEOUT_MS) netOpenPortal("connect failed");
      break;

    case NetState::Online:
      if (!WiFi.isConnected()) {
        internetOk = false;
        if (wifiLostSince == 0) {
          wifiLostSince = now ? now : 1;
          Serial.println("[net] WiFi lost, auto-reconnecting...");
        } else if (now - wifiLostSince >= WIFI_LOSS_PORTAL_MS) {
          netOpenPortal("WiFi lost too long");
        }
      } else {
        if (wifiLostSince) Serial.println("[net] WiFi restored");
        wifiLostSince = 0;
        updateInternet(now);
        checkNtp(now);
        if (internetLostSince && now - internetLostSince >= INTERNET_LOSS_PORTAL_MS)
          netOpenPortal("internet lost too long");
      }
      break;

    case NetState::Portal:
      if (WiFi.isConnected()) {
        // STA stayed connected (portal opened for internet loss or by button): close when appropriate.
        updateInternet(now);
        bool close = portalManual ? (now - stateSince >= MANUAL_PORTAL_MS)
                                  : (internetOk && now - stateSince > 5000);
        if (close) {
          Serial.println("[net] connection OK, closing hotspot");
          wm.stopConfigPortal();
          enterOnline();
        }
        break;
      }
      stopBackgroundReconnect();  // WiFi dropped or new settings failed: keep the hotspot usable
      if (wm.getWiFiIsSaved() && now - lastPortalRetry >= PORTAL_RETRY_INTERVAL_MS) {
        lastPortalRetry = now;
        if (WiFi.softAPgetStationNum() > 0) break;  // someone is configuring: do not interrupt
        Serial.println("[net] retrying saved WiFi...");
        wm.stopConfigPortal();
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);
        WiFi.begin();
        setState(NetState::PortalRetry);
      }
      break;

    case NetState::PortalRetry:
      if (WiFi.isConnected()) enterOnline();
      else if (now - stateSince >= PORTAL_RETRY_TIMEOUT_MS) netOpenPortal("retry failed");
      break;
  }
}

NetState netState() { return state; }
const char *netStateText() {
  switch (state) {
    case NetState::Connecting:  return "connecting";
    case NetState::Online:      return "online";
    case NetState::Portal:      return "hotspot";
    case NetState::PortalRetry: return "retry";
  }
  return "?";
}
bool netWifiConnected() { return WiFi.isConnected(); }
bool netInternetOk() { return WiFi.isConnected() && internetOk; }
bool netTimeValid() { return time(nullptr) > 1704067200; }  // after 2024-01-01: set by NTP
bool netPortalActive() { return wm.getConfigPortalActive(); }
const MqttSettings &netMqttSettings() { return mqtt; }
bool netMqttSettingsChanged() {
  bool c = mqttChanged;
  mqttChanged = false;
  return c;
}
