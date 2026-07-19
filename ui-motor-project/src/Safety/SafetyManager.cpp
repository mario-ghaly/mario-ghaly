#include "Safety/SafetyManager.h"

namespace Safety {

SafetyManager::SafetyManager(AxisControl::AxisManager &axisManager) : axisManager_(axisManager) {}

void SafetyManager::triggerEmergencyStop() {
    axisManager_.stopAllImmediate();
    emergencyActive_ = true;
}

void SafetyManager::clearEmergencyStop() { emergencyActive_ = false; }

} // namespace Safety
