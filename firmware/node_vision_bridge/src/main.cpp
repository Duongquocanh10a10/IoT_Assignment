#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "protocol.h"
#include "camera_handler.h"
#include "camera_web_ui.h"
#include "espnow_bridge.h"

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

// ==============================================================================
// Node 2: ESP32-S3 N16R8 CAM — Stage 2 Vision & ESP-NOW Bridge Node
//   - T06: 2-Way ESP-NOW <-> USB-UART NDJSON Bridge (to/from PC IoT Gateway)
//   - T09 (capture source): OV5640 Camera Studio UI + GET /capture JPEG endpoint
// ==============================================================================

static WebServer server(CAM_HTTP_PORT);
static bool g_isApMode = false;
static String g_serialLine;
static uint32_t g_testCmdId = 1000;
static uint8_t g_testLedMode = 0;

static String getMacString() {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char buf[20];
    snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return String(buf);
}

static void printMacAndNetwork() {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    Serial.printf("\n[Node2 MAC] String : %02X:%02X:%02X:%02X:%02X:%02X\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    Serial.printf("[Node2 MAC] C-Array: {0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X}\n",
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);

    String ip = g_isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    Serial.printf("[Network  ] Mode=%s | IP=%s | Channel=%d | RSSI=%d dBm\n",
                  g_isApMode ? "SoftAP" : "STA", ip.c_str(), WiFi.channel(),
                  g_isApMode ? 0 : WiFi.RSSI());
    Serial.printf("[Endpoints] Studio UI: http://%s/ | Capture: http://%s/capture | Info: http://%s/info\n",
                  ip.c_str(), ip.c_str(), ip.c_str());
    printBridgeStats();
}

static void initWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    String ssid = String(WIFI_SSID);

    if (ssid.length() > 0 && ssid != "YOUR_WIFI_SSID") {
        Serial.printf("[WiFi] Connecting to STA SSID '%s'...", WIFI_SSID);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        uint32_t t0 = millis();
        while (WiFi.status() != WL_CONNECTED && (millis() - t0 < 12000)) {
            delay(400);
            Serial.print(".");
        }
        Serial.println();
        if (WiFi.status() == WL_CONNECTED) {
            g_isApMode = false;
            Serial.println("[WiFi] Connected in STA mode.");
            return;
        }
        Serial.println("[WiFi] STA connection timed out — starting fallback SoftAP on CH 1.");
    } else {
        Serial.println("[WiFi] Default placeholder SSID — starting fallback SoftAP on CH 1.");
    }

    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(FALLBACK_AP_SSID, FALLBACK_AP_PASSWORD, 1);
    g_isApMode = true;
    Serial.printf("[WiFi] SoftAP started: SSID='%s', PASS='%s', IP=%s (CH 1)\n",
                  FALLBACK_AP_SSID, FALLBACK_AP_PASSWORD, WiFi.softAPIP().toString().c_str());
}

static void handleRoot() {
    server.send_P(200, "text/html; charset=utf-8", CAMERA_WEB_UI_HTML);
}

static void handleCapture() {
    uint32_t captureMs = 0;
    camera_fb_t* fb = captureFreshFrame(captureMs);
    if (!fb) {
        server.send(503, "application/json", "{\"error\":\"camera_capture_failed\"}");
        return;
    }

    server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    server.sendHeader("X-Capture-Ms", String(captureMs));
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.setContentLength(fb->len);
    server.send(200, "image/jpeg", "");
    WiFiClient client = server.client();
    client.write(fb->buf, fb->len);

    esp_camera_fb_return(fb);
}

static void handleInfo() {
    CameraStatus st = getCameraStatus();
    BridgeStats bs = getBridgeStats();
    uint32_t expected = bs.rx_telemetry + bs.missed_packets;
    float lossPct = (expected > 0) ? (100.0f * bs.missed_packets / expected) : 0.0f;

    JsonDocument doc;
    doc["node"]              = "vision_bridge";
    doc["stage"]             = 2;
    doc["mac"]               = getMacString();
    doc["mode"]              = g_isApMode ? "AP" : "STA";
    doc["ip"]                = g_isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    doc["wifi_channel"]      = WiFi.channel();
    doc["rssi"]              = g_isApMode ? 0 : WiFi.RSSI();
    doc["camera_ok"]         = st.initialized;
    doc["sensor"]            = st.sensor_name;
    doc["last_capture_ms"]   = st.last_capture_ms;
    doc["last_frame_bytes"]  = st.last_frame_bytes;
    doc["last_width"]        = st.last_width;
    doc["last_height"]       = st.last_height;
    doc["flash_mb"]          = ESP.getFlashChipSize() / (1024 * 1024);
    doc["psram_kb"]          = ESP.getPsramSize() / 1024;
    doc["free_psram_kb"]     = ESP.getFreePsram() / 1024;
    doc["espnow_ready"]      = bs.ready;
    doc["espnow_rx_tele"]    = bs.rx_telemetry;
    doc["espnow_missed"]     = bs.missed_packets;
    doc["espnow_loss_pct"]   = round(lossPct * 100.0) / 100.0;
    doc["espnow_rx_ack"]     = bs.rx_ack;
    doc["espnow_tx_cmd"]     = bs.tx_cmd_total;

    String out;
    serializeJson(doc, out);
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "application/json", out);
}

