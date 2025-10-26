#include <Arduino.h>
#include "Riwbox.h"

Riwbox joystick;

void setup() {
  Serial.begin(115200);
  Serial.println("Starting Riwbox Joystick example...");

  joystick.begin();

  if (joystick.connect()) {
    Serial.println("Ready! Move the joystick or press buttons.");
  } else {
    Serial.println("Connection failed. Restart and try again.");
  }
}

void loop() {
  // Notifications are handled asynchronously in the callback.
  // No need to poll; just delay to avoid busy loop.
  delay(100);
}