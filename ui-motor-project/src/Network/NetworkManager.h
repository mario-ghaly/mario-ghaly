#pragma once

#include <Arduino.h>
#include <cstdint>
#include <vector>

#include "Network/NetworkStatus.h"
#include "Storage/WiFiCredentialsStore.h"

// Non-blocking WiFi state machine:
//   - First boot (no saved credentials): starts an Access Point immediately
//     so the user can submit WiFi credentials through the Web UI.
//   - Saved credentials present: attempts a station (STA) connection with a
//     bounded timeout (Config::kStaConnectTimeoutMs).
//   - Timeout, connection failure, or an established connection dropping:
//     falls back to Access Point mode automatically.
// The Access Point always uses a static IP of 192.168.4.1 (Config defaults),
// including after a factory reset.
namespace Network {

// One access point found by a scan - the minimum a user needs to recognize
// their network and gauge signal quality.
struct ScanResult {
    String ssid;
    int32_t rssi = 0;
    bool open = false;
};

class NetworkManager {
public:
    explicit NetworkManager(Storage::WiFiCredentialsStore &credentials);

    // Loads any saved credentials and starts connecting, or starts the AP
    // immediately if none are saved. Call once from setup().
    void begin(const String &deviceName);

    // Advances the connection state machine. Call every loop iteration.
    void update();

    // Persists new credentials and attempts to connect to them. Used by the
    // Settings page and the first-boot AP setup flow. When useStaticIp is
    // false (the default), the device requests DHCP as before.
    void connect(const String &ssid, const String &password, bool useStaticIp = false, const String &staticIp = "",
                 const String &gateway = "", const String &subnet = "");

    // Erases saved credentials and switches to AP mode. Used by
    // Safety::SafetyManager::factoryReset().
    void forget();

    void setDeviceName(const String &name) { deviceName_ = name; }

    NetworkStatus status() const;

    // Starts an asynchronous network scan (non-blocking - WiFi.scanNetworks
    // runs in the background, results are picked up from update()). A scan
    // already in progress is left alone.
    void startScan();
    bool isScanning() const { return scanning_; }
    const std::vector<ScanResult> &scanResults() const { return scanResults_; }

private:
    Storage::WiFiCredentialsStore &credentials_;
    Mode mode_ = Mode::ApMode;
    String deviceName_;
    String apSsid_;
    String pendingSsid_;
    String pendingPassword_;
    bool pendingUseStaticIp_ = false;
    String pendingStaticIp_;
    String pendingGateway_;
    String pendingSubnet_;
    uint32_t staAttemptStartMs_ = 0;

    bool scanning_ = false;
    std::vector<ScanResult> scanResults_;

    void startApMode();
    void startStaAttempt(const String &ssid, const String &password, bool useStaticIp, const String &staticIp,
                          const String &gateway, const String &subnet);
    static String uniqueApSsid();
};

} // namespace Network
