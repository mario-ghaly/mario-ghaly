#include "Storage/StorageManager.h"

#include <algorithm>

#include <ArduinoJson.h>
#include <Preferences.h>

#include "Config/Defaults.h"

namespace Storage {

namespace {

String axisPrefix(AxisControl::AxisId axisId) { return axisId == AxisControl::AxisId::Pan ? "pan" : "tilt"; }

} // namespace

MotionSettings StorageManager::loadSettings() const {
    Preferences prefs;
    prefs.begin(Config::kNamespaceSettings, /*readOnly=*/true);
    MotionSettings s;
    s.maxSpeedPan = prefs.getFloat("maxSpeedPan", s.maxSpeedPan);
    s.maxSpeedTilt = prefs.getFloat("maxSpeedTilt", s.maxSpeedTilt);
    s.accelPan = prefs.getFloat("accelPan", s.accelPan);
    s.accelTilt = prefs.getFloat("accelTilt", s.accelTilt);
    s.microstep = prefs.getUChar("microstep", s.microstep);
    s.invertPan = prefs.getBool("invertPan", s.invertPan);
    s.invertTilt = prefs.getBool("invertTilt", s.invertTilt);
    s.deviceName = prefs.getString("deviceName", s.deviceName);
    s.externalTriggerEnabled = prefs.getBool("extTrigEn", s.externalTriggerEnabled);
    prefs.end();
    return s;
}

void StorageManager::saveSettings(const MotionSettings &settings) {
    Preferences prefs;
    prefs.begin(Config::kNamespaceSettings, /*readOnly=*/false);
    prefs.putFloat("maxSpeedPan", settings.maxSpeedPan);
    prefs.putFloat("maxSpeedTilt", settings.maxSpeedTilt);
    prefs.putFloat("accelPan", settings.accelPan);
    prefs.putFloat("accelTilt", settings.accelTilt);
    prefs.putUChar("microstep", settings.microstep);
    prefs.putBool("invertPan", settings.invertPan);
    prefs.putBool("invertTilt", settings.invertTilt);
    prefs.putString("deviceName", settings.deviceName);
    prefs.putBool("extTrigEn", settings.externalTriggerEnabled);
    prefs.end();
}

AxisCalibrationData StorageManager::loadCalibration(AxisControl::AxisId axisId) const {
    Preferences prefs;
    prefs.begin(Config::kNamespaceCalibration, /*readOnly=*/true);
    const String prefix = axisPrefix(axisId);
    AxisCalibrationData data;
    data.minSteps = prefs.getLong((prefix + "Min").c_str(), 0);
    data.maxSteps = prefs.getLong((prefix + "Max").c_str(), 0);
    data.calibrated = prefs.getBool((prefix + "Cal").c_str(), false);
    prefs.end();
    return data;
}

void StorageManager::saveCalibration(AxisControl::AxisId axisId, const AxisCalibrationData &data) {
    Preferences prefs;
    prefs.begin(Config::kNamespaceCalibration, /*readOnly=*/false);
    const String prefix = axisPrefix(axisId);
    prefs.putLong((prefix + "Min").c_str(), data.minSteps);
    prefs.putLong((prefix + "Max").c_str(), data.maxSteps);
    prefs.putBool((prefix + "Cal").c_str(), data.calibrated);
    prefs.end();
}

const std::vector<Preset> &StorageManager::loadPresets() const {
    if (presetCacheLoaded_) return presetCache_;

    Preferences prefs;
    prefs.begin(Config::kNamespacePresets, /*readOnly=*/true);
    const String raw = prefs.getString("list", "[]");
    prefs.end();

    presetCache_.clear();
    JsonDocument doc;
    if (deserializeJson(doc, raw) == DeserializationError::Ok) {
        for (JsonObjectConst item : doc.as<JsonArrayConst>()) {
            Preset p;
            p.id = item["id"] | 0;
            p.name = item["name"] | "";
            p.panSteps = item["pan"] | 0L;
            p.tiltSteps = item["tilt"] | 0L;
            presetCache_.push_back(p);
        }
    }
    presetCacheLoaded_ = true;
    return presetCache_;
}

void StorageManager::savePresets(const std::vector<Preset> &presets) {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (const Preset &p : presets) {
        JsonObject item = arr.add<JsonObject>();
        item["id"] = p.id;
        item["name"] = p.name;
        item["pan"] = p.panSteps;
        item["tilt"] = p.tiltSteps;
    }

    String out;
    serializeJson(doc, out);
    presetCache_ = presets;
    presetCacheLoaded_ = true;

    Preferences prefs;
    prefs.begin(Config::kNamespacePresets, /*readOnly=*/false);
    prefs.putString("list", out);
    prefs.end();
}

uint8_t StorageManager::savePreset(const String &name, long panSteps, long tiltSteps) {
    std::vector<Preset> presets = loadPresets();
    if (presets.size() >= Config::kMaxPresets) return 0;

    uint8_t nextId = 1;
    for (const Preset &p : presets) {
        if (p.id >= nextId) nextId = p.id + 1;
    }

    Preset p;
    p.id = nextId;
    p.name = name;
    p.panSteps = panSteps;
    p.tiltSteps = tiltSteps;
    presets.push_back(p);
    savePresets(presets);
    return nextId;
}

bool StorageManager::renamePreset(uint8_t id, const String &name) {
    std::vector<Preset> presets = loadPresets();
    for (Preset &p : presets) {
        if (p.id == id) {
            p.name = name;
            savePresets(presets);
            return true;
        }
    }
    return false;
}

bool StorageManager::deletePreset(uint8_t id) {
    std::vector<Preset> presets = loadPresets();
    const size_t before = presets.size();
    presets.erase(std::remove_if(presets.begin(), presets.end(), [id](const Preset &p) { return p.id == id; }),
                  presets.end());
    if (presets.size() == before) return false;
    savePresets(presets);
    return true;
}

void StorageManager::factoryReset() {
    Preferences prefs;

    prefs.begin(Config::kNamespaceSettings, /*readOnly=*/false);
    prefs.clear();
    prefs.end();

    prefs.begin(Config::kNamespaceCalibration, /*readOnly=*/false);
    prefs.clear();
    prefs.end();

    prefs.begin(Config::kNamespacePresets, /*readOnly=*/false);
    prefs.clear();
    prefs.end();

    presetCache_.clear();
    presetCacheLoaded_ = false;
}

} // namespace Storage
