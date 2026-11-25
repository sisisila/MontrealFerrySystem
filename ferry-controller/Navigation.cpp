
#include <Arduino.h>
#include <BluetoothSerial.h>

#include "include/Navigation.h"

BluetoothSerial SerialBT;

void navigationSetup() {
    SerialBT.begin("Ferry_ESP32");
    Serial.println("Navigation Bluetooth ready");
}

void navigationLoop() {
    if (!SerialBT.available()) {
        return;
    }

    String command = SerialBT.readStringUntil('\n');
    command.trim();
    command.toUpperCase();

    if (command == "FORWARD" ||
        command == "BACKWARD" ||
        command == "LEFT" ||
        command == "RIGHT" ||
        command == "STOP") {

        Serial.println("Command: " + command);
        SerialBT.println("ACK: " + command);

        // Later: forward the command
        // to the propulsion subsystem.

    } else {
        SerialBT.println("ERROR: Invalid command");
    }
}
