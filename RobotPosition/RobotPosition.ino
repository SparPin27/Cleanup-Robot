#include <math.h>

const int LEFT_ENC_PIN = 2;
const int RIGHT_ENC_PIN = 3;

const float WHEEL_DIAMETER_CM = 6.5;
const float WHEEL_BASE_CM = 15.0; // Distance between left and right wheels
const long PULSES_PER_REV = 20;
const float CM_PER_PULSE = (PI * WHEEL_DIAMETER_CM) / PULSES_PER_REV;

volatile long leftPulses = 0;
volatile long rightPulses = 0;

long prevLeftPulses = 0;
long prevRightPulses = 0;

float x = 0.0;
float y = 0.0;
float theta = 0.0; // Radians (0 = facing +X)

void countLeftPulse() { leftPulses++; }
void countRightPulse() { rightPulses++; }

void setup() {
  Serial.begin(115200);
  pinMode(LEFT_ENC_PIN, INPUT_PULLUP);
  pinMode(RIGHT_ENC_PIN, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(LEFT_ENC_PIN), countLeftPulse, RISING);
  attachInterrupt(digitalPinToInterrupt(RIGHT_ENC_PIN), countRightPulse, RISING);
}

void loop() {
  long currL, currR;
  noInterrupts();
  currL = leftPulses;
  currR = rightPulses;
  interrupts();

  float dL = (currL - prevLeftPulses) * CM_PER_PULSE;
  float dR = (currR - prevRightPulses) * CM_PER_PULSE;
  prevLeftPulses = currL;
  prevRightPulses = currR;

  float dCenter = (dL + dR) / 2.0;
  float dTheta = (dR - dL) / WHEEL_BASE_CM;

  x += dCenter * cos(theta + dTheta / 2.0);
  y += dCenter * sin(theta + dTheta / 2.0);
  theta += dTheta;

  // Send x,y coordinates for live plotting
  Serial.print(x, 2);
  Serial.print(",");
  Serial.println(y, 2);

  delay(50); // 20 Hz update rate
}