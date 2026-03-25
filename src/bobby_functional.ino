// A functional rewrite of the original bobby code.
#include <Servo.h>
enum StateTag {
  INIT,
  MOVING_TO_WALL,
  WALL_STOP,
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

// We implement the robot behaviour as a state machine,
// that takes in inputs and produces a new state based on it
struct RobotState {
  StateTag state;
  unsigned long enteredStateAt;
};

struct RobotInput {
  float distanceToWall;
  unsigned long currentTime;
};

// Function prototypes.
// Arduino compiler complains if these are not declared here.
void moveMotors(Direction dir);
float readDistance();

// Functional interfaces for state machine
RobotState transition(RobotState currentState, RobotInput input);
void runContinuousEffect(StateTag state, RobotInput input);
void runEntryEffect(StateTag state);

// Pinout
const int SERVO_OUT             = 10;
const int ULTR_TRIG             = 9;
const int ULTR_ECHO             = 8;

const int FWD_PINS[3]           = {7, 5, 3}; // L, R, F
const int BWD_PINS[3]           = {6, 4, 2}; // L, R, F

// Constants
const float SPEED_OF_SOUND      = 0.0345;
const int STOPPING_DISTANCE     = 15;   // Centimetres
const int HALT_DURATION_MS      = 2000;
// TODO: the values below still need to be calibrated. 
// They are just guesses for now
const int BACKWARD_DURATION_MS  = 20000;  // Milliseconds
const int PREP_ANGLE            = 20;   // Degrees
const int THROWN_ANGLE          = 160;  // Degrees

// Serial communication
const int BAUD_RATE             = 9600;

// Initial robot state
const RobotState INITIAL_STATE  = { StateTag::INIT, 0 };

// Robot state
RobotState state;

// Servo motor
Servo servo;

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
  digitalWrite(ULTR_TRIG, LOW);
  delayMicroseconds(10);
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
  state = INITIAL_STATE;
}

RobotState transition(RobotState currentState, RobotInput input) {
  switch (currentState.state) {
  case StateTag::INIT:
    // a short delay to let us mentally prepare
    return (input.currentTime - currentState.enteredStateAt >= HALT_DURATION_MS)
           ? RobotState{ StateTag::MOVING_TO_WALL, input.currentTime }
           : currentState;

  case StateTag::MOVING_TO_WALL:
    return (input.distanceToWall < STOPPING_DISTANCE)
           ? RobotState{ StateTag::WALL_STOP, input.currentTime }
           : currentState;

  case StateTag::WALL_STOP:
    return (input.currentTime - currentState.enteredStateAt >= HALT_DURATION_MS)
           ? RobotState{ StateTag::THROWING_BALL, input.currentTime }
           : currentState;

  case StateTag::THROWING_BALL:
    return (input.currentTime - currentState.enteredStateAt >= HALT_DURATION_MS)
           ? RobotState{ StateTag::AFTER_THROWING_BALL, input.currentTime }
           : currentState;

  case StateTag::AFTER_THROWING_BALL:
    return (input.currentTime - currentState.enteredStateAt >= HALT_DURATION_MS)
           ? RobotState{ StateTag::GO_HOME, input.currentTime }
           : currentState;

  case StateTag::GO_HOME:
    return (input.currentTime - currentState.enteredStateAt >= BACKWARD_DURATION_MS)
           ? RobotState{ StateTag::COMPLETE, input.currentTime }
           : currentState;

  case StateTag::COMPLETE:
  default:
    return currentState;
  }
}

void runContinuousEffect(StateTag state, RobotInput input) {
  switch (state) {
  case StateTag::MOVING_TO_WALL: {
    float distance = input.distanceToWall;
    Serial.print("Distance to wall: ");
    Serial.print(distance);
    Serial.println(" cm");
    moveMotors(Direction::FORWARD);
    break;
  }

  case StateTag::GO_HOME:
    moveMotors(Direction::BACKWARD);
    break;

  default:
    break;
  }
}

void runEntryEffect(StateTag state) {
  switch (state) {
  case StateTag::MOVING_TO_WALL:
    Serial.println("Moving towards the wall...");
    moveMotors(Direction::FORWARD);
    break;

  case StateTag::WALL_STOP:
    Serial.println("Reached the wall, stopping...");
    moveMotors(Direction::STOP);
    break;

  case StateTag::THROWING_BALL:
    Serial.println("Throwing the ball...");
    servo.write(THROWN_ANGLE);
    break;

  case StateTag::AFTER_THROWING_BALL:
    Serial.println("Ball thrown, preparing to go back...");
    servo.write(PREP_ANGLE);
    break;

  case StateTag::GO_HOME:
    Serial.println("Going back home...");
    moveMotors(Direction::BACKWARD);
    break;

  case StateTag::COMPLETE:
    Serial.println("Task complete!");
    moveMotors(Direction::STOP);
    break;

  default:
    break;
  }
}

void loop() {
  RobotInput input = { readDistance(), millis() };
  
  RobotState newState = transition(state, input);

  if (state.state != newState.state) {
    runEntryEffect(newState.state);
  }
  state = newState;
  runContinuousEffect(newState.state, input);
  delay(10);
}
