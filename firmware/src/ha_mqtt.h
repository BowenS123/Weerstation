#pragma once
#include <Arduino.h>
#include "sensors.h"

// Home Assistant integration via MQTT with automatic discovery.
void haBegin(const String &deviceId);
void haLoop();
bool haConnected();               // MQTT broker (= Home Assistant side) reachable
void haPublish(const WeatherData &d);
