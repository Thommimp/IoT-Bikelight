#pragma once
#ifndef BC66_H_
#define BC66_H_

// #define BC66_DEBUG 

#include <Arduino.h>
#include "charbuff.h"

extern HardwareSerial _bc66Serial;

// Why this scratch?
// The MCU (microcontroller) has different memory, in them the most
// the read only mem, the heap, the sram and the stack.
// The stack is limited, but very fast, it barely requires memory lookup
// , however, a lot of allocation makes the chipset overflow and panic.
// The heap is dangerous but big. It can become fragmented by poor memory
// safety, data leaks, etc.
// The SRAM is just there... Chilling, big enough, and limited to the scope
// we want. So I am allocating it in the SRAM.
static char _b66_scratch[MAX_CHARBUFF_SIZE] = {0};

static void BC66_debug(const char *fmt, ...) {
  #ifdef BC66_DEBUG
    va_list args;
    va_start(args, fmt);
    printf("[DEBUG] ");
    vprintf(fmt, args);

    va_end(args);
  #endif
}

static void BC66_printf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    printf("[BC66] ");
    vprintf(fmt, args);

    va_end(args);
}

static const char *BC66_AT_COMMAND_SOLICITED_SUBSTR = "AT";

/* Type of responses that you can get out of the library */
typedef short BC66_LibReturnCode;
const BC66_LibReturnCode BC66_LibOk = 0;
const BC66_LibReturnCode BC66_LibError = -1;

typedef short BC66_OperationResult;
const BC66_OperationResult BC66_OK = 1;
const BC66_OperationResult BC66_ERROR = 0;

/*
  Responses out of the BC66 module.
  It is either a SRC or an URC. An URC is an unsolicited
  response, that will always be of the form +STAT : arg1,arg2, ...
  A SRC will be of the form ECHO\n[+STAT : arg1,arg2,...]\nOpResult.
  That middle STAT can be counted as a URC.
*/
enum BC66_ReplyType {
  SOLICITED_REPLY_CODE=0,
  UNSOLICITED_REPLY_CODE=1
};

struct BC66_UnsolicitedReply {
  char *stat;
  char* args[MAX_PARSED_SPLIT];
  int nargs;
};

struct BC66_SolicitedReply {
  char *echo;
  BC66_OperationResult result = BC66_ERROR;
};

/*
  Why this? For one it can save memory.
  Secondly, it can help us generalise a bit the responses we get out
  of a reply from the BC66.
*/
union BC66_Reply {
  BC66_UnsolicitedReply urc;
  BC66_SolicitedReply src;
};

/*
  Now we can either get the type URC or SRC and handle accordingly.
*/
struct BC66_Response {
  BC66_ReplyType type;
  BC66_Reply reply;
};

/* CPIN refers to whether the SIM is unblocked. */
enum CPIN_Status {
  OFF = 0,
  READY = 1
};

enum BC66TcpPortStatus {
  BC66_TCP_PORT_FAILED = -1,
  BC66_TCP_PORT_OPEN = 0
};

enum BC66MqttStatus {
  BC66_MQTT_INITIAL = 1,
  BC66_MQTT_CONNECTING = 2,
  BC66_MQTT_CONNECTED = 3,
  BC66_MQTT_DISCONNECTING =4
};

enum BC66MqttConnectionReturnCode {
  BC66_MQTT_CONNECTION_ACCEPTED = 0,
  BC66_MQTT_CONNECTION_REFUSED_PROTOCOL = 1,
  BC66_MQTT_CONNECTION_REFUSED_IDENTIFIER = 2,
  BC66_MQTT_CONNECTION_REFUSED_SERVER_UNAVAIL = 3,
  BC66_MQTT_CONNECTION_REFUSED_BAD_CRED = 4,
  BC66_MQTT_CONNECTION_REFUSED_NOT_AUTH = 5
};

enum BC66MqttResultCode {
  BC66_MQTT_ACK_RECEIVED = 0,
  BC66_MQTT_PACKET_RETRANSMISSION = 1, // What ?
  BC66_MQTT_FAILED_TO_SEND = 2
};

enum BC66_RadioStatus {
  BC66_RADIO_OFF = 0,
  BC66_RADIO_ON = 1
};

static const char* BC66MqttResultCode_String(BC66MqttResultCode code) {
  switch (code) {
    case BC66_MQTT_ACK_RECEIVED: return "BC66_MQTT_ACK_RECEIVED";
    case BC66_MQTT_PACKET_RETRANSMISSION: return "BC66_MQTT_PACKET_RETRANSMISSION";
    case BC66_MQTT_FAILED_TO_SEND: return "BC66_MQTT_FAILED_TO_SEND";
    default: return "UNKNOWN";
  };
}

