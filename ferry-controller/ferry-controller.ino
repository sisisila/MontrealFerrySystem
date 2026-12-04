#include <Arduino.h>
#include <esp_system.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "include/CloudCommunication.h"
#include "include/Navigation.h"
#include "include/MotorControl.h"

#define START_DOCKING 1
#define DOCKING 2
#define START_LEAVING 3
#define DRIVING_MODE 4

typedef struct struct_message
{
    int command;
} struct_message;

struct_message receivedData;

void OnDataRecv(
    const uint8_t *mac,
    const uint8_t *incomingData,
    int len)
{
    if (len != sizeof(receivedData))
    {
        return;
    }

    memcpy(&receivedData, incomingData, sizeof(receivedData));

    switch (receivedData.command)
    {
    case START_DOCKING:
        Serial.println("Received START_DOCKING command");
        startAutomatedDocking();
        break;

    case DOCKING:
        Serial.println("Received DOCKING command");
        stopMotors();
        break;

    case START_LEAVING:
        Serial.println("Received START_LEAVING command");
        restoreNormalDriving();
        break;

    case DRIVING_MODE:
        Serial.println("Received DRIVING_MODE command");
        restoreNormalDriving();
        break;
    }
}

void initializeESPNow()
{

    // Set ESP32 to Wi-Fi station mode
    WiFi.mode(WIFI_STA);

    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK)
    {
        Serial.println("ESP-NOW initialization failed!");
        return;
    }

    Serial.println("ESP-NOW initialized successfully!");

    // Register callback to receive messages
    esp_now_register_recv_cb(OnDataRecv);

    Serial.println("ESP-NOW receiver ready!");
}

void setup()
{
    Serial.begin(115200);

    motorSetup();
    initializeESPNow();

    delay(1000);

    Serial.println("\n=== FERRY STARTUP ===");

    Serial.print("Reset reason: ");
    Serial.println((int)esp_reset_reason());

    cloudSetup();
    navigationSetup();

    Serial.println("=== SETUP COMPLETE ===");
}

void loop()
{
    cloudLoop();
    navigationLoop();
}
