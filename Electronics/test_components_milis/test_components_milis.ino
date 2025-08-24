#include <Wire.h>
#include <Adafruit_Sensor.h> 
#include <Adafruit_ADXL345_U.h>
#include "Adafruit_MAX1704X.h"

Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified();

#define LIGHT_PIN 15
#define SENSOR_PIN 12
#define LDR_THRESHOLD 1500
#define MOVEMENT 2

Adafruit_MAX17048 maxlipo;

int lightVal=0;   // light reading
bool found_a=false;
bool found_b=false;

bool lightOn=false;
unsigned long stoppedSince = 0;
const unsigned long STOP_TIMEOUT = 10000; // 10 segundos

float ac_x = 0, ac_y = 0, ac_z = 0;

float voltage = maxlipo.cellVoltage();
float percentage = maxlipo.cellPercent();


void setup(void) 
{
  Serial.begin(115200); 
  Wire.begin(27, 26); // SDA, SCL 
  pinMode(LIGHT_PIN, OUTPUT);
  

  // //acelerometer
  //   while(found_a==false){
  //     if(!accel.begin()){
  //     Serial.println("No ADXL345 sensor detected.");
  //     found_a=false;
  //     }else{
  //       Serial.println("ADXL345 sensor detected :)");
  //       found_a=true;
  //     }
  //     delay(1000);
  //   }
  //info battery
    // while(found_b==false){
    //   if (!maxlipo.begin(&Wire)){
    //     Serial.println("No MaxLipo detected.");
    //     found_b=false;
    //   }else{
    //     Serial.println("MaxLipo detected :)");
    //     found_b=true;
    //   }
    //   delay(1000);
    // }

}
void loop(void) 
{
  // // Leer acelerómetro
  // sensors_event_t event; 
  // accel.getEvent(&event);
  // ac_x = event.acceleration.x;
  // ac_y = event.acceleration.y;
  // ac_z = event.acceleration.z;

  // //Detectar movimiento
  // bool moving = (abs(ac_x) > MOVEMENT);

  // // //Leer luz
  // // lightVal = analogRead(SENSOR_PIN); 
  // // bool isDark = lightVal < LDR_THRESHOLD;

  // Serial.print("X: "); Serial.print(ac_x); Serial.print("  ");
  // Serial.print("Y: "); Serial.print(ac_y); Serial.print("  ");
  // Serial.print("Z: "); Serial.print(ac_z); Serial.print("  ");
  //Serial.print("LDR: "); 
  // Serial.println(lightVal);

  // if (!isDark) {
  //   // Day, always off
  //   digitalWrite(LIGHT_PIN, LOW);
  //   lightOn = false;
  //   stoppedSince = 0;
  // } else {
  //   // night
  //   if (moving) {
  //     digitalWrite(LIGHT_PIN, HIGH);
  //     if (!lightOn) {
  //       Serial.println("Moving, light on");
  //     }
  //     lightOn = true;
  //     stoppedSince = 0; // restart counter
  //   } else {
  //     // No movement
  //     if (lightOn) {
  //       if (stoppedSince == 0) {
  //         stoppedSince = millis(); //timar starts
  //       } else if (millis() - stoppedSince >= STOP_TIMEOUT) {
  //         digitalWrite(LIGHT_PIN, LOW);
  //         lightOn = false;
  //         stoppedSince = 0;
  //         Serial.println("Light off");
  //       }
  //     }
  //   }
  // }

  // float voltage = maxlipo.cellVoltage();
  // float percentage = maxlipo.cellPercent();


  // Serial.print("Voltage: ");
  // Serial.print(voltage);
  // Serial.println(" V");

  // Serial.print("Percentage: ");
  // Serial.print(percentage);
  // Serial.println(" %");
  // if(percentage<20){
  //   Serial.print("Low battery, need to charge");
  // }

  digitalWrite(LIGHT_PIN, HIGH);
  delay(2000);
  digitalWrite(LIGHT_PIN, LOW);

  delay(2000); // más sensible
}

