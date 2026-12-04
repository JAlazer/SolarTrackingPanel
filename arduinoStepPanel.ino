#include <Servo.h>

Servo servo;

const int panelPin = A5;   // solar panel divider
const int servoPin = 3;    // servo signal

// Average 20 readings to reduce noise. Returns 0-1023.
int readPanel() {
  long total = 0;
  for (int i = 0; i < 20; i++) {
    total += analogRead(panelPin);
    delay(2);
  }
  return total / 20;
}

void setup() {
  Serial.begin(9600);
  Serial.println("start");

  servo.attach(servoPin);

  int bestAngle = 90;
  int bestReading = -1;

  // Scan from 20 to 150 degrees in 5-degree steps
  for (int angle = 20; angle <= 150; angle += 5) {
    servo.write(angle);
    delay(300);                  // wait for the servo to stop moving

    int reading = readPanel();
    Serial.print(angle);
    Serial.print(" deg: ");
    Serial.println(reading);

    if (reading > bestReading) {
      bestReading = reading;
      bestAngle = angle;
    }
  }

  // Go to the best angle, then stop driving the servo
  servo.write(bestAngle);
  delay(500);
  servo.detach();                // no more pulses = no jitter

  Serial.print("best angle: ");
  Serial.print(bestAngle);
  Serial.print("  reading: ");
  Serial.println(bestReading);
}

void loop() {
  // Just keep printing the reading so you can watch it
  Serial.println(readPanel());
  delay(500);
}