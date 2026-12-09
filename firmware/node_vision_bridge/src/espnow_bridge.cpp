#include "espnow_bridge.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_idf_version.h>
#include <ArduinoJson.h>

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

static constexpr size_t TELEMETRY_Q_SIZE = 8;
static constexpr size_t ACK_Q_SIZE       = 4;

static TelemetryPacket g_teleQ[TELEMETRY_Q_SIZE];
static volatile size_t g_teleHead = 0, g_teleTail = 0;

static AckPacket g_ackQ[ACK_Q_SIZE];
static volatile size_t g_ackHead = 0, g_ackTail = 0;

static BridgeStats g_stats{};
static portMUX_TYPE g_qMux = portMUX_INITIALIZER_UNLOCKED;

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
static void onDataSent(const esp_now_send_info_t* tx_info, esp_now_send_status_t status) {
    (void)tx_info;
    if (status == ESP_NOW_SEND_SUCCESS) g_stats.tx_cmd_ok++;
    else g_stats.tx_cmd_fail++;
}
#else
static void onDataSent(const uint8_t* mac_addr, esp_now_send_status_t status) {
    (void)mac_addr;
    if (status == ESP_NOW_SEND_SUCCESS) g_stats.tx_cmd_ok++;
    else g_stats.tx_cmd_fail++;
}
#endif

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void onDataRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
    (void)info;
#else
static void onDataRecv(const uint8_t* mac_addr, const uint8_t* data, int len) {
    (void)mac_addr;
#endif
    if (len <= 0 || !data) return;

    if (data[0] == MSG_TELEMETRY && len == static_cast<int>(sizeof(TelemetryPacket))) {
        portENTER_CRITICAL(&g_qMux);
        size_t next = (g_teleHead + 1) % TELEMETRY_Q_SIZE;
        if (next != g_teleTail) {
            memcpy(&g_teleQ[g_teleHead], data, sizeof(TelemetryPacket));
            g_teleHead = next;
        }
        portEXIT_CRITICAL(&g_qMux);
    } else if (data[0] == MSG_ACK && len == static_cast<int>(sizeof(AckPacket))) {
        portENTER_CRITICAL(&g_qMux);
        size_t next = (g_ackHead + 1) % ACK_Q_SIZE;
        if (next != g_ackTail) {
            memcpy(&g_ackQ[g_ackHead], data, sizeof(AckPacket));
            g_ackHead = next;
        }
        portEXIT_CRITICAL(&g_qMux);
    }
}

bool initEspNowBridge() {
    g_stats = {};
    g_teleHead = g_teleTail = 0;
    g_ackHead = g_ackTail = 0;

    if (esp_now_init() != ESP_OK) {
        Serial.println("{\"type\":\"error\",\"source\":\"espnow\",\"msg\":\"init_failed\"}");
        return false;
    }

    esp_now_register_send_cb(onDataSent);
    esp_now_register_recv_cb(onDataRecv);

    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, FIELD_NODE_MAC_ADDR, 6);
    peer.channel = 0; // Follow active Wi-Fi channel automatically
    peer.encrypt = false;
    peer.ifidx   = WIFI_IF_STA;

    if (esp_now_is_peer_exist(FIELD_NODE_MAC_ADDR)) {
        esp_now_del_peer(FIELD_NODE_MAC_ADDR);
    }
    esp_err_t err = esp_now_add_peer(&peer);
    if (err != ESP_OK) {
        Serial.printf("{\"type\":\"error\",\"source\":\"espnow\",\"msg\":\"add_peer_failed\",\"err\":%d}\n", err);
        return false;
    }

    g_stats.ready = true;
    Serial.printf("[ESP-NOW Bridge] Ready on CH %d | Peer Field Node MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  WiFi.channel(),
                  FIELD_NODE_MAC_ADDR[0], FIELD_NODE_MAC_ADDR[1], FIELD_NODE_MAC_ADDR[2],
                  FIELD_NODE_MAC_ADDR[3], FIELD_NODE_MAC_ADDR[4], FIELD_NODE_MAC_ADDR[5]);
    return true;
}

static bool popTelemetry(TelemetryPacket& out) {
    bool has = false;
    portENTER_CRITICAL(&g_qMux);
    if (g_teleTail != g_teleHead) {
        out = g_teleQ[g_teleTail];
        g_teleTail = (g_teleTail + 1) % TELEMETRY_Q_SIZE;
        has = true;
    }
    portEXIT_CRITICAL(&g_qMux);
    return has;
}

static bool popAck(AckPacket& out) {
    bool has = false;
    portENTER_CRITICAL(&g_qMux);
    if (g_ackTail != g_ackHead) {
        out = g_ackQ[g_ackTail];
        g_ackTail = (g_ackTail + 1) % ACK_Q_SIZE;
        has = true;
    }
    portEXIT_CRITICAL(&g_qMux);
    return has;
}

