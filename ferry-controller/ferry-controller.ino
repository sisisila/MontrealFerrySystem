#include "include/Navigation.h"

void setup() {
    Serial.begin(115200);
    navigationSetup();
    // Add propulsion setup
}

void loop() {
    // Add propulsion loop
    navigationLoop();
}
