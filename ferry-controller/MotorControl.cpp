#include <Arduino.h>
#include "include/MotorControl.h"

// Motor 1 (Right motor)
const int IN1 = 17;
const int IN2 = 23;

// Motor 2 (Left motor)
const int IN3 = 13;
const int IN4 = 14;

// Speed settings
static int motorSpeed = 150;
static const int slowSpeed = 90;
static const int speedStep = 25;

static NavigationCommand direction =
    NavigationCommand::STOP;

static NavigationCommand lastDrivenDirection =
    NavigationCommand::STOP;

static unsigned long stoppedAt = 0;

static void moveForward()
{
    analogWrite(IN2, 0);
    analogWrite(IN4, 0);

    analogWrite(IN1, motorSpeed);
    analogWrite(IN3, motorSpeed);
}

static void moveBackward()
{
    analogWrite(IN1, 0);
    analogWrite(IN3, 0);

    analogWrite(IN2, motorSpeed);
    analogWrite(IN4, motorSpeed);
}

static void turnLeft()
{
    analogWrite(IN2, 0);
    analogWrite(IN3, 0);

    analogWrite(IN1, motorSpeed);
    analogWrite(IN4, motorSpeed);
}

static void turnRight()
{
    analogWrite(IN1, 0);
    analogWrite(IN4, 0);

    analogWrite(IN2, motorSpeed);
    analogWrite(IN3, motorSpeed);
}

void stopMotors()
{
    analogWrite(IN1, 0);
    analogWrite(IN2, 0);
    analogWrite(IN3, 0);
    analogWrite(IN4, 0);

    if (direction != NavigationCommand::STOP)
    {
        stoppedAt = millis();
    }

    direction = NavigationCommand::STOP;

    Serial.println("MOTOR: STOP");
}

void motorSetup()
{
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);

    stopMotors();

    Serial.println("Motor controller initialized");
}

static void updateMovement()
{
    switch (direction)
    {
    case NavigationCommand::FORWARD:
        moveForward();
        Serial.println("MOTOR: FORWARD");
        break;

    case NavigationCommand::BACKWARD:
        moveBackward();
        Serial.println("MOTOR: BACKWARD");
        break;

    case NavigationCommand::LEFT:
        turnLeft();
        Serial.println("MOTOR: LEFT");
        break;

    case NavigationCommand::RIGHT:
        turnRight();
        Serial.println("MOTOR: RIGHT");
        break;

    case NavigationCommand::STOP:
        stopMotors();
        break;
    }
}

void setMotorDirection(NavigationCommand command)
{
    if (command == NavigationCommand::STOP)
    {
        stopMotors();
        return;
    }

    if (direction != command)
    {
        stopMotors();

        // Brief protection when changing motor direction.
        if (lastDrivenDirection != NavigationCommand::STOP &&
            lastDrivenDirection != command)
        {

            unsigned long elapsed = millis() - stoppedAt;

            if (elapsed < 100)
            {
                delay(100 - elapsed);
            }
        }
    }

    direction = command;
    lastDrivenDirection = command;

    updateMovement();

    Serial.print("MOTOR PWM: ");
    Serial.println(motorSpeed);
}

void increaseSpeed()
{
    motorSpeed = min(motorSpeed + speedStep, 255);
    updateMovement();
}

void decreaseSpeed()
{
    motorSpeed = max(motorSpeed - speedStep, 0);
    updateMovement();
}

int getMotorSpeed()
{
    return motorSpeed;
}

void startAutomatedDocking()
{
    // Gradually reduce speed
    while (motorSpeed > slowSpeed)
    {
        motorSpeed -= 5;

        if (motorSpeed < slowSpeed)
        {
            motorSpeed = slowSpeed;
        }

        // Turn left at the updated speed
        direction = NavigationCommand::LEFT;
        updateMovement();

        delay(200);
    }

    Serial.println("Boat reached docking speed");
}

void restoreNormalDriving()
{
    motorSpeed = NORMAL_SPEED;
    updateMovement();
}