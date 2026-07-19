#pragma once

#include <cstdint>

#include "Config/Pins.h"
#include "Motor/IStepperMotor.h"
#include "Motor/MicrostepMode.h"

// Thin, stateless-as-possible wrapper around a single A4988 stepper driver.
// StepperMotor only knows about pins and pulses; it has no notion of
// position, speed or acceleration - that belongs to Axis, which owns one
// StepperMotor per physical motor.
namespace Motor {

class StepperMotor final : public IStepperMotor {
public:
    StepperMotor(const Config::MotorPins &pins, const Config::MicrostepPins &microstepPins);

    // Configures GPIO pin modes. Must be called once before use.
    void begin();

    // A4988 ENABLE is active-low: enabled == true drives the pin LOW.
    void setEnabled(bool enabled) override;
    bool isEnabled() const override { return enabled_; }

    // true == "forward" (DIR pin state depends on invertDirection).
    void setDirection(bool forward) override;
    bool direction() const override { return forward_; }
    void setInvertDirection(bool invert) override { invertDirection_ = invert; }
    bool invertDirection() const override { return invertDirection_; }

    void setMicrostepMode(MicrostepMode mode) override;
    MicrostepMode microstepMode() const override { return mode_; }

    // Issues a single STEP pulse in the currently configured direction.
    // Caller (Axis) is responsible for not exceeding the driver's max
    // step rate and for calling setDirection() beforehand as needed.
    void step() override;

private:
    Config::MotorPins pins_;
    Config::MicrostepPins microstepPins_;
    bool invertDirection_ = false;
    bool enabled_ = false;
    bool forward_ = true;
    MicrostepMode mode_ = MicrostepMode::Sixteenth;

    void applyMicrostepPins();
};

} // namespace Motor
