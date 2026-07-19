#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <string>

#include "Axis/AxisManager.h"
#include "Calibration/CalibrationManager.h"
#include "Network/NetworkManager.h"
#include "Safety/SafetyManager.h"

// Translates the WebSocket JSON protocol into calls on the domain managers,
// and builds the JSON telemetry snapshot broadcast back to clients. This is
// the only module that knows the wire format - AxisManager/NetworkManager/
// SafetyManager/CalibrationManager stay JSON-agnostic.
//
// Command set implemented so far (grows in Phase 6 as Storage/Presets
// land): enable, disable, home, stop, jog, moveTo, wifiConnect,
// settingsSet, calBegin/calSetMin/calSetMax/calSave/calCancel. Settings
// applied via settingsSet take effect immediately but are not yet
// persisted across reboots - that arrives in Phase 6 alongside Storage,
// which is also when a saved calibration starts surviving a reboot.
//
// Most commands only need the next periodic state broadcast to reflect
// their effect. Calibration commands can fail for reasons the UI should
// explain (e.g. "enable motors first"), so handleCommand returns an
// immediate ack/error JSON string for those (empty string == no ack to send).
namespace Core {

class CommandRouter {
public:
    CommandRouter(AxisControl::AxisManager &axisManager, Network::NetworkManager &networkManager,
                  Safety::SafetyManager &safetyManager, Calibration::CalibrationManager &calibrationManager);

    String handleCommand(const String &json);
    String buildStateJson() const;

private:
    AxisControl::AxisManager &axisManager_;
    Network::NetworkManager &networkManager_;
    Safety::SafetyManager &safetyManager_;
    Calibration::CalibrationManager &calibrationManager_;

    void handleJog(JsonObjectConst cmd);
    void handleMoveTo(JsonObjectConst cmd);
    void handleWifiConnect(JsonObjectConst cmd);
    void handleSettingsSet(JsonObjectConst cmd);
    String handleCalibration(const char *cmd, JsonObjectConst cmdObj);

    static String ackJson(bool ok, const std::string &message);
};

} // namespace Core
