#pragma once

#include <vector>

#include "Axis/AxisTypes.h"
#include "Storage/Types.h"

// Persists Settings, Calibration and Presets in flash via the Preferences
// (NVS) library, as required by the spec. WiFi credentials are handled by
// the separate Storage::WiFiCredentialsStore (needed earlier, in Phase 3).
//
// Settings and per-axis Calibration are stored as individual typed keys;
// Presets (a variable-length list) are stored as one JSON array string,
// which keeps the CRUD logic simple for the small cap (Config::kMaxPresets).
namespace Storage {

class StorageManager {
public:
    MotionSettings loadSettings() const;
    void saveSettings(const MotionSettings &settings);

    AxisCalibrationData loadCalibration(AxisControl::AxisId axisId) const;
    void saveCalibration(AxisControl::AxisId axisId, const AxisCalibrationData &data);

    // Cached after the first flash read and kept in sync by save/rename/
    // delete, since the state broadcast calls this ~10 times/sec and
    // re-opening Preferences + reparsing JSON that often would be wasteful.
    const std::vector<Preset> &loadPresets() const;

    // Returns the new preset's id, or 0 if at capacity (Config::kMaxPresets).
    uint8_t savePreset(const String &name, long panSteps, long tiltSteps);
    bool renamePreset(uint8_t id, const String &name);
    bool deletePreset(uint8_t id);

    // Erases Settings, Calibration and Presets (not WiFi credentials -
    // that's the caller's job, see Safety::SafetyManager::factoryReset()).
    void factoryReset();

private:
    mutable std::vector<Preset> presetCache_;
    mutable bool presetCacheLoaded_ = false;

    void savePresets(const std::vector<Preset> &presets);
};

} // namespace Storage
