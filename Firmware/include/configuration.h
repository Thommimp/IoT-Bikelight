/**
 * Configuration about pins and other many options.
 * Please place here definitions for pins. Furthermore, respect the pin lookup
 * function to avoid overlapping functions.
 */
#pragma once
#ifndef CONFIGURATION_H_
#define CONFIGURATION_H_

#include <Arduino.h>

namespace Configuration {
    // Baud rate for serial communication
    const int MAX_BAUD_RATE = 115200;

    // Controls the light sensitivity at what level we want to run.
    const int LDR_THRESHOLD = 1500;
    // Controls whether we can detect movement or not.
    const int MOVEMENT_THRESHOLD = 1;
}

/**
 * Enforce pin uniqueness.
 * This creates an empty but unique function and reserves no data.
 * Crashes at linker time
 */
#define REGISTER_PIN(pin, store) \
    char RESERVED_PIN_##pin = 0; \
    int store = pin
#endif