#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <cstring>

#include "include/DepartureCommunication.h"
#include "include/Navigation.h"

// Broadcast address: sends to all ESP-NOW devices on the channel
uint8_t broadcastAddress[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

QueueHandle_t dockingCommandQueue = nullptr;

typedef struct
{
    int command;
} Message;

// Called when a message arrives from the docking ESP32
void OnDataRecv(const esp_now_recv_info_t *recv_info,
                const uint8_t *incomingData,
                int len)
{
    Serial.printf("ESP-NOW RX: len=%d\n", len);
    if (incomingData == nullptr || len != sizeof(Message))
        return;

    if (dockingCommandQueue == nullptr)
        return;

    Message receivedMessage;
    memcpy(&receivedMessage, incomingData, sizeof(receivedMessage));

    int command = receivedMessage.command;

    if (command == START_DOCKING ||
        command == DOCKING ||
        command == DRIVING_MODE)
    {
        // Queue the command for navigationLoop() to process.
        xQueueSend(dockingCommandQueue, &command, 0);
    }
}

bool getNextDockingCommand(int &command)
{
    if (dockingCommandQueue == nullptr)
        return false;

    return xQueueReceive(
               dockingCommandQueue,
               &command,
               0) == pdTRUE;
}

void departureCommunicationSetup()
{
    // Create the queue once during setup, not inside the callback.
    dockingCommandQueue = xQueueCreate(5, sizeof(int));

    if (dockingCommandQueue == nullptr)
    {
        Serial.println("ERROR: Docking command queue failed");
        return;
    }

    // Wi-Fi should already be initialized by cloudSetup().
    if (esp_now_init() != ESP_OK)
    {
        Serial.println("ERROR: ESP-NOW initialization failed");
        return;
    }

    esp_now_register_recv_cb(OnDataRecv);

    // Add the broadcast peer so this ESP32 can send approval messages.
    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    peerInfo.channel = 0; // Use the current Wi-Fi channel.
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        Serial.println("ERROR: Failed to add broadcast peer");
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
        Serial.println("ESP-NOW: Departure approval queued");
    }
    else
    {
        Serial.print("ESP-NOW: Failed to send approval. Error: ");
        Serial.println(result);
    }
}