void processEspNowBridge() {
    TelemetryPacket tp{};
    while (popTelemetry(tp)) {
        if (g_stats.has_last_telemetry && tp.seq_id > g_stats.last_seq_id + 1) {
            g_stats.missed_packets += (tp.seq_id - g_stats.last_seq_id - 1);
        } else if (g_stats.has_last_telemetry && tp.seq_id < g_stats.last_seq_id) {
            // Node 1 rebooted; reset sequence baseline cleanly
            g_stats.missed_packets = 0;
        }
        g_stats.last_seq_id        = tp.seq_id;
        g_stats.rx_telemetry++;
        g_stats.last_rx_ms         = millis();
        g_stats.last_telemetry     = tp;
        g_stats.has_last_telemetry = true;

        // Emit NDJSON line conforming to docs/ARCHITECTURE.md §2.3
        JsonDocument doc;
        doc["type"]          = "telemetry";
        doc["node_id"]       = tp.node_id;
        doc["seq_id"]        = tp.seq_id;
        doc["uptime_ms"]     = tp.uptime_ms;
        doc["temp"]          = round(tp.temperature * 10.0) / 10.0;
        doc["hum"]           = round(tp.humidity * 10.0) / 10.0;
        doc["lux"]           = round(tp.lux * 10.0) / 10.0;
        doc["soil"]          = tp.soil_moisture;
        doc["pump"]          = tp.pump_state;
        doc["fan"]           = tp.fan_state;
        doc["led"]           = tp.led_state;
        doc["mode"]          = (tp.mode == MODE_AUTO) ? "AUTO" : "MANUAL";
        doc["sensor_status"] = tp.sensor_status;
        doc["espnow_rx"]     = g_stats.rx_telemetry;
        doc["espnow_missed"] = g_stats.missed_packets;
        serializeJson(doc, Serial);
        Serial.println();
    }

    AckPacket ack{};
    while (popAck(ack)) {
        g_stats.rx_ack++;
        g_stats.last_rx_ms = millis();

        JsonDocument doc;
        doc["type"]    = "ack";
        doc["node_id"] = ack.node_id;
        doc["cmd_id"]  = ack.cmd_id;
        doc["status"]  = (ack.status == 0) ? "ok" : "error";
        doc["pump"]    = ack.pump_state;
        doc["fan"]     = ack.fan_state;
        doc["led"]     = ack.led_state;
        doc["mode"]    = (ack.mode == MODE_AUTO) ? "AUTO" : "MANUAL";
        serializeJson(doc, Serial);
        Serial.println();
    }
}

bool sendEspNowCommand(uint8_t targetNode, uint32_t cmdId, uint8_t actuator, uint8_t value, uint16_t durationSec) {
    if (!g_stats.ready) return false;

    CommandPacket cmd{};
    cmd.msg_type     = MSG_COMMAND;
    cmd.target_node  = targetNode;
    cmd.cmd_id       = cmdId;
    cmd.actuator     = actuator;
    cmd.value        = value;
    cmd.duration_sec = durationSec;

    g_stats.tx_cmd_total++;
    esp_err_t res = esp_now_send(FIELD_NODE_MAC_ADDR, reinterpret_cast<const uint8_t*>(&cmd), sizeof(cmd));
    if (res != ESP_OK) {
        g_stats.tx_cmd_fail++;
        return false;
    }
    return true;
}

static uint8_t parseActuatorCode(JsonVariant v) {
    if (v.is<int>()) return static_cast<uint8_t>(v.as<int>());
    String s = v.as<String>();
    s.toLowerCase();
    if (s == "pump")   return 1;
    if (s == "fan")    return 2;
    if (s == "led")    return 3;
    if (s == "buzzer") return 4;
    if (s == "mode")   return 5;
    return 0;
}

void handleSerialCommandJson(const String& line) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, line);
    if (err) {
        Serial.printf("{\"type\":\"error\",\"source\":\"serial\",\"msg\":\"invalid_json\",\"detail\":\"%s\"}\n", err.c_str());
        return;
    }

    uint8_t targetNode   = doc["target_node"] | 1;
    uint32_t cmdId       = doc["cmd_id"] | millis();
    uint8_t actuator     = parseActuatorCode(doc["actuator"]);
    uint8_t value        = doc["value"] | 0;
    uint16_t durationSec = doc["duration_sec"] | 0;

    if (actuator == 0) {
        Serial.println("{\"type\":\"error\",\"source\":\"serial\",\"msg\":\"unknown_actuator\"}");
        return;
    }

    bool ok = sendEspNowCommand(targetNode, cmdId, actuator, value, durationSec);
    JsonDocument resp;
    resp["type"]     = "tx_cmd";
    resp["cmd_id"]   = cmdId;
    resp["actuator"] = actuator;
    resp["value"]    = value;
    resp["queued"]   = ok;
    serializeJson(resp, Serial);
    Serial.println();
}

BridgeStats getBridgeStats() {
    return g_stats;
}

void printBridgeStats() {
    uint32_t expected = g_stats.rx_telemetry + g_stats.missed_packets;
    float lossPct = (expected > 0) ? (100.0f * g_stats.missed_packets / expected) : 0.0f;
    Serial.printf("[ESP-NOW Bridge] Ready=%s | RX_Tele=%lu | Missed=%lu (Loss=%.2f%%) | RX_Ack=%lu | TX_Cmd=%lu (ok=%lu, fail=%lu)\n",
                  g_stats.ready ? "YES" : "NO",
                  static_cast<unsigned long>(g_stats.rx_telemetry),
                  static_cast<unsigned long>(g_stats.missed_packets),
                  lossPct,
                  static_cast<unsigned long>(g_stats.rx_ack),
                  static_cast<unsigned long>(g_stats.tx_cmd_total),
                  static_cast<unsigned long>(g_stats.tx_cmd_ok),
                  static_cast<unsigned long>(g_stats.tx_cmd_fail));
}
