#pragma once

#include "Axis/AxisManager.h"

// Owns the system-wide emergency stop latch. Emergency Stop immediately
// halts motion on both axes (without disabling the drivers - the motors
// stay energized and hold position) and then blocks further motion
// commands until explicitly cleared, which happens when the user presses
// "Enable Motors" again. This mirrors how most motion-control hardware
// separates "stop" (halt, can resume) from "disable" (de-energize).
//
// Factory Reset is added here in Phase 6 once Storage exists to erase.
namespace Safety {

class SafetyManager {
public:
    explicit SafetyManager(AxisControl::AxisManager &axisManager);

    void triggerEmergencyStop();
    void clearEmergencyStop();
    bool isEmergencyActive() const { return emergencyActive_; }

private:
    AxisControl::AxisManager &axisManager_;
    bool emergencyActive_ = false;
};

} // namespace Safety
