#pragma once
#include <stdint.h>

// ==============================================================================
// Copy this file to `config.h` and fill in your local credentials.
// NEVER commit `config.h` to GitHub.
// ==============================================================================

// 1. Wi-Fi STA (MUST match Node 1 YoloUNO in Stage 2+ so ESP-NOW shares channel)
//    If left as "YOUR_WIFI_SSID" or connection fails in Stage 1, the board
//    automatically starts a fallback SoftAP (`Greenhouse_CAM_Test` / `12345678`).
#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"

#define FALLBACK_AP_SSID        "Greenhouse_CAM_Test"
#define FALLBACK_AP_PASSWORD    "12345678"

// 2. ESP-NOW Peer MAC Address (MAC of Node 1 - YoloUNO)
// Obtained from Node 1 Serial Monitor during Stage 1 bring-up.
static const uint8_t FIELD_NODE_MAC_ADDR[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// 3. Camera HTTP Server Port (Gateway PC fetches GET http://<IP>:80/capture)
#define CAM_HTTP_PORT           80

// 4. Serial baudrate to PC IoT Gateway (use the UART/COM USB-C port on N16R8 CAM)
#define GATEWAY_SERIAL_BAUD     115200

// 5. Camera quality defaults (VGA 640x480 is optimal for YOLOv8n & low Wi-Fi airtime)
#define CAM_DEFAULT_FRAMESIZE   FRAMESIZE_VGA
#define CAM_DEFAULT_QUALITY     12       // 10 = higher quality, 20 = smaller file
#define CAM_XCLK_FREQ_HZ        10000000 // 10MHz is rock-solid for OV5640 / OV3660 / OV2640 on ESP32-S3

// 6. Camera DVP pinout for ESP32-S3 N16R8 CAM (16MB Flash, 8MB OPI PSRAM)
//    Matches CAMERA_MODEL_ESP32S3_EYE / Freenove ESP32-S3 WROOM CAM layout.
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
