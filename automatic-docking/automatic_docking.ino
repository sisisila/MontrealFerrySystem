#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_mac.h>

// Commands/Messages to be broadcasted ----------------------------------------------------------------------
#define START_DOCKING 1
#define DOCKING 2
#define START_LEAVING 3
#define DRIVING_MODE 4

// Automated Docking state machine states and variables ------------------------------------------------------
enum AD_States
{
    AD_Start,
    BoatParked,
    BoatLeaving,
    BoatGone,
    BoatArriving,
    BoatParking,
    BoatDockingFailed
};

AD_States AD_State = AD_Start; // Initial state
// Remember previous state
AD_States previousMessageState = AD_Start;
AD_States previousLEDState = AD_Start;

// Esp-now messages -------------------------------------------------------------------------------------------
typedef struct struct_message
{
    int command;
} struct_message;

struct_message myData;
esp_now_peer_info_t peerInfo;

// Broadcast address
uint8_t broadcastAddress[] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

void sendMessage(int command)
{
    myData.command = command;

    esp_err_t result = esp_now_send(
        broadcastAddress,
        (uint8_t *)&myData,
        sizeof(myData));

    if (result == ESP_OK)
    {
        Serial.print("Message queued:");
        Serial.println(command);
    }
    else
    {
        Serial.println("Error sending message");
    }
}

// Esp32 callback
void OnDataSent(const wifi_tx_info_t *tx_info,
                esp_now_send_status_t status)
{
    Serial.println(
        status == ESP_NOW_SEND_SUCCESS
            ? "Delivery Success"
            : "Delivery Fail");
}

unsigned long lastMessage = 0;
const unsigned long MOTOR_UPDATE_INTERVAL = 100;

// Pin mappings -------------------------------------------------------------------------------------------
const int RED_LED = 12;   // When initiating leaving/arriving (parking) sequence BLINK
const int GREEN_LED = 13; // When parked keep ON
const int SENSOR_PIN = 34;
const int BUTTON_PIN = 25;

// LED vars -----------------------------------------------------------------------------------------------
const unsigned long BLINK_INTERVAL = 500;
unsigned long previousBlinkTime = 0;
bool redLedState = LOW;

// Sensor vars --------------------------------------------------------------------------------------------
const int SENSOR_LEAVE_THRESHOLD = 100; // When boat has to start slowing down
const int SENSOR_ARRIVE_THRESHOLD = 300;
const int SENSOR_STOP_THRESHOLD = 800; // Stop a little bit before when parking
const int SENSOR_PARKED_THRESHOLD = 2500;

const int STABILITY_TOLERANCE = 50;
const unsigned long STABILITY_TIME = 2000;

int previousSensorValue = 0;
unsigned long stableStartTime = 0;
bool stabilityTimerStarted = false;

const unsigned long ARRIVAL_CONFIRM_TIME = 1000;
unsigned long arrivalStartTime = 0;
bool arrivalTimerStarted = false;

// Sensor functions ----------------------------------------------------------------------------------------
int readSensor()
{
    return analogRead(SENSOR_PIN);
}

bool boatHasLeft()
{
    int sensorValue = readSensor();
    return sensorValue < SENSOR_LEAVE_THRESHOLD;
}

bool boatIsArriving()
{
    int sensorValue = readSensor();
    return sensorValue >= SENSOR_ARRIVE_THRESHOLD;
}

// bool boatClose() {
//   int sensorValue = readSensor();

//   return sensorValue >= SENSOR_SLOW_THRESHOLD;
// }

bool boatTooClose()
{
    int sensorValue = readSensor();

    return sensorValue >= SENSOR_STOP_THRESHOLD;
}

bool boatParked()
{
    int sensorValue = readSensor();

    return sensorValue >= SENSOR_PARKED_THRESHOLD;
}

bool isStable()
{
    int currentValue = readSensor();

    // Boat must be within the docking range
    if (currentValue < SENSOR_STOP_THRESHOLD)
    {
        stabilityTimerStarted = false;
        return false;
    }

    // 1st stability measurement
    if (!stabilityTimerStarted)
    {
        previousSensorValue = currentValue;
        stableStartTime = millis();
        stabilityTimerStarted = true;
        return false;
    }

    // Check whether the sensor reading changed too much
    if (abs(currentValue - previousSensorValue) >
        STABILITY_TOLERANCE)
    {

        previousSensorValue = currentValue;
        stableStartTime = millis();

        return false;
    }

    // Check whether readings remained stable long enough
    if (millis() - stableStartTime >= STABILITY_TIME)
    {
        return true;
    }

    return false;
}

bool confirmArrival()
{
    int sensorValue = readSensor();

    // Sensor reading is below the arrival threshold
    if (sensorValue < SENSOR_ARRIVE_THRESHOLD)
    {
        arrivalTimerStarted = false;
        return false;
    }

    // Start confirmation timer
    if (!arrivalTimerStarted)
    {
        arrivalStartTime = millis();
        arrivalTimerStarted = true;
        return false;
    }

    // Confirm arrival after one continuous second
    return millis() - arrivalStartTime >= ARRIVAL_CONFIRM_TIME;
}

