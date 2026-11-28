
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#include "include/CloudCommunication.h"

// Replace with your Wi-Fi information
const char* WIFI_SSID = "silam";
const char* WIFI_PASSWORD = "20042004";

// Replace with your laptop's IPv4 address
const char* SERVER_URL =
    "http://192.168.1.102:5000/api/request-route";

// Simulated readings for initial testing
String currentDock = "dock_1";
float temperature = 8.0;
float humidity = 45.0;
int battery = 85;

unsigned long lastRequest = 0;
const unsigned long REQUEST_INTERVAL = 5000;

void cloudSetup() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting to Wi-Fi");

    unsigned long start = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - start < 15000) {
        delay(500);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWi-Fi connected!");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nWi-Fi connection failed");
    }
}

void cloudLoop() {
    if (millis() - lastRequest < REQUEST_INTERVAL) {
        return;
    }

    lastRequest = millis();

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Wi-Fi disconnected; no authorization");
        return;
    }

    WiFiClient client;
    HTTPClient http;

    if (!http.begin(client, SERVER_URL)) {
        Serial.println("HTTP initialization failed");
        return;
    }

    http.setTimeout(3000);
    http.addHeader("Content-Type", "application/json");

    StaticJsonDocument<256> payload; 
    payload["current_dock"] = currentDock;
    payload["temperature"] = temperature;
    payload["humidity"] = humidity;
    payload["battery"] = battery;

    String body;
    serializeJson(payload, body);

    Serial.println("\nSending data to Flask:");
    Serial.println(body);

    int statusCode = http.POST(body);

    if (statusCode == 200) {
        String response = http.getString();

        DynamicJsonDocument result(512);
        DeserializationError error =
            deserializeJson(result, response);

        if (error) {
            Serial.println("Invalid server response");
        } else {
            bool approved =
                result["departure_authorized"] | false;

            Serial.println(
                approved ? "Departure APPROVED"
                         : "Departure DENIED"
            );

            if (approved) {
                const char* destination =
                    result["destination"] | "Unknown";

                Serial.print("Destination: ");
                Serial.println(destination);
            } else {
                const char* reason =
                    result["reason"] | "Unknown";

                Serial.print("Reason: ");
                Serial.println(reason);
            }
        }
    } else {
        Serial.print("HTTP error: ");
        Serial.println(statusCode);
    }

    http.end();
}
