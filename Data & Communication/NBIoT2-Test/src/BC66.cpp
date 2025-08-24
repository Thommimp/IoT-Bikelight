#include <Arduino.h>
#include "BC66.h"
#include "charbuff.h"

int BC66_ATQMTPUB(BC66Context *ctx,int tcp_id, int pub_msg_id, int pub_qos, int retain, const char *pub_topic, char *payload) {
  int ATLen = sprintf(_b66_scratch,
    "AT+QMTPUB=%d,%d,%d,%d,\"%s\",\"%s\"",
    tcp_id,
    pub_msg_id,
    pub_qos,
    retain,
    pub_topic,
    payload
  );
  if (ATLen < 0) return BC66_LibError;
  
  return BC66_handleCommand(ctx, _b66_scratch, ATLen);
}

int BC66_ATQMTOPEN_QUERY(BC66Context *ctx) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTOPEN?");
  if (ATLen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATLen);
}

int BC66_ATQMTCONN_QUERY(BC66Context *ctx) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTCONN?");
  if (ATLen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATLen);
}

int BC66_ATCGPADDR(BC66Context *ctx) {
  int ATLen = sprintf(_b66_scratch, "AT+CGPADDR=1");
  if (ATLen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATLen);
}

int BC66_ATQMTOPEN(BC66Context *ctx, int tcp_id, const char *broker, int port) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTOPEN=%d,\"%s\",%d", tcp_id, broker, port);
  if (ATLen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATLen);
}

int BC66_ATQMTCLOSE(BC66Context *ctx, int tcp_id) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTCLOSE=%d", tcp_id);
  if (ATLen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATLen);
}

int BC66_ATQMTCONN(BC66Context *ctx, int tcp_id, const char *client_id) {
  sprintf(_b66_scratch, "AT+QMTCONN=%d,\"%s\"", tcp_id, client_id);
  int ATLen = safe_strlen(_b66_scratch, sizeof(_b66_scratch));
  if (ATLen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATLen);
}

int BC66_ATQMTDISC(BC66Context *ctx, int tcp_id) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTDISC=%d", tcp_id);
  if (ATLen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATLen);
}

int BC66_ATQMTSUB(BC66Context *ctx, int tcp_id, int msg_id, const char *sub_topic, int sub_qos) {
  int ATlen = sprintf(_b66_scratch, "AT+QMTSUB=%d,%d,\"%s\",%d", tcp_id, msg_id, sub_topic, sub_qos);
  if (ATlen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATlen);
}

int BC66_ATQMTPUB(BC66Context *ctx, int tcp_id, int msg_id, int pub_qos, int retain, char pub_topic, char payload) {
  int ATlen = sprintf(_b66_scratch, "AT+QMTPUB=%d,%d,%d,%d,\"%s\",\"%s\"", tcp_id, msg_id, pub_qos, retain, pub_topic, payload);
  if (ATlen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATlen);
}

int BC66_CFUN(BC66Context *ctx, int mode) {
  BC66_debug("CFUN command %d mode\n", mode);
  int cfunLen = sprintf ( 
    _b66_scratch,
    "AT+CFUN=%d",
    mode
  );

  // The copying to the _b66scratch was not possible.
  if (cfunLen < 0 || cfunLen >= (int)sizeof(_b66_scratch)) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, cfunLen);
}

int BC66_AT(BC66Context *ctx) {
  BC66_debug("AT command\n");
  int ATlen = sprintf(_b66_scratch, "AT");
  if (ATlen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATlen);
}

int BC66_handleCommand(BC66Context *ctx, char *cmd, int ATlen) {
  int len = BC66_sendCommand(_b66_scratch, ATlen, _b66_scratch, sizeof(_b66_scratch));
  // We can treat len as an error if this is a negative number.
  if (len < 0) return -1;

  char *parsed[MAX_PARSED_SPLIT];
  len = split(_b66_scratch, "/", parsed);
  if (len < 2) return -1;

  BC66_Response replies[MAX_PARSED_SPLIT] = {};
  int nreplies = BC66_parseResponse(ctx, parsed, len, replies);
  if (nreplies < 1) return -1;

  BC66_handleURCs(ctx, replies, nreplies);

  BC66_SolicitedReply src;
  if (BC66_getSrc(ctx, replies, &src) != 0) {
    BC66_printf("No SRC was found in the replies. There must be some issue.\n");
    return -1;
  }

  if (src.result == BC66_ERROR) {
    BC66_printf("SRC replied with ERROR.\n");
    return -1;
  }

  return BC66_LibOk;
}

