#include <Mouse.h>

/// Analogue Pin Variables
const int analogPin = A0;
const int left = A1;         
const int right = A2;
const int pot = A6;


const float v_ref = 5.0;
const float adc_steps = 1023.0;
const unsigned long sample_interval = 2000;   // microseconds (500 Hz)
unsigned long last_sample_time;

const float click_threshold = 140;
const float left_threshold = 100; // CHANGE
const float right_threshold = 100; //CHANGE

void setup() {
  Serial.begin(115200);
  last_sample_time = micros();
  Mouse.begin();
}


void loop() {
  if (micros() - last_sample_time >= sample_interval) {
    last_sample_time += sample_interval;
    int pot_value = analogRead(pot); // read the killswitch

    if (pot_value >= 510) {
      int pin_click_value = analogRead(analogPin);
      int pin_left_value = analogRead(left);
      int pin_right_value = analogRead(right);
      // voltage conversion: float raw_voltage = (digital_value / adc_steps) * v_ref;     
// printing output on serial plotter
     Serial.print("axis:");
     Serial.print(1000);
     //Serial.println(pin_click_value);
     Serial.print(",bicep:");
     Serial.println(pin_left_value);
      Serial.print(",tricep:");
     Serial.println(pin_right_value);
     Serial.print(1000); 

      if (pin_click_value>=click_threshold) {
       Mouse.click();
        delay(2000);
        }

      

      bool leftOn  = pin_left_value  >= left_threshold;
      bool rightOn = pin_right_value >= right_threshold;

       if (leftOn && (!rightOn || pin_left_value > pin_right_value)) {
         Mouse.move(-5, 0);  
        } 
        else if (rightOn) {
          Mouse.move(5, 0); 
       }
    } 



     
      }
    else {
      Serial.print("The device is turned off (safety switch)");
    }
    
  }
