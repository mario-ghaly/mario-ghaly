#include <Arduino.h>

#include "Axis/AxisManager.h"
#include "Config/Defaults.h"
#include "Config/Pins.h"
#include "Core/ArduinoClock.h"
#include "Motor/StepperMotor.h"
#include "Network/NetworkManager.h"
#include "Storage/WiFiCredentialsStore.h"

// Phase 3 bring-up: motor/axis control plus WiFi (AP-first-boot / STA /
// fallback). The web UI and unified storage are added in later phases and
// will replace this with Core::Application owning the whole system.

Core::ArduinoClock clock;
Motor::StepperMotor panMotor(Config::kPanMotorPins, Config::kMicrostepPins);
Motor::StepperMotor tiltMotor(Config::kTiltMotorPins, Config::kMicrostepPins);
AxisControl::AxisManager axisManager(panMotor, tiltMotor, clock);

Storage::WiFiCredentialsStore wifiCredentials;
Network::NetworkManager networkManager(wifiCredentials);

void setup() {
    Serial.begin(115200);

    panMotor.begin();
    tiltMotor.begin();
    axisManager.begin();

    networkManager.begin(Config::kDefaultDeviceName);
}

void loop() {
    axisManager.update();
    networkManager.update();
}
