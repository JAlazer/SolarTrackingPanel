/* Solar panel hill climber (continuous)
 Arduino Nano, SG90 servo on D3, solar panel 10k/10k divider on A5
 Every loop: take one step, measure, reverse direction if it got worse.
*/

#include <Servo.h>

Servo servo;                    // create servo object to control the panel's servo

const int panelPin = A5;        // solar panel divider midpoint connects to A5
const int servoPin = 3;         // servo signal wire (orange) connects to D3

const int minAngle = 20;        // west limit (degrees)
const int maxAngle = 150;       // east limit (degrees)
const int stepSize = 3;         // degrees moved per step (adjust this)
const int settleTime = 200;     // ms to wait after moving before measuring

int angle = 90;                 // current servo angle, start pointing straight up
int direction = 1;              // +1 = step east, -1 = step west
int lastReading = 0;            // panel reading from the previous step

// Reads the panel and returns the average ADC value (0-1023).
// With a fixed R_L, higher voltage means higher power.
int readPanel() {
  long total = 0;
  for (int i = 0; i < 20; i++) {   // average 20 readings to reduce noise
    total += analogRead(panelPin);
    delay(2);
  }
  return total / 20;
}

void setup() {
  Serial.begin(9600);
  Serial.println("start");         // if this repeats, the Nano is resetting
  servo.attach(servoPin);
  servo.write(angle);              // move to the starting angle
  delay(500);
  lastReading = readPanel();       // first reading to compare against
}

void loop() {
  // Take one step in the current direction, staying inside the limits
  int next = constrain(angle + direction * stepSize, minAngle, maxAngle);

  // Hit a limit: turn around and try the other way next loop
  if (next == angle) {
    direction = -direction;
    return;
  }

  angle = next;
  servo.write(angle);              // move the panel
  delay(settleTime);               // wait for it to stop moving

  int reading = readPanel();       // measure at the new angle

  // Worse (or equal) than before: we went past the peak, so turn around
  if (reading <= lastReading) {
    direction = -direction;
  }
  lastReading = reading;

  Serial.print("angle: ");
  Serial.print(angle);
  Serial.print("  reading: ");
  Serial.print(reading);
  Serial.print("  dir: ");
  Serial.println(direction);
}