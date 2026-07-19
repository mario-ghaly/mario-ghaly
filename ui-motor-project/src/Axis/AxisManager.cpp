#include "Axis/AxisManager.h"

namespace AxisControl {

AxisManager::AxisManager(Motor::IStepperMotor &panMotor, Motor::IStepperMotor &tiltMotor, Core::IClock &clock) {
    // Registration order defines telemetry/iteration order: Pan then Tilt,
    // matching the original fixed-member layout.
    addAxis(AxisId::Pan, panMotor, clock);
    addAxis(AxisId::Tilt, tiltMotor, clock);
}

Axis &AxisManager::addAxis(AxisId id, Motor::IStepperMotor &motor, Core::IClock &clock) {
    if (Axis *existing = find(id)) return *existing;
    axes_.push_back(std::make_unique<Axis>(id, motor, clock));
    return *axes_.back();
}

Axis *AxisManager::find(AxisId id) const {
    for (const auto &a : axes_) {
        if (a->id() == id) return a.get();
    }
    return nullptr;
}

bool AxisManager::hasAxis(AxisId id) const { return find(id) != nullptr; }

Axis &AxisManager::axis(AxisId id) {
    Axis *found = find(id);
    return found ? *found : *axes_.front();
}

const Axis &AxisManager::axis(AxisId id) const {
    const Axis *found = find(id);
    return found ? *found : *axes_.front();
}

void AxisManager::begin() {
    for (auto &a : axes_) a->begin();
}

void AxisManager::update() {
    for (auto &a : axes_) a->update();
}

void AxisManager::setEnabledAll(bool enabled) {
    for (auto &a : axes_) a->setEnabled(enabled);
}

bool AxisManager::isAnyEnabled() const {
    for (const auto &a : axes_) {
        if (a->isEnabled()) return true;
    }
    return false;
}

void AxisManager::stopAllImmediate() {
    for (auto &a : axes_) a->stopImmediate();
}

void AxisManager::homeAll() {
    for (auto &a : axes_) a->home();
}

} // namespace AxisControl
