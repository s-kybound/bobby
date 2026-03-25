#include <Servo.h>
Servo servo;

enum State {
  MOVING_TO_WALL,
  THROWING_BALL,
  AFTER_THROWING_BALL,
  GO_HOME,
  COMPLETE
};

// Pinout
int ULTR_TRIG = 9;  // Ultrasonic sensor trigger pin
int ULTR_ECHO = 8;  // Ultrasonic sensor echo pin

int L_FWD = 7;
int R_FWD = 5;
int F_FWD = 3;

int L_BWD = 6;
int R_BWD = 4;
int F_BWD = 2;

int SERVO_OUT = 10;

// Constants
int STOPPING_DISTANCE = 15; // Centimetres
int BAUD_RATE = 9600;
float SPEED_OF_SOUND = 0.0345;

State state = MOVING_TO_WALL;

void stopMotors() {
  digitalWrite(L_FWD, LOW);
  digitalWrite(R_FWD, LOW);
  digitalWrite(F_FWD, LOW);

  digitalWrite(L_BWD, LOW);
  digitalWrite(R_BWD, LOW);
  digitalWrite(F_BWD, LOW);
}

void moveMotors(bool fwd) {
  int frontVoltage = fwd ? HIGH : LOW;
  int backVoltage = fwd ? LOW : HIGH;
  
  digitalWrite(L_FWD, frontVoltage);
  digitalWrite(R_FWD, frontVoltage);
  digitalWrite(F_FWD, frontVoltage);
  
  digitalWrite(L_BWD, backVoltage);
  digitalWrite(R_BWD, backVoltage);
  digitalWrite(F_BWD, backVoltage);
}

float readDistance() {
  digitalWrite(ULTR_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTR_TRIG, LOW);

  int microsecs = pulseIn(ULTR_ECHO, HIGH);
  float cms = microsecs * SPEED_OF_SOUND / 2; 
  return cms;
}

void setup() {
  // Setup outputs
  pinMode(L_FWD, OUTPUT);
  pinMode(R_FWD, OUTPUT);
  pinMode(F_FWD, OUTPUT);

  pinMode(L_BWD, OUTPUT);
  pinMode(R_BWD, OUTPUT);
  pinMode(F_BWD, OUTPUT);

  pinMode(ULTR_TRIG, OUTPUT);

  servo.attach(SERVO_OUT, 1000, 2000);

  // Setup inputs
  pinMode(ULTR_ECHO, INPUT);
  Serial.begin(BAUD_RATE);

  // prepare the robot's motors and servo
  stopMotors();
  digitalWrite(ULTR_TRIG, LOW);
  servo.write(20);
  delay(1000);

  // setup the first state
  state = MOVING_TO_WALL;
}

void loop() {
  switch (state) {
    case MOVING_TO_WALL:
      // charge at the wall
      moveMotors(true);
      if (readDistance() < STOPPING_DISTANCE) {
        stopMotors();
        // wait and rest
        delay(1000);
        state = THROWING_BALL;
      }
      break;

    case THROWING_BALL:
      stopMotors();
      // throw the ball
      servo.write(160);
      delay(1000);
      state = AFTER_THROWING_BALL;
      break;

    case AFTER_THROWING_BALL:
      stopMotors();
      // retract our arm
      servo.write(20);
      delay(1000);
      state = GO_HOME;
      break;

    case GO_HOME:
      // run back to the start line
      moveMotors(false);

      // TODO: we need to estimate the time it takes to get back
      //       to the start line
      delay(5000);
      state = COMPLETE;
      break;

    case COMPLETE:
    default:
      // do nothing and give up
      stopMotors();
      break;
  }

  delay(10);
}
