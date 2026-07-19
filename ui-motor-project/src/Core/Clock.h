#pragma once

#include <cstdint>

// Abstracts the passage of time away from the Arduino micros()/millis()
// globals. Motion math (Axis, StepperMotor) depends only on IClock, which
// means it can be unit tested on a host machine with a FakeClock instead of
// requiring real ESP32 hardware. ArduinoClock is the production
// implementation, wired in by Core::Application.
namespace Core {

class IClock {
public:
    virtual ~IClock() = default;
    virtual uint32_t micros() const = 0;
    virtual uint32_t millis() const = 0;
};

} // namespace Core
