#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_mac.h>
#include <esp_wifi.h>

// Commands/Messages to be broadcasted ----------------------------------------------------------------------
#define START_DOCKING 1 // 1-3 (incl.) overrides controller
#define DOCKING 2
#define DRIVING_MODE 3 // Give back control to controller
#define DEPARTURE_APPROVED 4

// Automated Docking state machine states and variables ------------------------------------------------------
enum AD_States { 
  AD_Start,
  BoatParked, 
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
typedef struct struct_message {
  int command;
} struct_message;

struct_message myData;
esp_now_peer_info_t peerInfo;

bool approvalMessageReceived = false;
volatile bool waitingForDepartureClear = false;

// Broadcast address
uint8_t broadcastAddress[] = {
  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

void sendMessage(int command) {
    myData.command = command;

    Serial.print("Sending command: ");
    Serial.println(command);

    Serial.print("Current channel: ");
    Serial.println(WiFi.channel());

    esp_err_t result = esp_now_send(
        broadcastAddress,
        (uint8_t *)&myData,
        sizeof(myData)
    );

    if (result == ESP_OK) {
        Serial.println("Message queued successfully");
    }
    else {
        Serial.print("Send error: ");
        Serial.println(result);
    }
}

// Esp32 callback
void OnDataSent(const wifi_tx_info_t *tx_info,
                esp_now_send_status_t status) {
  Serial.println(
    status == ESP_NOW_SEND_SUCCESS
    ? "Delivery Success"
    : "Delivery Fail"
  );
}

// For receiving departure approval
volatile bool departureApproved = false;

void OnDataRecv(const esp_now_recv_info_t *recv_info,
                const uint8_t *incomingData,
                int len) {

    if (len != sizeof(struct_message)) {
        return;
    }

    struct_message receivedData;
    memcpy(&receivedData, incomingData, sizeof(receivedData));

    if (receivedData.command == DEPARTURE_APPROVED) {
        departureApproved = true;
        approvalMessageReceived = true;
    }
}

unsigned long lastMessage = 0;
const unsigned long MOTOR_UPDATE_INTERVAL = 100;

// Pin mappings -------------------------------------------------------------------------------------------
const int RED_LED = 12; // When initiating arriving (parking) sequence BLINK
const int GREEN_LED = 13; // When parked keep ON
const int SENSOR_PIN = 34;

// LED vars -----------------------------------------------------------------------------------------------
const unsigned long BLINK_INTERVAL = 500;
unsigned long previousBlinkTime = 0;
bool redLedState = LOW;

// Sensor vars --------------------------------------------------------------------------------------------
// const int SENSOR_LEAVE_THRESHOLD = 100; // When boat has to start slowing down
const int SENSOR_ARRIVE_THRESHOLD = 300; 
const int SENSOR_STOP_THRESHOLD = 800; // Stop a little bit before when parking
const int SENSOR_PARKED_THRESHOLD = 2500;

int previousSensorValue = 0;
unsigned long stableStartTime = 0;
bool stabilityTimerStarted = false;

const unsigned long ARRIVAL_CONFIRM_TIME = 1000;
unsigned long arrivalStartTime = 0;
bool arrivalTimerStarted = false;

// Sensor functions ----------------------------------------------------------------------------------------
int readSensor() {
  return analogRead(SENSOR_PIN);
}

bool boatIsArriving() {
  int sensorValue = readSensor();
  return sensorValue >= SENSOR_ARRIVE_THRESHOLD;
}

bool boatTooClose() {
  int sensorValue = readSensor();

  return sensorValue >= SENSOR_STOP_THRESHOLD;
}

bool boatParked() {
  int sensorValue = readSensor();

  return sensorValue >= SENSOR_PARKED_THRESHOLD;
}

bool confirmArrival() {
  int sensorValue = readSensor();

  // Sensor reading is below the arrival threshold
  if (sensorValue < SENSOR_ARRIVE_THRESHOLD) {
    arrivalTimerStarted = false;
    return false;
  }

  // Start confirmation timer
  if (!arrivalTimerStarted) {
    arrivalStartTime = millis();
    arrivalTimerStarted = true;
    return false;
  }

  // Confirm arrival after one continuous second
  return millis() - arrivalStartTime >= ARRIVAL_CONFIRM_TIME;
}

// Command actions ----------------------------------------------------------------------------------------
void sendStateMessage() {
  if (AD_State == previousMessageState) {
    return;
  }

  previousMessageState = AD_State;

  switch (AD_State) {
    case BoatParked:
      sendMessage(DOCKING);
      Serial.println("In state: parked");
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
void updateLEDs()  {
  // Reset LEDs
  if (AD_State != previousLEDState) {
    previousLEDState = AD_State;
    previousBlinkTime = millis();
    redLedState = LOW;
    digitalWrite(RED_LED, LOW);
  }

  switch (AD_State) {

    case AD_Start:
      break;

    case BoatParked:
      digitalWrite(RED_LED, LOW);
      digitalWrite(GREEN_LED, HIGH);
      redLedState = LOW;
      break;

    case BoatArriving:
      digitalWrite(GREEN_LED, LOW);

      if (millis() - previousBlinkTime >= BLINK_INTERVAL) {
        previousBlinkTime = millis();

        redLedState = !redLedState;
        digitalWrite(RED_LED, redLedState);
      }

      break;

    case BoatParking:
      digitalWrite(GREEN_LED, LOW);

      if (millis() - previousBlinkTime >= BLINK_INTERVAL) {
        previousBlinkTime = millis();

        redLedState = !redLedState;
        digitalWrite(RED_LED, redLedState);
      }

      break;

    case BoatGone:
      digitalWrite(RED_LED, LOW);
      digitalWrite(GREEN_LED, LOW);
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
void AutomatedDocking() {
  switch(AD_State) {
    case AD_Start:
      AD_State = BoatGone;
      break;
    
    case BoatParked:
      if (departureApproved) {
        departureApproved = false;
        waitingForDepartureClear = true;
        AD_State = BoatGone;

        Serial.println("Departure approved!");
      }
      else {
        AD_State = BoatParked;
      }
      break;
    
    case BoatGone:
      if (waitingForDepartureClear) {
         if (readSensor() < SENSOR_ARRIVE_THRESHOLD) {
            waitingForDepartureClear = false;
            arrivalTimerStarted = false;
            Serial.println("Boat has cleared the dock.");
          }
      }
      else if (confirmArrival()) {
        AD_State = BoatArriving;
        arrivalTimerStarted = false;
      }
      break;

    case BoatArriving:
      if (boatTooClose()) {
        AD_State = BoatParking;
        break;
      }
      else {
        AD_State = BoatArriving;
        break;
      }

    case BoatParking:
      if (boatParked()) {
        AD_State = BoatParked;
      }
      else {
        AD_State = BoatParking;
      }

      break;

      case BoatDockingFailed:
        AD_State = BoatGone; // Go back to manual mode
        break;
        
      default:
        break;
  }
}

void setup() {
  Serial.begin(115200);

  // Initialize sensor and LEDs
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(SENSOR_PIN, INPUT);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  esp_wifi_set_channel(6, WIFI_SECOND_CHAN_NONE);

  delay(100);

  // Print mac address to allow esp32 to esp32 communication
  uint8_t mac[6];

  if (esp_read_mac(mac, ESP_MAC_WIFI_STA) == ESP_OK) {
    Serial.printf(
      "MAC Address: %02X:%02X:%02X:%02X:%02X:%02X\n",
      mac[0], mac[1], mac[2],
      mac[3], mac[4], mac[5]
    );
  }

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW initialization failed");
    return;
  }

  esp_now_register_send_cb(OnDataSent);
  esp_now_register_recv_cb(OnDataRecv);

  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }

  Serial.println("ESP-NOW ready!");
}

void loop() {
  AutomatedDocking();
  updateLEDs();
  sendStateMessage();

  // Await departure approval
  if (approvalMessageReceived) {
    approvalMessageReceived = false;
    Serial.println("Cloud departure approval received!");
}