#include "local_webserver.h"
#include "actuators.h"
#include "espnow_node.h"
#include "protocol.h"
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

#ifndef DEFAULT_LIGHT_LOW_PCT
  #define DEFAULT_LIGHT_LOW_PCT 30
#endif

static WebServer g_web(LOCAL_WEBSERVER_PORT);
static bool g_fsMounted = false;
static const SensorReading* g_reading = nullptr;
static uint8_t* g_mode = nullptr;
static ControlThresholds* g_thresh = nullptr;
static StateChangedCallback g_onChanged = nullptr;

// Compact PROGMEM fallback page in case LittleFS (`uploadfs`) hasn't been flashed yet
static const char FALLBACK_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="vi"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>YoloUNO Local Control (T07)</title>
<style>body{font-family:system-ui;background:#0f172a;color:#e2e8f0;max-width:680px;margin:20px auto;padding:0 16px}
.card{background:#1e293b;padding:14px;border-radius:10px;margin-bottom:12px}button{padding:8px 14px;margin:4px;border-radius:6px;border:0;background:#22c55e;color:#052e16;font-weight:700;cursor:pointer}</style>
</head><body><h2>YoloUNO Local Webserver (T07 — Fallback)</h2>
<div class="card" id="info">Loading...</div>
<div class="card">
<button onclick="ctl('pump',1,10)">Bơm ON (10s)</button><button onclick="ctl('pump',0,0)">Bơm OFF</button>
<button onclick="ctl('fan',1,0)">Quạt ON</button><button onclick="ctl('fan',0,0)">Quạt OFF</button>
<button onclick="ctl('led',1,0)">Đèn ON</button><button onclick="ctl('led',0,0)">Đèn OFF</button>
<button onclick="ctl('all_off',0,0)">Tắt tất cả</button>
</div>
<p><small>Tip: Chạy <code>pio run -t uploadfs</code> để nạp giao diện dashboard đầy đủ từ LittleFS.</small></p>
<script>
async function refresh(){const d=await(await fetch('/api/status')).json();document.getElementById('info').innerText=JSON.stringify(d,null,2);}
async function ctl(a,v,du){await fetch(`/api/control?actuator=${a}&value=${v}&duration=${du}`,{method:'POST'});refresh();}
refresh();setInterval(refresh,2500);
</script></body></html>
)rawliteral";

static String getActiveIp() {
    if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
    return WiFi.softAPIP().toString();
}

static void sendCorsHeaders() {
    g_web.sendHeader("Access-Control-Allow-Origin", "*");
    g_web.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    g_web.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

static void handleRoot() {
    if (g_fsMounted && LittleFS.exists("/index.html")) {
        File f = LittleFS.open("/index.html", "r");
        if (f) {
            g_web.streamFile(f, "text/html; charset=utf-8");
            f.close();
            return;
        }
    }
    g_web.send_P(200, "text/html; charset=utf-8", FALLBACK_HTML);
}

static void handleStatus() {
    sendCorsHeaders();
    ActuatorState act = getActuatorState();
    EspNowStats en = getEspNowStats();
    SensorReading r = g_reading ? *g_reading : SensorReading{};
    uint8_t mode = g_mode ? *g_mode : MODE_AUTO;
    float tempHigh = g_thresh ? g_thresh->temp_high_c : DEFAULT_TEMP_HIGH_C;
    uint8_t soilLow = g_thresh ? g_thresh->soil_low_pct : DEFAULT_SOIL_LOW_PCT;
    uint8_t lightLow = g_thresh ? g_thresh->light_low_pct : DEFAULT_LIGHT_LOW_PCT;

    String ip = getActiveIp();
    String ssid = (WiFi.status() == WL_CONNECTED) ? WiFi.SSID() : String(FALLBACK_LOCAL_AP_SSID);
    float lossPct = (en.tx_total > 0) ? (100.0f * en.tx_fail / en.tx_total) : 0.0f;

    char json[768];
    snprintf(
        json, sizeof(json),
        "{\"node\":\"Greenhouse_Node1\",\"uptime_s\":%lu,"
        "\"sht20_ok\":%s,\"temp\":%.1f,\"hum\":%.1f,"
        "\"light_pct\":%u,\"light_raw\":%d,\"lux\":%.0f,"
        "\"soil_pct\":%u,\"soil_raw\":%d,"
        "\"pump\":%u,\"fan\":%u,\"led_mode\":%u,\"mode\":\"%s\","
        "\"temp_high\":%.1f,\"soil_low\":%u,\"light_low\":%u,"
        "\"espnow_ready\":%s,\"espnow_seq\":%lu,\"espnow_tx\":%lu,\"espnow_ok\":%lu,\"espnow_fail\":%lu,\"espnow_loss_pct\":%.1f,\"espnow_rx\":%lu,"
        "\"wifi_ssid\":\"%s\",\"wifi_ch\":%d,\"rssi\":%d,\"ip\":\"%s\",\"fs_ok\":%s}",
        static_cast<unsigned long>(millis() / 1000UL),
        r.sht20_ok ? "true" : "false", r.temperature, r.humidity,
        r.light_pct, r.light_raw, r.lux,
        r.soil_pct, r.soil_raw,
        act.pump ? 1 : 0, act.fan ? 1 : 0, act.led_mode,
        (mode == MODE_AUTO) ? "AUTO" : "MANUAL",
        tempHigh, soilLow, lightLow,
        en.ready ? "true" : "false",
        static_cast<unsigned long>(en.seq_id),
        static_cast<unsigned long>(en.tx_total),
        static_cast<unsigned long>(en.tx_ok),
        static_cast<unsigned long>(en.tx_fail),
        lossPct,
        static_cast<unsigned long>(en.rx_cmds),
        ssid.c_str(), WiFi.channel(),
        (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0,
        ip.c_str(),
        g_fsMounted ? "true" : "false"
    );
    g_web.send(200, "application/json", json);
}

static void handleControl() {
    sendCorsHeaders();
    if (!g_web.hasArg("actuator")) {
        g_web.send(400, "application/json", "{\"ok\":false,\"error\":\"missing actuator\"}");
        return;
    }

    String act = g_web.arg("actuator");
    act.toLowerCase();
    int val = g_web.hasArg("value") ? g_web.arg("value").toInt() : 0;
    uint16_t dur = g_web.hasArg("duration") ? static_cast<uint16_t>(g_web.arg("duration").toInt()) : 0;

    bool ok = true;
    if (act == "pump") {
        if (g_mode) *g_mode = MODE_MANUAL;
        setPump(val != 0, dur);
    } else if (act == "fan") {
        if (g_mode) *g_mode = MODE_MANUAL;
        setFan(val != 0, dur);
    } else if (act == "led") {
        if (g_mode) *g_mode = MODE_MANUAL;
        setGrowLed(static_cast<uint8_t>(val));
    } else if (act == "buzzer") {
        beepBuzzer(val > 50 ? static_cast<uint16_t>(constrain(val, 50, 1500)) : 250);
    } else if (act == "mode") {
        if (g_mode) *g_mode = (val == 0) ? MODE_AUTO : MODE_MANUAL;
        Serial.printf("[WebUI] Mode -> %s\n", (val == 0) ? "AUTO" : "MANUAL");
    } else if (act == "all_off") {
        if (g_mode) *g_mode = MODE_MANUAL;
        allActuatorsOff();
    } else {
        ok = false;
    }

    if (ok && g_onChanged) {
        g_onChanged();
    }
    g_web.send(ok ? 200 : 400, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"unknown actuator\"}");
}

static void handleThresholds() {
    sendCorsHeaders();
    if (g_thresh) {
        if (g_web.hasArg("temp_high")) {
            g_thresh->temp_high_c = constrain(g_web.arg("temp_high").toFloat(), 15.0f, 60.0f);
        }
        if (g_web.hasArg("soil_low")) {
            g_thresh->soil_low_pct = static_cast<uint8_t>(constrain(g_web.arg("soil_low").toInt(), 5, 95));
        }
        if (g_web.hasArg("light_low")) {
            g_thresh->light_low_pct = static_cast<uint8_t>(constrain(g_web.arg("light_low").toInt(), 5, 90));
        }
        Serial.printf("[WebUI] Thresholds updated: temp_high=%.1f C, soil_low=%u%%, light_low=%u%%\n",
                      g_thresh->temp_high_c, g_thresh->soil_low_pct, g_thresh->light_low_pct);
        if (g_onChanged) {
            g_onChanged();
        }
    }
    g_web.send(200, "application/json", "{\"ok\":true}");
}

static void handleOptions() {
    sendCorsHeaders();
    g_web.send(204);
}

void initLocalWebserver(
    const SensorReading* latestReadingPtr,
    uint8_t* modePtr,
    ControlThresholds* thresholdsPtr,
    StateChangedCallback onControlChanged
) {
    g_reading   = latestReadingPtr;
    g_mode      = modePtr;
    g_thresh    = thresholdsPtr;
    g_onChanged = onControlChanged;

    g_fsMounted = LittleFS.begin(true);
    Serial.printf("[WebServer T07] LittleFS=%s | index.html=%s\n",
                  g_fsMounted ? "MOUNTED" : "FAIL",
                  (g_fsMounted && LittleFS.exists("/index.html")) ? "FOUND" : "FALLBACK");

    g_web.on("/",               HTTP_GET,     handleRoot);
    g_web.on("/api/status",     HTTP_GET,     handleStatus);
    g_web.on("/api/control",    HTTP_POST,    handleControl);
    g_web.on("/api/control",    HTTP_GET,     handleControl);
    g_web.on("/api/control",    HTTP_OPTIONS, handleOptions);
    g_web.on("/api/thresholds", HTTP_POST,    handleThresholds);
    g_web.on("/api/thresholds", HTTP_GET,     handleThresholds);
    g_web.on("/api/thresholds", HTTP_OPTIONS, handleOptions);
    g_web.begin();

    Serial.printf("[WebServer T07] Local Dashboard ready at: http://%s/\n", getActiveIp().c_str());
}

void handleLocalWebserver() {
    g_web.handleClient();
}
