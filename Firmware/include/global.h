 /**
 * Configuration about pins and other many options.
 * Please place here definitions for pins. Furthermore, respect the pin lookup
 * function to avoid overlapping functions.
 */
#pragma once
#ifndef CONFIGURATION_H_
#define CONFIGURATION_H_

#include <Arduino.h>


// Baud rate for serial communication
const int MAX_BAUD_RATE = 115200;

// Controls the light sensitivity at what level we want to run.
const int LDR_THRESHOLD = 1500;
// Controls whether we can detect movement or not.
const int MOVEMENT_THRESHOLD = 0.4;

//light control variables
const int SENSOR_PIN = 12; //LDR sensor
const int LIGHT_PIN = 15;
extern int lightVal=0;   // light reading
extern bool lightOn=false;

// GPS variables:
#define NMEA 0
const uint32_t GPSBaud = 9600;
extern char datoCmd;
float lat, lng;

//aceloremeter variables
extern float ac_x = 0, ac_y = 0, ac_z = 0; //variables for accelerometer values
//extern bool moving; //bool to know if the bike is moving


//bools to detect the components 
extern bool found_a=false;     //aceloremeter
extern bool found_b=false;     //battery info


//with milis() behaviour
extern unsigned long stopped_light = 0;
extern unsigned long timer_ap = 0;
extern unsigned long timer_ps = 65.535;
const unsigned long STOP_LIGHT = 1000; // 10 s
const unsigned long STOP_A_P = 600000; // 10 mins
//const unsigned long STOP_A_P = 100000; // 20 mins
//const unsigned long STOP_P_S = 1200000; //20 mins
const unsigned long STOP_P_S = 43200000; // 12 hours




//voltage info variables
extern float voltage;
extern float percentage = 100.0;

//buttons variables
//const int buttonpPin = 5;
const int buttonpPin = 36;

//For sleep mode
const int SLEEP_INTERVAL_MS=3000;      // 3 sec
const int SEND_INTERVAL_MS = 600000;   // 600000;      // 10 mins (600,000 ms)
extern unsigned long lastSendTime = 0;
extern unsigned long lastMovement = 0;
extern int stillCounter = 0;
extern bool justWokeUp = false;

/*
 MQTT BC66 config
*/
const int TCP_ID = 0;
const char *MQTT_broker = "broker.emqx.io";
const int MQTT_PORT = 1883;
const char *MQTT_client_id = "Group_2_34346_MQTT_client_id";
const int MQTT_sub_msg_id = 1;
const int MQTT_pub_msg_id = 0;
const int MQTT_sub_qos = 1;
const int MQTT_pub_qos = 0;
const int MQTT_retain = 0;

const char *MQTT_sub_topic = "bikelights/bike_EC37CBAB6224/commands";
const char *MQTT_pub_topic = "bikelights/bike_EC37CBAB6224/status";
const char *MQTT_pub_topic_responses = "bikelights/bike_EC37CBAB6224/responses";





/**
 * Enforce pin uniqueness.
 * This creates an empty but unique function and reserves no data.
 * Crashes at linker time
 */
#define REGISTER_PIN(pin, store) \
    char RESERVED_PIN_##pin = 0; \
    int store = pin
#endif