void BC66_handleURCs(BC66Context *ctx, BC66_Response parsed[MAX_PARSED_SPLIT], int nReplies) {
  BC66_debug("Handling %d possible URCs.\n", nReplies);
  for (int i = 0; i < nReplies; i++) {
    if (parsed[i].type != BC66_ReplyType::UNSOLICITED_REPLY_CODE) continue;
    BC66_debug("idx=%d, stat=%s.\n", i, parsed[i].reply.urc.stat);
    
    if (strcmp(parsed[i].reply.urc.stat, "+IP") == 0) {
      if (parsed[i].reply.urc.nargs < 1) {
        BC66_printf("Uh oh! Some error parsing the +IP command.\n");
        continue;
      } 
      Serial.printf("Changed IP to %s\n", parsed[i].reply.urc.args[0]);
      ctx->hasIP = true;

    }
    else if (strcmp(parsed[i].reply.urc.stat, "+CPIN") == 0) {
      CPIN_Status status = CPIN_Status::OFF;
      if (strcmp(parsed[i].reply.urc.args[0], "READY") == 0) { 
        BC66_debug("SIM status READY\n");
        status = CPIN_Status::READY;
      };  
      ctx->cpin = status;

    } else if (strcmp(parsed[i].reply.urc.stat, "+QMTOPEN") == 0) {
      if (parsed[i].reply.urc.nargs < 2) continue;

      ctx->mqtt.tcpPort = atoi(parsed[i].reply.urc.args[0]);
      ctx->mqtt.tcpStatus = BC66TcpPortStatus(atoi(parsed[i].reply.urc.args[1]));
      BC66_printf("Changed tcpPort=%d, tcpStatus=%s\n",
        ctx->mqtt.tcpPort,
        BC66TcpPortStatus_String(ctx->mqtt.tcpStatus)
      );

    } else if (strcmp(parsed[i].reply.urc.stat, "+QMTSTAT") == 0) {
      if (parsed[i].reply.urc.nargs < 2) continue;

      ctx->mqtt.tcpPort = atoi(parsed[i].reply.urc.args[0]);
      ctx->mqtt.tcpStatus = BC66TcpPortStatus(-1);
      ctx->mqtt.mqttStatus = BC66MqttStatus::BC66_MQTT_INITIAL;
      BC66_printf("Changed tcpPort=%d, tcpStatus=%s, mqttStatus=%s\n",
        ctx->mqtt.tcpPort,
        BC66TcpPortStatus_String(ctx->mqtt.tcpStatus),
        BC66MqttStatus_String(ctx->mqtt.mqttStatus)
      );

    } else if (strcmp(parsed[i].reply.urc.stat, "+QMTCONN") == 0) {
      if (parsed[i].reply.urc.nargs == 2) {
        ctx->mqtt.tcpPort = atoi(parsed[i].reply.urc.args[0]);
        ctx->mqtt.mqttStatus = BC66MqttStatus(atoi(parsed[i].reply.urc.args[1]));
        BC66_printf("Changed tcpPort=%d, mqttStatus=%s\n",
          ctx->mqtt.tcpPort,
          BC66MqttStatus_String(ctx->mqtt.mqttStatus)
        );

      } else if (parsed[i].reply.urc.nargs == 3) {
        ctx->mqtt.tcpPort = atoi(parsed[i].reply.urc.args[0]);
        ctx->mqtt.mqttComSatus = BC66MqttResultCode(atoi(parsed[i].reply.urc.args[1]));
        ctx->mqtt.opReturnCode = BC66MqttConnectionReturnCode(atoi(parsed[i].reply.urc.args[2]));
        BC66_printf("Changed tcpPort=%d, mqttComStatus=%s, opReturnCode=%s\n",
          ctx->mqtt.tcpPort,
          BC66MqttResultCode_String(ctx->mqtt.mqttComSatus),
          BC66MqttConnectionReturnCode_String(ctx->mqtt.opReturnCode)
        );

      } else {
        BC66_printf("Uh Oh! QMTCONN response struct does not look right.\n");
      }
    } else if (strcmp(parsed[i].reply.urc.stat, "+CGPADDR") == 0) {
      if (parsed[i].reply.urc.nargs != 2) {
        ctx->hasIP = false;
        continue;
      }

      BC66_debug("Set the IP Address at %s\n", parsed[i].reply.urc.args[1]);
      ctx->hasIP = true;
    }
    else if (strcmp(parsed[i].reply.urc.stat, "+QMTCLOSE") == 0) {
      if (parsed[i].reply.urc.nargs != 2) {
        BC66_printf("QMTCLOSE struct does not look right.\n");
        continue;
      }

      ctx->mqtt.tcpPort = atoi(parsed[i].reply.urc.args[0]);
      ctx->mqtt.tcpStatus = BC66TcpPortStatus(atoi(parsed[i].reply.urc.args[1]));
      ctx->mqtt.mqttStatus = BC66MqttStatus::BC66_MQTT_DISCONNECTING;
      BC66_printf("Changed tcpPort=%d, tcpStatus=%s\n",
        ctx->mqtt.tcpPort,
        BC66TcpPortStatus_String(ctx->mqtt.tcpStatus)
      );
    } 
    else if (strcmp(parsed[i].reply.urc.stat, "+QMTDISC") == 0) {
      if (parsed[i].reply.urc.nargs != 2) {
        BC66_printf("QMTDISC struct does not look right.\n");
        continue;
      }

      ctx->mqtt.tcpPort = atoi(parsed[i].reply.urc.args[0]);
      ctx->mqtt.tcpStatus = BC66TcpPortStatus(-1);
      ctx->mqtt.mqttStatus = BC66MqttStatus::BC66_MQTT_DISCONNECTING;
      BC66_printf("Changed tcpPort=%d, tcpStatus=%s\n",
        ctx->mqtt.tcpPort,
        BC66TcpPortStatus_String(ctx->mqtt.tcpStatus)
      );
    }
    else {
      Serial.printf("Unsupported URC %s\n", parsed[i].reply.urc.stat );
    }
  }
}

