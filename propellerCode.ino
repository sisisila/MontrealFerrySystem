// Motor 1 (Right motor)
const int IN1 = 17;
const int IN2 = 23;

// Motor 2 (Left motor)
const int IN3 = 13;
const int IN4 = 14;

// Speed settings
int motorSpeed = 150;
const int speedStep = 25;

// Current direction
char direction = 'S';

// Safety timeout for testing
unsigned long lastCommand = 0;
const unsigned long timeout = 10000;

void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  stopMotors();

  Serial.println("Motor controller ready");
}

void moveForward() {
  analogWrite(IN2, 0);
  analogWrite(IN4, 0);

  analogWrite(IN1, motorSpeed);
  analogWrite(IN3, motorSpeed);
}

void moveBackward() {
  analogWrite(IN1, 0);
  analogWrite(IN3, 0);

  analogWrite(IN2, motorSpeed);
  analogWrite(IN4, motorSpeed);
}

void turnLeft() {
  // Right motor forward
  // Left motor backward

  analogWrite(IN2, 0);
  analogWrite(IN3, 0);

  analogWrite(IN1, motorSpeed);
  analogWrite(IN4, motorSpeed);
}

void turnRight() {
  // Right motor backward
  // Left motor forward

  analogWrite(IN1, 0);
  analogWrite(IN4, 0);

  analogWrite(IN2, motorSpeed);
  analogWrite(IN3, motorSpeed);
}

void stopMotors() {
  analogWrite(IN1, 0);
  analogWrite(IN2, 0);
  analogWrite(IN3, 0);
  analogWrite(IN4, 0);
}

void increaseSpeed() {
  motorSpeed = min(motorSpeed + speedStep, 255);
}

void decreaseSpeed() {
  motorSpeed = max(motorSpeed - speedStep, 0);
}

void updateMovement() {
  switch (direction) {
    case 'F':
      moveForward();
      break;

    case 'B':
      moveBackward();
      break;

    case 'L':
      turnLeft();
      break;

    case 'R':
      turnRight();
      break;

    case 'S':
      stopMotors();
      break;
  }
}

void loop() {
  if (Serial.available() > 0) {
    char command = Serial.read();

    switch (command) {
      case 'F':
      case 'B':
      case 'L':
      case 'R':
      case 'S':
        if (direction != command) {
          stopMotors();
        }
        direction = command;
        break;

      case '+':
        increaseSpeed();
        break;

      case '-':
        decreaseSpeed();
        break;

      default:
        return;
    }

    lastCommand = millis();
    updateMovement();

    Serial.print("Direction: ");
    Serial.println(direction);

    Serial.print("Speed: ");
    Serial.println(motorSpeed);
  }

  if (direction != 'S' &&
      millis() - lastCommand >= timeout) {
    direction = 'S';
    stopMotors();
    Serial.println("Safety stop");
  }
}