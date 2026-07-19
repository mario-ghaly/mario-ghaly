#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include "Axis/AxisManager.h"
#include "Network/NetworkManager.h"
#include "Safety/SafetyManager.h"

// Translates the WebSocket JSON protocol into calls on the domain managers,
// and builds the JSON telemetry snapshot broadcast back to clients. This is
// the only module that knows the wire format - AxisManager/NetworkManager/
// SafetyManager stay JSON-agnostic.
//
// Command set implemented so far (grows in Phase 5/6 as Calibration and
// Storage/Presets land): enable, disable, home, stop, jog, moveTo,
// wifiConnect, settingsSet. Settings applied via settingsSet take effect
// immediately but are not yet persisted across reboots - that arrives in
// Phase 6 alongside Storage.
namespace Core {

class CommandRouter {
public:
    CommandRouter(AxisControl::AxisManager &axisManager, Network::NetworkManager &networkManager,
                  Safety::SafetyManager &safetyManager);

    void handleCommand(const String &json);
    String buildStateJson() const;

private:
    AxisControl::AxisManager &axisManager_;
    Network::NetworkManager &networkManager_;
    Safety::SafetyManager &safetyManager_;

    void handleJog(JsonObjectConst cmd);
    void handleMoveTo(JsonObjectConst cmd);
    void handleWifiConnect(JsonObjectConst cmd);
    void handleSettingsSet(JsonObjectConst cmd);
};

} // namespace Core
