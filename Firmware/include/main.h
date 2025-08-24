#pragma once
#ifndef MAIN_H_
#define MAIN_H_
#include <Arduino.h>
#include "state.h"
#include "global.h"

void handleCommandFromDebug(String command, ExecutionContext context);
void dumpExecutionContext(ExecutionContext context);
//extern String deviceID;
// //void IRAM_ATTR onTimer_light();
// void check_acelerometer();
// void check_Maxilipo();
// void aceloremeter_reading();
// void light_reading();
// //void timer_light_off();
// //void light_behaviour();
// void battery_reading();
// void light_behaviour_milis();
// void button_active();

#endif // MAIN_H_