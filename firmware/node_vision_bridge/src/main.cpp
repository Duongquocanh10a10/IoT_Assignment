#include <Arduino.h>
#include "protocol.h"
// Copy `include/config.example.h` to `include/config.h` before building!
#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
  #warning "Using config.example.h — create include/config.h with real local settings!"
#endif

// ==============================================================================
// Node 2: ESP32-S3 DevKit Camera — Vision & ESP-NOW Bridge Node
// Technology mapping:
//   - T06: 2-way ESP-NOW receiver/transmitter <-> USB-UART JSON bridge to PC Gateway
//   - T09 (capture source): Lightweight HTTP /capture JPEG endpoint for Gateway AI
// Follow docs/INSTRUCTIONS.md (Stage 1 -> Stage 2) to implement modules.
// ==============================================================================

void setup() {
    Serial.begin(GATEWAY_SERIAL_BAUD);
    delay(1000);
    Serial.println("{\"event\":\"boot\",\"node\":\"vision_bridge\"}");
    // TODO Stage 1: Print STA MAC address, init OV2640 camera, verify /capture JPEG
    // TODO Stage 2: Init Wi-Fi STA (sync channel), ESP-NOW callback -> Serial JSON line
}

void loop() {
    // TODO Stage 2: Read newline-delimited JSON commands from Serial -> send ESP-NOW CommandPacket
    delay(10);
}
