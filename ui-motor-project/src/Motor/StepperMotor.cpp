#include "Motor/StepperMotor.h"

#include <Arduino.h>

namespace Motor {

StepperMotor::StepperMotor(const Config::MotorPins &pins, const Config::MicrostepPins &microstepPins)
    : pins_(pins), microstepPins_(microstepPins) {}

void StepperMotor::begin() {
    pinMode(pins_.step, OUTPUT);
    pinMode(pins_.dir, OUTPUT);
    pinMode(pins_.enable, OUTPUT);
    pinMode(microstepPins_.ms1, OUTPUT);
    pinMode(microstepPins_.ms2, OUTPUT);
    pinMode(microstepPins_.ms3, OUTPUT);

    digitalWrite(pins_.step, LOW);
    setEnabled(false);
    setDirection(forward_);
    applyMicrostepPins();
}

void StepperMotor::setEnabled(bool enabled) {
    enabled_ = enabled;
    // A4988 /ENABLE is active-low.
    digitalWrite(pins_.enable, enabled_ ? LOW : HIGH);
}

void StepperMotor::setDirection(bool forward) {
    forward_ = forward;
    const bool effective = invertDirection_ ? !forward_ : forward_;
    digitalWrite(pins_.dir, effective ? HIGH : LOW);
}

void StepperMotor::setMicrostepMode(MicrostepMode mode) {
    mode_ = mode;
    applyMicrostepPins();
}

void StepperMotor::applyMicrostepPins() {
    const MicrostepPinState state = microstepPinState(mode_);
    digitalWrite(microstepPins_.ms1, state.ms1 ? HIGH : LOW);
    digitalWrite(microstepPins_.ms2, state.ms2 ? HIGH : LOW);
    digitalWrite(microstepPins_.ms3, state.ms3 ? HIGH : LOW);
}

void StepperMotor::step() {
    // A4988 requires the STEP pin to be held HIGH for >= 1us. This is a
    // hardware pulse-width requirement, not a scheduling delay() in the
    // sense the project avoids elsewhere - it is a fixed 2us cost, not a
    // blocking wait for some condition, and Axis already rate-limits how
    // often step() is called based on the configured speed.
    digitalWrite(pins_.step, HIGH);
    delayMicroseconds(2);
    digitalWrite(pins_.step, LOW);
}

} // namespace Motor
