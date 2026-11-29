
#include <Arduino.h>
#include <esp_system.h>

#include "include/CloudCommunication.h"
#include "include/Navigation.h"

// SENSOR
const int SENSOR = 34;

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n=== FERRY STARTUP TEST ===");

    Serial.print("Reset reason: ");
    Serial.println((int)esp_reset_reason());
    Serial.flush();

    Serial.println("STEP 1: Initializing Wi-Fi");
    Serial.flush();

    cloudSetup();

    Serial.println("STEP 2: Wi-Fi setup returned");
    Serial.flush();

    delay(1000);

    Serial.println("STEP 3: Initializing Bluetooth");
    Serial.flush();

    navigationSetup();

    Serial.println("STEP 4: Bluetooth setup returned");
    Serial.flush();

    Serial.println("=== SETUP COMPLETE ===");
}

void loop() {
    cloudLoop();
    navigationLoop();
}
