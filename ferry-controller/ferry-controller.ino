
#include <Arduino.h>
#include <esp_system.h>

#include "include/CloudCommunication.h"
#include "include/Navigation.h"

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n=== FERRY STARTUP ===");

    Serial.print("Reset reason: ");
    Serial.println((int)esp_reset_reason());

    // Initializes DHT11 and Wi-Fi.
    // Does not request departure yet.
    cloudSetup();

    // Initializes BLE and IR obstacle detection.
    navigationSetup();

    Serial.println("=== SETUP COMPLETE ===");
}

void loop() {
    // Process cloud response without waiting for HTTP.
    cloudLoop();

    // Keep handling BLE and IR obstacle detection.
    navigationLoop();
}
