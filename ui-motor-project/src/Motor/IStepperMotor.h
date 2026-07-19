#pragma once

#include "Motor/MicrostepMode.h"

// Abstract motor interface consumed by Axis. Decoupling Axis from the
// concrete StepperMotor (which touches real GPIO) lets the motion profile
// math in Axis be unit tested on a host machine against a fake motor.
namespace Motor {

class IStepperMotor {
public:
    virtual ~IStepperMotor() = default;

    virtual void setEnabled(bool enabled) = 0;
    virtual bool isEnabled() const = 0;

    virtual void setDirection(bool forward) = 0;
    virtual bool direction() const = 0;
    virtual void setInvertDirection(bool invert) = 0;
    virtual bool invertDirection() const = 0;

    virtual void setMicrostepMode(MicrostepMode mode) = 0;
    virtual MicrostepMode microstepMode() const = 0;

    virtual void step() = 0;
};

} // namespace Motor
