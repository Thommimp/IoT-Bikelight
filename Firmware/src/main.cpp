#include <Arduino.h>
#include <Wire.h>//library for i2c comunicatoin
#include <Adafruit_Sensor.h>  //to read values from the acelerometer
#include <Adafruit_ADXL345_U.h> //acelerometer
#include "Adafruit_MAX1704X.h" //MaxiLipo (battery info)
#include <TinyGPS++.h> // GPS library
#include <HardwareSerial.h> // Serial library for both GPS and NB-IoT modules
#include <ArduinoJson.h>

#include "main.h"
#include "state.h"
#include "global.h"
#include "electronics_functions.h"
#include "BLE.h"
#include "driver/rtc_io.h"
#include "BC66.h"

// The context of the execution as explained in the diagrams.
ExecutionContext context;
char bc66_buffer[MAX_CHARBUFF_SIZE];

REGISTER_PIN(1, test_pin);

REGISTER_PIN(36, buttonPin);
REGISTER_PIN(12, sensor_pin);
REGISTER_PIN(27, sda);
REGISTER_PIN(26, scl);
REGISTER_PIN(15, light_pin);
REGISTER_PIN(32, RX_GPS_Pin); // Same pins for two different hardware serials?? NB_IOT and GPS
REGISTER_PIN(33, TX_GPS_Pin);
REGISTER_PIN(16, bc66_rx_pin);
REGISTER_PIN(17, bc66_tx_pin);

HardwareSerial _bc66Serial(2);

//info battery initialition
Adafruit_MAX17048 maxlipo;
//aceloremeter initialition
Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified();

// GPS initialization
HardwareSerial neogps(1);
TinyGPSPlus gps;
char datoCmd = 0;

bool moving = false;

float prev_x = 0;
float prev_y = 0;
float prev_z = 0;

bool has_sent = false;

// const char* MQTT_sub_topic;
// const char* MQTT_pub_topic;
// const char* MQTT_pub_topic_responses;


//String deviceID = "bike_xxx";

// char MQTT_sub_topic[256];
// char MQTT_pub_topic[256];
// char MQTT_pub_topic_responses[256];

void check_acelerometer();
void check_Maxilipo();
void aceloremeter_reading();
void light_reading();
void battery_reading();
void light_behaviour_milis();
void button_active();
void neogps_reading();
void neogpps_data_visualization();
void active_to_park();
void park_to_storage();
void button_storage_to_active();
void parked_mode_logic();
void enter_stored_mode();

/**
 * Hardware and pre-run configuration setups.
 * Place here anything to do with I2C, UART, GPIO, etc. Or
 * storage reads, configuration of certain aspects of the
 * architecture, such as the definition of the BLE advertising.
 * 
 * DO NOT START OTHER SERVICES OTHER THAN THE SERIALS, THE BLE
 * SERVICE WILL BE INITIATED AT A LATER STAGE.
 */

