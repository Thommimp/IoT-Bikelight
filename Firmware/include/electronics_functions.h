// #include <Arduino.h>
// #include "main.h"
// #include "state.h"
// #include "configuration.h"
// #include <Wire.h>//library for i2c comunicatoin
// #include <Adafruit_Sensor.h>  //to read values from the acelerometer
// #include <Adafruit_ADXL345_U.h> //acelerometer
// #include "Adafruit_MAX1704X.h" //MaxiLipo (battery info)



// //timer light interruption. every second is changing tick to true
// void IRAM_ATTR onTimer_light() {
//   tick=true;  // signal of 1s
// }

// //check if the esp32 can detect the aceloremeter
// void check_acelerometer(){
//       while(found_a==false){
//       if(!accel.begin()){
//       Serial.println("No ADXL345 sensor detected.");
//       found_a=false;
//       }else{
//         Serial.println("ADXL345 sensor detected :)");
//         found_a=true;
//       }
//       delay(1000);
//     }
// }
// //check if the esp32 can detect the MaxLipo (info battery)
// void check_Maxilipo(){
//     while(found_b==false){
//       if (!maxlipo.begin(&Wire)){
//         Serial.println("No MaxLipo detected.");
//         found_b=false;
//       }else{
//         Serial.println("MaxLipo detected :)");
//         found_b=true;
//       }
//       delay(1000);
//     }
// }

// void aceloremeter_reading(){
//   moving = abs(ac_x) > MOVEMENT_THRESHOLD;

//    //read acelerometer values
//   sensors_event_t event; 
//   accel.getEvent(&event);

//   ac_x= event.acceleration.x;
//   ac_y= event.acceleration.y;
//   ac_z= event.acceleration.z;

//   Serial.print("X: "); Serial.print(ac_x); Serial.print("  ");
//   Serial.print("Y: "); Serial.print(ac_y); Serial.print("  ");
//   Serial.print("Z: "); Serial.print(ac_z); Serial.print("  ");

// }

// void light_reading(){
//   lightVal = analogRead(SENSOR_PIN); // read the current light levels
//   Serial.print("LDR: ");
//   Serial.println(lightVal);
// }
// void timer_light_off(){
//   //tick change to true every second
//   //stopcounter ++ every second if the bike is not moving and light=on
//     if(tick){
//     tick=false;
//    if (stopCounter >= TIME_LIGHT_ON) { //if we reached the max time,the light will turn off
//         timeoutReached = true;
//         stopCounter = 0;
      
//     } else {
//       if(lightOn && !moving){
//         stopCounter++;
//         Serial.print(stopCounter);
//       }
//       timeoutReached = false;
//     }
//   }
// }

// void light_behaviour(){
//   if (lightVal > LDR_THRESHOLD) { // day 
//     digitalWrite(LIGHT_PIN, LOW);  
//     lightOn = false;
//     stopCounter=0;
//     timeoutReached = false;
//   } else {        // night
//       if(timeoutReached){
//         digitalWrite(LIGHT_PIN, LOW);
//         lightOn = false;
//       }else if(moving){ 
//         digitalWrite(LIGHT_PIN, HIGH); //night and bike moving
//         lightOn = true; 
//       }
//     }
// }

// void battery_reading(){
//   float voltage = maxlipo.cellVoltage();
//   float percentage = maxlipo.cellPercent();

//   Serial.print("Voltage: ");
//   Serial.print(voltage);
//   Serial.println(" V");

//   Serial.print("Percentage: ");
//   Serial.print(percentage);
//   Serial.println(" %");
//   if(percentage<20){
//     Serial.print("Low battery, need to charge");
//   }

// }