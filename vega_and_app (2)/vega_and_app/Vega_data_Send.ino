#include <Arduino.h>

// UART1 for Bluetooth
HardwareSerial UART_1(1);

// Ultrasonic pins
#define TRIG_PIN 5
#define ECHO_PIN 4

#define TANK_EMPTY_DISTANCE 15   // cm (distance when tank is empty)
#define TANK_FULL_DISTANCE 5     // cm (distance when tank is full)

long duration;
float distance;

int level = 0;
int prev_level = 0;

void setup() {
  Serial.begin(115200);     // USB debug
  UART_1.begin(9600);       // Bluetooth (HC-05)

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Serial.println("Water Level System Started...");
}

void loop() {


  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);


  duration = pulseIn(ECHO_PIN, HIGH, 30000);


  distance = duration * 0.034 / 2;

  if (duration == 0) {
    Serial.println("No Echo!");
    return;
  }

  if (distance > TANK_EMPTY_DISTANCE) distance = TANK_EMPTY_DISTANCE;
  if (distance < TANK_FULL_DISTANCE) distance = TANK_FULL_DISTANCE;

  float percentage = ((TANK_EMPTY_DISTANCE - distance) * 100.0) /
                     (TANK_EMPTY_DISTANCE - TANK_FULL_DISTANCE);

  level = (int)percentage;


  level = constrain(level, 0, 100);

  level = (0.7 * prev_level) + (0.3 * level);
  prev_level = level;


  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.print(" cm | Level: ");
  Serial.print(level);
  Serial.println(" %");

  UART_1.println(level);

  delay(500);
}