void setup() {

  uint64_t chipid = ESP.getEfuseMac();
    char id_str[17];
    sprintf(id_str, "%llX", chipid);
    deviceID = "bike_" + String(id_str);

  //snprintf(MQTT_sub_topic, sizeof(MQTT_sub_topic), "bikelights/%s/commands", deviceID);
  //snprintf(MQTT_pub_topic, sizeof(MQTT_pub_topic), "bikelights/%s/status", deviceID);
  //snprintf(MQTT_pub_topic_responses, sizeof(MQTT_pub_topic_responses), "bikelights/%s/responses", deviceID);

  // build topics once
  // String subTopic    = "bikelights/" + deviceID + "/commands";
  // String pubTopic    = "bikelights/" + deviceID + "/status";
  // String respTopic   = "bikelights/" + deviceID + "/responses";

  // MQTT_sub_topic = subTopic.c_str();
  // MQTT_pub_topic = pubTopic.c_str();
  // MQTT_pub_topic_responses = respTopic.c_str();

  Serial.begin(MAX_BAUD_RATE);
  Serial.println("Initialising SmartLight3000-ProMax New 32 GB (7-day free trial, after 34.99€/month)");
  _bc66Serial.begin(MAX_BAUD_RATE, SERIAL_8N1, bc66_rx_pin, bc66_tx_pin);
  delay(500);

  //i2c comunication
  Wire.begin(27, 26); // SDA, SCL 
  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(SENSOR_PIN, INPUT);

  digitalWrite(LIGHT_PIN, LOW);

  //neogps commented becasue it was giving error
  neogps.begin(GPSBaud, SERIAL_8N1, RX_GPS_Pin, TX_GPS_Pin);  


  check_acelerometer();
  
  check_Maxilipo(); //info battery

  //button configuration
  pinMode(buttonpPin, INPUT); //changed to use the internal pull-up resistor

  while (BC66_CFUN(&context.bc66ctx, 0) < 0) delay(300);
  while(BC66_CFUN(&context.bc66ctx, 1) < 0) delay(300);

  //for sleep mode  
  //esp_sleep_enable_ext0_wakeup(GPIO_NUM_2, 0); 
  //pinMode(buttonpPin, INPUT); //changed to use the internal pull-up resistor


    esp_sleep_wakeup_cause_t wakeupReason = esp_sleep_get_wakeup_cause();

  if (wakeupReason == ESP_SLEEP_WAKEUP_EXT0 && !justWokeUp) {
  Serial.println("Woke up from button press!");
  justWokeUp = true;
  context.operationalMode = OperationalMode::ACTIVE;
  }
  else if (wakeupReason == ESP_SLEEP_WAKEUP_TIMER) {
    Serial.println("Woke up from timer. Sending data...");
    context.operationalMode = OperationalMode::STORED;
  }

  pinMode(BUILTIN_LED, OUTPUT);


}

/**
 * Hardware run defined by the ExecutionContext structure.
 */
