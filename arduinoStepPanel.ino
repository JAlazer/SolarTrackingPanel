/* Solar panel tracker (scan-and-hold)
 Arduino Nano, SG90 servo on D3, solar panel 10k/10k divider on A5
 The panel itself is the light sensor: sweep, find the brightest angle, point there.
*/

#include <Servo.h>

Servo servo;                    // create servo object to control the panel's servo

int panelPin = A5;              // solar panel divider midpoint connects to analog pin A5
int servoPin = 3;               // servo signal wire (orange) connects to digital pin D3

int minAngle = 20;              // west limit of the sweep (degrees)
int maxAngle = 150;             // east limit of the sweep (degrees)
int stepSize = 2;               // degrees moved between each measurement

float darkThreshold = 0.20;     // below this panel voltage (V) we treat it as night
float loadResistance = 220.0;   // R_L across the panel (ohms), used for power

int servoposition = 90;         // current servo angle, starts at 90 (pointing straight up)

unsigned long holdTime = 5000;  // ms to stay at the best angle before scanning again

// Reads the panel voltage in volts.
// Averages 10 readings to smooth out noise, then undoes the /2 divider.
float readPanelVoltage() {
  long total = 0;
  for (int i = 0; i < 10; i++) {
    total += analogRead(panelPin);   // 0-1023 reading at A5
    delay(2);
  }
  float adc = total / 10.0;          // average reading
  return adc * 5.0 / 1023.0 * 2.0;   // convert to volts, x2 for the 10k/10k divider
}

void setup() {
  Serial.begin(9600);                // open serial so you can watch readings
  servo.attach(servoPin);            // attaches the servo on D3 to the servo object
  servo.write(servoposition);        // move the panel to the starting position
  delay(500);                        // give the servo time to get there
}

void loop() {
  float bestVoltage = 0;             // highest panel voltage found during this sweep
  int bestAngle = servoposition;     // angle where that voltage happened

  // Sweep from west limit to east limit, measuring the panel at each step
  for (servoposition = minAngle; servoposition <= maxAngle; servoposition += stepSize) {
    servo.write(servoposition);      // tell servo to go to this angle
    delay(40);                       // wait for the servo to settle before measuring

    float v = readPanelVoltage();    // measure the panel at this angle
    if (v > bestVoltage) {           // brighter than anything seen so far?
      bestVoltage = v;               // remember the voltage
      bestAngle = servoposition;     // and the angle it happened at
    }
  }

  // Night / darkness check: if even the best angle is dark,
  // park the panel facing east so it's ready for sunrise
  if (bestVoltage < darkThreshold) {
    bestAngle = maxAngle;
  }

  servoposition = bestAngle;         // move to the brightest angle
  servo.write(servoposition);
  delay(300);                        // let it settle before the live reading

  // Report what the panel is producing at its chosen angle
  float v = readPanelVoltage();
  float powerMW = v * v / loadResistance * 1000.0;   // P = V^2 / R_L, in milliwatts

  Serial.print("angle: ");
  Serial.print(servoposition);
  Serial.print("  V_PV: ");
  Serial.print(v, 2);
  Serial.print(" V  P: ");
  Serial.print(powerMW, 1);
  Serial.println(" mW");

  delay(holdTime);                   // hold this position before the next sweep
}