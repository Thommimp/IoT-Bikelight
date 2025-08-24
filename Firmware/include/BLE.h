// BLE.h
#include "Arduino.h"
#ifndef BLE_H
#define BLE_H

void BLEinit();  // Declare BLEinit function
void stopAdvertisingIfNeeded();  // Declare the function to stop advertising after a set time
void checkIfButtonPressed5Secounds (int BLE_BUTTON);

extern unsigned long startMillis;  // Declare the start time variable
extern unsigned long advertisingTime;  // Declare the advertising duration
extern bool isAdvertising;
extern String deviceID;
#endif

