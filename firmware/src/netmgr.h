#pragma once
#include <Arduino.h>

// Network management: WiFi, internet check and configuration hotspot.
// Three separate states are tracked:
//   WiFi connected      -> WiFi.isConnected()
//   internet reachable  -> TCP connection to public DNS servers (port 53)
//   Home Assistant      -> MQTT broker connected (see ha_mqtt.cpp)

enum class NetState { Connecting, Online, Portal, PortalRetry };

struct MqttSettings {
  String host;
  uint16_t port;
  String user;
  String pass;
};

void netBegin(const String &deviceId);
void netLoop();
void netOpenPortal(const char *reason);

NetState netState();
const char *netStateText();
bool netWifiConnected();
bool netInternetOk();
bool netTimeValid();             // clock set by NTP
bool netPortalActive();
const MqttSettings &netMqttSettings();
bool netMqttSettingsChanged();   // true once after a change in the portal