void loop() {
  // The delay is to be modified by a function of the operational mode
  delay(2000); 
  int err = 0;

  // if (lightOn) {
  //   digitalWrite(BUILTIN_LED, HIGH);
  // } else {
  //   digitalWrite(BUILTIN_LED, LOW);
  // }

  //esp_sleep_wakeup_cause_t wakeupReason = esp_sleep_get_wakeup_cause();

  // Chek wake up from deep sleep mode
  // if (esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0 && !justWokeUp) {
  //   Serial.println("Woke up from button press!");
  //   justWokeUp = true;
  //   context.operationalMode = OperationalMode::ACTIVE;
  // } 
  

  

  checkIfButtonPressed5Secounds(buttonPin);

  if(isAdvertising) {
    stopAdvertisingIfNeeded();
  }


  context.executionPhase = ExecutionPhase::GUARD;
  // After here, put the necessary guarding phase operations,
  // retry connect, for example.

  // We may need to dump the state of the device in order to check the
  // debug status.
  if (Serial.available() > 0) {
    String receivedCommand = Serial.readStringUntil('\n');
    receivedCommand.trim();
    handleCommandFromDebug(receivedCommand, context);
  }

  err = BC66_CCLK(&context.bc66ctx);
  /*
    We are still in the guarded phase, so now we will try to connect to
    the network, if we are not connected.
  */
  // First step, check IP again.
  if (!context.bc66ctx.hasIP) {
    err = BC66_ATCGPADDR(&context.bc66ctx); 
    if (err < 0) return;
  }
  
  // We need to probe the TCP port.
  err = BC66_ATQMTOPEN_QUERY(&context.bc66ctx); 
  if (err < 0) return;

  // If everything is all right, we can try to connect.
  if (context.bc66ctx.hasIP && context.bc66ctx.mqtt.tcpStatus == BC66TcpPortStatus::BC66_TCP_PORT_FAILED){
    err = BC66_ATQMTOPEN(&context.bc66ctx, 0, MQTT_broker, MQTT_PORT);
    if (err < 0) {
      Serial.printf("Could not open TCP PORT.\n");
      context.communicationStatus = CommunicationStatus::NOT_CONNECTED;
    }
  }

  err = BC66_ATQMTCONN_QUERY(&context.bc66ctx);
  if (err < 0) return;

  if (
    context.bc66ctx.mqtt.mqttStatus != BC66MqttStatus::BC66_MQTT_CONNECTED
    && context.bc66ctx.mqtt.mqttStatus != BC66MqttStatus::BC66_MQTT_CONNECTING
    && context.bc66ctx.mqtt.tcpStatus == BC66TcpPortStatus::BC66_TCP_PORT_OPEN
  ) {
    err = BC66_ATQMTCONN(&context.bc66ctx, context.bc66ctx.mqtt.tcpPort, MQTT_client_id);
    if (err < 0) {
      Serial.printf("Could not connect MQTT.\n");
      BC66_ATQMTDISC(&context.bc66ctx, 0);
      BC66_ATQMTCLOSE(&context.bc66ctx, 0);
    } 
  }

  if (context.bc66ctx.mqtt.mqttStatus == BC66MqttStatus::BC66_MQTT_CONNECTED && !context.mqtt_subscribed) {
    err = BC66_ATQMTSUB(&context.bc66ctx, 0, 1, MQTT_sub_topic, MQTT_sub_qos);
    if (err < 0) {
      Serial.printf("Could not register to topic=%s.\n", MQTT_sub_topic);
      context.communicationStatus == CommunicationStatus::NOT_CONNECTED;
    } else {
      context.communicationStatus = CommunicationStatus::CONNECTED;
      context.mqtt_subscribed = true;
    }
  }

  if (context.communicationStatus == CommunicationStatus::CONNECTED) {
    // In here we try to receive information from the server if connected.
    context.executionPhase = ExecutionPhase::DOWNLINK;
    if (context.bc66ctx.mqtt.len_last_received > 0) {
      strcpy(bc66_buffer, context.bc66ctx.mqtt.last_received);
      context.bc66ctx.mqtt.len_last_received = 0;

      Serial.printf("Received: %s\n", bc66_buffer);
      // Removing beginning and ending quotes:
      int len = strlen(bc66_buffer);
      if (bc66_buffer[0] == '"' && bc66_buffer[len - 1] == '"') {
          bc66_buffer[len - 1] = '\0';  
          memmove(bc66_buffer, bc66_buffer + 1, len);  
      }
      OperationalMode newOp = stringToOperationalMode(bc66_buffer);
      JsonDocument json;

      if (newOp == context.operationalMode){
        json["deviceId"] = deviceID;
        json["commandType"] = "MODE_CHANGE";
        json["success"] = false;
        json["timestamp"] = "2025-04-12T12:09:00.000Z";
        json["message"] = "This " + operationalModeToString(newOp) + " mode was already set.";
        

        serializeJson(json, bc66_buffer);
      }
      else{

        json["deviceId"] = deviceID;
        json["commandType"] = "MODE_CHANGE";
        json["success"] = true;
        json["timestamp"] = "2025-04-12T12:09:00.000Z";
        json["message"] = "Mode changed to " + operationalModeToString(newOp) + " successfully.";

        serializeJson(json, bc66_buffer);
        context.operationalMode = newOp;
      }
        
      err = BC66_ATQMTPUB(&context.bc66ctx, TCP_ID, MQTT_pub_msg_id, MQTT_pub_qos, MQTT_retain, MQTT_pub_topic_responses, bc66_buffer);
      
   }
  }

  context.executionPhase = ExecutionPhase::READ;
  // Put in here any operations that fall under the category of READING PHASE
  
  if (context.operationalMode != OperationalMode::PARKED) { //reading acelerometer
   aceloremeter_reading(); //aceleration value saved at ac_x
  }
 
  light_reading();         //light value saved at lightVal
  battery_reading();
  neogps_reading();

  context.executionPhase = ExecutionPhase::UPDATE;
  // Put in here any operations that fall under the category of UPDATING
  // the behaviour of the system. Not necessarily the context.
  
  light_behaviour_milis();

  //state change: active, park or storage

  if (context.operationalMode == OperationalMode::ACTIVE) {
    Serial.println("active");
    //has_sent = false;
   active_to_park(); 
   button_storage_to_active(); 

  }else if (context.operationalMode == OperationalMode::PARKED) {
    Serial.println("parked");
   parked_mode_logic(); 
   timer_ap = 0;
   return; //stop the main loop
    
  }else if (context.operationalMode == OperationalMode::STORED) {
    Serial.println("stored");
    //reset mode timers
    timer_ap = 0;
    timer_ps = 0;

    //deep sleep mode
    if (has_sent == true) {
      enter_stored_mode();

    }
    
    return;
  }

  if (context.communicationStatus == CommunicationStatus::CONNECTED) {
    // Put in here the sending the payload upwards.
    context.executionPhase = ExecutionPhase::TRANSMIT;
    JsonDocument json;
    json["deviceId"] = deviceID;
    json["batteryLevel"] = percentage;
    json["mode"] = operationalModeToString(context.operationalMode);
    json["lightOn"] = lightOn;
    json["latitude"] = lat;
    json["longitude"] = lng;
    json["timestamp"] = "2025-04-12T12:09:00.000Z";

    serializeJson(json, bc66_buffer);
    err = BC66_ATQMTPUB(&context.bc66ctx, TCP_ID, MQTT_pub_msg_id, MQTT_pub_qos, MQTT_retain, MQTT_pub_topic, bc66_buffer);
    has_sent = true;
  }

}

