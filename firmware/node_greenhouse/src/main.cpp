#include <Arduino.h>
#include <WiFi.h>
#include "protocol.h"
#include "sensors.h"
#include "actuators.h"
#include "espnow_node.h"
#include "local_webserver.h"
#include "tft_display.h"

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

#ifndef FALLBACK_BRIDGE_SSID
  #define FALLBACK_BRIDGE_SSID   "Greenhouse_CAM_Test"
  #define FALLBACK_BRIDGE_PASS   "12345678"
#endif
#ifndef FALLBACK_LOCAL_AP_SSID
  #define FALLBACK_LOCAL_AP_SSID "Greenhouse_Node1_Local"
  #define FALLBACK_LOCAL_AP_PASS "12345678"
#endif

#ifndef DEFAULT_LIGHT_LOW_PCT
  #define DEFAULT_LIGHT_LOW_PCT  30
#endif

// ==============================================================================
// Node 1: YoloUNO (ESP32-S3) — Stage 2 Field Sensor & Actuator Node
//   - T02: Industrial SHT20 Modbus RS485 + OhStem GL5528 Light + OhStem Soil
//   - T06: 2-Way ESP-NOW telemetry TX & command RX + ACK TX with Node 2 Bridge
//   - T07: Local Webserver (LittleFS offline dashboard + REST control API)
// ==============================================================================

static bool g_autoPoll = true;
static uint32_t g_lastPollMs = 0;
static uint32_t g_lastTftSyncMs = 0;
static uint32_t g_lastAutoPumpMs = 0;
static SensorReading g_latestReading{};
static uint8_t g_mode = MODE_AUTO;
static ControlThresholds g_thresholds = {DEFAULT_TEMP_HIGH_C, DEFAULT_SOIL_LOW_PCT, DEFAULT_LIGHT_LOW_PCT};

static String getActiveIpString() {
    return (WiFi.status() == WL_CONNECTED)
        ? WiFi.localIP().toString()
        : WiFi.softAPIP().toString();
}

static void syncTftScreen(bool forceRedraw = false) {
    updateTftDisplay(g_latestReading, getActuatorState(), g_mode,
                     g_thresholds, getEspNowStats(), getActiveIpString(), forceRedraw);
}

static void printMacAddress() {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    Serial.printf("[Node1 MAC] String : %02X:%02X:%02X:%02X:%02X:%02X\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    Serial.printf("[Node1 MAC] C-Array: {0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X}\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static bool tryConnectWiFi(const char* ssid, const char* pass, uint32_t timeoutMs) {
    if (!ssid || strlen(ssid) == 0 || strcmp(ssid, "YOUR_WIFI_SSID") == 0) {
        return false;
    }
    Serial.printf("[WiFi] Connecting to '%s'...", ssid);
    WiFi.begin(ssid, pass);
    uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - t0 < timeoutMs)) {
        delay(350);
        Serial.print(".");
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WiFi] Connected! IP=%s | CH=%d | RSSI=%d dBm\n",
                      WiFi.localIP().toString().c_str(), WiFi.channel(), WiFi.RSSI());
        return true;
    }
    WiFi.disconnect(false);
    return false;
}

static void initWiFiForEspNow() {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false); // Keep Wi-Fi + ESP-NOW latency low & responsive

    // 1. Primary home/lab Wi-Fi STA (matches Node 2 when configured)
    if (tryConnectWiFi(WIFI_SSID, WIFI_PASSWORD, 10000)) {
        return;
    }
    // 2. Auto-join Node 2's fallback SoftAP so both share Wi-Fi Channel 1 automatically
    //    Assign fixed IP 192.168.4.20 so Node 1 Dashboard URL never shifts with DHCP order!
    Serial.println("[WiFi] Primary SSID unavailable — trying Node 2 SoftAP '" FALLBACK_BRIDGE_SSID "'...");
    WiFi.config(IPAddress(192, 168, 4, 20), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
    if (tryConnectWiFi(FALLBACK_BRIDGE_SSID, FALLBACK_BRIDGE_PASS, 8000)) {
        return;
    }
    WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
    // 3. Standalone Local AP fallback on Channel 1 (so T07 Local Webserver still works offline)
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(FALLBACK_LOCAL_AP_SSID, FALLBACK_LOCAL_AP_PASS, 1);
    Serial.printf("[WiFi] Standalone Local AP started: SSID='%s', PASS='%s', IP=%s (CH 1)\n",
                  FALLBACK_LOCAL_AP_SSID, FALLBACK_LOCAL_AP_PASS,
                  WiFi.softAPIP().toString().c_str());
}

