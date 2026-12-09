#include "espnow_node.h"
#include "actuators.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_idf_version.h>

#if __has_include("config.h")
  #include "config.h"
#else
  #include "config.example.h"
#endif

static EspNowStats g_stats{};
static volatile bool g_hasPendingCmd = false;
static CommandPacket g_pendingCmd{};
static portMUX_TYPE g_cmdMux = portMUX_INITIALIZER_UNLOCKED;

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
static void onDataSent(const esp_now_send_info_t* tx_info, esp_now_send_status_t status) {
    (void)tx_info;
    if (status == ESP_NOW_SEND_SUCCESS) g_stats.tx_ok++;
    else g_stats.tx_fail++;
}
#else
static void onDataSent(const uint8_t* mac_addr, esp_now_send_status_t status) {
    (void)mac_addr;
    if (status == ESP_NOW_SEND_SUCCESS) g_stats.tx_ok++;
    else g_stats.tx_fail++;
}
#endif

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
static void onDataRecv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
    (void)info;
#else
static void onDataRecv(const uint8_t* mac_addr, const uint8_t* data, int len) {
    (void)mac_addr;
#endif
    if (len == static_cast<int>(sizeof(CommandPacket)) && data[0] == MSG_COMMAND) {
        portENTER_CRITICAL(&g_cmdMux);
        memcpy(&g_pendingCmd, data, sizeof(CommandPacket));
        g_hasPendingCmd = true;
        g_stats.rx_cmds++;
        portEXIT_CRITICAL(&g_cmdMux);
    }
}

bool initEspNowNode() {
    g_stats = {};
    g_stats.channel = WiFi.channel();

    if (esp_now_init() != ESP_OK) {
        Serial.println("[ESP-NOW] Init FAILED!");
        return false;
    }

    esp_now_register_send_cb(onDataSent);
    esp_now_register_recv_cb(onDataRecv);

    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, BRIDGE_MAC_ADDR, 6);
    peer.channel = 0; // Follow current active Wi-Fi STA/AP channel automatically
    peer.encrypt = false;
    peer.ifidx   = WIFI_IF_STA;

    if (esp_now_is_peer_exist(BRIDGE_MAC_ADDR)) {
        esp_now_del_peer(BRIDGE_MAC_ADDR);
    }

    esp_err_t err = esp_now_add_peer(&peer);
    if (err != ESP_OK) {
        Serial.printf("[ESP-NOW] Add peer FAILED (err=0x%x)\n", err);
        return false;
    }

    g_stats.ready = true;
    Serial.printf("[ESP-NOW] Ready on CH %u | Peer Bridge MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                  g_stats.channel,
                  BRIDGE_MAC_ADDR[0], BRIDGE_MAC_ADDR[1], BRIDGE_MAC_ADDR[2],
                  BRIDGE_MAC_ADDR[3], BRIDGE_MAC_ADDR[4], BRIDGE_MAC_ADDR[5]);
    return true;
}

bool sendTelemetryPacket(const SensorReading& r, uint8_t mode) {
    if (!g_stats.ready) return false;

    ActuatorState act = getActuatorState();
    TelemetryPacket pkt{};
    pkt.msg_type      = MSG_TELEMETRY;
    pkt.node_id       = 1;
    pkt.seq_id        = ++g_stats.seq_id;
    pkt.uptime_ms     = millis();
    pkt.temperature   = r.sht20_ok ? r.temperature : -99.0f;
    pkt.humidity      = r.sht20_ok ? r.humidity : -1.0f;
    pkt.lux           = r.lux;
    pkt.soil_moisture = r.soil_pct;
    pkt.pump_state    = act.pump ? 1 : 0;
    pkt.fan_state     = act.fan ? 1 : 0;
    pkt.led_state     = act.led_mode;
    pkt.mode          = mode;
    pkt.sensor_status = r.sensor_status;

    g_stats.tx_total++;
    esp_err_t res = esp_now_send(BRIDGE_MAC_ADDR, reinterpret_cast<const uint8_t*>(&pkt), sizeof(pkt));
    if (res != ESP_OK) {
        g_stats.tx_fail++;
        Serial.printf("[ESP-NOW] TX telemetry #%lu FAILED (err=0x%x)\n",
                      static_cast<unsigned long>(pkt.seq_id), res);
        return false;
    }
    return true;
}

bool sendAckPacket(uint32_t cmd_id, uint8_t status, uint8_t mode) {
    if (!g_stats.ready) return false;

    ActuatorState act = getActuatorState();
    AckPacket ack{};
    ack.msg_type   = MSG_ACK;
    ack.node_id    = 1;
    ack.cmd_id     = cmd_id;
    ack.status     = status;
    ack.pump_state = act.pump ? 1 : 0;
    ack.fan_state  = act.fan ? 1 : 0;
    ack.led_state  = act.led_mode;
    ack.mode       = mode;

    esp_err_t res = esp_now_send(BRIDGE_MAC_ADDR, reinterpret_cast<const uint8_t*>(&ack), sizeof(ack));
    return res == ESP_OK;
}

bool hasPendingEspNowCommand() {
    return g_hasPendingCmd;
}

CommandPacket popPendingEspNowCommand() {
    CommandPacket out{};
    portENTER_CRITICAL(&g_cmdMux);
    out = g_pendingCmd;
    g_hasPendingCmd = false;
    portEXIT_CRITICAL(&g_cmdMux);
    return out;
}

EspNowStats getEspNowStats() {
    g_stats.channel = WiFi.channel();
    return g_stats;
}