void handleCommandFromDebug(String command, ExecutionContext context) {
  if (command.equals("d")) {
    Serial.println("Dump ====================");
    dumpExecutionContext(context);
    Serial.println("EndDump =================");
  }
}

void dumpExecutionContext(ExecutionContext context) {
  Serial.println("ExecutionContext");
  Serial.print("  ");
  Serial.print("communicationStatus=");
  Serial.println(communicationStateToString(context.communicationStatus));
  Serial.print("  ");
  Serial.print("operaitionalMode=");
  Serial.println(operationalModeToString(context.operationalMode));
}



//check if the esp32 can detect the aceloremeter
void check_acelerometer(){
      while(found_a==false){
      if(!accel.begin()){
      Serial.println("No ADXL345 sensor detected.");
      found_a=false;
      }else{
        Serial.println("ADXL345 sensor detected :)");
        found_a=true;
      }
      delay(1000);
    }
}
//check if the esp32 can detect the MaxLipo (info battery)
void check_Maxilipo(){
    while(found_b==false){
      if (!maxlipo.begin(&Wire)){
        Serial.println("No MaxLipo detected.");
        found_b=false;
      }else{
        Serial.println("MaxLipo detected :)");
        found_b=true;
      }
      delay(1000);
    }
}

// void aceloremeter_reading(){ 
//   Serial.println("Reading adxl");

//    //read acelerometer values
//   sensors_event_t event; 
//   accel.getEvent(&event);

//   ac_x= event.acceleration.x;
//   ac_y= event.acceleration.y;
//   ac_z= event.acceleration.z;

//   Serial.print("X: "); Serial.print(ac_x); Serial.print("  ");
//   Serial.print("Y: "); Serial.print(ac_y); Serial.print("  ");
//   Serial.print("Z: "); Serial.print(ac_z); Serial.println("  ");

//   Serial.print(abs(ac_x))

//   if(abs(ac_x) && abs > MOVEMENT_THRESHOLD){
//     moving = true;
//   }else{
//     moving = false;
//   }


// }

