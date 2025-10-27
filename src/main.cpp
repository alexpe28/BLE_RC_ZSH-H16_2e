#include <Arduino.h>
#include "Riwbox.h"

Riwbox joystick;

void setup() {
  Serial.begin(115200);
  Serial.println("Starting Riwbox Joystick example...");

  joystick.begin();

  if (joystick.connect()) {
    Serial.println("Ready! Move the joystick or press buttons.");
    Serial.println("Output: Signed X/Y (center=0, positive=right/up, negative=left/down).");
  } else {
    Serial.println("Connection failed. Restart and try again.");
  }
}

void loop() {
  delay(10); // Notifications handled in callback
}