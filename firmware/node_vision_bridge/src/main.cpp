#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "protocol.h"
#include "camera_handler.h"

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

// ==============================================================================
// Node 2: ESP32-S3 N16R8 CAM — Stage 1 Camera & MAC Bring-Up
//   - Prints Wi-Fi STA MAC address needed for Stage 2 ESP-NOW (T06)
//   - Verifies 16MB Flash & 8MB OPI PSRAM
//   - Serves GET /capture (JPEG) for Stage 1 dataset collection & Stage 4 AI (T09)
//   - Serves GET / (interactive preview) and GET /info (JSON status)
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
    Serial.println("  -> Copy C-Array above into `firmware/node_greenhouse/include/config.h` (BRIDGE_MAC_ADDR).");

    String ip = g_isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    Serial.printf("[Network  ] Mode=%s | IP=%s | Channel=%d | RSSI=%d dBm\n",
                  g_isApMode ? "SoftAP" : "STA", ip.c_str(), WiFi.channel(),
                  g_isApMode ? 0 : WiFi.RSSI());
    Serial.printf("[Endpoints] Preview: http://%s/  |  Capture: http://%s/capture  |  Info: http://%s/info\n",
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
    CameraStatus st = getCameraStatus();
    String ip = g_isApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>ESP32-S3 N16R8 CAM — Stage 1 Test</title>
  <style>
    body { font-family: system-ui, sans-serif; max-width: 760px; margin: 20px auto; padding: 0 16px; background: #0f172a; color: #e2e8f0; }
    h1 { font-size: 1.3rem; color: #4ade80; }
    .meta { background: #1e293b; padding: 12px; border-radius: 8px; margin-bottom: 14px; font-size: 0.9rem; line-height: 1.6; }
    .controls { display: flex; gap: 8px; flex-wrap: wrap; margin-bottom: 12px; }
    button { background: #22c55e; color: #052e16; border: none; padding: 8px 14px; border-radius: 6px; font-weight: 600; cursor: pointer; }
    button.sec { background: #334155; color: #f8fafc; }
    img { width: 100%; border-radius: 8px; border: 2px solid #334155; background: #020617; min-height: 240px; }
  </style>
</head>
<body>
  <h1>Smart Greenhouse — ESP32-S3 N16R8 CAM (Stage 1)</h1>
  <div class="meta">
    <b>Sensor:</b> )rawliteral" + String(st.sensor_name) + R"rawliteral( |
    <b>MAC:</b> )rawliteral" + getMacString() + R"rawliteral( |
    <b>IP:</b> )rawliteral" + ip + R"rawliteral(<br/>
    <b>PSRAM:</b> )rawliteral" + String(ESP.getPsramSize() / 1024) + R"rawliteral( KB |
    <b>Endpoint AI:</b> <code>/capture</code> |
    <span id="perf">Ready</span>
  </div>
  <div class="controls">
    <button onclick="snap()">Chụp 1 ảnh (/capture)</button>
    <button class="sec" id="autoBtn" onclick="toggleAuto()">Auto Refresh (1.5s): OFF</button>
    <button class="sec" onclick="toggleCtrl('vflip')">Đảo dọc (V-Flip)</button>
    <button class="sec" onclick="toggleCtrl('hmirror')">Lật ngang (H-Mirror)</button>
  </div>
  <img id="preview" src="/capture" alt="Camera frame" />
  <script>
    let timer = null, state = { vflip: 0, hmirror: 0 };
    async function snap() {
      const t0 = performance.now();
      const res = await fetch('/capture?t=' + Date.now());
      const blob = await res.blob();
      const ms = Math.round(performance.now() - t0);
      document.getElementById('preview').src = URL.createObjectURL(blob);
      document.getElementById('perf').textContent = `Size: ${(blob.size/1024).toFixed(1)} KB | Total: ${ms} ms (Cam: ${res.headers.get('X-Capture-Ms') || '?'} ms)`;
    }
    function toggleAuto() {
      const btn = document.getElementById('autoBtn');
      if (timer) { clearInterval(timer); timer = null; btn.textContent = 'Auto Refresh (1.5s): OFF'; }
      else { snap(); timer = setInterval(snap, 1500); btn.textContent = 'Auto Refresh (1.5s): ON'; }
    }
    async function toggleCtrl(name) {
      state[name] = state[name] ? 0 : 1;
      await fetch(`/control?var=${name}&val=${state[name]}`);
      snap();
    }
  </script>
</body>
</html>
)rawliteral";
    server.send(200, "text/html; charset=utf-8", html);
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
    doc["flash_mb"]         = ESP.getFlashChipSize() / (1024 * 1024);
    doc["psram_kb"]         = ESP.getPsramSize() / 1024;
    doc["free_psram_kb"]    = ESP.getFreePsram() / 1024;

    String out;
    serializeJson(doc, out);
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "application/json", out);
}

static void handleControl() {
    if (!server.hasArg("var") || !server.hasArg("val")) {
        server.send(400, "application/json", "{\"error\":\"missing var or val\"}");
        return;
    }
    bool ok = setCameraControl(server.arg("var"), server.arg("val").toInt());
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
    Serial.println(" SMART GREENHOUSE — NODE 2 (ESP32-S3 N16R8 CAM) — STAGE 1");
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
