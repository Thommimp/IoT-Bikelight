#pragma once
#ifndef STATE_H_
#define STATE_H_

#include "BC66.h"

/**
 * The operational mode of the bike, as explained in the architecture.
 */
enum OperationalMode {
    ACTIVE,
    PARKED,
    STORED
};

/**
 * The status of the communication channel.
 */
enum CommunicationStatus {
    // If the credentials have not been obtained, then it may be necessary
    // to try and obtain them using BLE.
    CREDENTIALS_NOT_OBTAINED,
    // Once the credentials have been obtained, we can connect, save or other
    // things with them.
    CREDENTIALS_OBTAINED,
    // Connection has not yet been stabilised.
    NOT_CONNECTED,
    // Connection made.
    CONNECTED
};

enum ExecutionPhase {
    // The phase where hardware and communication are being
    // set up.
    SETUP,
    // At the start of the loop we want to check the guards
    // and perform any specific operations to modify the context
    // of the loop.
    GUARD,      
    // The phase where the device may download the necessary
    // data from the server.
    DOWNLINK,    
    // Phase of reading the different onboard sensors.
    READ,
    // Updating the different values of the behaviour.
    UPDATE,
    // Transmitting phase, sending data upward.
    TRANSMIT
};

String communicationStateToString(CommunicationStatus cm) {
    String result;
    switch (cm) {
    case CommunicationStatus::CONNECTED:
        result = "CONNECTED"; 
        break;
    case CommunicationStatus::NOT_CONNECTED:
        result = "NOT_CONNECTED";
        break;
    case CommunicationStatus::CREDENTIALS_NOT_OBTAINED:
        result = "CREDENTIALS_NOT_OBTAINED";
        break;
    case CommunicationStatus::CREDENTIALS_OBTAINED:
        result = "CREDENTIALS_OBTAINED";
        break;
    default:
        result = "UNKNOWN";
        break;
    }

    return result;
}

String operationalModeToString(OperationalMode om) {
    String result;
    switch (om) {
    case OperationalMode::ACTIVE :
        result = "ACTIVE";
        break;
    case OperationalMode::PARKED:
        result = "PARKED";
        break;
    case OperationalMode::STORED:
        result = "STORED";
        break;
    default:
        break;
    }

    return result;
}

OperationalMode stringToOperationalMode(const char* str) {
    if (strcmp(str, "0") == 0) {
        return OperationalMode::ACTIVE;
    } else if (strcmp(str, "1") == 0) {
        return OperationalMode::PARKED;
    } else if (strcmp(str, "2") == 0) {
        return OperationalMode::STORED;
    } else {
        // Default case, you can handle it as needed
        return OperationalMode::ACTIVE; // Default to ACTIVE
    }
}

/**
 * ExecutionContext holds the entire information of the current
 * status of the execution. By accessing any of these fields,
 * it is possible to assume the different behaviour of the elements.
 */
typedef struct {
    // This holds the execution phase of the code, whether it is reading
    // the sensors, or uploading the information.
    ExecutionPhase executionPhase = ExecutionPhase::SETUP;
    // This holds the status of the communication channel.
    CommunicationStatus communicationStatus =
        CommunicationStatus::CREDENTIALS_NOT_OBTAINED;
    // Holding the BC66 context, this will be probably used instead
    // of the CommunicationStatus.
    BC66Context bc66ctx; 
    bool mqtt_subscribed = false;
    // The operational mode of the light is stored in this variable
    OperationalMode operationalMode = OperationalMode::ACTIVE;
} ExecutionContext; 

#endif // STATE_H_