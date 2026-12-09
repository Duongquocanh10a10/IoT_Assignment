#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "protocol.h"
#include "camera_handler.h"
#include "camera_web_ui.h"

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

// ==============================================================================
// Node 2: ESP32-S3 N16R8 CAM — Stage 1 Camera Studio & MAC Bring-Up
//   - Serves rich Camera Studio UI at GET / (Live, Capture, Download, Grid,
//     Presets, full OV5640 optical/color/exposure/flip controls)
//   - Serves GET /capture (JPEG) for Stage 1 dataset & Stage 4 Gateway AI (T09)
//   - Serves GET /status (OV5640 register JSON) and GET /info (System JSON)
// ==============================================================================

static WebServer server(CAM_HTTP_PORT);
static bool g_isApMode = false;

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
    Serial.printf("[Endpoints] Studio UI: http://%s/ | Capture: http://%s/capture | Status: http://%s/status\n",
                  ip.c_str(), ip.c_str(), ip.c_str());
}

static void initWiFi() {
    WiFi.mode(WIFI_STA);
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
        Serial.println("[WiFi] STA connection timed out — starting fallback SoftAP.");
    } else {
        Serial.println("[WiFi] Default placeholder SSID detected — starting fallback SoftAP for Stage 1 test.");
    }

    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(FALLBACK_AP_SSID, FALLBACK_AP_PASSWORD);
    g_isApMode = true;
    Serial.printf("[WiFi] SoftAP started: SSID='%s', PASS='%s', IP=%s\n",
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
    JsonDocument doc;
    doc["node"]             = "vision_bridge";
    doc["stage"]            = 1;
    doc["mac"]              = getMacString();
    doc["mode"]             = g_isApMode ? "AP" : "STA";
    doc["ip"]               = g_isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    doc["wifi_channel"]     = WiFi.channel();
    doc["rssi"]             = g_isApMode ? 0 : WiFi.RSSI();
    doc["camera_ok"]        = st.initialized;
    doc["sensor"]           = st.sensor_name;
    doc["last_capture_ms"]  = st.last_capture_ms;
    doc["last_frame_bytes"] = st.last_frame_bytes;
    doc["last_width"]       = st.last_width;
    doc["last_height"]      = st.last_height;
    doc["flash_mb"]         = ESP.getFlashChipSize() / (1024 * 1024);
    doc["psram_kb"]         = ESP.getPsramSize() / 1024;
    doc["free_psram_kb"]    = ESP.getFreePsram() / 1024;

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

void setup() {
    Serial.begin(GATEWAY_SERIAL_BAUD);
    delay(800);

    Serial.println("\n============================================================");
    Serial.println(" SMART GREENHOUSE — NODE 2 (ESP32-S3 N16R8 CAM) — STUDIO UI");
    Serial.printf(" Chip: %s | Flash: %u MB | PSRAM: %u KB\n",
                  ESP.getChipModel(),
                  ESP.getFlashChipSize() / (1024 * 1024),
                  ESP.getPsramSize() / 1024);
    Serial.println("============================================================");

    initWiFi();
    initCameraModule();
    testLocalCapture();
    printMacAndNetwork();

    server.on("/",        HTTP_GET, handleRoot);
    server.on("/capture", HTTP_GET, handleCapture);
    server.on("/info",    HTTP_GET, handleInfo);
    server.on("/status",  HTTP_GET, handleStatus);
    server.on("/control", HTTP_GET, handleControl);
    server.begin();

    Serial.println("\n[Serial Menu] [m]=MAC & IP | [c]=Test Capture | [r]=Restart");
}

void loop() {
    server.handleClient();

    while (Serial.available()) {
        char c = static_cast<char>(Serial.read());
        if (c == 'm' || c == 'M') {
            printMacAndNetwork();
        } else if (c == 'c' || c == 'C') {
            testLocalCapture();
        } else if (c == 'r' || c == 'R') {
            Serial.println("[System] Restarting...");
            delay(200);
            ESP.restart();
        }
    }
}
