// ==========================
// DC MOTOR PID SPEED CONTROL
// ==========================

// Motor pins
const int pwmPin = 10;
const int dir1 = 4;
const int dir2 = 5;

// Encoder pins
const int encoderA = 2;
const int encoderB = 3;

volatile long pulseCount = 0;

const int PPR = 20;  // pulses per revolution

// PID constants
float Kp = 1.2;
float Ki = 0.4;
float Kd = 0.05;

float setSpeed = 150;    // RPM target
float error, prevError = 0;
float integral = 0;
float derivative;
float controlSignal;

unsigned long lastTime = 0;
float dt = 0.05;  // 50 ms

// =======================
// Encoder Interrupt
// =======================
void countEncoder() {
  pulseCount++;
}

// =======================
// SETUP
// =======================
void setup() {
  Serial.begin(9600);

  pinMode(pwmPin, OUTPUT);
  pinMode(dir1, OUTPUT);
  pinMode(dir2, OUTPUT);

  pinMode(encoderA, INPUT_PULLUP);
  pinMode(encoderB, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(encoderA), countEncoder, RISING);

  Serial.println("PID Motor Speed Control Started");
}

// =======================
// MAIN LOOP
// =======================
void loop() {
  unsigned long currentTime = millis();
  if ((currentTime - lastTime) >= (dt * 1000)) {

    // --------------------
    // 1) Calculate RPM
    // --------------------
    long count = pulseCount;
    pulseCount = 0;

    float rpm = (count / (float)PPR) * (60.0 / dt);

    // --------------------
    // 2) PID Controller
    // --------------------
    error = setSpeed - rpm;

    integral += error * dt;
    derivative = (error - prevError) / dt;

    controlSignal = Kp * error + Ki * integral + Kd * derivative;
    prevError = error;

    int pwmValue = constrain(controlSignal, 0, 255);

    // Forward direction
    digitalWrite(dir1, HIGH);
    digitalWrite(dir2, LOW);
    analogWrite(pwmPin, pwmValue);

    // --------------------
    // 3) Serial Plotter Output
    // --------------------
    Serial.print(rpm);
    Serial.print(",");
    Serial.println(setSpeed);

    lastTime = currentTime;
  }
}

