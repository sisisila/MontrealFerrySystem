
#include "include/Navigation.h"
// #include "include/CloudCommunication.h"

void setup() {
    Serial.begin(115200);

    navigationSetup();
    // cloudSetup();

    // Add propulsion setup later
}

void loop() {
    navigationLoop();
    //cloudLoop();

    // Add propulsion loop later
}
