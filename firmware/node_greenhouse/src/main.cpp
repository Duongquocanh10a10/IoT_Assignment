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
// Node 1: YoloUNO (ESP32-S3) — Smart Greenhouse Field Node
// Technology mapping:
//   - T02: SHT20 Industrial Sensor via Modbus RS485
//   - T06: 2-way ESP-NOW communication with Vision/Bridge Node
//   - T07: Local Webserver (ESPAsyncWebServer + LittleFS)
// Follow docs/INSTRUCTIONS.md (Stage 1 -> Stage 2) to implement modules.
// ==============================================================================

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("[Node1-YoloUNO] Booting Smart Greenhouse Field Node...");
    // TODO Stage 1: Init RS485 Modbus (SHT20), BH1750 (I2C), Soil ADC, Relays
    // TODO Stage 2: Init Wi-Fi STA (sync channel), ESP-NOW peer, Local Webserver (T07)
}

void loop() {
    // TODO Stage 1/2: Periodic sensor reading, ESP-NOW telemetry TX, failsafe auto-off
    delay(1000);
}
