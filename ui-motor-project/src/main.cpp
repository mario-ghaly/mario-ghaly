#include <Arduino.h>

// Phase 1: project skeleton bring-up.
// This is replaced by Core::Application in later phases; kept minimal here
// only to prove the toolchain, board target and build flags are correct.

void setup() {
    Serial.begin(115200);
}

void loop() {
    Serial.println("UI Motor Project - Phase 1 skeleton alive");
    delay(1000); // temporary only: removed once Core::Application owns the loop
}
