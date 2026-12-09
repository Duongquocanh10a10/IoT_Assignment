#pragma once
#include <stdint.h>

// ==============================================================================
// Shared ESP-NOW Binary Protocol (T06)
// Keep identical between `node_greenhouse` and `node_vision_bridge`!
// Max ESP-NOW payload = 250 bytes. Structs below are < 40 bytes.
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
    uint8_t  msg_type;       // MSG_TELEMETRY
    uint8_t  node_id;        // 1 = Greenhouse_Node1
    uint32_t seq_id;         // Monotonically increasing counter for Packet Loss (%) measurement
    uint32_t uptime_ms;      // Sender millis() for latency / drift tracking
    float    temperature;    // SHT20 RS485 (°C)
    float    humidity;       // SHT20 RS485 (%RH)
    float    lux;            // BH1750 (Lux)
    uint8_t  soil_moisture;  // Capacitive sensor (0-100%)
    uint8_t  pump_state;     // 0 = OFF, 1 = ON
    uint8_t  fan_state;      // 0 = OFF, 1 = ON
    uint8_t  led_state;      // 0 = OFF, 1 = ON
    uint8_t  mode;           // MODE_AUTO / MODE_MANUAL
    uint8_t  sensor_status;  // Bitmask: bit0=SHT20_OK, bit1=BH1750_OK, bit2=SOIL_OK
} TelemetryPacket;

typedef struct __attribute__((packed)) {
    uint8_t  msg_type;       // MSG_COMMAND
    uint8_t  target_node;    // 1 = Greenhouse_Node1
    uint32_t cmd_id;         // Correlates with CoreIOT RPC request_id & latency measurement
    uint8_t  actuator;       // 1=PUMP, 2=FAN, 3=LED, 4=BUZZER, 5=MODE
    uint8_t  value;          // 0=OFF/AUTO, 1=ON/MANUAL
    uint16_t duration_sec;   // Optional auto-off duration (0 = stay until next command)
} CommandPacket;

typedef struct __attribute__((packed)) {
    uint8_t  msg_type;       // MSG_ACK
    uint8_t  node_id;        // 1 = Greenhouse_Node1
    uint32_t cmd_id;         // Echoed from CommandPacket
    uint8_t  status;         // 0 = OK, 1 = ERROR
    uint8_t  pump_state;
    uint8_t  fan_state;
    uint8_t  led_state;
    uint8_t  mode;
} AckPacket;
