#pragma once
#include <stdint.h>

// ==============================================================================
// Copy this file to `config.h` and fill in your local credentials.
// NEVER commit `config.h` to GitHub.
// ==============================================================================

// 1. Wi-Fi (MUST be identical to Node 1 YoloUNO so ESP-NOW shares the same channel)
#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"

// 2. ESP-NOW Peer MAC Address (MAC of Node 1 - YoloUNO)
// Run Stage 1 MAC print sketch on Node 1 to obtain this value.
static const uint8_t FIELD_NODE_MAC_ADDR[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// 3. Camera HTTP Capture Server Port (Gateway PC fetches GET http://<IP>:80/capture)
#define CAM_HTTP_PORT           80

// 4. Serial baudrate to PC IoT Gateway (USB-UART)
#define GATEWAY_SERIAL_BAUD     115200

// 5. Camera pinout for ESP32-S3 N16R8 CAM (16MB Flash, 8MB OPI PSRAM, OV3660 / OV5660)
// Note: esp_camera auto-detects OV3660 and OV5660 on this pinout.
// For OV3660, set `s->set_vflip(s, 1)` after esp_camera_init() if image is inverted;
// for OV5660, 10MHz-20MHz XCLK with VGA/SVGA + PSRAM works cleanly.
#define PWDN_GPIO_NUM          -1
#define RESET_GPIO_NUM         -1
#define XCLK_GPIO_NUM          15
#define SIOD_GPIO_NUM           4
#define SIOC_GPIO_NUM           5
#define Y9_GPIO_NUM            16
#define Y8_GPIO_NUM            17
#define Y7_GPIO_NUM            18
#define Y6_GPIO_NUM            12
#define Y5_GPIO_NUM            10
#define Y4_GPIO_NUM             8
#define Y3_GPIO_NUM             9
#define Y2_GPIO_NUM            11
#define VSYNC_GPIO_NUM          6
#define HREF_GPIO_NUM           7
#define PCLK_GPIO_NUM          13
