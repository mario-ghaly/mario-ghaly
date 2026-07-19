#pragma once

#include <Arduino.h>
#include <cstdint>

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

class NetworkManager {
public:
    explicit NetworkManager(Storage::WiFiCredentialsStore &credentials);

    // Loads any saved credentials and starts connecting, or starts the AP
    // immediately if none are saved. Call once from setup().
    void begin(const String &deviceName);

    // Advances the connection state machine. Call every loop iteration.
    void update();

    // Persists new credentials and attempts to connect to them. Used by the
    // Settings page and the first-boot AP setup flow.
    void connect(const String &ssid, const String &password);

    // Erases saved credentials and switches to AP mode. Used by
    // Safety::SafetyManager::factoryReset().
    void forget();

    void setDeviceName(const String &name) { deviceName_ = name; }

    NetworkStatus status() const;

private:
    Storage::WiFiCredentialsStore &credentials_;
    Mode mode_ = Mode::ApMode;
    String deviceName_;
    String apSsid_;
    String pendingSsid_;
    String pendingPassword_;
    uint32_t staAttemptStartMs_ = 0;

    void startApMode();
    void startStaAttempt(const String &ssid, const String &password);
    static String uniqueApSsid();
};

} // namespace Network
