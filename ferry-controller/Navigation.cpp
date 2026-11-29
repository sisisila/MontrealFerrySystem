
#include "include/Navigation.h"
#include <BluetoothSerial.h>

BluetoothSerial* SerialBT = nullptr;

// Communication settings
const unsigned long COMMAND_TIMEOUT = 1000;

// Current movement state
NavigationCommand currentCommand =
    NavigationCommand::STOP;

unsigned long lastKeepalive = 0;

// Incoming Bluetooth command buffer
String incomingCommand = "";

// Convert command to readable text
const char* commandToString(NavigationCommand command) {
    switch (command) {
        case NavigationCommand::FORWARD:
            return "FORWARD";
        case NavigationCommand::BACKWARD:
            return "BACKWARD";
        case NavigationCommand::LEFT:
            return "LEFT";
        case NavigationCommand::RIGHT:
            return "RIGHT";
        default:
            return "STOP";
    }
}

// Update the navigation state
void setNavigationCommand(NavigationCommand command) {

    if (currentCommand == command) {
        return;
    }

    currentCommand = command;

    Serial.print("Navigation state: ");
    Serial.println(commandToString(currentCommand));

    // MOTOR INTEGRATION LATER:
    //
    // Forward  -> propulsionForward()
    // Backward -> propulsionBackward()
    // Left     -> propulsionLeft()
    // Right    -> propulsionRight()
    // Stop     -> propulsionStop()
}

// Process incoming Bluetooth messages
void processCommand(String command) {

    command.trim();
    command.toUpperCase();

    if (command == "HB") {
        // Refresh watchdog only for a valid active session.
        // A heartbeat alone never initiates movement.
        if (currentCommand != NavigationCommand::STOP) {
            lastKeepalive = millis();
        }
        return;
    }

    if (command == "STOP") {
        setNavigationCommand(NavigationCommand::STOP);
        SerialBT->println("ACK: STOP");
        return;
    }

    NavigationCommand newCommand;

    if (command == "FORWARD") {
        newCommand = NavigationCommand::FORWARD;
    }
    else if (command == "BACKWARD") {
        newCommand = NavigationCommand::BACKWARD;
    }
    else if (command == "LEFT") {
        newCommand = NavigationCommand::LEFT;
    }
    else if (command == "RIGHT") {
        newCommand = NavigationCommand::RIGHT;
    }
    else {
        Serial.println("Invalid navigation command");
        SerialBT->println("ERROR: Unknown command");
        return;
    }

    lastKeepalive = millis();
    setNavigationCommand(newCommand);

    SerialBT->print("ACK: ");
    SerialBT->println(command);
}

void navigationSetup() {
    // Construct Bluetooth only when navigation starts
    static BluetoothSerial bluetooth;
    SerialBT = &bluetooth;

    currentCommand = NavigationCommand::STOP;

    if (SerialBT->begin("Ferry_ESP32")) {
        Serial.println("Bluetooth initialized!");
    } else {
        Serial.println("Bluetooth initialization failed!");
    }

    Serial.println("Navigation controller ready");
    Serial.println("Current state: STOP");
}

void navigationLoop() {

    // Read Bluetooth messages without blocking
    while (SerialBT->available()) {

        char received = (char)SerialBT->read();

        if (received == '\n') {
            processCommand(incomingCommand);
            incomingCommand = "";
        }
        else if (received != '\r') {
            // Limit incoming message length
            if (incomingCommand.length() < 24) {
                incomingCommand += received;
            } else {
                incomingCommand = "";
                setNavigationCommand(NavigationCommand::STOP);
                SerialBT->println("ERROR: Command too long");
            }
        }
    }

    // Stop if communication is lost
    if (currentCommand != NavigationCommand::STOP &&
        millis() - lastKeepalive > COMMAND_TIMEOUT) {

        Serial.println("Communication timeout!");
        Serial.println("Stopping navigation");

        setNavigationCommand(NavigationCommand::STOP);
    }
}

NavigationCommand getNavigationCommand() {
    return currentCommand;
}
