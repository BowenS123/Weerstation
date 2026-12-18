#pragma once
// Copy this file to secrets.h and fill in your own values.
// secrets.h is listed in .gitignore: NEVER commit real passwords to GitHub.
//
// The WiFi network and MQTT broker are NOT set here but through the configuration
// hotspot (see docs/netwerk-en-hotspot.md). They are stored in the ESP32's flash (NVS).

// Password of the configuration hotspot (at least 8 characters, WPA2).
#define AP_PASSWORD "CHANGE_ME_8+"
