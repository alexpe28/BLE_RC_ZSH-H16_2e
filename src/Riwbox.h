#ifndef Riwbox_h
#define Riwbox_h

#include "Arduino.h"
#include "BLEDevice.h"
#include "BLEUtils.h"
#include "BLEScan.h"
#include "BLEAdvertisedDevice.h"

class Riwbox {
public:
  Riwbox();
  void begin();
  bool connect();
  void disconnect();

private:
  static void notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify);
  static int16_t prevYRaw;  // Предыдущее значение Y для отслеживания переполнения
  // static int16_t prevWRaw;
  static int16_t Y;
  BLEClient* pClient;
  BLEScan* pBLEScan;
  bool connected;
};

#endif