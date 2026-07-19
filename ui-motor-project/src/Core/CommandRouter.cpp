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
                              Safety::SafetyManager &safetyManager, Calibration::CalibrationManager &calibrationManager)
    : axisManager_(axisManager),
      networkManager_(networkManager),
      safetyManager_(safetyManager),
      calibrationManager_(calibrationManager) {}

String CommandRouter::handleCommand(const String &json) {
    JsonDocument doc;
    if (deserializeJson(doc, json) != DeserializationError::Ok) return "";

    const char *cmd = doc["cmd"] | "";

    if (strcmp(cmd, "enable") == 0) {
        safetyManager_.clearEmergencyStop();
        axisManager_.setEnabledAll(true);
    } else if (strcmp(cmd, "disable") == 0) {
        axisManager_.setEnabledAll(false);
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
    } else if (strcmp(cmd, "settingsSet") == 0) {
        handleSettingsSet(doc.as<JsonObjectConst>());
    } else if (strncmp(cmd, "cal", 3) == 0) {
        return handleCalibration(cmd, doc.as<JsonObjectConst>());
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
        networkManager_.connect(ssid, password);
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
    } else if (strcmp(cmd, "calCancel") == 0) {
        result = calibrationManager_.cancel(axisId);
    } else {
        return "";
    }
    return ackJson(result.success, result.message);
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

    JsonObject safety = doc["safety"].to<JsonObject>();
    safety["emergency"] = safetyManager_.isEmergencyActive();

    JsonObject axes = doc["axes"].to<JsonObject>();
    for (const AxisControl::AxisId id : {AxisControl::AxisId::Pan, AxisControl::AxisId::Tilt}) {
        const AxisControl::AxisStatus status = axisManager_.axis(id).status();
        JsonObject a = axes[AxisControl::axisIdToString(id)].to<JsonObject>();
        a["position"] = status.currentPositionSteps;
        a["target"] = status.targetPositionSteps;
        a["speed"] = status.currentSpeedStepsPerSec;
        a["enabled"] = status.enabled;
        a["moving"] = status.moving;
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

    String out;
    serializeJson(doc, out);
    return out;
}

} // namespace Core
