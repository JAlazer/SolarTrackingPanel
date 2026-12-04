/* Solar panel hill climber with convergence
 Arduino Nano, SG90 servo on D3, solar panel 10k/10k divider on A5
 Climbs smoothly toward more power. After overshooting the peak on both
 sides, it glides to the best angle and holds still. If the light moves
 and the power drops, it starts climbing again.
*/

#include <Servo.h>

Servo servo;                    // create servo object to control the panel's servo

const int panelPin = A5;        // solar panel divider midpoint connects to A5
const int servoPin = 3;         // servo signal wire (orange) connects to D3

const int minAngle = 20;        // west limit (degrees)
const int maxAngle = 150;       // east limit (degrees)
const int stepSize = 5;         // degrees moved per step (adjust this)
const int glideDelay = 20;      // ms per degree while gliding (bigger = slower, smoother)
const int dropThreshold = 5;    // while holding, resume climbing if the reading falls
                                // this many counts below the held reading (adjust this)

int servoPos = 90;              // where the servo physically is right now
int angle = 90;                 // current target angle, start pointing straight up
int direction = 1;              // +1 = step east, -1 = step west
int lastReading = 0;            // panel reading from the previous step

int reversals = 0;              // times we've turned around since climbing started
int bestAngle = 90;             // angle with the highest reading this climb
int bestReading = 0;            // that highest reading
bool holding = false;           // true = parked at the peak, false = climbing
int heldReading = 0;            // reading at the parked position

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

// Glides the servo from where it is to the target, 1 degree at a time.
void moveSmooth(int target) {
  while (servoPos < target) {      // moving east
    servoPos++;
    servo.write(servoPos);
    delay(glideDelay);
  }
  while (servoPos > target) {      // moving west
    servoPos--;
    servo.write(servoPos);
    delay(glideDelay);
  }
}

// Resets the climb bookkeeping, starting from the current angle and reading.
void startClimb(int reading) {
  reversals = 0;
  bestAngle = angle;
  bestReading = reading;
  lastReading = reading;
}

void setup() {
  Serial.begin(9600);
  Serial.println("start");         // if this repeats, the Nano is resetting
  servo.write(servoPos);           // set the starting angle before attaching
  servo.attach(servoPin);
  delay(500);
  startClimb(readPanel());         // first reading to compare against
}

void loop() {
  // ---------- HOLDING: parked at the peak, just watching the panel ----------
  if (holding) {
    int reading = readPanel();

    // Light got stronger here: raise the bar we compare against
    if (reading > heldReading) {
      heldReading = reading;
    }

    // Power dropped clearly: the light moved, so start climbing again
    if (heldReading - reading > dropThreshold) {
      Serial.println("light moved, climbing");
      servo.write(servoPos);       // set the pulse to where the servo is,
      servo.attach(servoPin);      // then re-attach so it doesn't jump
      holding = false;
      startClimb(reading);
    }

    delay(200);                    // check about 5 times a second
    return;
  }

  // ---------- CLIMBING: same hill climb as before ----------
  int next = constrain(angle + direction * stepSize, minAngle, maxAngle);

  // Hit a limit: turn around (this counts as a reversal)
  if (next == angle) {
    direction = -direction;
    reversals++;
  } else {
    angle = next;
    moveSmooth(angle);             // glide to the new angle

    int reading = readPanel();     // measure at the new angle

    // Remember the best spot seen during this climb
    if (reading > bestReading) {
      bestReading = reading;
      bestAngle = angle;
    }

    // Worse (or equal) than before: we went past the peak, so turn around
    if (reading <= lastReading) {
      direction = -direction;
      reversals++;
    }
    lastReading = reading;

    Serial.print("angle: ");
    Serial.print(angle);
    Serial.print("  reading: ");
    Serial.print(reading);
    Serial.print("  dir: ");
    Serial.println(direction);
  }

  // Overshot the peak on both sides: glide to the best angle and park
  if (reversals >= 2) {
    angle = bestAngle;
    moveSmooth(angle);
    delay(200);                    // let it settle
    heldReading = readPanel();
    servo.detach();                // release the servo: no buzzing while parked
    holding = true;

    Serial.print("peak at ");
    Serial.print(angle);
    Serial.print(" deg, reading ");
    Serial.print(heldReading);
    Serial.println(" -- holding");
  }
}