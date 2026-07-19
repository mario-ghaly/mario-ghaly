#pragma once

#include "Axis/AxisManager.h"
#include "Network/NetworkManager.h"
#include "Storage/StorageManager.h"

// Owns the system-wide emergency stop latch and Factory Reset.
//
// Emergency Stop immediately halts motion on both axes (without disabling
// the drivers - the motors stay energized and hold position) and then
// blocks further motion commands until explicitly cleared, which happens
// when the user presses "Enable Motors" again. This mirrors how most
// motion-control hardware separates "stop" (halt, can resume) from
// "disable" (de-energize).
//
// Factory Reset erases Settings/Calibration/Presets (Storage) and WiFi
// credentials (Network), then restarts the ESP32, which - per the spec -
// boots straight into Access Point mode with no saved credentials.
namespace Safety {

class SafetyManager {
public:
    SafetyManager(AxisControl::AxisManager &axisManager, Storage::StorageManager &storageManager,
                  Network::NetworkManager &networkManager);

    void triggerEmergencyStop();
    void clearEmergencyStop();
    bool isEmergencyActive() const { return emergencyActive_; }

    // Erases all saved data and restarts the device. Does not return.
    void factoryReset();

private:
    AxisControl::AxisManager &axisManager_;
    Storage::StorageManager &storageManager_;
    Network::NetworkManager &networkManager_;
    bool emergencyActive_ = false;
};

} // namespace Safety
