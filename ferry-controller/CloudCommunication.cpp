
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

#include "include/CloudCommunication.h"

namespace {
     const char* WIFI_SSID = "silam";
     const char* WIFI_PASSWORD = "20042004";
//    const char* WIFI_SSID = "nok-5";
//    const char* WIFI_PASSWORD = "shambhala";
//      const char* WIFI_SSID = "no (2)";
//      const char* WIFI_PASSWORD = "elif5446";

    const char* SERVER_URL = "http://192.168.1.102:5000/api/request-route";

    unsigned long lastRequest = 0;
    const unsigned long REQUEST_INTERVAL = 5000;

    // TEMP SENSOR
    // DHT11 sensor configuration
    constexpr uint8_t DHT_PIN = 13;
    constexpr uint8_t DHT_TYPE = DHT11;

    DHT dht(DHT_PIN, DHT_TYPE);
}

void cloudSetup() {
    Serial.println("=== FERRY CLOUD TEST ===");
    Serial.flush();

    // Initialize temperature sensor
    dht.begin();
    Serial.println("DHT11 initialized!");

    // Initialize wifi (home or hotspot)
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    // Initialize school wifi
//    WiFi.mode(WIFI_STA);
//    WiFi.begin(
//      ssid,
//      WPA2_AUTH_PEAP,
//      eapIdentity,
//      eapUsername,
//      eapPassword
//    );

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

    
    WiFiClient testClient;
    
    Serial.println("Testing TCP connection to laptop...");
    
    bool connected = testClient.connect(
        IPAddress(172, 20, 10, 7),
        5000,
        3000
    );
    
    if (connected) {
        Serial.println("TCP CONNECTION SUCCESS!");
        testClient.stop();
    } else {
        Serial.println("TCP CONNECTION FAILED!");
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

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    // Validation check
    if (isnan(temperature) || isnan(humidity)) {
      Serial.println("DHT11 reading failed!");
      Serial.println("Request not sent: invalid sensor data");
      return;
    }

    // TO DO!: DELETE LATER!!!
    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");
    
    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    // DATA GETTING SENT TO SERVER
    payload["current_dock"] = "dock_1";
    payload["temperature"] = temperature;
    payload["humidity"] = humidity;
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
