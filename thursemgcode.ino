#include <Mouse.h>

const int clickPin = A0;
const int leftPin  = A1;
const int rightPin = A2;
const int killPin  = 2;    // kill switch

const unsigned long sample_interval = 2000;    // us (500 Hz)
const unsigned long move_interval   = 2;       // ms between 1 px steps 
const unsigned long click_lockout   = 300;     // ms minimum between clicks
const unsigned long print_interval  = 20;      // ms between plotter lines

const int click_on  = 250;
const int click_off = 200;          // must drop below this to click again

const int left_on   = 80;           // tune: turns left on above this
const int left_off  = 30;           // tune: turns left off below this
const int right_on  = 200;          // tune: turns right on above this
const int right_off = 140;          // tune: turns right off below this

const float alpha = 0.1;            

// Fixed plotter axis limits
const int plot_min = 0;
const int plot_max = 1023;

unsigned long last_sample_time, last_move, last_click, last_print;
bool clickArmed = true;
bool leftActive = false;
bool rightActive = false;
float leftSmooth = 0;
float rightSmooth = 0;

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
    last_sample_time = micros();  // stops a burst of catch-up samples on resume
  }

  if (micros() - last_sample_time < sample_interval) return;
  last_sample_time += sample_interval;
  unsigned long now = millis();

  int clickValue = analogRead(clickPin);
  int leftValue  = analogRead(leftPin);
  int rightValue = analogRead(rightPin);

  // Smooth the signals to remove jitter
  leftSmooth  += alpha * (leftValue  - leftSmooth);
  rightSmooth += alpha * (rightValue - rightSmooth);

  // Hysteresis: separate on and off levels so noise can't flicker the state
  if (!leftActive && leftSmooth >= left_on)   leftActive = true;
  if (leftActive  && leftSmooth <  left_off)  leftActive = false;
  if (!rightActive && rightSmooth >= right_on)  rightActive = true;
  if (rightActive  && rightSmooth <  right_off) rightActive = false;
   
  if (now - last_print >= print_interval) {
    last_print = now;
    Serial.print("min:");     Serial.print(plot_min);
    Serial.print(",max:");    Serial.print(plot_max);
    Serial.print(",click:");  Serial.print(clickValue);
    Serial.print(",left:");   Serial.print(leftSmooth);
    Serial.print(",right:");  Serial.println(rightSmooth);
  
  }

  // Click once per contraction, without blocking
  if (clickArmed && clickValue >= click_on && now - last_click >= click_lockout && (leftActive = false) && (rightActive = false) ) {
    Mouse.click();
    last_click = now;
    clickArmed = false;
  } else if (clickValue < click_off) {
    clickArmed = true;
  }

  // Smooth movement: 1 px at a time, only while a side is active
  if (now - last_move >= move_interval) {
    last_move = now;

    if (leftActive) {
      Mouse.move(-3, 0);
    } else if (rightActive) {
      Mouse.move(5, 0);
    }
    // neither active: mouse stays still
  }
}