#include "Network/NetworkManager.h"

#include <WiFi.h>

#include "Config/Defaults.h"

namespace Network {

NetworkManager::NetworkManager(Storage::WiFiCredentialsStore &credentials) : credentials_(credentials) {}

String NetworkManager::uniqueApSsid() {
    // Last 3 bytes of the STA MAC keep the SSID short but unique per device,
    // so multiple units on a bench don't collide during first-time setup.
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char suffix[7];
    snprintf(suffix, sizeof(suffix), "%02X%02X%02X", mac[3], mac[4], mac[5]);
    return String(Config::kApSsidPrefix) + suffix;
}

void NetworkManager::begin(const String &deviceName) {
    deviceName_ = deviceName;
    apSsid_ = uniqueApSsid();

    const Storage::WiFiCredentials saved = credentials_.load();
    if (saved.valid) {
        startStaAttempt(saved.ssid, saved.password, saved.useStaticIp, saved.staticIp, saved.gateway, saved.subnet);
    } else {
        startApMode();
    }
}

void NetworkManager::update() {
    switch (mode_) {
        case Mode::ConnectingSta:
            if (WiFi.status() == WL_CONNECTED) {
                mode_ = Mode::Connected;
            } else if (millis() - staAttemptStartMs_ > Config::kStaConnectTimeoutMs) {
                startApMode();
            }
            break;

        case Mode::Connected:
            if (WiFi.status() != WL_CONNECTED) {
                // Link dropped - try to re-establish it before giving up and
                // falling back to AP, using the same bounded timeout.
                startStaAttempt(pendingSsid_, pendingPassword_, pendingUseStaticIp_, pendingStaticIp_, pendingGateway_,
                                 pendingSubnet_);
            }
            break;

        case Mode::ApMode:
            // Nothing to poll: the AP itself doesn't "fail". A new attempt
            // is only started when connect() is called from the UI.
            break;
    }

    if (scanning_) {
        const int16_t n = WiFi.scanComplete();
        if (n >= 0) {
            scanResults_.clear();
            scanResults_.reserve(n);
            for (int16_t i = 0; i < n; ++i) {
                ScanResult r;
                r.ssid = WiFi.SSID(i);
                r.rssi = WiFi.RSSI(i);
                r.open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
                scanResults_.push_back(r);
            }
            WiFi.scanDelete();
            scanning_ = false;
        } else if (n == WIFI_SCAN_FAILED) {
            scanning_ = false;
        }
    }
}

void NetworkManager::connect(const String &ssid, const String &password, bool useStaticIp, const String &staticIp,
                              const String &gateway, const String &subnet) {
    credentials_.save(ssid, password, useStaticIp, staticIp, gateway, subnet);
    startStaAttempt(ssid, password, useStaticIp, staticIp, gateway, subnet);
}

void NetworkManager::forget() {
    credentials_.clear();
    startApMode();
}

void NetworkManager::startScan() {
    if (scanning_) return;
    scanning_ = true;
    WiFi.scanNetworks(/*async=*/true);
}

void NetworkManager::startStaAttempt(const String &ssid, const String &password, bool useStaticIp,
                                      const String &staticIp, const String &gateway, const String &subnet) {
    pendingSsid_ = ssid;
    pendingPassword_ = password;
    pendingUseStaticIp_ = useStaticIp;
    pendingStaticIp_ = staticIp;
    pendingGateway_ = gateway;
    pendingSubnet_ = subnet;
    WiFi.mode(WIFI_STA);
    if (useStaticIp) {
        IPAddress ip, gw, mask;
        ip.fromString(staticIp);
        gw.fromString(gateway);
        mask.fromString(subnet);
        WiFi.config(ip, gw, mask);
    } else {
        // Explicitly request DHCP - WiFi.config() may have been left in a
        // static configuration by an earlier connection attempt.
        WiFi.config(IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0));
    }
    WiFi.begin(ssid.c_str(), password.c_str());
    staAttemptStartMs_ = millis();
    mode_ = Mode::ConnectingSta;
}

void NetworkManager::startApMode() {
    WiFi.mode(WIFI_AP);
    const IPAddress ip(Config::kApIp0, Config::kApIp1, Config::kApIp2, Config::kApIp3);
    const IPAddress netmask(255, 255, 255, 0);
    WiFi.softAPConfig(ip, ip, netmask);
    WiFi.softAP(apSsid_.c_str(), Config::kApPassword);
    mode_ = Mode::ApMode;
}

NetworkStatus NetworkManager::status() const {
    NetworkStatus s;
    s.mode = mode_;
    s.deviceName = deviceName_;

    switch (mode_) {
        case Mode::ConnectingSta:
            s.connected = false;
            s.ssid = pendingSsid_;
            s.ipAddress = "";
            break;
        case Mode::Connected:
            s.connected = true;
            s.ssid = WiFi.SSID();
            s.ipAddress = WiFi.localIP().toString();
            break;
        case Mode::ApMode:
            s.connected = false;
            s.ssid = apSsid_;
            s.ipAddress = WiFi.softAPIP().toString();
            s.apClientCount = WiFi.softAPgetStationNum();
            break;
    }
    return s;
}

} // namespace Network
