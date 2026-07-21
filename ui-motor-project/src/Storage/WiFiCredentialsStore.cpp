#include "Storage/WiFiCredentialsStore.h"

#include <Preferences.h>

#include "Config/Defaults.h"

namespace Storage {

namespace {
constexpr const char *kKeySsid = "ssid";
constexpr const char *kKeyPassword = "password";
constexpr const char *kKeyUseStaticIp = "staticIp";
constexpr const char *kKeyIp = "ip";
constexpr const char *kKeyGateway = "gateway";
constexpr const char *kKeySubnet = "subnet";
} // namespace

WiFiCredentials WiFiCredentialsStore::load() const {
    Preferences prefs;
    prefs.begin(Config::kNamespaceWiFi, /*readOnly=*/true);
    WiFiCredentials creds;
    creds.ssid = prefs.getString(kKeySsid, "");
    creds.password = prefs.getString(kKeyPassword, "");
    creds.valid = creds.ssid.length() > 0;
    creds.useStaticIp = prefs.getBool(kKeyUseStaticIp, false);
    creds.staticIp = prefs.getString(kKeyIp, "");
    creds.gateway = prefs.getString(kKeyGateway, "");
    creds.subnet = prefs.getString(kKeySubnet, "");
    prefs.end();
    return creds;
}

void WiFiCredentialsStore::save(const String &ssid, const String &password, bool useStaticIp,
                                 const String &staticIp, const String &gateway, const String &subnet) {
    Preferences prefs;
    prefs.begin(Config::kNamespaceWiFi, /*readOnly=*/false);
    prefs.putString(kKeySsid, ssid);
    prefs.putString(kKeyPassword, password);
    prefs.putBool(kKeyUseStaticIp, useStaticIp);
    prefs.putString(kKeyIp, staticIp);
    prefs.putString(kKeyGateway, gateway);
    prefs.putString(kKeySubnet, subnet);
    prefs.end();
}

void WiFiCredentialsStore::clear() {
    Preferences prefs;
    prefs.begin(Config::kNamespaceWiFi, /*readOnly=*/false);
    prefs.clear();
    prefs.end();
}

} // namespace Storage
