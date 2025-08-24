#include "BLE.h"
#include <BLEDevice.h>
#include <Arduino.h>

#define SERVICE_UUID "4fafc201-1fb5-459e-8fcc-c5c9c3319177"


unsigned long startMillis;  // To track when advertising started
unsigned long advertisingTime = 30000;  // Advertising duration (30 seconds)
bool isAdvertising = false;
//int BUTTON_PIN = 34;  // Pin for the button
String deviceID = "bike_xxx";


void BLEinit() {
    
    BLEDevice::init(deviceID.c_str());
  
    BLEServer *pServer = BLEDevice::createServer();
  
    BLEService *pService = pServer->createService(SERVICE_UUID);
    pService->start();
  
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);  // <-- now it's advertised
    pAdvertising->setScanResponse(true);
    pAdvertising->setMinPreferred(0x06);
    pAdvertising->setMinPreferred(0x12);
    BLEDevice::startAdvertising();
  
    isAdvertising = true;
    startMillis = millis();
  }

void stopAdvertisingIfNeeded() {
    // Check if 30 seconds have passed since advertising started
    if (millis() - startMillis >= advertisingTime) {
      BLEDevice::stopAdvertising();  // Stop advertising after 30 seconds
      Serial.println("Stopped advertising after 30 seconds");
      isAdvertising = false;
    }
  }

void checkIfButtonPressed5Secounds (int BLE_BUTTON) {
    // Check if the button is pressed for 5 seconds
    if (digitalRead(BLE_BUTTON) == LOW) {  // Assuming LOW means pressed
      unsigned long buttonPressStart = millis();
      while (digitalRead(BLE_BUTTON) == LOW) {
        if (millis() - buttonPressStart >= 5000) {
          Serial.println("Button pressed for 5 seconds, esp is advertising");
          BLEinit();
          break;
        }
      }
    }

  }
