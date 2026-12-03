
#ifndef CLOUD_COMMUNICATION_H
#define CLOUD_COMMUNICATION_H

enum class DepartureState {
    DOCKED,
    CHECKING,
    APPROVED,
    DENIED,
    ERROR
};

void cloudSetup();
void cloudLoop();

bool requestDepartureCheck();
void resetDepartureCheck();

DepartureState getDepartureState();
bool isDepartureAuthorized();

#endif
