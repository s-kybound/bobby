#include <Servo.h>
Servo servo;

/* Inputs */
int ECHO_PIN = 12;  /* Ultrasonic sensor echo pin */

/* Outputs */
int SERVO_PIN = 9;
int MOTOR_PIN1 = 6;
int MOTOR_PIN2 = 5;
int TRIG_PIN = 13;  /* Ultrasonic sensor trigger pin */

/* Constants */
int STOPPING_DISTANCE = 1; /* Centimetres */
int BAUD_RATE = 9600;
float SPEED_OF_SOUND = 0.0345;

void setup() {
  /* Setup outputs */
  pinMode(MOTOR_PIN1, OUTPUT);
  pinMode(MOTOR_PIN2, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  servo.attach(SERVO_PIN, 1000, 2000);

  /* Setup inputs */
  pinMode(ECHO_PIN, INPUT);
  Serial.begin(BAUD_RATE);
}

void loop() {
  for (int i = 0;i <= 180; i++) {
    servo.write(i);
    delay(5);
  }

  for (int i = 180;i >= 0; i--) {
    servo.write(i);
    delay(5);
  }

  /* Send a pulse to the ultrasonic sensor */
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  /* Figure out how long the pulse was */
  int microsecs = pulseIn(ECHO_PIN, HIGH);
  float cms = microsecs * SPEED_OF_SOUND / 2; 
  Serial.println(cms);

  if (cms < STOPPING_DISTANCE) {
    digitalWrite(MOTOR_PIN1, LOW);
    digitalWrite(MOTOR_PIN2, LOW);
  } else {
    digitalWrite(MOTOR_PIN1, HIGH);
    digitalWrite(MOTOR_PIN2, HIGH);
  }
  
  delay(10);
}
