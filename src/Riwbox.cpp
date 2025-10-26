#include "Riwbox.h"

Riwbox::Riwbox() {
  pClient = nullptr;
  pBLEScan = nullptr;
  connected = false;
}

void Riwbox::begin() {
  BLEDevice::init("ESP32_Riwbox");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);
}

bool Riwbox::connect() {
  if (connected) return true;

  Serial.println("Scanning for ZSH-H16_2e...");
  BLEScanResults foundDevices = pBLEScan->start(10, false);
  int totalDevices = foundDevices.getCount();

  for (int i = 0; i < totalDevices; i++) {
    BLEAdvertisedDevice device = foundDevices.getDevice(i);
    std::string name = device.getName();
    if (name == "ZSH-H16_2e") {
      Serial.println("ZSH-H16_2e found! Connecting...");
      pClient = BLEDevice::createClient();
      if (pClient->connect(&device)) {
        Serial.println("Connected!");
        connected = true;

        // Get all services and subscribe to notify characteristics
        std::map<std::string, BLERemoteService*>* services = pClient->getServices();
        for (auto& servicePair : *services) {
          BLERemoteService* pService = servicePair.second;
          std::map<std::string, BLERemoteCharacteristic*>* chars = pService->getCharacteristics();
          for (auto& charPair : *chars) {
            BLERemoteCharacteristic* pChar = charPair.second;
            if (pChar->canNotify()) {
              pChar->registerForNotify(notifyCallback);
            }
          }
        }

        pBLEScan->clearResults();
        return true;
      } else {
        Serial.println("Connection failed!");
      }
    }
  }

  pBLEScan->clearResults();
  Serial.println("ZSH-H16_2e not found.");
  return false;
}

void Riwbox::disconnect() {
  if (pClient && connected) {
    pClient->disconnect();
    connected = false;
    Serial.println("Disconnected.");
  }
}

void Riwbox::notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify) {
  if (length != 16 || pData[0] != 0xA5 || pData[1] != 0x10 || pData[2] != 0x08) {
    Serial.println("Invalid data packet.");
    return;
  }

  // Verify checksum (sum of bytes 0-14 should equal byte 15)
  uint8_t sum = 0;
  for (int i = 0; i < 15; i++) {
    sum += pData[i];
  }
  if (sum != pData[15]) {
    Serial.println("Checksum mismatch.");
    return;
  }

  uint8_t eventType = pData[3];
  uint8_t val1 = pData[4];  // Assumed X raw (0-255)
  uint8_t val2 = pData[5];  // Assumed Y raw (0-255)
  uint8_t val3 = pData[6];  // Unused for now (possible Z or other)

  if (eventType == 0x13 || eventType == 0x12) {
    bool isPress = (eventType == 0x13);
    std::string action = isPress ? "pressed" : "released";

    if (val1 == 0xC2 && val2 == 0x90 && val3 == 0x08) {
      Serial.printf("Front button %s\n", action.c_str());
    } else if (val1 == 0xAA && val2 == 0xF0 && val3 == 0x26) {
      Serial.printf("Stick button %s\n", action.c_str());
    } else {
      Serial.printf("Unknown button %s (values: %02X %02X %02X)\n", action.c_str(), val1, val2, val3);
    }
  } else if (eventType == 0x53) {
    // Stick movement - output raw X/Y (0-255), user can map/calibrate as needed
    // For signed: int x = (int)val1 - 128; int y = (int)val2 - 128;
    Serial.printf("Stick position: X=%u, Y=%u (raw)\n", val1, val2);
  } else if (eventType == 0x52) {
    Serial.println("Stick returned to center");
  } else {
    Serial.printf("Unknown event type: %02X\n", eventType);
  }
}