#include <Arduino.h>
#include "BLEDevice.h"
#include "BLEUtils.h"
#include "BLEScan.h"
#include "BLEAdvertisedDevice.h"

// ПРОТОТИПЫ ФУНКЦИЙ
void scanAndConnect();
void dumpAllServices();

// Пины для L298N 
#define ENA  19
#define IN1  18
#define IN2  5
#define ENB  16
#define IN3  17
#define IN4  4

BLEClient* pClient = nullptr;
BLEScan* pBLEScan = nullptr;
bool connected = false;

// CALLBACK ДЛЯ NOTIFY
void notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify) {
  Serial.printf("NOTIFY from %s: ", pBLERemoteCharacteristic->getUUID().toString().c_str());
  for (int i = 0; i < length; i++) {
    Serial.printf("%02X ", pData[i]);
  }
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== RIWBOX GATT DUMP v11 - SIMPLE SCAN ===");
  
  // Пины
  pinMode(ENA, OUTPUT); pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  
  // ESP32 BLE
  BLEDevice::init("ESP32_Riwbox");
  pBLEScan = BLEDevice::getScan();
  pBLEScan->setActiveScan(true);
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);
  
  Serial.println("=== SCAN ONCE (10 sec) ===");
  scanAndConnect();
}

void scanAndConnect() {
  Serial.println("\n" + String(60, '='));
  Serial.println("SCANNING FOR ZSH-H16_2e (10 sec)");
  Serial.println(String(60, '='));
  
  BLEScanResults foundDevices = pBLEScan->start(10, false);
  int totalDevices = foundDevices.getCount();
  
  Serial.printf("FOUND %d DEVICES\n", totalDevices);
  Serial.println(String(50, '-'));
  
  for (int i = 0; i < totalDevices; i++) {
    BLEAdvertisedDevice device = foundDevices.getDevice(i);
    std::string name = device.getName();
    if (name.empty()) continue;
    
    Serial.printf("[%2d] %-15s | RSSI:%3d\n", i, name.c_str(), device.getRSSI());
    
    if (name == "ZSH-H16_2e") {
      Serial.println("RIWBOX FOUND! CONNECTING...");
      
      pClient = BLEDevice::createClient();
      if (pClient->connect(&device)) {
        Serial.println("CONNECTED!");
        connected = true;
        dumpAllServices();  // ПОЛНЫЙ ДАМП!
        pBLEScan->clearResults();
        return;
      } else {
        Serial.println("CONNECTION FAILED!");
      }
    }
  }
  
  pBLEScan->clearResults();
  Serial.println("ZSH-H16_2e NOT FOUND. RESET AND TRY AGAIN.");
}

void dumpAllServices() {
  Serial.println("\n" + String(60, '='));
  Serial.println("DUMPING ALL SERVICES & CHARACTERISTICS");
  Serial.println(String(60, '='));
  
  // ИСПРАВЛЕНО: ПРАВИЛЬНЫЙ ТИП std::map<std::string, ...>*
  std::map<std::string, BLERemoteService*>* services = pClient->getServices();
  
  Serial.printf("TOTAL SERVICES: %d\n", services->size());
  Serial.println(String(50, '-'));
  
  int serviceCount = 0;
  for (auto& servicePair : *services) {
    BLERemoteService* pService = servicePair.second;
    std::string svcUUID = pService->getUUID().toString();
    
    serviceCount++;
    Serial.printf("\nSERVICE [%d/%d]\n", serviceCount, services->size());
    Serial.printf("   UUID: %s\n", svcUUID.c_str());
    
    // ИСПРАВЛЕНО: ПРАВИЛЬНЫЙ ТИП для характеристик
    std::map<std::string, BLERemoteCharacteristic*>* chars = pService->getCharacteristics();
    
    Serial.printf("   CHARACTERISTICS: %d\n", chars->size());
    Serial.println("   " + String(50, '-'));
    
    int charCount = 0;
    for (auto& charPair : *chars) {
      BLERemoteCharacteristic* pChar = charPair.second;
      std::string charUUID = pChar->getUUID().toString();
      
      charCount++;
      
      // СВОЙСТВА
      std::string properties = "";
      if (pChar->canRead()) properties += "R ";
      if (pChar->canWrite()) properties += "W ";
      if (pChar->canNotify()) properties += "NOTIFY ";
      if (pChar->canIndicate()) properties += "INDICATE ";
      
      Serial.printf("   [%d] %-38s | %s\n", charCount, charUUID.c_str(), properties.c_str());
      
      // ЕСЛИ NOTIFY - ПОДПИСЫВАЕМСЯ!
      if (pChar->canNotify()) {
        Serial.printf("   SUBSCRIBING TO NOTIFY...\n");
        pChar->registerForNotify(notifyCallback);
        Serial.printf("   SUBSCRIBED! MOVE STICK TO TEST!\n");
      }
      
      // ТЕСТ ЧТЕНИЯ
      if (pChar->canRead()) {
        std::string value = pChar->readValue();
        Serial.printf("   READ (%d bytes): ", value.length());
        for (size_t j = 0; j < value.length() && j < 16; j++) {
          Serial.printf("%02X ", (uint8_t)value[j]);
        }
        Serial.println();
      }
    }
  }
  
  Serial.println("\n" + String(60, '='));
  Serial.println("DUMP COMPLETE! MOVE STICK - SEE NOTIFY DATA!");
  Serial.println("RIWBOX DATA = 3 BYTES: [Buttons][X][Y]");
  Serial.println(String(60, '='));
}

void loop() {
  // ПРОСТОЙ LOOP - НИЧЕГО НЕ ДЕЛАЕМ
  delay(100);
}