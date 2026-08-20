// Line Following and Obstacle Avoiding Robot
// Components: 2 IR sensors, 1 Ultrasonic sensor, 1 Servo motor, L298N motor driver

#include <Servo.h>

// Motor pins for L298N
const int enA = 1;     // Enable pin for Motor A (PWM)
const int in1 = 2;     // Motor A direction 1
const int in2 = 3;     // Motor A direction 2
const int in3 = 4;     // Motor B direction 1
const int in4 = 5;     // Motor B direction 2
const int enB = 6;     // Enable pin for Motor B (PWM)

// IR sensor pins for line following
const int leftIR = 12;  // Left IR sensor
const int rightIR = 11; // Right IR sensor

// Ultrasonic sensor pins
const int trigPin = 9;
const int echoPin = 8;

// Servo motor
Servo myServo;
const int servoPin = 10;

// Variables
int leftIRValue = 0;
int rightIRValue = 0;
long duration;
int distance;
int obstacleDistance = 15; // Distance threshold for obstacle (in cm)
int servoPosition = 90;    // Center position

// Motor speeds
int motorSpeed = 150;      // Base speed (0-255)
int turnSpeed = 200;       // Turning speed

void setup() {
  // Initialize motor pins
  pinMode(enA, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  
  // Initialize IR sensor pins
  pinMode(leftIR, INPUT);
  pinMode(rightIR, INPUT);
  
  // Initialize ultrasonic sensor pins
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  
  // Initialize servo
  myServo.attach(servoPin);
  myServo.write(servoPosition); // Center the servo
  
  // Set initial motor state to STOP
  stopMotors();
  
  // Start serial communication for debugging
  Serial.begin(9600);
  Serial.println("Robot Started!");
  
  delay(2000); // Initial delay
}

void loop() {
  // Read IR sensors
  leftIRValue = digitalRead(leftIR);
  rightIRValue = digitalRead(rightIR);
  
  // Check for obstacles
  distance = getDistance();
  
  Serial.print("Left IR: ");
  Serial.print(leftIRValue);
  Serial.print(" | Right IR: ");
  Serial.print(rightIRValue);
  Serial.print(" | Distance: ");
  Serial.println(distance);
  
  // If obstacle detected within threshold distance
  if (distance <= obstacleDistance && distance > 0) {
    avoidObstacle();
  } else {
    // Normal line following mode
    followLine();
  }
  
  delay(50); // Small delay for stability
}

int getDistance() {
  // Clear the trigPin
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  
  // Set trigPin HIGH for 10 microseconds
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  // Read echoPin, returns the sound wave travel time in microseconds
  duration = pulseIn(echoPin, HIGH);
  
  // Calculate distance (in cm)
  distance = duration * 0.034 / 2;
  
  return distance;
}

void followLine() {
  // Line following logic
  if (leftIRValue == LOW && rightIRValue == LOW) {
    // Both sensors on white - move forward
    moveForward();
    Serial.println("Moving FORWARD");
  }
  else if (leftIRValue == HIGH && rightIRValue == LOW) {
    // Left sensor on black line - turn left
    turnLeft();
    Serial.println("Turning LEFT");
  }
  else if (leftIRValue == LOW && rightIRValue == HIGH) {
    // Right sensor on black line - turn right
    turnRight();
    Serial.println("Turning RIGHT");
  }
  else if (leftIRValue == HIGH && rightIRValue == HIGH) {
    // Both sensors on black line - stop or special case
    stopMotors();
    Serial.println("STOP - Both on line");
    delay(500);
    moveForward(); // Continue forward after brief stop
  }
}

void avoidObstacle() {
  Serial.println("OBSTACLE DETECTED! Avoiding...");
  
  // Stop motors initially
  stopMotors();
  delay(500);
  
  // Look left and right to find clear path
  int leftDistance = lookLeft();
  int rightDistance = lookRight();
  
  // Return servo to center
  myServo.write(90);
  delay(500);
  
  // Decide which way to turn based on distances
  if (leftDistance > rightDistance && leftDistance > obstacleDistance) {
    // More space on left - turn left
    Serial.println("Turning LEFT to avoid obstacle");
    moveBackward();
    delay(300);
    turnLeft();
    delay(600);
  } else if (rightDistance > obstacleDistance) {
    // More space on right - turn right
    Serial.println("Turning RIGHT to avoid obstacle");
    moveBackward();
    delay(300);
    turnRight();
    delay(600);
  } else {
    // No clear path - turn around
    Serial.println("No clear path - TURNING AROUND");
    moveBackward();
    delay(500);
    turnRight();
    delay(1200);
  }
  
  // Move forward after turning
  moveForward();
  delay(800);
}

int lookLeft() {
  myServo.write(180); // Look left
  delay(500);
  int dist = getDistance();
  delay(100);
  return dist;
}

int lookRight() {
  myServo.write(0); // Look right
  delay(500);
  int dist = getDistance();
  delay(100);
  return dist;
}

// Motor control functions
void moveForward() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  analogWrite(enA, motorSpeed);
  analogWrite(enB, motorSpeed);
}

void moveBackward() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
  analogWrite(enA, motorSpeed);
  analogWrite(enB, motorSpeed);
}

void turnLeft() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
  analogWrite(enA, turnSpeed);
  analogWrite(enB, turnSpeed);
}

void turnRight() {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
  analogWrite(enA, turnSpeed);
  analogWrite(enB, turnSpeed);
}

void stopMotors() {
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
  analogWrite(enA, 0);
  analogWrite(enB, 0);
}