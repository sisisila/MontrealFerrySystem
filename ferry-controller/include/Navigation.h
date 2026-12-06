
#ifndef NAVIGATION_H
#define NAVIGATION_H

#include <Arduino.h>

enum class NavigationCommand
{
    STOP,
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT
};

void navigationSetup();
void navigationLoop();

NavigationCommand getNavigationCommand();
void processDockingCommand(int command);

#endif
