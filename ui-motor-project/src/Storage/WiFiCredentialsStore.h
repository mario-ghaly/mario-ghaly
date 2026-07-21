#pragma once

#include <Arduino.h>

// Persists WiFi station credentials in flash (via the Preferences/NVS
// library, as required by the spec) so the device reconnects automatically
// on the next boot. Split out from the rest of Storage (Settings,
// Calibration, Presets - added in Phase 6) because Network::NetworkManager
// needs it earlier, in Phase 3.
namespace Storage {

struct WiFiCredentials {
    String ssid;
    String password;
    bool valid = false;
    // Static IP configuration, optional - when useStaticIp is false the
    // device requests DHCP as before (the pre-existing, default behaviour).
    bool useStaticIp = false;
    String staticIp;
    String gateway;
    String subnet;
};

class WiFiCredentialsStore {
public:
    WiFiCredentials load() const;
    void save(const String &ssid, const String &password, bool useStaticIp = false, const String &staticIp = "",
              const String &gateway = "", const String &subnet = "");
    void clear();
};

} // namespace Storage
