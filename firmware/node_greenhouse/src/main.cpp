#include <Arduino.h>
#include <WiFi.h>
#include "protocol.h"
#include "sensors.h"
#include "actuators.h"

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

// ==============================================================================
// Node 1: YoloUNO (ESP32-S3) — Stage 1 Hardware Bring-Up & Sensor/Actuator Test
//   - T02: Industrial SHT20 Modbus RS485 (DC 5V-30V)
//   - Auxiliary: BH1750 (I2C), Capacitive Soil Moisture v1.2 (ADC)
//   - Actuators: Relay CH1 (Pump), Relay CH2 (Fan), Buzzer, NeoPixel RGB
//   - Prints Wi-Fi STA MAC address needed for Stage 2 ESP-NOW (T06)
// ==============================================================================

static bool g_autoPoll = true;
static uint32_t g_lastPollMs = 0;

static void printMacAddress() {
    WiFi.mode(WIFI_STA);
    uint8_t mac[6];
    WiFi.macAddress(mac);
    Serial.printf("\n[Node1 MAC] String : %02X:%02X:%02X:%02X:%02X:%02X\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    Serial.printf("[Node1 MAC] C-Array: {0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X}\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    Serial.println("  -> Copy C-Array above into `firmware/node_vision_bridge/include/config.h` (FIELD_NODE_MAC_ADDR).");
}

static void printHelp() {
    Serial.println("\n================ STAGE 1 TEST MENU (YoloUNO) ================");
    Serial.println("  [r] Read all sensors once (SHT20 RS485 + Light GL5528 + Soil ADC)");
    Serial.println("  [a] Toggle auto-poll every 3s (currently " + String(g_autoPoll ? "ON" : "OFF") + ")");
    Serial.println("  [d] Run SHT20 Modbus RS485 register diagnostic (FC04/FC03)");
    Serial.println("  [i] Run I2C bus scanner");
    Serial.println("  [p] Scan all Analog Grove pins (A0=G1, A1=G2, A2=G3, A3=G4)");
    Serial.println("  [m] Print Wi-Fi STA MAC address (for Stage 2 ESP-NOW)");
    Serial.println("  [1] Toggle PUMP Relay (CH1, auto-off safety 10s)");
    Serial.println("  [2] Toggle FAN  Relay (CH2)");
    Serial.println("  [3] Test BUZZER beep");
    Serial.println("  [4] Cycle NeoPixel RGB / Grow LED (R -> G -> B -> Grow -> Off)");
    Serial.println("  [0] ALL ACTUATORS OFF");
    Serial.println("  [h] Show this menu");
    Serial.println("=============================================================");
}

static void handleSerialCommand(char c) {
    ActuatorState st = getActuatorState();
    switch (c) {
        case 'r':
        case 'R':
            printSensorReading(readAllSensors());
            break;
        case 'a':
        case 'A':
            g_autoPoll = !g_autoPoll;
            Serial.printf("[Stage1] Auto-poll -> %s\n", g_autoPoll ? "ON" : "OFF");
            break;
        case 'd':
        case 'D':
            runSHT20Diagnostic();
            break;
        case 'i':
        case 'I':
            scanI2CBus();
            break;
        case 'p':
        case 'P':
            scanAdcPins();
            break;
        case 'm':
        case 'M':
            printMacAddress();
            break;
        case '1':
            setPump(!st.pump, 10);
            break;
        case '2':
            setFan(!st.fan, 0);
            break;
        case '3':
            beepBuzzer(250);
            break;
        case '4':
            setGrowLed(st.led_mode + 1);
            break;
        case '0':
            allActuatorsOff();
            break;
        case 'h':
        case 'H':
        case '?':
            printHelp();
            break;
        default:
            break;
    }
}

void setup() {
    Serial.begin(115200);
    // Give Native USB CDC time to enumerate on Windows
    uint32_t t0 = millis();
    while (!Serial && (millis() - t0 < 2500)) {
        delay(10);
    }

    Serial.println("\n============================================================");
    Serial.println(" SMART GREENHOUSE — NODE 1 (YoloUNO ESP32-S3) — STAGE 1 TEST");
    Serial.printf(" Chip: %s | Flash: %u MB | PSRAM: %u KB\n",
                  ESP.getChipModel(),
                  ESP.getFlashChipSize() / (1024 * 1024),
                  ESP.getPsramSize() / 1024);
    Serial.println("============================================================");

    printMacAddress();
    initActuators();
    initSensors();
    scanI2CBus();

    // Quick visual boot indicator on NeoPixel (Green -> Off)
    setGrowLed(2);
    delay(300);
    setGrowLed(0);

    printHelp();
    printSensorReading(readAllSensors());
    g_lastPollMs = millis();
}

void loop() {
    updateActuatorTimers();

    while (Serial.available()) {
        char c = static_cast<char>(Serial.read());
        if (c != '\n' && c != '\r') {
            handleSerialCommand(c);
        }
    }

    if (g_autoPoll && (millis() - g_lastPollMs >= TELEMETRY_INTERVAL_MS)) {
        g_lastPollMs = millis();
        printSensorReading(readAllSensors());
    }
}
