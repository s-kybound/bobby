#include <Servo.h>
enum State {
  INIT,
  MOVING_TO_WALL,
  THROWING_BALL,
  AFTER_THROWING_BALL,
  GO_HOME,
  COMPLETE
};

enum Direction {
  FORWARD,
  BACKWARD,
  STOP
};

// Function prototypes.
// Arduino compiler complains if these are not declared here.
void moveMotors(Direction dir);
float readDistance();

// Pinout
const int SERVO_OUT         = 10;
const int ULTR_TRIG         = 9;
const int ULTR_ECHO         = 8;

const int FWD_PINS[3]       = {7, 5, 3}; // L, R, F
const int BWD_PINS[3]       = {6, 4, 2}; // L, R, F

// Servo motor
Servo servo;

// Constants
const float SPEED_OF_SOUND  = 0.0345;
const int STOPPING_DISTANCE = 15;   // Centimetres
const int HALT_DURATION     = 5;    // Seconds
// TODO: the values below still need to be calibrated. 
// They are just guesses for now
const int BACKWARD_DURATION = 20;   // Seconds
const int PREP_ANGLE        = 20;   // Degrees
const int THROWN_ANGLE      = 160;  // Degrees

// Serial communication
const int BAUD_RATE         = 9600;

// Robot state
State state;

void moveMotors(Direction dir) {
  int frontVoltage = dir == Direction::FORWARD
                     ? HIGH 
                     : LOW; 
  int backVoltage  = dir == Direction::BACKWARD 
                     ? HIGH 
                     : LOW;
  
  for (int i = 0; i < 3; i++) {
    digitalWrite(FWD_PINS[i], frontVoltage);
    digitalWrite(BWD_PINS[i], backVoltage);
  }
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
  for (int i = 0; i < 3; i++) {
    pinMode(FWD_PINS[i], OUTPUT);
    pinMode(BWD_PINS[i], OUTPUT);
  }

  pinMode(ULTR_TRIG, OUTPUT);

  servo.attach(SERVO_OUT, 1000, 2000);

  // Setup inputs
  pinMode(ULTR_ECHO, INPUT);
  Serial.begin(BAUD_RATE);

  // Prepare the robot's motors and servo
  moveMotors(Direction::STOP);
  digitalWrite(ULTR_TRIG, LOW);
  servo.write(PREP_ANGLE);
  delay(HALT_DURATION * 1000);

  // Setup the first state
  state = State::INIT;
}

void loop() {
  switch (state) {
  case State::INIT:
    Serial.println("Starting the robot...");
    state = State::MOVING_TO_WALL;
    Serial.println("Moving towards the wall...");
    break;

  case State::MOVING_TO_WALL: {
    moveMotors(Direction::FORWARD);
    float distance = readDistance();
    Serial.print("Distance to wall: ");
    Serial.print(distance);
    Serial.println(" cm");
    if (distance < STOPPING_DISTANCE) {
      Serial.println("Reached the wall, stopping...");
      moveMotors(Direction::STOP);
      
      delay(HALT_DURATION * 1000);
      
      state = State::THROWING_BALL;
    }
    break;
  }

  case State::THROWING_BALL:
    Serial.println("Throwing the ball...");
    servo.write(THROWN_ANGLE);
    
    delay(HALT_DURATION * 1000);
    
    state = State::AFTER_THROWING_BALL;
    break;

  case State::AFTER_THROWING_BALL:
    Serial.println("Ball thrown, preparing to go back...");
    servo.write(PREP_ANGLE);
    
    delay(HALT_DURATION * 1000);
    
    state = State::GO_HOME;
    break;

  case State::GO_HOME:
    Serial.println("Going back home...");
    moveMotors(Direction::BACKWARD);
    
    delay(BACKWARD_DURATION * 1000);
    
    Serial.println("Task complete!");
    state = State::COMPLETE;
    break;

  case State::COMPLETE:
  default:
    moveMotors(Direction::STOP);
    break;
  }

  delay(10);
}
