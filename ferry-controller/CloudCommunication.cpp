
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#include "include/CloudCommunication.h"

namespace {
    // const char* WIFI_SSID = "silam";
    // const char* WIFI_PASSWORD = "20042004";
//    const char* WIFI_SSID = "nok-5";
//    const char* WIFI_PASSWORD = "shambhala";
      const char* WIFI_SSID = "no (2)";
      const char* WIFI_PASSWORD = "elif5446";

    const char* SERVER_URL = "http://172.25.160.1:5000/api/request-route";
//        "http://192.168.1.102:5000/api/request-route";

    unsigned long lastRequest = 0;
    const unsigned long REQUEST_INTERVAL = 5000;
}

void cloudSetup() {
    Serial.println("=== FERRY CLOUD TEST ===");
    Serial.flush();

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long start = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - start < 15000) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("Wi-Fi connected!");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("Wi-Fi failed.");
    }

    lastRequest = millis();
}

void cloudLoop() {
    if (millis() - lastRequest < REQUEST_INTERVAL) {
        return;
    }

    lastRequest = millis();

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("Wi-Fi disconnected");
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

    payload["current_dock"] = "dock_1";
    payload["temperature"] = 8.0;
    payload["humidity"] = 45.0;
    payload["battery"] = 85;

    String body;
    serializeJson(payload, body);

    Serial.println("Sending request:");
    Serial.println(body);

    int statusCode = http.POST(body);

    Serial.print("HTTP status: ");
    Serial.println(statusCode);

    if (statusCode == 200) {
        String response = http.getString();

        Serial.println("Server response:");
        Serial.println(response);

        DynamicJsonDocument result(512);

        if (deserializeJson(result, response)) {
            Serial.println("Invalid JSON response");
        } else {
            bool approved =
                result["departure_authorized"] | false;

            Serial.println(
                approved ? "Departure APPROVED"
                         : "Departure DENIED"
            );
        }
    } else {
        Serial.println(http.errorToString(statusCode));
    }

    http.end();
}
