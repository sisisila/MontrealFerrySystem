#include <Arduino.h>
#include <esp_system.h>

#include "include/CloudCommunication.h"
#include "include/Navigation.h"
#include "include/MotorControl.h"
#include "include/DepartureCommunication.h"

#define START_DOCKING 1 // 1-3 (incl.) overrides controller
#define DOCKING 2
#define DRIVING_MODE 3 // Give back control to controller
#define DEPARTURE_APPROVED 4

void setup()
{
    Serial.begin(115200);

    motorSetup();

    delay(1000);

    Serial.println("\n=== FERRY STARTUP ===");

    Serial.print("Reset reason: ");
    Serial.println((int)esp_reset_reason());

    cloudSetup();
    departureCommunicationSetup();
    navigationSetup();

    Serial.println("=== SETUP COMPLETE ===");
}

void loop()
{
    cloudLoop();
    navigationLoop();
}