static void runLocalAutoFailsafe(const SensorReading& r);

static void onLocalControlChanged() {
    if (g_mode == MODE_AUTO) {
        runLocalAutoFailsafe(g_latestReading);
    }
    // Push immediate telemetry snapshot over ESP-NOW & sync TFT when user toggles locally
    sendTelemetryPacket(g_latestReading, g_mode);
    syncTftScreen();
}

static void runLocalAutoFailsafe(const SensorReading& r) {
    if (g_mode != MODE_AUTO) return;

    ActuatorState act = getActuatorState();
    // 1. Hysteresis cooling fan control on SHT20 temperature (ON >= temp_high_c, OFF <= temp_high_c - 2.0 C)
    if (r.sht20_ok) {
        if (!act.fan && r.temperature >= g_thresholds.temp_high_c) {
            Serial.printf("[AUTO] Temp %.1f C >= %.1f C -> Fan ON\n", r.temperature, g_thresholds.temp_high_c);
            setFan(true, 0);
        } else if (act.fan && r.temperature <= (g_thresholds.temp_high_c - 2.0f)) {
            Serial.printf("[AUTO] Temp %.1f C <= %.1f C -> Fan OFF\n", r.temperature, g_thresholds.temp_high_c - 2.0f);
            setFan(false, 0);
        }
    }

    // 2. Hysteresis LED Relay control on GL5528 light % (ON < light_low_pct, OFF >= light_low_pct + 10%)
    if (r.light_ok) {
        uint8_t lightOffPct = (g_thresholds.light_low_pct <= 85)
                                  ? static_cast<uint8_t>(g_thresholds.light_low_pct + 10)
                                  : 95;
        if (!act.led && r.light_pct < g_thresholds.light_low_pct) {
            Serial.printf("[AUTO] Light %u%% < %u%% -> LED Relay ON\n",
                          r.light_pct, g_thresholds.light_low_pct);
            setGrowLed(1);
        } else if (act.led && r.light_pct >= lightOffPct) {
            Serial.printf("[AUTO] Light %u%% >= %u%% -> LED Relay OFF\n",
                          r.light_pct, lightOffPct);
            setGrowLed(0);
        }
    }

    // 3. Soil moisture pulse watering (max once every 60s when below threshold)
    uint32_t now = millis();
    if (r.soil_ok && !act.pump && r.soil_pct < g_thresholds.soil_low_pct) {
        if (g_lastAutoPumpMs == 0 || (now - g_lastAutoPumpMs >= 60000UL)) {
            g_lastAutoPumpMs = now;
            Serial.printf("[AUTO] Soil %u%% < %u%% -> Pump ON (5s safety pulse)\n",
                          r.soil_pct, g_thresholds.soil_low_pct);
            setPump(true, 5);
        }
    }
}

static void processEspNowCommand(const CommandPacket& cmd) {
    Serial.printf("[ESP-NOW RX CMD] cmd_id=%lu | actuator=%u | val=%u | dur=%us\n",
                  static_cast<unsigned long>(cmd.cmd_id),
                  cmd.actuator, cmd.value, cmd.duration_sec);

    uint8_t status = 0;
    switch (cmd.actuator) {
        case 1: // PUMP
            g_mode = MODE_MANUAL;
            setPump(cmd.value != 0, cmd.duration_sec);
            break;
        case 2: // FAN
            g_mode = MODE_MANUAL;
            setFan(cmd.value != 0, cmd.duration_sec);
            break;
        case 3: // LED
            g_mode = MODE_MANUAL;
            setGrowLed(cmd.value);
            break;
        case 4: // BUZZER
            beepBuzzer(cmd.duration_sec > 0 ? cmd.duration_sec * 100 : 250);
            break;
        case 5: // MODE (0=AUTO, 1=MANUAL)
            g_mode = (cmd.value == 0) ? MODE_AUTO : MODE_MANUAL;
            Serial.printf("[ESP-NOW] Mode -> %s\n", g_mode == MODE_AUTO ? "AUTO" : "MANUAL");
            if (g_mode == MODE_AUTO) {
                runLocalAutoFailsafe(g_latestReading);
            }
            break;
        default:
            status = 1;
            break;
    }

    bool ackOk = sendAckPacket(cmd.cmd_id, status, g_mode);
    Serial.printf("[ESP-NOW TX ACK] cmd_id=%lu | status=%u | sent=%s\n",
                  static_cast<unsigned long>(cmd.cmd_id), status, ackOk ? "OK" : "FAIL");
    syncTftScreen();
}

