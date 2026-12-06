#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "include/DepartureCommunication.h"

#define DEPARTURE_APPROVED 4

// Broadcast address: sends to all ESP-NOW devices on the channel
uint8_t broadcastAddress[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

typedef struct
{
    int command;
} Message;

void departureCommunicationSetup()
{
    // Wi-Fi should already be initialized by cloudSetup()
    if (esp_now_init() != ESP_OK)
    {
        Serial.println("ERROR: ESP-NOW initialization failed");
        return;
    }

    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);

    // Use the ESP32's current Wi-Fi channel (channel 6)
    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        Serial.println("ERROR: Failed to add ESP-NOW broadcast peer");
        return;
    }

    uint8_t primaryChannel;
    wifi_second_chan_t secondaryChannel;
    esp_wifi_get_channel(&primaryChannel, &secondaryChannel);

    Serial.print("ESP-NOW initialized. Wi-Fi channel: ");
    Serial.println(primaryChannel);
}

void sendDepartureApproval()
{
    Message message;
    message.command = DEPARTURE_APPROVED;

    esp_err_t result = esp_now_send(
        broadcastAddress,
        (uint8_t *)&message,
        sizeof(message));

    if (result == ESP_OK)
    {
        Serial.println("ESP-NOW: DEPARTURE_APPROVED broadcast queued");
    }
    else
    {
        Serial.print("ESP-NOW: Failed to send approval. Error: ");
        Serial.println(result);
    }
}