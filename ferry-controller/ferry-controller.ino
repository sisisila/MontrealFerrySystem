#include <Arduino.h>
#include <esp_system.h>

#include "include/CloudCommunication.h"
#include "include/Navigation.h"
#include "include/MotorControl.h"

void setup() {
    Serial.begin(115200);

    motorSetup();

    delay(1000);

    Serial.println("\n=== FERRY STARTUP ===");

    Serial.print("Reset reason: ");
    Serial.println((int)esp_reset_reason());

    cloudSetup();
    navigationSetup();

    Serial.println("=== SETUP COMPLETE ===");
}

void loop() {
    cloudLoop();
    navigationLoop();
}
