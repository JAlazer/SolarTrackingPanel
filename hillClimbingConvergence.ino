/* Solar panel tracker: hill climb, converge, hold
 Arduino Nano, SG90 servo on D3, solar panel 10k/10k divider on A5
 SEARCHING: hill climb with a deadband until no direction improves.
 HOLDING:   servo detached (no power to move), panel monitored.
            Re-search if power drops or a timer runs out.
*/

#include <Servo.h>

Servo servo;                          // create servo object to control the panel's servo

const int panelPin = A5;              // solar panel divider midpoint connects to A5
const int servoPin = 3;               // servo signal wire (orange) connects to D3

// --- servo limits and movement ---
const int minAngle = 20;              // west limit (degrees)
const int maxAngle = 150;             // east limit (degrees)
const int stepSize = 3;               // degrees per hill-climbing step (adjust this)
const int settleTime = 200;           // ms to wait after a move before measuring

// --- decision thresholds ---
const int deadband = 3;               // a step must improve the reading by MORE than this
                                      // (ADC counts) to count as better; filters out noise
const float dropFraction = 0.15;      // while holding, re-search if reading falls 15%
                                      // below the best reading at this position
const int minDrop = 5;                // ...and by at least this many counts (ignores noise
                                      // when readings are small)

// --- timing ---
const unsigned long checkInterval = 1000;   // ms between readings while holding
const unsigned long recheckTime = 60000;    // ms before a forced re-search, even with no drop

// --- state ---
enum State { SEARCHING, HOLDING };
State state = SEARCHING;              // start by searching for the peak

int angle = 90;                       // current servo angle, start pointing straight up
int direction = 1;                    // +1 = try east, -1 = try west
int currentReading = 0;               // reading at the current angle
int failCount = 0;                    // directions tried in a row with no improvement
int heldReading = 0;                  // best reading seen while holding
unsigned long holdStart = 0;          // when we started holding (ms)
unsigned long lastCheck = 0;          // when we last read the panel while holding (ms)

// Reads the panel and returns the average ADC value (0-1023).
// With a fixed R_L, higher voltage means higher power.
int readPanel() {
  long total = 0;
  for (int i = 0; i < 20; i++) {      // average 20 readings to reduce noise
    total += analogRead(panelPin);
    delay(2);
  }
  return total / 20;
}

// Moves the servo to an angle, waits for it to settle, and returns the reading there.
int measureAt(int a) {
  servo.write(a);
  delay(settleTime);
  return readPanel();
}

// Switches from HOLDING back to SEARCHING.
void startSearch() {
  servo.write(angle);                 // set the pulse to the current angle first,
  servo.attach(servoPin);             // then re-attach, so the servo doesn't jump
  delay(settleTime);
  currentReading = readPanel();       // fresh reading to compare against
  failCount = 0;
  state = SEARCHING;
  Serial.println("--- searching ---");
}

// Switches from SEARCHING to HOLDING.
void startHold() {
  servo.detach();                     // stop driving the servo: no jitter, less power
  heldReading = currentReading;
  holdStart = millis();
  lastCheck = millis();
  state = HOLDING;
  Serial.print("--- holding at ");
  Serial.print(angle);
  Serial.print(" deg, reading ");
  Serial.print(heldReading);
  Serial.println(" ---");
}

void setup() {
  Serial.begin(9600);
  Serial.println("start");            // if this repeats, the Nano is resetting
  servo.write(angle);
  servo.attach(servoPin);
  delay(500);                         // let the servo reach the starting angle
  currentReading = readPanel();
}

void loop() {
  if (state == SEARCHING) {
    // Try one step in the current direction
    int next = constrain(angle + direction * stepSize, minAngle, maxAngle);

    if (next != angle) {
      int reading = measureAt(next);

      Serial.print("try ");
      Serial.print(next);
      Serial.print(" deg: ");
      Serial.print(reading);

      if (reading > currentReading + deadband) {
        // Clearly better: accept the step and keep going this way
        angle = next;
        currentReading = reading;
        failCount = 0;
        Serial.println("  -> better, keep going");
        return;
      }

      // Not clearly better: go back to where we were
      servo.write(angle);
      delay(settleTime);
      Serial.println("  -> not better, back up");
    }

    // This direction failed (or we hit a limit): try the other way
    direction = -direction;
    failCount++;

    // Both directions failed: we're at the peak
    if (failCount >= 2) {
      startHold();
    }
  }

  else if (state == HOLDING) {
    // Only check the panel once per checkInterval; otherwise do nothing
    if (millis() - lastCheck < checkInterval) return;
    lastCheck = millis();

    int reading = readPanel();
    Serial.print("holding, reading: ");
    Serial.println(reading);

    // Light got stronger here: raise the bar we compare against
    if (reading > heldReading) {
      heldReading = reading;
    }

    // Trigger 1: power dropped clearly below the best reading here
    int drop = heldReading - reading;
    bool powerDropped = (drop > heldReading * dropFraction) && (drop > minDrop);

    // Trigger 2: enough time has passed, so check for a better spot anyway
    bool timeUp = (millis() - holdStart > recheckTime);

    if (powerDropped || timeUp) {
      Serial.println(powerDropped ? "power dropped" : "recheck timer");
      startSearch();
    }
  }
}