#include "Storage/WiFiCredentialsStore.h"

#include <Preferences.h>

#include "Config/Defaults.h"

namespace Storage {

namespace {
constexpr const char *kKeySsid = "ssid";
constexpr const char *kKeyPassword = "password";
} // namespace

WiFiCredentials WiFiCredentialsStore::load() const {
    Preferences prefs;
    prefs.begin(Config::kNamespaceWiFi, /*readOnly=*/true);
    WiFiCredentials creds;
    creds.ssid = prefs.getString(kKeySsid, "");
    creds.password = prefs.getString(kKeyPassword, "");
    creds.valid = creds.ssid.length() > 0;
    prefs.end();
    return creds;
}

void WiFiCredentialsStore::save(const String &ssid, const String &password) {
    Preferences prefs;
    prefs.begin(Config::kNamespaceWiFi, /*readOnly=*/false);
    prefs.putString(kKeySsid, ssid);
    prefs.putString(kKeyPassword, password);
    prefs.end();
}

void WiFiCredentialsStore::clear() {
    Preferences prefs;
    prefs.begin(Config::kNamespaceWiFi, /*readOnly=*/false);
    prefs.clear();
    prefs.end();
}

} // namespace Storage
