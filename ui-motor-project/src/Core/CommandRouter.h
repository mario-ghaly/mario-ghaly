#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <string>

#include "Axis/AxisManager.h"
#include "Calibration/CalibrationManager.h"
#include "Network/NetworkManager.h"
#include "Safety/SafetyManager.h"
#include "Storage/StorageManager.h"

// Translates the WebSocket JSON protocol into calls on the domain managers,
// and builds the JSON telemetry snapshot broadcast back to clients. This is
// the only module that knows the wire format - the domain managers stay
// JSON-agnostic.
//
// Full command set: enable, disable (each takes an optional "axis": "pan"/
// "tilt" to target a single axis; omitted means all axes, preserving prior
// behaviour), home, stop, jog, moveTo,
// wifiConnect (ssid/password, plus optional useStaticIp/staticIp/gateway/
// subnet - omitted means DHCP as before), wifiScan (starts an async scan;
// results ride the next few state broadcasts in "wifiScan"/"network.scanning"),
// settingsSet (persisted immediately via StorageManager; also carries
// externalTriggerEnabled, which arms/disarms the external trigger GPIO -
// see main.cpp's loop()), triggerTest (manually fires the same
// {"type":"trigger","armed":bool} broadcast the GPIO produces - "armed"
// reflects whether it's currently armed, so testing shows the same
// detected-but-not-armed feedback the real signal would give before it's
// armed - for testing without hardware wired up yet),
// calBegin/calSetMin/calSetMax/calSave/calCancel (a
// successful calSave persists), calImport (applies and persists a min/max
// pair restored from an exported calibration file, without the physical
// jog-to-limit workflow), presetSave/presetRename/presetDelete/
// presetMoveTo, factoryReset.
//
// Most commands only need the next periodic state broadcast to reflect
// their effect. Commands that can fail for reasons the UI should explain
// (calibration, presets) get an immediate ack/error JSON from
// handleCommand (empty string == no ack to send).
namespace Core {

class CommandRouter {
public:
    CommandRouter(AxisControl::AxisManager &axisManager, Network::NetworkManager &networkManager,
                  Safety::SafetyManager &safetyManager, Calibration::CalibrationManager &calibrationManager,
                  Storage::StorageManager &storageManager);

    String handleCommand(const String &json);
    String buildStateJson() const;

    // Set from Storage::MotionSettings on boot (see main.cpp's
    // restoreSavedState()) since this flag has no natural home in any other
    // domain manager - it just arms/disarms the external trigger GPIO.
    void setExternalTriggerEnabled(bool enabled) { externalTriggerEnabled_ = enabled; }
    bool externalTriggerEnabled() const { return externalTriggerEnabled_; }

private:
    AxisControl::AxisManager &axisManager_;
    Network::NetworkManager &networkManager_;
    Safety::SafetyManager &safetyManager_;
    Calibration::CalibrationManager &calibrationManager_;
    Storage::StorageManager &storageManager_;
    bool externalTriggerEnabled_ = false;

    void handleJog(JsonObjectConst cmd);
    void handleMoveTo(JsonObjectConst cmd);
    void handleWifiConnect(JsonObjectConst cmd);
    void handleSettingsSet(JsonObjectConst cmd);
    String handleCalibration(const char *cmd, JsonObjectConst cmdObj);
    String handlePreset(const char *cmd, JsonObjectConst cmdObj);

    void persistCurrentSettings();

    static String ackJson(bool ok, const std::string &message);
};

} // namespace Core
