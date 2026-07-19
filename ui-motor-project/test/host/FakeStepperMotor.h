#pragma once

#include "Motor/IStepperMotor.h"

// Records every pulse instead of touching real GPIO, so Axis's motion
// profile can be exercised and inspected on a host machine.
class FakeStepperMotor : public Motor::IStepperMotor {
public:
    void setEnabled(bool enabled) override { enabled_ = enabled; }
    bool isEnabled() const override { return enabled_; }

    void setDirection(bool forward) override { forward_ = forward; }
    bool direction() const override { return forward_; }
    void setInvertDirection(bool invert) override { invertDirection_ = invert; }
    bool invertDirection() const override { return invertDirection_; }

    void setMicrostepMode(Motor::MicrostepMode mode) override { mode_ = mode; }
    Motor::MicrostepMode microstepMode() const override { return mode_; }

    void step() override {
        stepCount_++;
        forward_ ? forwardSteps_++ : backwardSteps_++;
    }

    int stepCount_ = 0;
    int forwardSteps_ = 0;
    int backwardSteps_ = 0;

private:
    bool enabled_ = false;
    bool forward_ = true;
    bool invertDirection_ = false;
    Motor::MicrostepMode mode_ = Motor::MicrostepMode::Sixteenth;
};
