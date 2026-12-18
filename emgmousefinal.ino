#include <Mouse.h>

const int clickPin = A0;
const int leftPin  = A1;
const int rightPin = A2;
const int upPin    = A3;
const int downPin  = A4;
const int killPin  = 2;    // kill switch: wired to GND = run, unplugged = stop

const unsigned long sample_interval = 2000;    // us (500 Hz)
const unsigned long move_interval   = 2;       // ms between steps
const unsigned long click_lockout   = 300;     // ms minimum between clicks
const unsigned long click_move_lockout = 250;  // ms after a click with no movement
const unsigned long print_interval  = 20;      // ms between plotter lines

const int click_on  = 300;
const int click_off = 200;          // must drop below this to click again

const int left_on   = 80;           // tune: turns left on above this
const int left_off  = 40;           // tune: turns left off below this
const int right_on  = 180;          // tune: turns right on above this
const int right_off = 140;          // tune: turns right off below this

const int up_on     = 180;           // tune: turns up on above this
const int up_off    = 130;           // tune: turns up off below this
const int down_on   = 100;          // tune: turns down on above this
const int down_off  = 80;          // tune: turns down off below this

const float alpha = 0.1;            // smoothing: smaller = smoother but slower to react

// Fixed plotter axis limits
const int plot_min = 0;
const int plot_max = 800;

unsigned long last_sample_time, last_move, last_click, last_print;
bool clickArmed = true;
bool leftActive = false;
bool rightActive = false;
bool upActive = false;
bool downActive = false;
float leftSmooth = 0;
float rightSmooth = 0;
float upSmooth = 0;
float downSmooth = 0;

void setup() {
  Serial.begin(115200);
  pinMode(killPin, INPUT_PULLUP);
  Mouse.begin();
  last_sample_time = micros();
}

void loop() {
  // Kill switch: if pin 2 is not connected to GND, do nothing
  while (digitalRead(killPin) == HIGH) {
    if (millis() - last_print >= 1000) {
      last_print = millis();
      Serial.println("Device off (kill switch)");
    }
    leftActive = false;
    rightActive = false;
    upActive = false;
    downActive = false;
    last_sample_time = micros();  // stops a burst of catch-up samples on resume
  }

  if (micros() - last_sample_time < sample_interval) return;
  last_sample_time += sample_interval;
  unsigned long now = millis();

  int clickValue = analogRead(clickPin);
  int leftValue  = analogRead(leftPin);
  int rightValue = analogRead(rightPin);
  int upValue    = analogRead(upPin);
  int downValue  = analogRead(downPin);

  // Smooth the signals to remove jitter
  leftSmooth  += alpha * (leftValue  - leftSmooth);
  rightSmooth += alpha * (rightValue - rightSmooth);
  upSmooth    += alpha * (upValue    - upSmooth);
  downSmooth  += alpha * (downValue  - downSmooth);

  // Hysteresis: separate on and off levels so noise can't flicker the state
  if (!leftActive && leftSmooth >= left_on)   leftActive = true;
  if (leftActive  && leftSmooth <  left_off)  leftActive = false;
  if (!rightActive && rightSmooth >= right_on)  rightActive = true;
  if (rightActive  && rightSmooth <  right_off) rightActive = false;
  if (!upActive && upSmooth >= up_on)   upActive = true;
  if (upActive  && upSmooth <  up_off)  upActive = false;
  if (!downActive && downSmooth >= down_on)  downActive = true;
  if (downActive  && downSmooth <  down_off) downActive = false;

  if (now - last_print >= print_interval) {
    last_print = now;
    Serial.print("min:");     Serial.print(plot_min);
    Serial.print(",max:");    Serial.print(plot_max);
    Serial.print(",click:");  Serial.print(clickValue);
    Serial.print(",left:");   Serial.print(leftSmooth);
    Serial.print(",right:");  Serial.print(rightSmooth);
    Serial.print(",up:");     Serial.print(upSmooth);
    Serial.print(",down:");   Serial.println(downSmooth);
  }

  // Click once per contraction, only when nothing is moving
  if (clickArmed && clickValue >= click_on && now - last_click >= click_lockout
      && !leftActive && !rightActive && !upActive && !downActive) {
    Mouse.click();
    last_click = now;
    clickArmed = false;
  } else if (clickValue < click_off) {
    clickArmed = true;
  }

  // Click-to-move lockout: for a short time after a click, ignore all movement
  // so crosstalk from the click contraction can't move the cursor
  if (now - last_click < click_move_lockout) {
    leftActive = false;
    rightActive = false;
    upActive = false;
    downActive = false;
  }

  // Movement: only while a side is active
  if (now - last_move >= move_interval) {
    last_move = now;

    int dx = 0;
    int dy = 0;

    if (leftActive) {
      dx = -3;
    } else if (rightActive) {
      dx = 5;
    }

    if (upActive) {
      dy = -3;
    } else if (downActive) {
      dy = 5;
    }

    if (dx != 0 || dy != 0) {
      Mouse.move(dx, dy);
    }
    // nothing active: mouse stays still
  }
}