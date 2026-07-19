#pragma once

#include "Core/Clock.h"

// Deterministic IClock test double: time only moves when advance*() is
// called, so motion-profile tests are reproducible and fast (no sleeping).
class FakeClock : public Core::IClock {
public:
    uint32_t micros() const override { return microsValue_; }
    uint32_t millis() const override { return microsValue_ / 1000; }

    void advanceMicros(uint32_t deltaUs) { microsValue_ += deltaUs; }

private:
    uint32_t microsValue_ = 0;
};
