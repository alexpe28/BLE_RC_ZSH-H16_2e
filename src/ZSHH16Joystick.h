#ifndef ZSHH16_JOYSTICK_H
#define ZSHH16_JOYSTICK_H

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEClient.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <map>

//#define DEBUG // Раскомментируйте для включения режима отладки

#define ZSHH16_DEVICE_NAME "ZSH-H16_2e"

class ZSHH16Joystick {
public:
  // Структура для хранения данных джойстика
  struct JoystickData {
    uint8_t buttons; // Состояние кнопок
    int16_t x;       // Положение по оси X (нормализованное)
    int16_t y;       // Положение по оси Y (нормализованное)
    bool isValid;    // Флаг валидности данных
  };

  ZSHH16Joystick();
  ~ZSHH16Joystick();

  // Инициализация BLE
  bool begin();
  // Подключение к джойстику
  bool connect();
  // Проверка статуса подключения
  bool isConnected();
  // Получение последних данных джойстика
  JoystickData getData();
  // Отключение от устройства
  void disconnect();

private:
  BLEClient* pClient;
  BLEScan* pScan;
  std::map<std::string, BLERemoteCharacteristic*> notifyCharacteristics; // Храним все NOTIFY характеристики
  bool connected;
  JoystickData currentData;
  static ZSHH16Joystick* instance;

  // Callback для обработки NOTIFY
  static void notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, 
                            uint8_t* pData, size_t length, bool isNotify);
  // Внутренний метод для парсинга данных
  void parseData(uint8_t* pData, size_t length);
  // Поиск и подписка на все NOTIFY характеристики
  bool discoverAndSubscribeToNotifyCharacteristics();
  // Внутренний метод для вывода отладочной информации
  void debugPrint(const char* message);
  void debugPrint(const String& message);
  void debugPrintln(const char* message);
  void debugPrintln(const String& message);
  void debugDumpServices();
};

#endif