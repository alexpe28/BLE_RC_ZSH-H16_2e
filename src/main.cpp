#include <Arduino.h>
#include <ZSHH16Joystick.h>

ZSHH16Joystick joystick;

void setup() {
  Serial.begin(115200);
  Serial.println("Starting ZSH-H16_2e Joystick Test...");

  if (!joystick.begin()) {
    Serial.println("Failed to initialize BLE!");
    while (1);
  }

  if (!joystick.connect()) {
    Serial.println("Failed to connect to ZSH-H16_2e!");
    while (1);
  }

  Serial.println("Connected to ZSH-H16_2e!");
}

void loop() {
  if (joystick.isConnected()) {
    ZSHH16Joystick::JoystickData d = joystick.getData();
    if (d.isValid) {
      Serial.printf("Buttons: %02X, X: %02X, Y: %02X\n", d.buttons, d.x, d.y);
    }
  }
  delay(100);
}