#include <Arduino.h>
#include "BC66.h"
#include "charbuff.h"

const char *terminators_basic[] = {"\r\nOK\r\n", "\r\nERROR\r\n", nullptr};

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
  const char *terminators[] = {"\r\n+QMTPUB:", nullptr}; 
  return BC66_handleCommand(ctx, _b66_scratch, ATLen, 41000, terminators_basic);
}

int BC66_ATQMTOPEN_QUERY(BC66Context *ctx) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTOPEN?");
  if (ATLen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATLen, 76000, terminators_basic);
}

int BC66_ATQMTCONN_QUERY(BC66Context *ctx) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTCONN?");
  if (ATLen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATLen, 11000, terminators_basic);
}

int BC66_ATCGPADDR(BC66Context *ctx) {
  int ATLen = sprintf(_b66_scratch, "AT+CGPADDR=1");
  if (ATLen < 0) return BC66_LibError;

  /*
    In their manual they mention about 300 ms to reply, however
    I don't trust them, it is not their first time, times do not match.
  */
  return BC66_handleCommand(ctx, _b66_scratch, ATLen, 1000, terminators_basic);
}

int BC66_ATQMTOPEN(BC66Context *ctx, int tcp_id, const char *broker, int port) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTOPEN=%d,\"%s\",%d", tcp_id, broker, port);
  if (ATLen < 0) return BC66_LibError;

  const char *terminators[] = {"\r\n+QMTOPEN:", nullptr};
  return BC66_handleCommand(ctx, _b66_scratch, ATLen, 76000, terminators);
}

int BC66_ATQMTCLOSE(BC66Context *ctx, int tcp_id) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTCLOSE=%d", tcp_id);
  if (ATLen < 0) return BC66_LibError;

  const char *terminators[]= {"\r\n+QMTCLOSE:", nullptr};
  return BC66_handleCommand(ctx, _b66_scratch, ATLen, 500, terminators);
}

int BC66_ATQMTCONN(BC66Context *ctx, int tcp_id, const char *client_id) {
  sprintf(_b66_scratch, "AT+QMTCONN=%d,\"%s\"", tcp_id, client_id);
  int ATLen = safe_strlen(_b66_scratch, sizeof(_b66_scratch));
  if (ATLen < 0) return BC66_LibError;

  const char *terminators[] = {"\r\n+QMTCONN:", nullptr};
  return BC66_handleCommand(ctx, _b66_scratch, ATLen, 11000, terminators);
}

int BC66_ATQMTDISC(BC66Context *ctx, int tcp_id) {
  int ATLen = sprintf(_b66_scratch, "AT+QMTDISC=%d", tcp_id);
  if (ATLen < 0) return BC66_LibError;

  const char *terminators[] = {"\r\n+QMTDISC:", nullptr};
  return BC66_handleCommand(ctx, _b66_scratch, ATLen, 500, terminators);
}

int BC66_ATQMTSUB(BC66Context *ctx, int tcp_id, int msg_id, const char *sub_topic, int sub_qos) {
  int ATlen = sprintf(_b66_scratch, "AT+QMTSUB=%d,%d,\"%s\",%d", tcp_id, msg_id, sub_topic, sub_qos);
  if (ATlen < 0) return BC66_LibError;

  const char *terminators[] = {"\r\n+QMTSUB:", nullptr};
  return BC66_handleCommand(ctx, _b66_scratch, ATlen, 41000, terminators);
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

  return BC66_handleCommand(ctx, _b66_scratch, cfunLen, 86000, terminators_basic);
}

int BC66_CCLK(BC66Context *ctx) {
  int cclkLen = sprintf ( 
    _b66_scratch,
    "AT+CCLK?"
  );

  // The copying to the _b66scratch was not possible.
  if (cclkLen < 0 || cclkLen >= (int)sizeof(_b66_scratch)) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, cclkLen, 500, terminators_basic);
}

int BC66_AT(BC66Context *ctx) {
  BC66_debug("AT command\n");
  int ATlen = sprintf(_b66_scratch, "AT");
  if (ATlen < 0) return BC66_LibError;

  return BC66_handleCommand(ctx, _b66_scratch, ATlen, 500, terminators_basic);
}

int BC66_handleCommand(BC66Context *ctx, char *cmd, int ATlen, int max_delay_time, const char *terminators[]) {
  int len = BC66_sendCommand(_b66_scratch, ATlen, _b66_scratch, sizeof(_b66_scratch), max_delay_time, terminators);
  // We can treat len as an error if this is a negative number.
  if (len < 0) return -1;

  /*
    After command has been sent AND read, then we need to parse them as 
    possible responses. Since all of these lines must be separated by \r\n
    characters, in BC66_sendCommand we invoke BC66_sanitizeResponse and thus
    clean \r characters, then we can split and create an slice of possible
    responses.
  */
  char *parsed[MAX_PARSED_SPLIT];
  const char *delimeters = "\n";
  len = split(_b66_scratch, delimeters, parsed);
  if (len < 2) return -1;

  /*
    Once splitted, we parse them into actual responses that will either be
    URCs or SRCs.
  */
  BC66_Response replies[MAX_PARSED_SPLIT] = {};
  int nreplies = BC66_parseResponse(ctx, parsed, len, replies);
  if (nreplies < 1) return -1;

  /*
    Most of the commands return URCs of the form +<STAT>: arg1, arg2, ...
    since we don't actually know fully which to expect and when passive
    URCs such as +QMTRECV will apear, we need to handle them generically
    and work ontop of a "context" object that holds the state of the BC66 comm.
  */
  BC66_handleURCs(ctx, replies, nreplies);

  /*
    Although URCs exists, we need to be sure that there exists an SRC in the
    actual payloads, as those are needed to handle if the BC66 ended with an
    error or not.
  */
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
  for (int i = 0; i < nReplies; i++) {
    if (parsed[i].type != BC66_ReplyType::UNSOLICITED_REPLY_CODE) continue;
    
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
    else if (strcmp(parsed[i].reply.urc.stat, "+QMTRECV") == 0) {
      if (parsed[i].reply.urc.nargs != 4) {
        BC66_printf("QMTRECV struct does not look right.\n");
        continue;
      }

      strcpy(ctx->mqtt.last_received, parsed[i].reply.urc.args[3]);
      ctx->mqtt.len_last_received = strlen(ctx->mqtt.last_received);

    }
    else if (strcmp(parsed[i].reply.urc.stat, "+QMTSUB") == 0) {
      
    }
    else {
      BC66_printf("Unsupported URC %s\n", parsed[i].reply.urc.stat );
    }
  }
}

