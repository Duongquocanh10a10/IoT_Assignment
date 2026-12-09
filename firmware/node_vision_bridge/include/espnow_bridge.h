#pragma once
#include <Arduino.h>
#include "protocol.h"

struct BridgeStats {
    bool     ready;
    uint32_t rx_telemetry;
    uint32_t rx_ack;
    uint32_t last_seq_id;
    uint32_t missed_packets;
    uint32_t tx_cmd_total;
    uint32_t tx_cmd_ok;
    uint32_t tx_cmd_fail;
    uint32_t last_rx_ms;
    bool     has_last_telemetry;
    TelemetryPacket last_telemetry;
};

bool initEspNowBridge();
void processEspNowBridge();
bool sendEspNowCommand(uint8_t targetNode, uint32_t cmdId, uint8_t actuator, uint8_t value, uint16_t durationSec);
void handleSerialCommandJson(const String& line);
BridgeStats getBridgeStats();
void printBridgeStats();
