#include <Servo.h>

// Pin Definitions
const int SERVO_PIN = 13;
const int TRIG_PIN  = 9;
const int ECHO_PIN  = 8;
const int LED_PIN   = 3;

// System Constants
const int DIST_THRESHOLD    = 30;     // 30 cm detection threshold
const unsigned long RUN_TIME      = 30000;  // 30 seconds total program runtime
const unsigned long SWEEP_SPEED   = 20;     // ms per degree (controls servo speed)
const unsigned long BLINK_SPEED   = 150;    // ms per LED toggle
const unsigned long SERIAL_RATE   = 50;     // ms between graph data updates

Servo scannerServo;

// State & Timing Variables
int servoAngle = 0;
int sweepDirection = 1;

bool ledState = LOW;
bool systemFinished = false;

unsigned long programStartTime = 0;
unsigned long lastServoMoveTime = 0;
unsigned long lastLedBlinkTime = 0;
unsigned long lastSerialTime = 0;

void setup() {
  Serial.begin(9600); // Start serial communication for graphing

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);

  scannerServo.attach(SERVO_PIN);
  scannerServo.write(0);
  delay(500);

  programStartTime = millis();
}

void loop() {
  unsigned long currentMillis = millis();

  // 1. Check if the 30-second total runtime has elapsed
  if (currentMillis - programStartTime >= RUN_TIME) {
    if (!systemFinished) {
      scannerServo.write(0);
      digitalWrite(LED_PIN, LOW);
      systemFinished = true;
    }
    return;
  }

  // 2. Measure distance from the ultrasonic sensor
  long distance = getDistance();

  // 3. Send Angle and Distance to Serial for Graphing
  if (currentMillis - lastSerialTime >= SERIAL_RATE) {
    lastSerialTime = currentMillis;
    
    // Cap display distance at 100 cm so the graph scale stays readable
    long plotDistance = (distance > 100) ? 100 : distance;
    
    Serial.print("Angle:");
    Serial.print(servoAngle);
    Serial.print(",");
    Serial.print("Distance_cm:");
    Serial.println(plotDistance);
  }

  // 4. Handle Object Detection Logic
  if (distance > 0 && distance <= DIST_THRESHOLD) {
    // Pause servo and flash the warning LED
    if (currentMillis - lastLedBlinkTime >= BLINK_SPEED) {
      lastLedBlinkTime = currentMillis;
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);
    }
  } 
  else {
    // Object is removed: turn off LED and resume sweeping
    ledState = LOW;
    digitalWrite(LED_PIN, LOW);

    if (currentMillis - lastServoMoveTime >= SWEEP_SPEED) {
      lastServoMoveTime = currentMillis;
      servoAngle += sweepDirection;

      if (servoAngle >= 180) {
        servoAngle = 180;
        sweepDirection = -1;
      } else if (servoAngle <= 0) {
        servoAngle = 0;
        sweepDirection = 1;
      }

      scannerServo.write(servoAngle);
    }
  }
}

long getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 25000);
  
  if (duration == 0) {
    return 999;
  }
  
  return duration * 0.034 / 2;
}