#pragma once
#include <stdint.h>

// ==============================================================================
// Shared ESP-NOW Binary Protocol (T06)
// Keep identical between `node_greenhouse` and `node_vision_bridge`!
// ==============================================================================

enum MsgType : uint8_t {
    MSG_TELEMETRY = 0x01,  // Field Node -> Bridge -> Gateway
    MSG_COMMAND   = 0x02,  // Gateway -> Bridge -> Field Node
    MSG_ACK       = 0x03   // Field Node -> Bridge -> Gateway (for RPC latency benchmark)
};

enum ControlMode : uint8_t {
    MODE_AUTO   = 0,
    MODE_MANUAL = 1
};

typedef struct __attribute__((packed)) {
    uint8_t  msg_type;
    uint8_t  node_id;
    uint32_t seq_id;
    uint32_t uptime_ms;
    float    temperature;
    float    humidity;
    float    lux;
    uint8_t  soil_moisture;
    uint8_t  pump_state;
    uint8_t  fan_state;
    uint8_t  led_state;
    uint8_t  mode;
    uint8_t  sensor_status;
} TelemetryPacket;

typedef struct __attribute__((packed)) {
    uint8_t  msg_type;
    uint8_t  target_node;
    uint32_t cmd_id;
    uint8_t  actuator;       // 1=PUMP, 2=FAN, 3=LED, 4=BUZZER, 5=MODE
    uint8_t  value;          // 0=OFF/AUTO, 1=ON/MANUAL
    uint16_t duration_sec;
} CommandPacket;

typedef struct __attribute__((packed)) {
    uint8_t  msg_type;
    uint8_t  node_id;
    uint32_t cmd_id;
    uint8_t  status;
    uint8_t  pump_state;
    uint8_t  fan_state;
    uint8_t  led_state;
    uint8_t  mode;
} AckPacket;