void aceloremeter_reading() {
  sensors_event_t event; 
  accel.getEvent(&event);

  float ac_x = event.acceleration.x;
  float ac_y = event.acceleration.y;
  float ac_z = event.acceleration.z;

  float dx = abs(ac_x - prev_x);
  float dy = abs(ac_y - prev_y);
  float dz = abs(ac_z - prev_z);

  bool x_movement = dx > 0.4;
  bool y_movement =   dy > 0.4;
  bool z_movement = dz > 0.4;

  moving = x_movement || y_movement || z_movement;
  Serial.println(moving);

  // Store current values for next comparison
  prev_x = ac_x;
  prev_y = ac_y;
  prev_z = ac_z;

    // Optional: Debug output
  Serial.print("dx: "); Serial.println(x_movement);
  Serial.print("dy: "); Serial.println(y_movement);
  Serial.print("dz: "); Serial.println(z_movement);

  // Optional: Debug output
  Serial.print("dx: "); Serial.println(dx);
  Serial.print("dy: "); Serial.println(dy);
  Serial.print("dz: "); Serial.println(dz);
}

void light_reading(){
  lightVal = analogRead(SENSOR_PIN); // read the current light levels
  Serial.print("LDR: ");
  Serial.println(lightVal);
}


void light_behaviour_milis(){
  bool isDark = lightVal < LDR_THRESHOLD;
   if (!isDark) {
    // Day, always off
    digitalWrite(LIGHT_PIN, LOW);
    lightOn = false;
    stopped_light = 0;
    //moving = 0;
  } else {
    // night
    if (moving) {
      if (!lightOn) {
        Serial.println("Moving, light on");
      }
      digitalWrite(LIGHT_PIN, HIGH);
      lightOn = true;
      stopped_light = 0; // restart counter
    } else {
      // No movement
      if (lightOn) {
        if (stopped_light == 0) {
          stopped_light = millis(); //timar starts
          //digitalWrite(BUILTIN_LED, HIGH);
        } else if (millis() - stopped_light >= STOP_LIGHT) {
          digitalWrite(LIGHT_PIN, LOW);
          lightOn = false;
          stopped_light = 0;
          Serial.println("Light off");
        }
      }
    }
  }

}

void button_storage_to_active(){
  //button to change from storage
  bool ButtonState = digitalRead(buttonpPin);
  Serial.print("Button State:");
  Serial.println(ButtonState);
  Serial.print("Context operational mode:");
  Serial.println(context.operationalMode);
  if(ButtonState==false && context.operationalMode==OperationalMode::STORED){
    context.operationalMode = OperationalMode::ACTIVE;
    Serial.println("Changing state from stored to active");
    timer_ap = 0;//reset timer
    timer_ps = 0;//reset timer
  }
}

void active_to_park(){
  if (!moving){
    if(timer_ap ==0){
      timer_ap = millis();//timer starts
      Serial.println("Timer ap starts");
    }else if(millis() - timer_ap >= STOP_A_P){
      Serial.println("Changing state from active to parked");
      context.operationalMode = OperationalMode::PARKED;
      timer_ps = 0;//reset timer
    }
  }else{//moving
    timer_ap = 0;//reset timer
    Serial.println("Timer ap reset, moving");
  }
}

void parked_to_active(){
  if (context.operationalMode == OperationalMode::PARKED && moving) {
    context.operationalMode = OperationalMode::ACTIVE;
    Serial.println("Changing state from parked to active");
    timer_ap = 0;
    timer_ps = 0;
  }
}

void park_to_storage(){
  if (context.operationalMode != OperationalMode::PARKED) {
    timer_ps = 0;
    return; // Salimos si no estamos en PARKED
  }

  if (!moving){
    if (context.operationalMode == OperationalMode::PARKED){
      if(timer_ps==0){ 
        timer_ps = millis();//timer starts
        Serial.println("Timer ps starts");
      }else if(millis() - timer_ps >= STOP_P_S && context.operationalMode == OperationalMode::PARKED){
        Serial.println("Changing state from parked to stored");
        context.operationalMode = OperationalMode::STORED;
      }
    }else{//no moving
      timer_ps = 0;//reset timer
      //Serial.println("Timer ps reset, no parking mode");
    }
  }else{//moving
    timer_ps = 0;//reset timer
    Serial.println("Timer ps reset, moving");
  }
}