int BC66_sendCommand(
  const char *cmd,
  size_t cmdLen,
  char *response,
  size_t responseSize,
  int max_delay_time,
  const char *terminators[]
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

  BC66_printf("Payload %d bytes: %s", bytes, _b66_scratch);

  /*
    We want to write the command, and wait for a response.
    Problems: URCs, more specifically the +QRECV from the MQTT.
  */
  _bc66Serial.write(_b66_scratch, bytes);
  delay(300);
  int responseLength = BC66_readFromSerial(
    _b66_scratch, sizeof(_b66_scratch), max_delay_time, terminators);
  if (responseLength < 0)return BC66_LibError;

  responseLength = BC66_sanitizeResponse(
    _b66_scratch, sizeof(_b66_scratch), response, responseSize);
  /*
   Fails because it either break with -1 or because actually no response
   was found.
  */
  if (responseLength <= 0) return BC66_LibError;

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
      response, responseLength, output, outputSize, '\r');
    if (responseLength < 0) return -1;

    // responseLength = chrReplace(
    //   _b66_scratch,
    //   sizeof(_b66_scratch),
    //   output,
    //   outputSize,
    //   '\n', '/'
    // );

    // if (responseLength < 0) { 
    //   BC66_debug("Replacing new line got some error.\n");
    //   return -1;
    // }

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

int BC66_readFromSerial(char *response, size_t responseSize, int timeout,  const char *terminators[]) {
  if (!response || responseSize == 0) return -1;

  // Clear the _b66_scratch buffer by setting all bytes to 0
  memset(_b66_scratch, 0, sizeof(_b66_scratch));

  int responseLength = 0;
  long startTime = millis();
  long now = startTime;
  bool terminated = false;
  /*
    The machine must be block until either we have been able to read as much
    data as the response buffer can hold or until the timeout specified by
    quectel can be trusted to end.
  */
  while(
    now - startTime < timeout
    && responseLength < MAX_CHARBUFF_SIZE
    && !terminated
  ) {
    /*
      The UART buffer has at least one byte to read from the buffer.
      It should be read. It is necessary to trust that the timeout
      will be more than enough to handle the late URCs.
    */
    while (_bc66Serial.available() > 0) 
      _b66_scratch[responseLength++] = _bc66Serial.read();
    
    if (responseLength > 1) {
      for (int i = 0; terminators[i]; i++)
        if (strstr(_b66_scratch, terminators[i]))
          terminated = true;
    }

    now = millis();
  }
  /*
    @HACK: we actually don't have anything in the buffer,
    reason ? I truly don't know, sometimes this works like a mystery.
  */
  if (responseLength < 1) return BC66_LibError; 
  BC66_debug(
    "Reading from UART to BC66 %d bytes %s\n", responseLength, _b66_scratch);
  /*
    If everything went right, we want to save the response into the
    response buffer from the _b66_scratch buffer. Since we are not sure
    that the sizes of the response buffer and the internal scratch
    buffer can hold up the same size, if by any chanche the response
    length read is longer, then we are in big trouble to overflow. 
  */
  if (responseLength > responseSize) return -1;
  strncpy(response, _b66_scratch, responseLength);
  // Only if we can allocate more space.
  if (responseLength < responseSize)
    response[responseLength++] = '\0';

  return responseLength;
}

char BC66_readCharBlocking(int timeout) {
  int start = millis();
  while(millis() - start < timeout) {
    if (_bc66Serial.available() > 0)
      return _bc66Serial.read();
  }
  return -1;
}

int BC66_parseResponse(BC66Context *ctx, char *parsed[MAX_PARSED_SPLIT], int nsplit, BC66_Response replies[MAX_PARSED_SPLIT]) {
  char *parts[MAX_PARSED_SPLIT];
  int cuts = 0, nreplies = 0;
  // Let's assume that we will have one SRC. And only always ONE SRC. Never more.
  BC66_SolicitedReply src;
  /* @HACK: I can't truly articulate why. */
  src.echo = NULL;

  /*
    For every single possible response, we must categorise it. This means that
    either we found an URC (those that start with +) or we are in a part of an
    SRC.

    This is some sort of conflict, because the BC66 chip will reply with an
    answer that may not be any type of response, specifically after a RESET.

    However, due to lack of time and resources on this project, we will take
    this with a lightness and pray we don't break if this happens.
  */
  BC66_Response response = {};
  for (int i = 0;i < nsplit && i < MAX_PARSED_SPLIT; i++) {
    BC66_debug("idx=%d, parsed=%s \n", i, parsed[i]);
    // First let's get the URCs.
    if (parsed[i][0] == '+') {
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
  // If a SRC was formed, then we want to add it into the replies.
  if (src.echo != NULL) {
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