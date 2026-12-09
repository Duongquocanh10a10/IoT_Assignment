#pragma once
#include <Arduino.h>
#include "protocol.h"
#include "sensors.h"

struct EspNowStats {
    bool     ready;
    uint32_t seq_id;
    uint32_t tx_total;
    uint32_t tx_ok;
    uint32_t tx_fail;
    uint32_t rx_cmds;
    uint8_t  channel;
};

bool initEspNowNode();
bool sendTelemetryPacket(const SensorReading& r, uint8_t mode);
bool sendAckPacket(uint32_t cmd_id, uint8_t status, uint8_t mode);
bool hasPendingEspNowCommand();
CommandPacket popPendingEspNowCommand();
EspNowStats getEspNowStats();