int BC66_sendCommand(
  const char *cmd,
  size_t cmdLen,
  char *response,
  size_t responseSize
) {

  if (!cmd || cmdLen == 0 || cmdLen > MAX_CHARBUFF_SIZE) {
    BC66_debug("cmd exceeds command buffer to send.\n");
    return BC66_LibError;
  }
    
  if (!response || responseSize == 0 || responseSize > MAX_CHARBUFF_SIZE ) {
    BC66_debug("response exceeds command buffer to recv.\n");
    return BC66_LibError;
  }

  // Prepare the payload by adding the new lines and the carrier return.
  int bytes = snprintf(
    _b66_scratch,
    sizeof(_b66_scratch),
    "%s\r\n",
    cmd
  );

  BC66_printf("Payload %d bytes: %s.\n", bytes, cmd);

  _bc66Serial.write(_b66_scratch, bytes);
  delay(3000);

  int responseLength = BC66_readFromSerial(response, responseSize);
  if (responseLength <= 0) return BC66_LibError;

  response[responseLength] = '\0';
  
  responseLength = BC66_sanitizeResponse(
    response, responseSize, response, responseSize);
  if (responseLength < 0) return BC66_LibError;

  BC66_printf("Received %d bytes (%s)\n", responseLength, response);
  return responseLength;
}

int BC66_sanitizeResponse(
  char *response,
  size_t responseSize,
  char *output,
  size_t outputSize
) {
    int responseLength = safe_strlen(response, responseSize);
    if (responseLength < 0) return -1;

    responseLength = ensureNullTerminated(
      response, responseLength, responseSize);
    if (responseLength < 0) return -1;

    responseLength = chrRemove(
      response, responseLength, _b66_scratch, sizeof(_b66_scratch), '\r');
    if (responseLength < 0) return -1;

    responseLength = chrReplace(
      _b66_scratch,
      sizeof(_b66_scratch),
      output,
      outputSize,
      '\n', '/'
    );

    if (responseLength < 0) { 
      BC66_debug("Replacing new line got some error.\n");
      return -1;
    }

    return responseLength;
}

