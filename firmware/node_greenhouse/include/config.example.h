#pragma once
#include <stdint.h>

// ==============================================================================
// Copy this file to `config.h` and fill in your local credentials.
// NEVER commit `config.h` to GitHub.
// ==============================================================================

// 1. Wi-Fi (MUST be the same Wi-Fi network/channel as Node 2 Vision Bridge)
#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"

// 2. ESP-NOW Peer MAC Address (MAC of Node 2 - ESP32-S3 Vision Bridge)
// Run Stage 1 MAC print sketch on Node 2 to obtain this value.
static const uint8_t BRIDGE_MAC_ADDR[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// 3. Pinout Mapping on YoloUNO (ESP32-S3) — verify against your board silkscreen
#define PIN_RS485_RX            18   // UART1 RX <- RS485 TXD
#define PIN_RS485_TX            17   // UART1 TX -> RS485 RXD
// #define PIN_RS485_DE_RE      -1   // Set GPIO pin only if using manual MAX485 (not auto-direction)

#define PIN_I2C_SDA             11   // BH1750 / OLED SDA (check YoloUNO Grove I2C pins)
#define PIN_I2C_SCL             12   // BH1750 / OLED SCL

#define PIN_SOIL_MOISTURE_ADC   1    // Analog input from Capacitive Soil Sensor v1.2
#define PIN_RELAY_PUMP          5    // Relay CH1: Water Pump
#define PIN_RELAY_FAN           6    // Relay CH2: Cooling Fan
#define PIN_BUZZER              7    // Active Buzzer
#define PIN_NEOPIXEL            45   // Onboard RGB LED on YoloUNO (verify silkscreen)

// 4. SHT20 Modbus RS485 Configuration (T02)
#define SHT20_MODBUS_SLAVE_ID   1
#define SHT20_MODBUS_BAUDRATE   9600

// 5. Capacitive Soil Moisture Calibration (measure in dry air vs submerged water)
#define SOIL_ADC_DRY            3200
#define SOIL_ADC_WET            1400

// 6. Sampling & Safety Defaults
#define TELEMETRY_INTERVAL_MS   5000
#define LOCAL_WEBSERVER_PORT    80
#define DEFAULT_TEMP_HIGH_C     35.0f
#define DEFAULT_SOIL_LOW_PCT    40
