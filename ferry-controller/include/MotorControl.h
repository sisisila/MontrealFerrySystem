#ifndef MOTOR_CONTROL_H
#define MOTOR_CONTROL_H

#include "Navigation.h"

void motorSetup();

void setMotorDirection(NavigationCommand command);
void stopMotors();

void increaseSpeed();
void decreaseSpeed();
int getMotorSpeed();

void startAutomatedDocking();
void restoreNormalDriving();

#endif