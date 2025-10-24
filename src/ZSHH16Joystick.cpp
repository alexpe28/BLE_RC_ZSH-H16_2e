#include "ZSHH16Joystick.h"

// Инициализация статического указателя
ZSHH16Joystick* ZSHH16Joystick::instance = nullptr;

ZSHH16Joystick::ZSHH16Joystick() : pClient(nullptr), pScan(nullptr), connected(false) {
  currentData = {0, 0, 0, false};
  instance = this;
  notifyCharacteristics.clear();
}

ZSHH16Joystick::~ZSHH16Joystick() {
  disconnect();
  if (pClient) {
    delete pClient;
  }
  if (pScan) {
    delete pScan;
  }
  instance = nullptr;
  notifyCharacteristics.clear();
}

void ZSHH16Joystick::debugPrint(const char* message) {
#ifdef DEBUG
  Serial.print(message);
#endif
}

void ZSHH16Joystick::debugPrint(const String& message) {
#ifdef DEBUG
  Serial.print(message);
#endif
}

void ZSHH16Joystick::debugPrintln(const char* message) {
#ifdef DEBUG
  Serial.println(message);
#endif
}

void ZSHH16Joystick::debugPrintln(const String& message) {
#ifdef DEBUG
  Serial.println(message);
#endif
}

bool ZSHH16Joystick::begin() {
  debugPrintln("=== Initializing ESP32 BLE ===");
  BLEDevice::init("ESP32_ZSHH16");
  pScan = BLEDevice::getScan();
  pScan->setActiveScan(true);
  pScan->setInterval(100);
  pScan->setWindow(99);
  debugPrintln("BLE Initialized");
  return true;
}

bool ZSHH16Joystick::connect() {
  if (connected) {
    debugPrintln("Already connected");
    return true;
  }

  debugPrintln(String(60, '='));
  debugPrintln("SCANNING FOR ZSH-H16_2e (10 sec)");
  debugPrintln(String(60, '='));
  
  BLEScanResults foundDevices = pScan->start(10, false);
  int totalDevices = foundDevices.getCount();
  
  debugPrint("FOUND ");
  debugPrint(String(totalDevices));
  debugPrintln(" DEVICES");
  debugPrintln(String(50, '-'));
  
  for (int i = 0; i < totalDevices; i++) {
    BLEAdvertisedDevice device = foundDevices.getDevice(i);
    std::string name = device.getName();
    if (name.empty()) continue;

    debugPrint("[");
    debugPrint(String(i));
    debugPrint("] ");
    debugPrint(String(name.c_str()));
    debugPrint(" | RSSI:");
    debugPrintln(String(device.getRSSI()));

    if (name == ZSHH16_DEVICE_NAME) {
      debugPrintln("ZSH-H16_2e FOUND! CONNECTING...");
      
      pClient = BLEDevice::createClient();
      if (!pClient->connect(&device)) {
        debugPrintln("CONNECTION FAILED!");
        pScan->clearResults();
        return false;
      }

      debugPrintln("CONNECTED!");
      debugPrintln("Discovering services and characteristics...");

      // Дамп всех сервисов для отладки
      debugDumpServices();

      // Поиск и подписка на все NOTIFY характеристики
      if (!discoverAndSubscribeToNotifyCharacteristics()) {
        debugPrintln("Failed to find NOTIFY characteristics!");
        pClient->disconnect();
        pScan->clearResults();
        return false;
      }

      connected = true;
      pScan->clearResults();
      debugPrintln("SUCCESS: Connected and subscribed to NOTIFY characteristics!");
      return true;
    }
  }

  pScan->clearResults();
  debugPrintln("ZSH-H16_2e NOT FOUND");
  return false;
}

bool ZSHH16Joystick::discoverAndSubscribeToNotifyCharacteristics() {
  // Получаем все сервисы
  std::map<std::string, BLERemoteService*>* services = pClient->getServices();
  if (!services || services->empty()) {
    debugPrintln("No services found!");
    return false;
  }

  debugPrintln("\n=== DISCOVERING NOTIFY CHARACTERISTICS ===");
  int notifyCount = 0;

  for (auto& servicePair : *services) {
    BLERemoteService* pService = servicePair.second;
    std::string svcUUID = pService->getUUID().toString();
    
    debugPrintln("\nService UUID: " + String(svcUUID.c_str()));
    
    // Получаем все характеристики сервиса
    std::map<std::string, BLERemoteCharacteristic*>* chars = pService->getCharacteristics();
    
    for (auto& charPair : *chars) {
      BLERemoteCharacteristic* pChar = charPair.second;
      std::string charUUID = pChar->getUUID().toString();
      
      // Проверяем поддержку NOTIFY
      if (pChar->canNotify()) {
        notifyCount++;
        debugPrintln("  NOTIFY characteristic found: " + String(charUUID.c_str()));
        
        // Подписываемся на NOTIFY
        pChar->registerForNotify(notifyCallback);
        debugPrintln("    ✓ SUBSCRIBED!");
        // Сохраняем характеристику для отслеживания
        notifyCharacteristics[charUUID] = pChar;
      }
    }
  }

  debugPrintln("\nTotal NOTIFY characteristics subscribed: " + String(notifyCount));
  return notifyCount > 0;
}

