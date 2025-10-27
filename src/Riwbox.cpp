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

  // Verify checksum (sum of bytes 0-14 % 256)
  uint8_t sum = 0;
  for (int i = 0; i < 15; i++) {
    sum += pData[i];
  }
  if ((sum % 256) != pData[15]) {
    Serial.println("Checksum mismatch.");
    return;
  }

  uint8_t eventType = pData[3];

  if (eventType == 0x13 || eventType == 0x12) {
    bool isPress = (eventType == 0x13);
    std::string action = isPress ? "pressed" : "released";

    uint8_t b1 = pData[4];
    uint8_t b2 = pData[5];
    uint8_t b3 = pData[6];

    if (b1 == 0xC2 && b2 == 0x90 && b3 == 0x08) {
      Serial.printf("Front button %s\n", action.c_str());
    } else if (b1 == 0xAA && b2 == 0xF0 && b3 == 0x26) {
      Serial.printf("Stick button %s\n", action.c_str());
    } else {
      Serial.printf("Unknown button %s (values: %02X %02X %02X)\n", action.c_str(), b1, b2, b3);
    }
  } else if (eventType == 0x53) {
    // Stick movement: [6]=X raw (10-50, center 30), [4,5]=Y raw (16-bit, ~0x0200-0x2600, center ~0x1400)
    uint8_t a_raw = pData[4];
    uint8_t b_raw = pData[5];
    uint8_t x_raw = pData[6];
    // uint16_t y_raw = (pData[4] << 8) | pData[5];
    
    // int8_t x = (int8_t)(x_raw - 30);  // X: -20 to +20
    // int16_t y = (int16_t)(y_raw); 
    Serial.printf("%d, %d, %d\n", a_raw, b_raw, x_raw);
  } else if (eventType == 0x52) {
    Serial.println("Stick returned to center");
  } else {
    Serial.printf("Unknown event type: %02X\n", eventType);
  }
}