static const char* BC66MqttConnectionReturnCode_String(BC66MqttConnectionReturnCode code) {
  switch (code) {
    case BC66_MQTT_CONNECTION_ACCEPTED: return "BC66_MQTT_CONNECTION_ACCEPTED";
    case BC66_MQTT_CONNECTION_REFUSED_PROTOCOL: return "BC66_MQTT_CONNECTION_REFUSED_PROTOCOL";
    case BC66_MQTT_CONNECTION_REFUSED_IDENTIFIER: return "BC66_MQTT_CONNECTION_REFUSED_IDENTIFIER";
    case BC66_MQTT_CONNECTION_REFUSED_SERVER_UNAVAIL: return "BC66_MQTT_CONNECTION_REFUSED_SERVER_UNAVAIL";
    case BC66_MQTT_CONNECTION_REFUSED_BAD_CRED: return "BC66_MQTT_CONNECTION_REFUSED_BAD_CRED";
    case BC66_MQTT_CONNECTION_REFUSED_NOT_AUTH: return "BC66_MQTT_CONNECTION_REFUSED_NOT_AUTH";
    default: return "UNKNOWN";
  };
}

static const char* BC66MqttStatus_String(BC66MqttStatus status) {
  switch (status) {
    case BC66_MQTT_INITIAL: return "BC66_MQTT_INITIAL";
    case BC66_MQTT_CONNECTING: return "BC66_MQTT_CONNECTING";
    case BC66_MQTT_CONNECTED: return "BC66_MQTT_CONNECTED";
    case BC66_MQTT_DISCONNECTING: return "BC66_MQTT_DISCONNECTING";
    default: return "UNKNOWN";
  };
}

static const char* BC66TcpPortStatus_String(BC66TcpPortStatus status) {
  switch (status) {
    case BC66_TCP_PORT_FAILED: return "BC66_TCP_PORT_FAILED";
    case BC66_TCP_PORT_OPEN: return "BC66_TCP_PORT_OPEN";
    default: return "UNKNOWN";
  };
}

static const char* CPIN_Status_String(CPIN_Status status) {
  switch (status) {
    case OFF: return "OFF";
    case READY: return "READY";
    default: return "UNKNOWN";
  };
}

static const char* BC66RadioStatus_String(BC66_RadioStatus status) {
  switch (status) {
    case BC66_RADIO_OFF: return "BC66_RADIO_OFF";
    case BC66_RADIO_ON: return "BC66_RADIO_ON";
    default: return "UNKNOWN";
  };
}

typedef struct BC66MqttContext {
  int tcpPort;
  BC66TcpPortStatus tcpStatus = BC66TcpPortStatus::BC66_TCP_PORT_FAILED;
  BC66MqttStatus mqttStatus = BC66MqttStatus::BC66_MQTT_DISCONNECTING;
  BC66MqttConnectionReturnCode opReturnCode;
  BC66MqttResultCode mqttComSatus;
  char *topics[MAX_PARSED_SPLIT];
  bool subscribed[MAX_PARSED_SPLIT];
  int nsuscribed = 0;
  char last_received[MAX_CHARBUFF_SIZE];
  int len_last_received = 0;
} BC66MqttContext;


typedef struct BC66Context {
  BC66_RadioStatus radio = BC66_RadioStatus::BC66_RADIO_OFF;
  CPIN_Status cpin = CPIN_Status::OFF; 
  bool hasIP;
  BC66MqttContext mqtt;
} BC66Context;

int BC66_sendCommand(
  const char *cmd,
  size_t cmdLen,
  char *response,
  size_t responseSize,
  int max_delay_time,
  const char *terminators[]
);

int BC66_sanitizePaylaod(
  char *cmd,
  size_t cmdLen,
  char *sanitized,
  size_t sanitizedSize
);

int BC66_sanitizeResponse(
  char *response,
  size_t responseSize,
  char *output,
  size_t outputSize
);

int BC66_handleCommand(BC66Context *ctx, char *cmd, int ATlen, int max_delay_time, const char *terminators[]);
int BC66_getSrc(BC66Context *ctx, BC66_Response replies[MAX_PARSED_SPLIT], BC66_SolicitedReply *src);
int BC66_parseResponse(BC66Context *ctx, char *parsed[MAX_PARSED_SPLIT], int nsplit, BC66_Response replies[MAX_PARSED_SPLIT]);
void BC66_handleURCs(BC66Context *ctx, BC66_Response parse[MAX_PARSED_SPLIT], int repliesSize); 

int BC66_AT(BC66Context *ctx); 
int BC66_CFUN(BC66Context *ctx, int mode);
int BC66_CCLK(BC66Context *ctx);
int BC66_ATCGPADDR(BC66Context *ctx);
int BC66_ATQMTOPEN_QUERY(BC66Context *ctx); 
int BC66_ATQMTOPEN(BC66Context *ctx, int tcp_id, const char *broker, int port);
int BC66_ATQMTCLOSE(BC66Context *ctx, int tcp_id);
int BC66_ATQMTCONN(BC66Context *ctx, int tcp_id, const char *client_id);
int BC66_ATQMTCONN_QUERY(BC66Context *ctx);
int BC66_ATQMTDISC(BC66Context *ctx, int tcp_id);
int BC66_ATQMTSUB(BC66Context *ctx, int tcp_id, int sub_msg_id, const char *sub_topic, int sub_qos);
int BC66_ATQMTPUB(BC66Context *ctx,int tcp_id, int pub_msg_id, int pub_qos, int retain, const char *pub_topic, char *payload);

int BC66_readFromSerial(char *response, size_t responseSize, int timeout, const char *terminators[]);
char BC66_readCharBlocking(int timeout);

#endif // BC66_H_