static void handleStatus() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "application/json", getCameraStatusJson());
}

static void handleControl() {
    if (!server.hasArg("var") || !server.hasArg("val")) {
        server.send(400, "application/json", "{\"error\":\"missing var or val\"}");
        return;
    }
    bool ok = setCameraControl(server.arg("var"), server.arg("val").toInt());
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

static void testLocalCapture() {
    uint32_t ms = 0;
    camera_fb_t* fb = captureFreshFrame(ms);
    if (!fb) {
        Serial.println("[Camera Test] FAILED to grab frame.");
        return;
    }
    Serial.printf("[Camera Test] OK | %ux%u JPEG | %u bytes (%.1f KB) | %lu ms\n",
                  fb->width, fb->height, static_cast<unsigned>(fb->len),
                  fb->len / 1024.0f, static_cast<unsigned long>(ms));
    esp_camera_fb_return(fb);
}

static void handleSerialLine(String line) {
    line.trim();
    if (line.length() == 0) return;

    if (line.startsWith("{")) {
        handleSerialCommandJson(line);
        return;
    }

    if (line.length() == 1) {
        char c = line[0];
        if (c == 'm' || c == 'M') {
            printMacAndNetwork();
        } else if (c == 'c' || c == 'C') {
            testLocalCapture();
        } else if (c == 't' || c == 'T') {
            // Quick 2-way ESP-NOW test: toggle Node 1 RGB LED and expect ACK JSON back!
            g_testLedMode = (g_testLedMode == 0) ? 2 : ((g_testLedMode == 2) ? 4 : 0);
            uint32_t id = ++g_testCmdId;
            bool ok = sendEspNowCommand(1, id, 3, g_testLedMode, 0);
            Serial.printf("{\"type\":\"tx_cmd\",\"cmd_id\":%lu,\"actuator\":3,\"value\":%u,\"queued\":%s}\n",
                          static_cast<unsigned long>(id), g_testLedMode, ok ? "true" : "false");
        } else if (c == 'r' || c == 'R') {
            Serial.println("[System] Restarting...");
            delay(200);
            ESP.restart();
        }
    }
}

void setup() {
    Serial.begin(GATEWAY_SERIAL_BAUD);
    delay(800);

    Serial.println("\n============================================================");
    Serial.println(" SMART GREENHOUSE — NODE 2 (ESP32-S3 N16R8 CAM) — STAGE 2");
    Serial.printf(" Chip: %s | Flash: %u MB | PSRAM: %u KB\n",
                  ESP.getChipModel(),
                  ESP.getFlashChipSize() / (1024 * 1024),
                  ESP.getPsramSize() / 1024);
    Serial.println("============================================================");

    initWiFi();
    initCameraModule();
    initEspNowBridge();
    testLocalCapture();
    printMacAndNetwork();

    server.on("/",        HTTP_GET, handleRoot);
    server.on("/capture", HTTP_GET, handleCapture);
    server.on("/info",    HTTP_GET, handleInfo);
    server.on("/status",  HTTP_GET, handleStatus);
    server.on("/control", HTTP_GET, handleControl);
    server.begin();

    g_serialLine.reserve(256);
    Serial.println("\n[Serial Menu] [m]=MAC/Stats | [c]=Cam Test | [t]=ESP-NOW Toggle Node1 LED | [r]=Restart");
    Serial.println("              Or paste JSON cmd: {\"type\":\"cmd\",\"target_node\":1,\"cmd_id\":1,\"actuator\":\"pump\",\"value\":1,\"duration_sec\":5}");
}

void loop() {
    server.handleClient();
    processEspNowBridge();

    while (Serial.available()) {
        char ch = static_cast<char>(Serial.read());
        if (ch == '\n' || ch == '\r') {
            if (g_serialLine.length() > 0) {
                handleSerialLine(g_serialLine);
                g_serialLine = "";
            }
        } else if (g_serialLine.length() < 250) {
            g_serialLine += ch;
        }
    }
}