// Departure request --------------------------------------------------------------------------------------
bool wantsLeave()
{
    return digitalRead(BUTTON_PIN) == HIGH; // For now, when button is pressed in state parked, boat starts leaving
}

// Command actions ----------------------------------------------------------------------------------------
void sendStateMessage()
{
    if (AD_State == previousMessageState)
    {
        return;
    }

    previousMessageState = AD_State;

    switch (AD_State)
    {
    case BoatParked:
        sendMessage(DOCKING);
        Serial.println("In state: parked");
        break;

    case BoatLeaving:
        sendMessage(START_LEAVING);
        Serial.println("In state: leaving");
        break;

    case BoatArriving:
        sendMessage(START_DOCKING);
        Serial.println("In state: arrivng");
        break;

    case BoatParking:
        sendMessage(DOCKING);
        Serial.println("In state: parking");
        break;

    case BoatGone:
        sendMessage(DRIVING_MODE);
        Serial.print("In state: gone");
        break;

    case BoatDockingFailed:
        break;

    default:
        break;
    }
}

// LED actions -------------------------------------------------------------------------------------------
void updateLEDs()
{
    // Reset LEDs
    if (AD_State != previousLEDState)
    {
        previousLEDState = AD_State;
        previousBlinkTime = millis();
        redLedState = LOW;
        digitalWrite(RED_LED, LOW);
    }

    switch (AD_State)
    {

    case AD_Start:
        break;

    case BoatParked:
        digitalWrite(RED_LED, LOW);
        digitalWrite(GREEN_LED, HIGH);
        redLedState = LOW;
        break;

    case BoatLeaving:
        digitalWrite(GREEN_LED, LOW);

        if (millis() - previousBlinkTime >= BLINK_INTERVAL)
        {
            previousBlinkTime = millis();

            redLedState = !redLedState;
            digitalWrite(RED_LED, redLedState);
        }

        break;

    case BoatArriving:
        digitalWrite(GREEN_LED, LOW);

        if (millis() - previousBlinkTime >= BLINK_INTERVAL)
        {
            previousBlinkTime = millis();

            redLedState = !redLedState;
            digitalWrite(RED_LED, redLedState);
        }

        break;

    case BoatParking:
        digitalWrite(GREEN_LED, LOW);

        if (millis() - previousBlinkTime >= BLINK_INTERVAL)
        {
            previousBlinkTime = millis();

            redLedState = !redLedState;
            digitalWrite(RED_LED, redLedState);
        }

        break;

    case BoatGone:
        break;

    case BoatDockingFailed:
        digitalWrite(RED_LED, LOW);
        digitalWrite(GREEN_LED, LOW);
        redLedState = LOW;
        break;

    default:
        break;
    }
}

// Transition state machine ---------------------------------------------------------------------------------
void AutomatedDocking()
{
    switch (AD_State)
    {
    case AD_Start:
        AD_State = BoatParked;
        break;

    case BoatParked:
        if (wantsLeave())
        {
            Serial.println("Button detected! Leaving...");
            AD_State = BoatLeaving;
            break;
        }
        else
        {
            AD_State = BoatParked;
            break;
        }

    case BoatLeaving:
        if (boatHasLeft())
        {
            AD_State = BoatGone;
        }
        else
        {
            AD_State = BoatLeaving;
        }

        break;

    case BoatGone:
        if (confirmArrival())
        {
            AD_State = BoatArriving;
            arrivalTimerStarted = false;
        }
        else
        {
            AD_State = BoatGone;
        }
        break;

    case BoatArriving:
        if (boatTooClose())
        {
            AD_State = BoatParking;
            break;
        }
        else
        {
            AD_State = BoatArriving;
            break;
        }

    case BoatParking:
        if (boatParked())
        {
            AD_State = BoatParked;
        }
        else
        {
            AD_State = BoatParking;
        }

        break;

    case BoatDockingFailed:
        // Notify controller
        break;

    default:
        break;
    }
}

void setup()
{
    Serial.begin(115200);

    // Initialize sensor and LEDs
    pinMode(RED_LED, OUTPUT);
    pinMode(GREEN_LED, OUTPUT);
    pinMode(SENSOR_PIN, INPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    WiFi.mode(WIFI_MODE_STA);
    delay(100);

    // Print mac address to allow esp32 to esp32 communication
    uint8_t mac[6];

    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) == ESP_OK)
    {
        Serial.printf(
            "MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\n",
            mac[0], mac[1], mac[2],
            mac[3], mac[4], mac[5]);
    }

    if (esp_now_init() != ESP_OK)
    {
        Serial.println("ESP-NOW initialization failed");
        return;
    }

    esp_now_register_send_cb(OnDataSent);

    memcpy(peerInfo.peer_addr, broadcastAddress, 6);
    peerInfo.channel = 0;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        Serial.println("Failed to add peer");
        return;
    }

    Serial.println("ESP-NOW ready!");
}

void loop()
{
    AutomatedDocking();
    updateLEDs();
    sendStateMessage();
}