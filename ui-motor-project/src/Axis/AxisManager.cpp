#include "Axis/AxisManager.h"

namespace AxisControl {

AxisManager::AxisManager(Motor::IStepperMotor &panMotor, Motor::IStepperMotor &tiltMotor, Core::IClock &clock)
    : pan_(AxisId::Pan, panMotor, clock), tilt_(AxisId::Tilt, tiltMotor, clock) {}

void AxisManager::begin() {
    pan_.begin();
    tilt_.begin();
}

void AxisManager::update() {
    pan_.update();
    tilt_.update();
}

void AxisManager::setEnabledAll(bool enabled) {
    pan_.setEnabled(enabled);
    tilt_.setEnabled(enabled);
}

bool AxisManager::isAnyEnabled() const { return pan_.isEnabled() || tilt_.isEnabled(); }

void AxisManager::stopAllImmediate() {
    pan_.stopImmediate();
    tilt_.stopImmediate();
}

void AxisManager::homeAll() {
    pan_.home();
    tilt_.home();
}

} // namespace AxisControl
