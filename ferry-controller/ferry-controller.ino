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
    Serial.println("MESSAGE RECEIVED!");

    Serial.print("Message length: ");
    Serial.println(len);

    if (len != sizeof(receivedData))
    {
        Serial.println("Invalid message size");
        return;
    }

    memcpy(&receivedData, incomingData, sizeof(receivedData));

    Serial.print("Received command: ");
    Serial.println(receivedData.command);
}

void initializeESPNow()
{
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    esp_wifi_set_channel(6, WIFI_SECOND_CHAN_NONE);

    Serial.print("Receiver MAC: ");
    Serial.println(WiFi.macAddress());

    Serial.print("WiFi channel: ");
    Serial.println(WiFi.channel());

    if (esp_now_init() != ESP_OK)
    {
        Serial.println("ESP-NOW initialization failed!");
        return;
    }

    Serial.println("ESP-NOW initialized!");

    esp_err_t result = esp_now_register_recv_cb(OnDataRecv);

    if (result == ESP_OK)
    {
        Serial.println("Receive callback registered!");
    }
    else
    {
        Serial.println("Callback registration failed!");
    }
}

void printWiFiChannel(const char *message)
{
    uint8_t primaryChannel;
    wifi_second_chan_t secondaryChannel;

    esp_wifi_get_channel(&primaryChannel, &secondaryChannel);

    Serial.print(message);
    Serial.println(primaryChannel);
}

void setup()
{
    Serial.begin(115200);

    motorSetup();
    initializeESPNow();

    delay(1000);

    printWiFiChannel("Channel before cloud setup: ");

    Serial.println("\n=== FERRY STARTUP ===");

    Serial.print("Reset reason: ");
    Serial.println((int)esp_reset_reason());

    cloudSetup();

    printWiFiChannel("Channel after cloud setup: ");

    navigationSetup();

    Serial.println("=== SETUP COMPLETE ===");
}

void loop()
{
    static unsigned long lastPrint = 0;

    if (millis() - lastPrint >= 2000)
    {
        lastPrint = millis();
        Serial.print("MAIN LOOP RUNNING");
        printWiFiChannel(" | Channel:");
    }
    cloudLoop();
    navigationLoop();
}