void battery_reading(){
  float voltage = maxlipo.cellVoltage();
  percentage = maxlipo.cellPercent();

  Serial.print("Voltage: ");
  Serial.print(voltage);
  Serial.println(" V");

  Serial.print("Percentage: ");
  Serial.print(percentage);
  Serial.println(" %");
  if(percentage<20){
    Serial.print("Low battery, need to charge");
  }

}

void parked_mode_logic(){
  aceloremeter_reading();

  if (!moving){
    stillCounter++;
  }else { //moving
    stillCounter = 0;
    lastMovement = millis();
    context.operationalMode = OperationalMode::ACTIVE;
    Serial.println("Changing state from PARKED to ACTIVE");
    return;
  }

  // chage to stored after x time
  if (stillCounter * SLEEP_INTERVAL_MS >= STOP_P_S) {
    context.operationalMode = OperationalMode::STORED;
    Serial.println("Transition from PARKED to STORED");
    return;  // no sleep, stage changed
  }

  // Send data with IoT narrow band
  if (millis() - lastSendTime > SEND_INTERVAL_MS) {
    Serial.println("Sending data in parking mode");
    //has_sent = false;
    //sendData();  
    //

    //need to be completed
    lastSendTime = millis();
  }

  //Entering light sleep
  Serial.println("Entering light sleep...");
  esp_sleep_enable_timer_wakeup(SLEEP_INTERVAL_MS * 1000);
  esp_light_sleep_start();
  Serial.println("Woke up from light sleep");

}

void enter_stored_mode(){
  Serial.println("Entering deep sleep (STORED mode)");
  
  justWokeUp = false;
  has_sent = false;

  // messaje before sleeping
  delay(100);  // give some time for serial print
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  esp_sleep_enable_ext0_wakeup(GPIO_NUM_36, 0); 

  esp_sleep_enable_timer_wakeup(3600000000ULL);  // 1 hour in microseconds

  //here code for sending data


  digitalWrite(LIGHT_PIN, LOW);

  delay(100);  // give some time 

  // go to sleep
  esp_deep_sleep_start();

  // would never reach this point
  Serial.println("ERROR: Woke up without button?");

}


void neogps_reading(){
// If NMEA is enabled, print raw GPS NMEA sentences to Serial
  if (NMEA)
  {
    while (neogps.available())
    {
      datoCmd = (char)neogps.read(); 
      Serial.print(datoCmd);
    }
  } 
  else
  {
    // Try to read and decode GPS data for up to 1 second
    boolean newData = false;
    for (unsigned long start = millis(); millis() - start < 1000;)
    {
      while (neogps.available())
      {
        if (gps.encode(neogps.read()))
        {
          newData = true;         
        }
      }
    }  

    // If new GPS data was successfully decoded
    if(newData == true)
    {
      newData = false;

      // Print number of satellites (for debugging)
      Serial.println(gps.satellites.value());    

      // Display full GPS information
      neogpps_data_visualization();
    }
  }
}

void neogpps_data_visualization(){

  // Check if location data is valid
  if (gps.location.isValid() == 1)
  {  
    Serial.print("Lat: ");
    Serial.println(gps.location.lat(), 6);
    lat = gps.location.lat();

    Serial.print("Lng: ");
    Serial.println(gps.location.lng(), 6); 
    lng = gps.location.lng();

    Serial.print("Speed: ");
    Serial.println(gps.speed.kmph());    

    Serial.print("SAT:");
    Serial.println(gps.satellites.value());

    Serial.print("ALT:");   
    Serial.println(gps.altitude.meters(), 0);     

    Serial.print("Date: ");
    Serial.print(gps.date.day()); Serial.print("/");
    Serial.print(gps.date.month()); Serial.print("/");
    Serial.println(gps.date.year());

    Serial.print("Hour: ");
    Serial.print(gps.time.hour()); Serial.print(":");
    Serial.print(gps.time.minute()); Serial.print(":");
    Serial.println(gps.time.second());

    Serial.println("---------------------------");
  }
  else
  {
    // Location is invalid – likely no satellite fix yet
    Serial.println("No GPS signal");  
    Serial.println(gps.location.lat(), 6); // 6 is the number of decimal places
  }  
}
