#ifndef DEPARTURE_COMMUNICATION_H
#define DEPARTURE_COMMUNICATION_H

constexpr int START_DOCKING = 1;
constexpr int DOCKING = 2;
constexpr int DRIVING_MODE = 3;
constexpr int DEPARTURE_APPROVED = 4;

void departureCommunicationSetup();
void sendDepartureApproval();
bool getNextDockingCommand(int &command);

#endif