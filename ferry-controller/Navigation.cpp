
#include "include/Navigation.h"

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <string>

#include "include/CloudCommunication.h"
#include "include/MotorControl.h"
#include "include/DepartureCommunication.h"

// Same BLE UART UUIDs as your previous lab
#define SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define RX_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define TX_UUID "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

// IR obstacle detection
const int IR_SENSOR = 34;
const int OBSTACLE_THRESHOLD = 1500;
const int CLEAR_THRESHOLD = 1350;
const unsigned long IR_INTERVAL = 20;
const int REQUIRED_SAMPLES = 3;

// Heartbeat timeout for plain-text BLE controller.
// Bluefruit buttons do not transmit heartbeats, so their
// movement is limited to 3 seconds per press.
const unsigned long COMMAND_TIMEOUT = 1000;
const unsigned long BLUEFRUIT_TIMEOUT = 10000;

unsigned long lastIRReading = 0;
unsigned long lastKeepalive = 0;

int obstacleSamples = 0;
int clearSamples = 0;
bool obstacleDetected = false;
bool bluefruitCommand = false;

NavigationCommand currentCommand = NavigationCommand::STOP;

bool dockingMode = false;
int speedBeforeDocking = 150;

BLEServer *bleServer = nullptr;
BLECharacteristic *txCharacteristic = nullptr;
bool bleConnected = false;

void processDockingCommand(int command);

// BLE callbacks run separately from the main Arduino loop.
// Queue commands so navigationLoop processes them safely.
struct BLEMessage
{
    char text[24];
    bool fromBluefruit;
};

QueueHandle_t commandQueue = nullptr;

