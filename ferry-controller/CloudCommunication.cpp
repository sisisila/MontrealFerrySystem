
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include <new>
#include <WiFiClientSecure.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "include/CloudCommunication.h"
#include "include/Secrets.h"

namespace
{
    // From home
    //    const char* SERVER_URL =
    //        "http://192.168.1.102:5000/api/request-route";
    // Deployed
    const char *SERVER_URL =
        "https://montrealferrysystem.onrender.com/api/request-route";

    constexpr uint8_t DHT_PIN = 27;
    DHT dht(DHT_PIN, DHT11);

    // Only accessed by the main Arduino loop.
    DepartureState departureState = DepartureState::DOCKED;
    bool requestInFlight = false;
    uint32_t requestGeneration = 0;

    struct CheckResult
    {
        uint32_t generation;
        bool success;
        bool approved;
        int httpStatus;
        char reason[96];
    };

    QueueHandle_t resultQueue = nullptr;

    void pinEspNowChannel()
    {
        esp_wifi_set_promiscuous(true);
        esp_wifi_set_channel(6, WIFI_SECOND_CHAN_NONE);
        esp_wifi_set_promiscuous(false);
    }

    bool connectWiFi(uint32_t timeoutMs)
    {
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

        uint32_t start = millis();
        while (WiFi.status() != WL_CONNECTED &&
               millis() - start < timeoutMs)
        {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
        return WiFi.status() == WL_CONNECTED;
    }

    void releaseWiFi()
    {
        WiFi.disconnect(false, false);
        vTaskDelay(pdMS_TO_TICKS(200));
        pinEspNowChannel();
    }

    void doHttpCheck(CheckResult &result, float temperature, float humidity)
    {
        Serial.print("Free heap before HTTPS: ");
        Serial.println(ESP.getFreeHeap());

        WiFiClientSecure client;
        client.setInsecure();

        HTTPClient http;
        http.setConnectTimeout(3000);
        http.setTimeout(3000);

        if (!http.begin(client, SERVER_URL))
        {
            snprintf(result.reason, sizeof(result.reason),
                     "HTTP initialization failed");
            return;
        }

        http.addHeader("Content-Type", "application/json");

        StaticJsonDocument<256> payload;
        payload["current_dock"] = "dock_1";
        payload["temperature"] = temperature;
        payload["humidity"] = humidity;
        payload["battery"] = 85;

        String body;
        serializeJson(payload, body);

        Serial.println("Departure safety check:");
        Serial.println(body);

        int code = http.POST(body);
        result.httpStatus = code;

        Serial.print("HTTP status: ");
        Serial.println(code);

        String response = "";
        if (code > 0)
        {
            response = http.getString();
            Serial.println("Server response:");
            Serial.println(response);
        }
        else
        {
            Serial.print("HTTP error: ");
            Serial.println(http.errorToString(code));
        }

        if (code == 200)
        {
            DynamicJsonDocument doc(512);

            if (!deserializeJson(doc, response) &&
                doc["departure_authorized"].is<bool>())
            {
                result.success = true;
                result.approved = doc["departure_authorized"].as<bool>();

                String reason = doc["reason"] | "No reason given";
                snprintf(result.reason, sizeof(result.reason),
                         "%s", reason.c_str());
            }
            else
            {
                snprintf(result.reason, sizeof(result.reason),
                         "Invalid server response");
            }
        }
        else
        {
            snprintf(result.reason, sizeof(result.reason),
                     "HTTP status: %d", code);
        }

        http.end();
    } // client and http are destroyed here, before Wi-Fi is released

    void departureTask(void *argument)
    {
        uint32_t generation = *(uint32_t *)argument;
        delete (uint32_t *)argument;

        CheckResult result = {};
        result.generation = generation;
        result.httpStatus = -1;

        float temperature = dht.readTemperature();
        float humidity = dht.readHumidity();

        if (isnan(temperature) || isnan(humidity))
        {
            snprintf(result.reason, sizeof(result.reason),
                     "DHT11 reading failed");
        }
        else
        {
            if (connectWiFi(10000))
            {
                doHttpCheck(result, temperature, humidity);
            }
            else
            {
                snprintf(result.reason, sizeof(result.reason),
                         "Wi-Fi unavailable");
            }

            // Always return to the ESP-NOW channel, success or not.
            releaseWiFi();

            Serial.print("Free heap after release: ");
            Serial.println(ESP.getFreeHeap());
        }

        if (resultQueue != nullptr)
        {
            xQueueOverwrite(resultQueue, &result);
        }

        vTaskDelete(nullptr);
    }
} // end of anonymous namespace

void cloudSetup()
{
    Serial.println("=== FERRY CLOUD SETUP ===");

    dht.begin();
    Serial.println("DHT11 initialized");

    resultQueue = xQueueCreate(1, sizeof(CheckResult));
    if (resultQueue == nullptr)
    {
        Serial.println("Cloud result queue failed!");
        return;
    }

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    WiFi.persistent(false);
    WiFi.disconnect(false, false);
    delay(100);
    pinEspNowChannel();

    Serial.print("Free heap after cloud setup: ");
    Serial.println(ESP.getFreeHeap());
    Serial.println("Wi-Fi idle (connects only for departure checks)");
    Serial.println("Departure authorization: LOCKED");
}

bool requestDepartureCheck()
{
    if (departureState == DepartureState::APPROVED)
        return false;

    if (departureState == DepartureState::CHECKING ||
        requestInFlight || resultQueue == nullptr)
        return false;

    departureState = DepartureState::CHECKING;
    requestGeneration++;

    uint32_t *generation =
        new (std::nothrow) uint32_t(requestGeneration);

    if (generation == nullptr)
    {
        departureState = DepartureState::ERROR;
        return false;
    }

    requestInFlight = true;

    BaseType_t created = xTaskCreate(
        departureTask, "DepartureCheck", 10240, generation, 1, nullptr);

    if (created != pdPASS)
    {
        delete generation;
        requestInFlight = false;
        departureState = DepartureState::ERROR;
        return false;
    }

    Serial.println("Checking departure conditions...");
    return true;
}

void cloudLoop()
{
    if (resultQueue == nullptr)
        return;

    CheckResult result;

    if (xQueueReceive(resultQueue, &result, 0) == pdTRUE)
    {
        requestInFlight = false;

        if (result.generation != requestGeneration ||
            departureState != DepartureState::CHECKING)
            return;

        Serial.print("Cloud response: ");
        Serial.println(result.reason);

        if (!result.success)
        {
            departureState = DepartureState::ERROR;
            Serial.println("Departure check FAILED");
        }
        else if (result.approved)
        {
            departureState = DepartureState::APPROVED;
            Serial.println("Departure APPROVED");
        }
        else
        {
            departureState = DepartureState::DENIED;
            Serial.println("Departure DENIED");
        }
    }
}

void resetDepartureCheck()
{
    requestGeneration++;
    departureState = DepartureState::DOCKED;

    Serial.println("Ferry docked");
    Serial.println("Departure authorization reset");
}

DepartureState getDepartureState()
{
    return departureState;
}

bool isDepartureAuthorized()
{
    return departureState == DepartureState::APPROVED;
}