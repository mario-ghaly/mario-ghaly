#include "Core/ArduinoClock.h"

#include <Arduino.h>

namespace Core {

uint32_t ArduinoClock::micros() const { return ::micros(); }
uint32_t ArduinoClock::millis() const { return ::millis(); }

} // namespace Core
