#pragma once

#include <Arduino.h>

namespace Network {

enum class Mode {
    ConnectingSta,
    Connected,
    ApMode,
};

// Snapshot used by the WebServer layer to build the Dashboard's
// "Connection Status" and by the Settings page's WiFi panel.
struct NetworkStatus {
    Mode mode = Mode::ApMode;
    bool connected = false; // true only when mode == Connected
    String ssid;            // STA SSID when connected/connecting, AP SSID in AP mode
    String ipAddress;
    uint8_t apClientCount = 0;
    String deviceName;
};

} // namespace Network
