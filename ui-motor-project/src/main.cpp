#include <Arduino.h>

#include "Axis/AxisManager.h"
#include "Config/Pins.h"
#include "Core/ArduinoClock.h"
#include "Motor/StepperMotor.h"

// Phase 2 bring-up: motor + axis motion control wired to real hardware.
// Networking, the web UI and storage are added in later phases and will
// replace this with Core::Application owning the whole system.

Core::ArduinoClock clock;
Motor::StepperMotor panMotor(Config::kPanMotorPins, Config::kMicrostepPins);
Motor::StepperMotor tiltMotor(Config::kTiltMotorPins, Config::kMicrostepPins);
AxisControl::AxisManager axisManager(panMotor, tiltMotor, clock);

void setup() {
    Serial.begin(115200);

    panMotor.begin();
    tiltMotor.begin();
    axisManager.begin();
}

void loop() {
    axisManager.update();
}
