#include "Core/CommandRouter.h"

namespace Core {

namespace {

bool parseAxisId(const char *s, AxisControl::AxisId &out) {
    if (strcmp(s, "pan") == 0) {
        out = AxisControl::AxisId::Pan;
        return true;
    }
    if (strcmp(s, "tilt") == 0) {
        out = AxisControl::AxisId::Tilt;
        return true;
    }
    return false;
}

} // namespace

CommandRouter::CommandRouter(AxisControl::AxisManager &axisManager, Network::NetworkManager &networkManager,
                              Safety::SafetyManager &safetyManager, Calibration::CalibrationManager &calibrationManager,
                              Storage::StorageManager &storageManager)
    : axisManager_(axisManager),
      networkManager_(networkManager),
      safetyManager_(safetyManager),
      calibrationManager_(calibrationManager),
      storageManager_(storageManager) {}

String CommandRouter::handleCommand(const String &json) {
    JsonDocument doc;
    if (deserializeJson(doc, json) != DeserializationError::Ok) return "";

    const char *cmd = doc["cmd"] | "";

    if (strcmp(cmd, "enable") == 0) {
        safetyManager_.clearEmergencyStop();
        AxisControl::AxisId axisId;
        if (parseAxisId(doc["axis"] | "", axisId)) {
            axisManager_.axis(axisId).setEnabled(true);
        } else {
            axisManager_.setEnabledAll(true);
        }
    } else if (strcmp(cmd, "disable") == 0) {
        AxisControl::AxisId axisId;
        if (parseAxisId(doc["axis"] | "", axisId)) {
            axisManager_.axis(axisId).setEnabled(false);
        } else {
            axisManager_.setEnabledAll(false);
        }
    } else if (strcmp(cmd, "home") == 0) {
        if (!safetyManager_.isEmergencyActive()) axisManager_.homeAll();
    } else if (strcmp(cmd, "stop") == 0) {
        safetyManager_.triggerEmergencyStop();
    } else if (strcmp(cmd, "jog") == 0) {
        handleJog(doc.as<JsonObjectConst>());
    } else if (strcmp(cmd, "moveTo") == 0) {
        handleMoveTo(doc.as<JsonObjectConst>());
    } else if (strcmp(cmd, "wifiConnect") == 0) {
        handleWifiConnect(doc.as<JsonObjectConst>());
    } else if (strcmp(cmd, "wifiScan") == 0) {
        networkManager_.startScan();
    } else if (strcmp(cmd, "settingsSet") == 0) {
        handleSettingsSet(doc.as<JsonObjectConst>());
    } else if (strcmp(cmd, "triggerTest") == 0) {
        // Mirrors the real GPIO edge's behaviour exactly, including
        // whether it's currently armed, so testing before any wiring is
        // done shows the same "detected but not armed" feedback the real
        // signal would give.
        return String("{\"type\":\"trigger\",\"armed\":") + (externalTriggerEnabled_ ? "true" : "false") + "}";
    } else if (strncmp(cmd, "cal", 3) == 0) {
        return handleCalibration(cmd, doc.as<JsonObjectConst>());
    } else if (strncmp(cmd, "preset", 6) == 0) {
        return handlePreset(cmd, doc.as<JsonObjectConst>());
    } else if (strcmp(cmd, "factoryReset") == 0) {
        safetyManager_.factoryReset(); // does not return - the device reboots
    }
    return "";
}

void CommandRouter::handleJog(JsonObjectConst cmd) {
    if (safetyManager_.isEmergencyActive()) return;
    axisManager_.pan().jog(cmd["pan"] | 0.0f);
    axisManager_.tilt().jog(cmd["tilt"] | 0.0f);
}

void CommandRouter::handleMoveTo(JsonObjectConst cmd) {
    if (safetyManager_.isEmergencyActive()) return;
    if (!cmd["pan"].isNull()) axisManager_.pan().setTargetPosition(cmd["pan"].as<long>());
    if (!cmd["tilt"].isNull()) axisManager_.tilt().setTargetPosition(cmd["tilt"].as<long>());
}

void CommandRouter::handleWifiConnect(JsonObjectConst cmd) {
    const char *ssid = cmd["ssid"] | "";
    const char *password = cmd["password"] | "";
    if (strlen(ssid) > 0) {
        const bool useStaticIp = cmd["useStaticIp"] | false;
        const char *staticIp = cmd["staticIp"] | "";
        const char *gateway = cmd["gateway"] | "";
        const char *subnet = cmd["subnet"] | "";
        networkManager_.connect(ssid, password, useStaticIp, staticIp, gateway, subnet);
    }
}

void CommandRouter::handleSettingsSet(JsonObjectConst cmd) {
    if (!cmd["maxSpeedPan"].isNull()) axisManager_.pan().setMaxSpeed(cmd["maxSpeedPan"].as<float>());
    if (!cmd["maxSpeedTilt"].isNull()) axisManager_.tilt().setMaxSpeed(cmd["maxSpeedTilt"].as<float>());
    if (!cmd["accelPan"].isNull()) axisManager_.pan().setAcceleration(cmd["accelPan"].as<float>());
    if (!cmd["accelTilt"].isNull()) axisManager_.tilt().setAcceleration(cmd["accelTilt"].as<float>());
    if (!cmd["invertPan"].isNull()) axisManager_.pan().setInvertDirection(cmd["invertPan"].as<bool>());
    if (!cmd["invertTilt"].isNull()) axisManager_.tilt().setInvertDirection(cmd["invertTilt"].as<bool>());
    if (!cmd["microstep"].isNull()) {
        const auto mode = static_cast<Motor::MicrostepMode>(cmd["microstep"].as<uint8_t>());
        axisManager_.pan().setMicrostepMode(mode);
        axisManager_.tilt().setMicrostepMode(mode);
    }
    if (!cmd["deviceName"].isNull()) {
        networkManager_.setDeviceName(cmd["deviceName"].as<String>());
    }
    if (!cmd["externalTriggerEnabled"].isNull()) {
        externalTriggerEnabled_ = cmd["externalTriggerEnabled"].as<bool>();
    }
    persistCurrentSettings();
}

void CommandRouter::persistCurrentSettings() {
    Storage::MotionSettings s;
    s.maxSpeedPan = axisManager_.pan().maxSpeed();
    s.maxSpeedTilt = axisManager_.tilt().maxSpeed();
    s.accelPan = axisManager_.pan().acceleration();
    s.accelTilt = axisManager_.tilt().acceleration();
    s.microstep = static_cast<uint8_t>(axisManager_.pan().microstepMode());
    s.invertPan = axisManager_.pan().invertDirection();
    s.invertTilt = axisManager_.tilt().invertDirection();
    s.deviceName = networkManager_.status().deviceName;
    s.externalTriggerEnabled = externalTriggerEnabled_;
    storageManager_.saveSettings(s);
}

String CommandRouter::ackJson(bool ok, const std::string &message) {
    JsonDocument doc;
    doc["type"] = "ack";
    doc["ok"] = ok;
    doc["message"] = message.c_str();
    String out;
    serializeJson(doc, out);
    return out;
}

String CommandRouter::handleCalibration(const char *cmd, JsonObjectConst cmdObj) {
    AxisControl::AxisId axisId;
    if (!parseAxisId(cmdObj["axis"] | "", axisId)) {
        return ackJson(false, "Missing or invalid \"axis\" (expected \"pan\" or \"tilt\")");
    }

    Calibration::CalibrationResult result{};
    if (strcmp(cmd, "calBegin") == 0) {
        result = calibrationManager_.begin(axisId);
    } else if (strcmp(cmd, "calSetMin") == 0) {
        result = calibrationManager_.setMinimum(axisId);
    } else if (strcmp(cmd, "calSetMax") == 0) {
        result = calibrationManager_.setMaximum(axisId);
    } else if (strcmp(cmd, "calSave") == 0) {
        result = calibrationManager_.save(axisId);
        if (result.success) {
            const AxisControl::AxisStatus status = axisManager_.axis(axisId).status();
            storageManager_.saveCalibration(axisId, {status.minLimitSteps, status.maxLimitSteps, true});
        }
    } else if (strcmp(cmd, "calCancel") == 0) {
        result = calibrationManager_.cancel(axisId);
    } else if (strcmp(cmd, "calImport") == 0) {
        const long lo = cmdObj["min"] | 0L;
        const long hi = cmdObj["max"] | 0L;
        if (lo >= hi) {
            return ackJson(false, "Invalid calibration file: min must be less than max");
        }
        axisManager_.axis(axisId).applyStoredCalibration(lo, hi, true);
        storageManager_.saveCalibration(axisId, {lo, hi, true});
        result = {true, "Calibration imported"};
    } else {
        return "";
    }
    return ackJson(result.success, result.message);
}

String CommandRouter::handlePreset(const char *cmd, JsonObjectConst cmdObj) {
    if (strcmp(cmd, "presetSave") == 0) {
        const String name = cmdObj["name"] | "Preset";
        const long pan = axisManager_.pan().status().currentPositionSteps;
        const long tilt = axisManager_.tilt().status().currentPositionSteps;
        const uint8_t id = storageManager_.savePreset(name, pan, tilt);
        return ackJson(id != 0, id != 0 ? "Position saved" : "Preset storage is full");
    }

    if (strcmp(cmd, "presetRename") == 0) {
        const uint8_t id = cmdObj["id"] | 0;
        const String name = cmdObj["name"] | "";
        const bool ok = name.length() > 0 && storageManager_.renamePreset(id, name);
        return ackJson(ok, ok ? "Preset renamed" : "Preset not found");
    }

    if (strcmp(cmd, "presetDelete") == 0) {
        const uint8_t id = cmdObj["id"] | 0;
        const bool ok = storageManager_.deletePreset(id);
        return ackJson(ok, ok ? "Preset deleted" : "Preset not found");
    }

    if (strcmp(cmd, "presetMoveTo") == 0) {
        if (safetyManager_.isEmergencyActive()) {
            return ackJson(false, "Clear the emergency stop first");
        }
        const uint8_t id = cmdObj["id"] | 0;
        for (const Storage::Preset &p : storageManager_.loadPresets()) {
            if (p.id == id) {
                axisManager_.pan().setTargetPosition(p.panSteps);
                axisManager_.tilt().setTargetPosition(p.tiltSteps);
                return ackJson(true, "Moving to preset");
            }
        }
        return ackJson(false, "Preset not found");
    }

    return "";
}

String CommandRouter::buildStateJson() const {
    JsonDocument doc;
    doc["type"] = "state";

    const Network::NetworkStatus netStatus = networkManager_.status();
    JsonObject net = doc["network"].to<JsonObject>();
    switch (netStatus.mode) {
        case Network::Mode::Connected:
            net["mode"] = "connected";
            break;
        case Network::Mode::ConnectingSta:
            net["mode"] = "connecting";
            break;
        case Network::Mode::ApMode:
            net["mode"] = "ap";
            break;
    }
    net["connected"] = netStatus.connected;
    net["ssid"] = netStatus.ssid;
    net["ip"] = netStatus.ipAddress;
    net["apClients"] = netStatus.apClientCount;
    net["deviceName"] = netStatus.deviceName;
    net["scanning"] = networkManager_.isScanning();

    JsonArray wifiScan = doc["wifiScan"].to<JsonArray>();
    for (const Network::ScanResult &r : networkManager_.scanResults()) {
        JsonObject item = wifiScan.add<JsonObject>();
        item["ssid"] = r.ssid;
        item["rssi"] = r.rssi;
        item["open"] = r.open;
    }

    JsonObject safety = doc["safety"].to<JsonObject>();
    safety["emergency"] = safetyManager_.isEmergencyActive();

    // Iterate every registered axis in registration order, so telemetry
    // covers whatever axes the composition root wired up (Pan, Tilt, and any
    // future axis) with no change here.
    JsonObject axes = doc["axes"].to<JsonObject>();
    for (const auto &axisPtr : axisManager_.axes()) {
        const AxisControl::AxisStatus status = axisPtr->status();
        JsonObject a = axes[AxisControl::axisIdToString(status.id)].to<JsonObject>();
        a["position"] = status.currentPositionSteps;
        a["target"] = status.targetPositionSteps;
        a["speed"] = status.currentSpeedStepsPerSec;
        a["enabled"] = status.enabled;
        a["moving"] = status.moving;
        a["homing"] = status.homing;
        a["jogging"] = status.jogging;
        a["calibrated"] = status.calibrated;
        a["calibrating"] = status.calibrating;
        a["calMinSet"] = status.calibrationMinSet;
        a["calMaxSet"] = status.calibrationMaxSet;
        a["min"] = status.minLimitSteps;
        a["max"] = status.maxLimitSteps;
        a["home"] = status.homePositionSteps;
        a["atMin"] = status.atMinLimit;
        a["atMax"] = status.atMaxLimit;
    }

    JsonObject settings = doc["settings"].to<JsonObject>();
    settings["maxSpeedPan"] = axisManager_.pan().maxSpeed();
    settings["maxSpeedTilt"] = axisManager_.tilt().maxSpeed();
    settings["accelPan"] = axisManager_.pan().acceleration();
    settings["accelTilt"] = axisManager_.tilt().acceleration();
    settings["microstep"] = static_cast<uint8_t>(axisManager_.pan().microstepMode());
    settings["invertPan"] = axisManager_.pan().invertDirection();
    settings["invertTilt"] = axisManager_.tilt().invertDirection();
    settings["deviceName"] = netStatus.deviceName;
    settings["externalTriggerEnabled"] = externalTriggerEnabled_;

    JsonArray presets = doc["presets"].to<JsonArray>();
    for (const Storage::Preset &p : storageManager_.loadPresets()) {
        JsonObject item = presets.add<JsonObject>();
        item["id"] = p.id;
        item["name"] = p.name;
        item["pan"] = p.panSteps;
        item["tilt"] = p.tiltSteps;
    }

    String out;
    serializeJson(doc, out);
    return out;
}

} // namespace Core
