#include "Safety/SafetyManager.h"

#include <Arduino.h>

namespace Safety {

SafetyManager::SafetyManager(AxisControl::AxisManager &axisManager, Storage::StorageManager &storageManager,
                              Network::NetworkManager &networkManager)
    : axisManager_(axisManager), storageManager_(storageManager), networkManager_(networkManager) {}

void SafetyManager::triggerEmergencyStop() {
    axisManager_.stopAllImmediate();
    emergencyActive_ = true;
}

void SafetyManager::clearEmergencyStop() { emergencyActive_ = false; }

void SafetyManager::factoryReset() {
    axisManager_.stopAllImmediate();
    axisManager_.setEnabledAll(false);

    storageManager_.factoryReset();
    networkManager_.forget();

    delay(200); // let the WebSocket ack flush out before the reboot
    ESP.restart();
}

} // namespace Safety
