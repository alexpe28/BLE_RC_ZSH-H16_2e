#include <Arduino.h>
#include "Riwbox.h"

Riwbox joystick;

void setup() {
  Serial.begin(115200);
  Serial.println("Starting Riwbox Joystick example...");

  joystick.begin();

  if (joystick.connect()) {
    Serial.println("Ready! Move the joystick or press buttons.");
    Serial.println("Output: Signed X (center=0, positive=right), Y (signed, center=0, -128..128).");
  } else {
    Serial.println("Connection failed. Restart and try again.");
  }
}

void loop() {
  delay(100);
}