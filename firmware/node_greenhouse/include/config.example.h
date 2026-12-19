#pragma once
#include <stdint.h>

// ==============================================================================
// Copy this file to `config.h` and fill in your local settings.
// NEVER commit `config.h` to GitHub.
// ==============================================================================

// 1. Wi-Fi (Stage 2+ — MUST match Node 2 Vision Bridge for ESP-NOW channel sync)
//    If left as placeholder, Node 1 automatically connects to Node 2's SoftAP
//    (`Greenhouse_CAM_Test` / `12345678`) so both share Wi-Fi Channel 1 out of the box!
#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"
#define FALLBACK_BRIDGE_SSID    "Greenhouse_CAM_Test"
#define FALLBACK_BRIDGE_PASS    "12345678"
#define FALLBACK_LOCAL_AP_SSID  "Greenhouse_Node1_Local"
#define FALLBACK_LOCAL_AP_PASS  "12345678"

// 2. ESP-NOW Peer MAC Address (MAC of Node 2 - ESP32-S3 N16R8 CAM)
// Obtained from Node 2 Serial Monitor during Stage 1 bring-up.
static const uint8_t BRIDGE_MAC_ADDR[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// 3. Pinout Mapping on OhStem YoloUNO (ESP32-S3)
//    Arduino header reference: A0=GPIO1, D2=GPIO5, D3=GPIO6, D4=GPIO7,
//    D5=GPIO8, D6=GPIO9, D7=GPIO10, I2C SDA=GPIO11, SCL=GPIO12,
//    NeoPixel=GPIO45, LED_BUILTIN(D13)=GPIO48.
#define PIN_RS485_RX            18   // D9 (GPIO18) -> Module RS485 RXD (XY-017/XY-485 straight-through)
#define PIN_RS485_TX            17   // D8 (GPIO17) -> Module RS485 TXD (XY-017/XY-485 straight-through)
#define PIN_RS485_DE_RE         -1   // -1 for auto-direction XY-017/XY-485; set GPIO if manual MAX485

#define PIN_I2C_SDA             11   // YoloUNO Grove I2C SDA (Optional OLED SSD1306)
#define PIN_I2C_SCL             12   // YoloUNO Grove I2C SCL (Optional OLED SSD1306)

#define PIN_SOIL_MOISTURE_ADC   1    // A0 (GPIO1 / ADC1_CH0 — OhStem Soil Moisture Grove A0-A1)
#define PIN_LIGHT_ADC           2    // A1 (GPIO2 / ADC1_CH1 — OhStem Light Sensor GL5528 Grove A1-A2)
#define PIN_RELAY_PUMP          6    // D3 (GPIO6) -> Grove D3-D4 Relay (Water Pump)
#define PIN_RELAY_FAN           3    // A2 (GPIO3) -> Grove A2-A3 Relay (Cooling Fan, primary SIG)
#define PIN_RELAY_FAN_ALT       4    // A3 (GPIO4) -> Grove A2-A3 secondary pin (mirrors Fan so both Grove wiring orders work)
#define PIN_BUZZER              5    // D2  (GPIO5)  -> Active Buzzer 5V
#define PIN_RELAY_LED           48   // D13 (GPIO48) -> 3-pin Relay IN/SIG (External LED Vin)
#define LED_RELAY_ACTIVE_LOW    1    // 1 = Active-LOW (LOW=ON), 0 = Active-HIGH (HIGH=ON, e.g. KY-019)

// TFT SPI 1.8" 128x160 (ST7735) — uses free pins D5, D6, D7, D10, D11, D12
#define TFT_ENABLED             1
#define PIN_TFT_SCK             8    // D5  (GPIO8)  -> TFT SCK / SCL
#define PIN_TFT_MOSI            9    // D6  (GPIO9)  -> TFT SDA / MOSI
#define PIN_TFT_RST             10   // D7  (GPIO10) -> TFT RES / RST
#define PIN_TFT_DC              21   // D10 (GPIO21) -> TFT DC / A0 / RS
#define PIN_TFT_CS              38   // D11 (GPIO38) -> TFT CS
#define PIN_TFT_BLK             47   // D12 (GPIO47) -> TFT BLK / LED (or wire directly to 3V3)
#define TFT_ROTATION            1    // 1 = Landscape 160x128 (use 3 to rotate 180 deg)

// Set to 1 if your 2-channel 5V relay module is Active-LOW (most opto-isolated modules)
#define RELAY_ACTIVE_LOW        1

// 4. SHT20 Industrial Modbus RS485 Configuration (T02) — Power: DC 5V-30V
#define SHT20_MODBUS_SLAVE_ID   1
#define SHT20_MODBUS_BAUDRATE   9600

// 5. Analog Sensor Calibration (measure raw values in Stage 1)
//    OhStem Soil Moisture (Grove Analog A0-A1): dry in air (~0) -> submerged in water (~3200)
#define SOIL_ADC_DRY            0
#define SOIL_ADC_WET            3200
//    OhStem Light Sensor GL5528 (Grove Analog A1-A2): dark (covered) vs bright light
#define LIGHT_ADC_DARK          0
#define LIGHT_ADC_BRIGHT        4095

// 6. Sampling & Safety Defaults
#define TELEMETRY_INTERVAL_MS   3000
#define MAX_PUMP_RUN_SEC        15   // Hardware failsafe so 5V submersible pump never runs dry
#define LOCAL_WEBSERVER_PORT    80
#define DEFAULT_TEMP_HIGH_C     35.0f
#define DEFAULT_SOIL_LOW_PCT    40
#define DEFAULT_LIGHT_LOW_PCT   30   // Auto-ON LED Relay when light_pct < 30% (OFF at >= +10% hysteresis)