const char *commandToString(NavigationCommand command)
{
    switch (command)
    {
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

void sendBLEStatus(const String &message)
{
    Serial.println(message);

    if (bleConnected && txCharacteristic != nullptr)
    {
        txCharacteristic->setValue(message.c_str());
        txCharacteristic->notify();
    }
}

void setNavigationCommand(NavigationCommand command)
{
    currentCommand = command;

    setMotorDirection(command);

    Serial.print("Navigation state: ");
    Serial.println(commandToString(currentCommand));
}

void queueCommand(const char *command, bool fromBluefruit)
{
    if (commandQueue == nullptr)
        return;

    BLEMessage message = {};
    strncpy(message.text, command, sizeof(message.text) - 1);
    message.fromBluefruit = fromBluefruit;

    // If the queue is full, fail safe by queuing STOP.
    if (xQueueSend(commandQueue, &message, 0) != pdTRUE)
    {
        xQueueReset(commandQueue);

        BLEMessage stopMessage = {};
        strcpy(stopMessage.text, "STOP");
        xQueueSend(commandQueue, &stopMessage, 0);
    }
}

// BLE receives messages from the phone or computer.
class ControllerCallbacks : public BLECharacteristicCallbacks
{
    void onWrite(BLECharacteristic *characteristic) override
    {
        std::string data = characteristic->getValue();

        if (data.empty())
            return;

        // Bluefruit Connect controller packets:
        // !B51 = UP pressed
        // !B50 = UP released
        if (data.size() >= 4 &&
            data[0] == '!' &&
            data[1] == 'B')
        {

            char button = data[2];
            char action = data[3];

            if (action == '0')
            {
                // Release any directional button -> STOP
                if (button >= '5' && button <= '8')
                {
                    queueCommand("STOP", true);
                }
                return;
            }

            if (action != '1')
                return;

            switch (button)
            {
            case '1':
                queueCommand("SPEED_DOWN", true);
                break;
            case '2':
                queueCommand("DEPART", true);
                break;
            case '3':
                queueCommand("DOCKED", true);
                break;
            case '4':
                queueCommand("SPEED_UP", true);
                break;
            case '5':
                queueCommand("FORWARD", true);
                break;
            case '6':
                queueCommand("BACKWARD", true);
                break;
            case '7':
                queueCommand("LEFT", true);
                break;
            case '8':
                queueCommand("RIGHT", true);
                break;
            }

            return;
        }

        // Also support ordinary BLE text commands:
        // FORWARD, BACKWARD, LEFT, RIGHT, STOP, HB
        String command = String(data.c_str());
        command.trim();
        command.toUpperCase();

        queueCommand(command.c_str(), false);
    }
};

class FerryServerCallbacks : public BLEServerCallbacks
{
    void onConnect(BLEServer *server) override
    {
        bleConnected = true;
        Serial.println("BLE client connected!");
    }

    void onDisconnect(BLEServer *server) override
    {
        bleConnected = false;
        Serial.println("BLE client disconnected!");

        // Discard old commands, ensuring STOP is processed.
        if (commandQueue != nullptr)
        {
            xQueueReset(commandQueue);
            queueCommand("STOP", false);
        }

        BLEDevice::startAdvertising();
    }
};

void checkObstacle()
{
    unsigned long now = millis();

    if (now - lastIRReading < IR_INTERVAL)
        return;
    lastIRReading = now;

    int sensorValue = analogRead(IR_SENSOR);

    if (!obstacleDetected)
    {
        if (sensorValue > OBSTACLE_THRESHOLD)
            obstacleSamples++;
        else
            obstacleSamples = 0;

        if (obstacleSamples >= REQUIRED_SAMPLES)
        {
            obstacleDetected = true;
            obstacleSamples = 0;
            clearSamples = 0;

            Serial.print("Obstacle detected! IR: ");
            Serial.println(sensorValue);

            setNavigationCommand(NavigationCommand::STOP);
            sendBLEStatus("STOP: Obstacle detected");
        }
    }
    else
    {
        if (sensorValue < CLEAR_THRESHOLD)
            clearSamples++;
        else
            clearSamples = 0;

        if (clearSamples >= REQUIRED_SAMPLES)
        {
            obstacleDetected = false;
            clearSamples = 0;
            obstacleSamples = 0;

            sendBLEStatus("Obstacle cleared");
            // Do not restart movement automatically.
        }
    }
}

void processCommand(String command, bool fromBluefruit)
{
    command.trim();
    command.toUpperCase();

    // Request departure authorization once per trip
    if (command == "DEPART")
    {
        if (isDepartureAuthorized())
        {
            sendBLEStatus("Already approved for this trip");
        }
        else if (getDepartureState() ==
                 DepartureState::CHECKING)
        {
            sendBLEStatus("Departure check in progress");
        }
        else if (requestDepartureCheck())
        {
            sendBLEStatus("Checking departure safety...");
        }
        else
        {
            sendBLEStatus("ERROR: Cannot start safety check");
        }
        return;
    }

    // Operator confirms arrival at the dock
    if (command == "DOCKED")
    {
        setNavigationCommand(NavigationCommand::STOP);
        bluefruitCommand = false;

        resetDepartureCheck();

        sendBLEStatus("Docked: Movement locked");
        return;
    }

    if (command == "HB")
    {
        if (currentCommand != NavigationCommand::STOP &&
            !bluefruitCommand)
        {
            lastKeepalive = millis();
        }
        return;
    }

    if (command == "STOP")
    {
        setNavigationCommand(NavigationCommand::STOP);
        bluefruitCommand = false;
        sendBLEStatus("ACK: STOP");
        return;
    }
    if (dockingMode)
    {
        sendBLEStatus("Manual control disabled during docking");
        return;
    }

    // SPEED OPTIONS
    if (command == "+" || command == "SPEED_UP")
    {
        if (!isDepartureAuthorized() || obstacleDetected)
        {
            sendBLEStatus("ERROR: Speed increase blocked");
            return;
        }

        increaseSpeed();

        sendBLEStatus(
            String("PWM: ") + getMotorSpeed());

        return;
    }

    if (command == "-" || command == "SPEED_DOWN")
    {
        decreaseSpeed();

        sendBLEStatus(
            String("PWM: ") + getMotorSpeed());

        return;
    }

    NavigationCommand newCommand;

    if (command == "FORWARD")
        newCommand = NavigationCommand::FORWARD;
    else if (command == "BACKWARD")
        newCommand = NavigationCommand::BACKWARD;
    else if (command == "LEFT")
        newCommand = NavigationCommand::LEFT;
    else if (command == "RIGHT")
        newCommand = NavigationCommand::RIGHT;
    else
    {
        sendBLEStatus("ERROR: Unknown command");
        return;
    }

    // Reject movement until Flask approves departure.
    if (!isDepartureAuthorized())
    {
        setNavigationCommand(NavigationCommand::STOP);
        sendBLEStatus(
            "ERROR: Departure not authorized");
        return;
    }

    if (obstacleDetected)
    {
        setNavigationCommand(NavigationCommand::STOP);
        sendBLEStatus("ERROR: Obstacle detected");
        return;
    }

    bluefruitCommand = fromBluefruit;
    lastKeepalive = millis();
    setNavigationCommand(newCommand);

    sendBLEStatus("ACK: " + command);
}

void navigationSetup()
{
    pinMode(IR_SENSOR, INPUT);
    analogReadResolution(12);

    Serial.println("IR obstacle sensor initialized");

    currentCommand = NavigationCommand::STOP;

    commandQueue = xQueueCreate(16, sizeof(BLEMessage));

    if (commandQueue == nullptr)
    {
        Serial.println("ERROR: BLE command queue failed!");
        return;
    }

    BLEDevice::init("Ferry_ESP32_BLE");

    bleServer = BLEDevice::createServer();
    bleServer->setCallbacks(new FerryServerCallbacks());

    BLEService *service =
        bleServer->createService(SERVICE_UUID);

    BLECharacteristic *rx =
        service->createCharacteristic(
            RX_UUID,
            BLECharacteristic::PROPERTY_WRITE |
                BLECharacteristic::PROPERTY_WRITE_NR);

    rx->setCallbacks(new ControllerCallbacks());

    txCharacteristic =
        service->createCharacteristic(
            TX_UUID,
            BLECharacteristic::PROPERTY_NOTIFY);

    txCharacteristic->addDescriptor(new BLE2902());

    service->start();

    BLEAdvertising *advertising =
        BLEDevice::getAdvertising();

    advertising->addServiceUUID(SERVICE_UUID);
    advertising->setScanResponse(true);
    advertising->start();

    Serial.println("BLE controller ready!");
    Serial.println("Waiting for phone...");
    Serial.println("Current state: STOP");
}

void navigationLoop()
{
    // Process commands received from the docking ESP32.
    int dockingCommand;

    while (getNextDockingCommand(dockingCommand))
    {
        Serial.print("ESP-NOW docking command received: ");
        Serial.println(dockingCommand);

        processDockingCommand(dockingCommand);
    }

    checkObstacle();

    // Track changes to cloud authorization.
    static DepartureState previousState =
        DepartureState::DOCKED;

    DepartureState state = getDepartureState();

    if (state != previousState)
    {
        previousState = state;

        if (state == DepartureState::APPROVED)
        {
            sendBLEStatus("Departure APPROVED");
            sendDepartureApproval(); // ESP NOW
        }
        else if (state == DepartureState::DENIED)
        {
            setNavigationCommand(NavigationCommand::STOP);
            sendBLEStatus("Departure DENIED");
        }
        else if (state == DepartureState::ERROR)
        {
            setNavigationCommand(NavigationCommand::STOP);
            sendBLEStatus("Departure check FAILED");
        }
    }

    // Additional safeguard against movement without approval.
    if (!isDepartureAuthorized() &&
        currentCommand != NavigationCommand::STOP && !dockingMode)
    {
        setNavigationCommand(NavigationCommand::STOP);
    }

    if (commandQueue == nullptr)
        return;

    // Consume pending BLE commands.
    BLEMessage message;

    while (xQueueReceive(commandQueue, &message, 0) == pdTRUE)
    {
        processCommand(
            String(message.text),
            message.fromBluefruit);
    }

    // Stop navigation if commands/heartbeats stop arriving.
    if (currentCommand != NavigationCommand::STOP && !dockingMode)
    {
        unsigned long timeout =
            bluefruitCommand
                ? BLUEFRUIT_TIMEOUT
                : COMMAND_TIMEOUT;

        if (millis() - lastKeepalive > timeout)
        {
            setNavigationCommand(NavigationCommand::STOP);
            sendBLEStatus("STOP: Communication timeout");
        }
    }
}

NavigationCommand getNavigationCommand()
{
    return currentCommand;
}

void processDockingCommand(int command)
{
    switch (command)
    {
    case START_DOCKING:
        if (!dockingMode)
        {
            dockingMode = true;
            speedBeforeDocking = getMotorSpeed();
        }

        // Reduce speed while approaching the dock.
        decreaseSpeed();

        sendBLEStatus("Docking started");
        break;

    case DOCKING:
        dockingMode = true;

        // Stop the motors and allow the boat to drift.
        setNavigationCommand(NavigationCommand::STOP);

        sendBLEStatus("Parking: Motors stopped");
        break;

    case DRIVING_MODE:
        if (dockingMode)
        {
            setMotorSpeed(speedBeforeDocking);
            dockingMode = false;
        }

        sendBLEStatus("Docking mode disabled");
        break;
    }
}