static void printNetworkAndEspNow() {
    EspNowStats st = getEspNowStats();
    float loss = (st.tx_total > 0) ? (100.0f * st.tx_fail / st.tx_total) : 0.0f;
    String ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
    Serial.printf("\n[Network ] SSID=%s | IP=http://%s/ | CH=%d | RSSI=%d dBm\n",
                  (WiFi.status() == WL_CONNECTED) ? WiFi.SSID().c_str() : FALLBACK_LOCAL_AP_SSID,
                  ip.c_str(), WiFi.channel(),
                  (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0);
    Serial.printf("[ESP-NOW ] Ready=%s | TX=%lu | OK=%lu | Fail=%lu (Loss=%.1f%%) | RX_Cmds=%lu\n",
                  st.ready ? "YES" : "NO",
                  static_cast<unsigned long>(st.tx_total),
                  static_cast<unsigned long>(st.tx_ok),
                  static_cast<unsigned long>(st.tx_fail),
                  loss,
                  static_cast<unsigned long>(st.rx_cmds));
}

static void runEspNowBurstTest() {
    Serial.println("\n[ESP-NOW Burst] Sending 20 telemetry packets (100ms apart)...");
    for (int i = 0; i < 20; i++) {
        sendTelemetryPacket(g_latestReading, g_mode);
        delay(100);
    }
    delay(200);
    printNetworkAndEspNow();
}

static void printHelp() {
    Serial.println("\n============== STAGE 2 MENU (YoloUNO — T02/T06/T07) ==============");
    Serial.println("  [r] Read all sensors & send 1 ESP-NOW telemetry packet");
    Serial.println("  [a] Toggle auto-poll + ESP-NOW TX (" + String(g_autoPoll ? "ON" : "OFF") + ")");
    Serial.println("  [w] Show Wi-Fi IP, Local Webserver URL & ESP-NOW stats");
    Serial.println("  [b] ESP-NOW burst test (send 20 packets to measure packet loss)");
    Serial.println("  [o] Toggle AUTO / MANUAL mode (currently " + String(g_mode == MODE_AUTO ? "AUTO" : "MANUAL") + ")");
    Serial.println("  [d] SHT20 Modbus RS485 diagnostic | [i] I2C scan | [p] ADC A0-A3 scan");
    Serial.println("  [t] Cycle TFT ST7735 color/tab profile (BLACK/GREEN/RED)");
    Serial.println("  [m] Print Node 1 MAC address");
    Serial.println("  [1] Pump (10s) | [2] Fan | [3] Buzzer | [4] LED Relay (D13) | [0] ALL OFF");
    Serial.println("==================================================================");
}

static void handleSerialCommand(char c) {
    ActuatorState st = getActuatorState();
    switch (c) {
        case 'r':
        case 'R':
            g_latestReading = readAllSensors();
            printSensorReading(g_latestReading);
            sendTelemetryPacket(g_latestReading, g_mode);
            break;
        case 'a':
        case 'A':
            g_autoPoll = !g_autoPoll;
            Serial.printf("[Stage2] Auto-poll & ESP-NOW TX -> %s\n", g_autoPoll ? "ON" : "OFF");
            break;
        case 'w':
        case 'W':
            printNetworkAndEspNow();
            break;
        case 'b':
        case 'B':
            runEspNowBurstTest();
            break;
        case 'o':
        case 'O':
            g_mode = (g_mode == MODE_AUTO) ? MODE_MANUAL : MODE_AUTO;
            Serial.printf("[Stage2] Mode -> %s\n", g_mode == MODE_AUTO ? "AUTO" : "MANUAL");
            if (g_mode == MODE_AUTO) {
                runLocalAutoFailsafe(g_latestReading);
            }
            sendTelemetryPacket(g_latestReading, g_mode);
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
        case 't':
        case 'T':
            cycleTftTabProfile();
            syncTftScreen(true);
            break;
        case 'm':
        case 'M':
            printMacAddress();
            break;
        case '1':
            g_mode = MODE_MANUAL;
            setPump(!st.pump, 10);
            sendTelemetryPacket(g_latestReading, g_mode);
            break;
        case '2':
            g_mode = MODE_MANUAL;
            setFan(!st.fan, 0);
            sendTelemetryPacket(g_latestReading, g_mode);
            break;
        case '3':
            beepBuzzer(250);
            break;
        case '4':
            g_mode = MODE_MANUAL;
            setGrowLed(st.led ? 0 : 1);
            sendTelemetryPacket(g_latestReading, g_mode);
            break;
        case '0':
            g_mode = MODE_MANUAL;
            allActuatorsOff();
            sendTelemetryPacket(g_latestReading, g_mode);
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
    uint32_t t0 = millis();
    while (!Serial && (millis() - t0 < 2500)) {
        delay(10);
    }

    Serial.println("\n============================================================");
    Serial.println(" SMART GREENHOUSE — NODE 1 (YoloUNO) — STAGE 2 (T02/T06/T07)");
    Serial.printf(" Chip: %s | Flash: %u MB\n",
                  ESP.getChipModel(), ESP.getFlashChipSize() / (1024 * 1024));
    Serial.println("============================================================");

    initActuators();
    initSensors();
    initWiFiForEspNow();
    printMacAddress();
    initEspNowNode();
    initLocalWebserver(&g_latestReading, &g_mode, &g_thresholds, onLocalControlChanged);

    // Initialize TFT AFTER Wi-Fi + ESP-NOW radio startup so the 3.3V TX calibration
    // current spike never browns out / resets the ST7735 controller!
    delay(300);
    initTftDisplay();

    // Keep LED Relay cleanly OFF at startup (avoid unnecessary relay click on boot)
    setGrowLed(0);

    printHelp();
    g_latestReading = readAllSensors();
    runLocalAutoFailsafe(g_latestReading);
    printSensorReading(g_latestReading);
    sendTelemetryPacket(g_latestReading, g_mode);
    syncTftScreen(true);
    g_lastPollMs = millis();
    g_lastTftSyncMs = millis();
}

void loop() {
    updateActuatorTimers();
    handleLocalWebserver();

    if (hasPendingEspNowCommand()) {
        CommandPacket cmd = popPendingEspNowCommand();
        processEspNowCommand(cmd);
    }

    while (Serial.available()) {
        char c = static_cast<char>(Serial.read());
        if (c != '\n' && c != '\r') {
            handleSerialCommand(c);
            syncTftScreen();
        }
    }

    if (g_autoPoll && (millis() - g_lastPollMs >= TELEMETRY_INTERVAL_MS)) {
        g_latestReading = readAllSensors();
        runLocalAutoFailsafe(g_latestReading);
        printSensorReading(g_latestReading);
        bool ok = sendTelemetryPacket(g_latestReading, g_mode);
        EspNowStats st = getEspNowStats();
        Serial.printf("[ESP-NOW TX] seq=%lu | queued=%s | ok=%lu fail=%lu\n",
                      static_cast<unsigned long>(st.seq_id),
                      ok ? "YES" : "NO",
                      static_cast<unsigned long>(st.tx_ok),
                      static_cast<unsigned long>(st.tx_fail));
        syncTftScreen();
        g_lastPollMs = millis();
    }

    if (millis() - g_lastTftSyncMs >= 250) {
        g_lastTftSyncMs = millis();
        syncTftScreen();
    }
}
