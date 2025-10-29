#include "Riwbox.h"

int16_t Riwbox::prevYRaw = 105;  // Изначально центр (105)
// int16_t Riwbox::prevWRaw = 105;  
int16_t Riwbox::Y = 0;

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
    uint8_t x_raw = pData[6];
    // int8_t w_raw = pData[5];
    int8_t y_raw = pData[4];  // Y — это pData[4]
    int8_t x = (int8_t)(x_raw - 30);  // X: -20 to +20

    // Коррекция переполнения для кумулятивного Y
    int16_t y_diff = y_raw - prevYRaw;
    // int16_t w_diff = w_raw - prevWRaw;
    if (y_diff > 127) y_diff -= 256;    // Переполнение вниз (255 → 0)
    else if (y_diff < -127) y_diff += 256;  // Переполнение вверх (0 → 255)
    Y = Y + y_diff;
    prevYRaw = y_raw;
    Serial.printf("%d, %d, %d \n", y_diff, Y, x);
  } else if (eventType == 0x52) {
    prevYRaw = 105;  // Сброс при возвращении в центр
    // prevWRaw = 105;
    Y = 0;
    Serial.println("Stick returned to center");
  } else {
    Serial.printf("Unknown event type: %02X\n", eventType);
  }
}