#pragma once

#include "Axis/Axis.h"
#include "Core/Clock.h"
#include "Motor/IStepperMotor.h"

// Owns the Pan and Tilt Axis instances and coordinates whole-system motion
// operations (enable/disable both, home both, emergency stop both). Each
// Axis remains completely independent - AxisManager never couples their
// motion profiles together, it only fans commands out to both.
namespace AxisControl {

class AxisManager {
public:
    AxisManager(Motor::IStepperMotor &panMotor, Motor::IStepperMotor &tiltMotor, Core::IClock &clock);

    void begin();
    void update();

    Axis &pan() { return pan_; }
    Axis &tilt() { return tilt_; }
    const Axis &pan() const { return pan_; }
    const Axis &tilt() const { return tilt_; }

    Axis &axis(AxisId id) { return id == AxisId::Pan ? pan_ : tilt_; }
    const Axis &axis(AxisId id) const { return id == AxisId::Pan ? pan_ : tilt_; }

    void setEnabledAll(bool enabled);
    bool isAnyEnabled() const;

    void stopAllImmediate();
    void homeAll();

private:
    Axis pan_;
    Axis tilt_;
};

} // namespace AxisControl
