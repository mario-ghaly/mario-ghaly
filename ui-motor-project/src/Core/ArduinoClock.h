#pragma once

#include "Core/Clock.h"

// Production IClock implementation backed by the real Arduino micros()/millis().
namespace Core {

class ArduinoClock final : public IClock {
public:
    uint32_t micros() const override;
    uint32_t millis() const override;
};

} // namespace Core