void ZSHH16Joystick::debugDumpServices() {
#ifdef DEBUG
  Serial.println("\n" + String(60, '='));
  Serial.println("DUMPING ALL SERVICES & CHARACTERISTICS");
  Serial.println(String(60, '='));
  
  std::map<std::string, BLERemoteService*>* services = pClient->getServices();
  if (!services) {
    Serial.println("No services available!");
    return;
  }

  Serial.printf("TOTAL SERVICES: %d\n", services->size());
  Serial.println(String(50, '-'));
  
  int serviceCount = 0;
  for (auto& servicePair : *services) {
    BLERemoteService* pService = servicePair.second;
    std::string svcUUID = pService->getUUID().toString();
    
    serviceCount++;
    Serial.printf("\nSERVICE [%d/%d]\n", serviceCount, services->size());
    Serial.printf("   UUID: %s\n", svcUUID.c_str());
    
    std::map<std::string, BLERemoteCharacteristic*>* chars = pService->getCharacteristics();
    
    Serial.printf("   CHARACTERISTICS: %d\n", chars->size());
    Serial.println("   " + String(50, '-'));
    
    int charCount = 0;
    for (auto& charPair : *chars) {
      BLERemoteCharacteristic* pChar = charPair.second;
      std::string charUUID = pChar->getUUID().toString();
      
      charCount++;
      
      // Свойства
      std::string properties = "";
      if (pChar->canRead()) properties += "R ";
      if (pChar->canWrite()) properties += "W ";
      if (pChar->canNotify()) properties += "NOTIFY ";
      if (pChar->canIndicate()) properties += "INDICATE ";
      
      Serial.printf("   [%d] %-38s | %s\n", charCount, charUUID.c_str(), properties.c_str());
    }
  }
  
  Serial.println("\n" + String(60, '='));
  Serial.println("SERVICE DUMP COMPLETE");
  Serial.println(String(60, '='));
#endif
}

bool ZSHH16Joystick::isConnected() {
  return connected;
}

ZSHH16Joystick::JoystickData ZSHH16Joystick::getData() {
  return currentData;
}

void ZSHH16Joystick::disconnect() {
  if (pClient && connected) {
    // Очищаем список характеристик
    notifyCharacteristics.clear();
    
    pClient->disconnect();
    connected = false;
    debugPrintln("DISCONNECTED");
  }
}

void ZSHH16Joystick::notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, 
                                   uint8_t* pData, size_t length, bool isNotify) {
  if (instance) {
    instance->parseData(pData, length);
  }
}

void ZSHH16Joystick::parseData(uint8_t* pData, size_t length) {
  // Проверяем формат данных джойстика
  if (length >= 7 && pData[0] == 0xA5 && pData[1] == 0x10 && pData[2] == 0x08) {
    currentData.buttons = pData[3];  // Байт кнопок
    currentData.isValid = true;

    // Если buttons = 0x52, стик отпущен -> X=0, Y=0
    if (pData[3] == 0x52) {
      currentData.x = 0;
      currentData.y = 0;
    } else {
      // Нормализуем X и Y
      currentData.x = pData[4] - 194; // Центр X = 0xC2 (194)
      currentData.y = pData[5] - 144; // Центр Y = 0x90 (144)
    }
    
#ifdef DEBUG
    Serial.printf("NOTIFY: ");
    for (int i = 0; i < length && i < 16; i++) {
      Serial.printf("%02X ", pData[i]);
    }
    Serial.printf(" | Parsed: Buttons=%d, X=%d, Y=%d\n", currentData.buttons, currentData.x, currentData.y);
#endif
  } else {
    currentData.isValid = false;
#ifdef DEBUG
    Serial.printf("NOTIFY ignored (invalid format): ");
    for (int i = 0; i < length && i < 16; i++) {
      Serial.printf("%02X ", pData[i]);
    }
    Serial.println();
#endif
  }
}