int BC66_sanitizePaylaod(
  char *cmd,
  size_t cmdLen,
  char *sanitized,
  size_t sanitizedSize
) {
  if (!cmd || !sanitized) return -1;
  if (cmdLen == 0 || cmdLen > MAX_CHARBUFF_SIZE) return -1;
  if (sanitizedSize == 0 || sanitizedSize > MAX_CHARBUFF_SIZE) return -1;
  
  strncpy(sanitized, cmd, cmdLen);

  return ensureNullTerminated(sanitized, cmdLen, sanitizedSize);
}

int BC66_readFromSerial(char *response, size_t responseSize) {
  if (!response || responseSize == 0) return -1;

  int responseLength = 0;
  while (_bc66Serial.available() > 0 && responseLength < responseSize) {
    response[responseLength++] = _bc66Serial.read();

  }
  return responseLength;
}

int BC66_parseResponse(BC66Context *ctx, char *parsed[MAX_PARSED_SPLIT], int nsplit, BC66_Response replies[MAX_PARSED_SPLIT]) {
  char *parts[MAX_PARSED_SPLIT];
  int cuts = 0, nreplies = 0;
  // Let's assume that we will have one SRC. And only always ONE SRC. Never more.
  BC66_SolicitedReply src;

  BC66_Response response = {};
  for (int i = 0;i < nsplit && i < MAX_PARSED_SPLIT; i++) {
    BC66_debug("idx=%d, parsed=%s \n", i, parsed[i]);
    // First let's get the URCs.
    if (parsed[i][0] == '+') {
      BC66_debug("Found URC\n");
      cuts = split(parsed[i], ": ", parts);
      if (cuts < 2) continue;
      response.reply.urc.stat = parts[0]; 

      cuts = split(parts[1], ",", parts);
      if (cuts < 0) continue;

      // Copy all the args to the args buffer.
      for (int j = 0; j < cuts && j < MAX_PARSED_SPLIT; j++)
        response.reply.urc.args[j] = parts[j];
      
      // How many arguments are there.
      response.type = BC66_ReplyType::UNSOLICITED_REPLY_CODE;
      response.reply.urc.nargs = cuts;

      replies[nreplies++] = response;
    } else {
      /* Handle the ECHO part of a command or result. */
      if (strncmp(parsed[i], BC66_AT_COMMAND_SOLICITED_SUBSTR, strlen(BC66_AT_COMMAND_SOLICITED_SUBSTR)) == 0) {
        src.echo = parsed[i];
      } else if (strcmp(parsed[i], "OK") == 0) {
        src.result = BC66_OK;
      } else if (strcmp(parsed[i], "ERROR") == 0) {
        src.result = BC66_ERROR;
      }
      // For now i don't want to handle anything else.
    }
  }
  BC66_debug("Finalised parsing replies.\n");
  // If a SRC was formed, then we want to add it into the replies.
  if (src.echo != NULL) {
    BC66_debug("Adding SRC to the list of responses. (echo=%s, result=%d)\n",
      src.echo, src.result);
    response.type = BC66_ReplyType::SOLICITED_REPLY_CODE;
    response.reply.src = src;

    replies[nreplies++] = response;
  }

  return nreplies;
}

int BC66_getSrc(BC66Context *ctx, BC66_Response replies[MAX_PARSED_SPLIT], BC66_SolicitedReply *src) {
  // Iterate through the array of replies
  for (int i = 0; i < MAX_PARSED_SPLIT; i++) {
      // Check if the current response is a solicited reply (SRC)
      if (replies[i].type == BC66_ReplyType::SOLICITED_REPLY_CODE) {
          // Point to the SRC in the response
          *src = replies[i].reply.src;
          return 0; // SRC found
      }
  }

  // If no SRC is found, return -1
  return -1;
}