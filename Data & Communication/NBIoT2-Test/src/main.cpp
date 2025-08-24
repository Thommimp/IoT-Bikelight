#include <Arduino.h>
#include <IPAddress.h>
#include <ArduinoJson.h>

#include "nb2iot.h"
#include "BC66.h"
#include "charbuff.h"

static const int TCP_ID = 0;
static const char *MQTT_broker = "broker.emqx.io";
static const int MQTT_PORT = 1883;
static const char *MQTT_client_id = "Group_2_34346_MQTT_client_id";
static const int MQTT_sub_msg_id = 1;
static const int MQTT_pub_msg_id = 0;
static const char *MQTT_sub_topic = "Group_2_34346_MQTT_sub_topic";
static const int MQTT_sub_qos = 2;
static const int MQTT_pub_qos = 0;
static const int MQTT_retain = 0;
static const char *MQTT_pub_topic = "Group_2_34346_MQTT_pub_topic";
static const char *MQTT_payload = "Manolo";

static bool subscribed = false;

static char buffer[MAX_CHARBUFF_SIZE];

HardwareSerial _bc66Serial(2);

BC66Context ctx;

void setup() {
  Serial.begin(115200);

  // put your setup code here, to run once:
  _bc66Serial.begin(115200, SERIAL_8N1, 16, 17);

  BC66_ATCGPADDR(&ctx); 
  BC66_CFUN(&ctx, 0);
  delay(1000);
  BC66_CFUN(&ctx, 1);
  // Probe if there is anything in the buffer.

  int err = BC66_ATCGPADDR(&ctx); 
  if (err < 0) return;
}

void loop() {
  int err;

  // put your main code here, to run repeatedly:
  delay(2000);
  
  if (!ctx.hasIP) {
    int err = BC66_ATCGPADDR(&ctx); 
    if (err < 0) return;
  }
  
  // We need to probe the TCP port.
  err = BC66_ATQMTOPEN_QUERY(&ctx); 
  if (err < 0) return;

  /*
    Let's try to establish a connection. First, if we are not
    already connected or connecting.
  */
  if (
    ctx.mqtt.tcpStatus == BC66TcpPortStatus::BC66_TCP_PORT_FAILED
    && ctx.hasIP
  ) {
    err = BC66_ATQMTOPEN(&ctx, 0, MQTT_broker, MQTT_PORT);
    if (err < 0) {
      Serial.printf("Could not open TCP port.\n");
    }  
  }

  err = BC66_ATQMTCONN_QUERY(&ctx);
  if (err < 0) return;

  if (
    ctx.mqtt.mqttStatus != BC66MqttStatus::BC66_MQTT_CONNECTED
    && ctx.mqtt.mqttStatus != BC66MqttStatus::BC66_MQTT_CONNECTING
    && ctx.mqtt.tcpStatus == BC66TcpPortStatus::BC66_TCP_PORT_OPEN
  ) {
    err = BC66_ATQMTCONN(&ctx, ctx.mqtt.tcpPort, MQTT_client_id);
    if (err < 0) {
      Serial.printf("Could not connect MQTT.\n");
      BC66_ATQMTDISC(&ctx, 0);
      BC66_ATQMTCLOSE(&ctx, 0);
    } 
  }

  if (ctx.mqtt.mqttStatus == BC66MqttStatus::BC66_MQTT_CONNECTED && !subscribed) {
    err = BC66_ATQMTSUB(&ctx, 0, 1, MQTT_sub_topic, MQTT_sub_qos);
    if (err < 0) {
      Serial.printf("Could not register to topic=%s.\n", MQTT_sub_topic);
    } else {
      subscribed = true;
    }
  }

  if (ctx.mqtt.mqttStatus == BC66MqttStatus::BC66_MQTT_CONNECTED) {
    char jsonOutput[MAX_CHARBUFF_SIZE];
    JsonDocument doc;
    doc["latitude"] = 48.9999;
    doc["longitude"] = 48.9999;
    doc["battery"] = 10;
    serializeJson(doc, jsonOutput);
    Serial.printf("%s\n", jsonOutput);
    err = BC66_ATQMTPUB(&ctx, TCP_ID, MQTT_pub_msg_id, MQTT_pub_qos, MQTT_retain, MQTT_pub_topic, jsonOutput);
  }
}