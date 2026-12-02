#include <Arduino.h>
#include <esp_system.h>

#include "include/CloudCommunication.h"

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n=== FERRY STARTUP TEST ===");

    Serial.print("Reset reason: ");
    Serial.println((int)esp_reset_reason());
    Serial.flush();

    Serial.println("STEP 1: Initializing Wi-Fi");
    Serial.flush();

     cloudSetup();

    Serial.println("STEP 2: Wi-Fi setup returned");
    Serial.flush();

    delay(1000);

//    Serial.println("STEP 3: Initializing Bluetooth");
//    Serial.flush();
//
//    navigationSetup();
//
//    Serial.println("STEP 4: Bluetooth setup returned");
//    Serial.flush();

    Serial.println("=== SETUP COMPLETE ===");
}

void loop() {
    cloudLoop();
    // navigationLoop();
}


// ---------------------------------------------

//#include <Arduino.h>
//#include <DHT.h>
//
//// Pin configuration
//#define DHT_PIN 13
//#define DHT_TYPE DHT11
//
//DHT dht(DHT_PIN, DHT_TYPE);
//
//void setup() {
//  Serial.begin(115200);
//  dht.begin();
//
//  // Serial.println("DHT11 Sensor Test");
//}
//
//void loop() {
//  // Read humidity and temperature
//  float humidity = dht.readHumidity();
//  float temperature = dht.readTemperature();
//
//  // Check whether readings are valid
//  if (isnan(humidity) || isnan(temperature)) {
//    Serial.println("Failed to read from DHT11!");
//    delay(2000);
//    return;
//  }
//
//   Serial.print("Temperature: ");
//   Serial.print(temperature);
//   Serial.println(" °C");
//
//   Serial.print("Humidity: ");
//   Serial.print(humidity);
//   Serial.println(" %");
//
//   Serial.println("-------------------");
//
//  delay(2000);
//}
