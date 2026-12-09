# Kiến trúc Hệ thống & Đặc tả Giao thức (ARCHITECTURE.md)

Tài liệu này định nghĩa **giao diện kỹ thuật chung (Interface Contract)** giữa Firmware (`TV1`), Gateway/AI (`TV2`) và CoreIOT/LLM (`TV3`) để cả 3 thành viên có thể phát triển song song mà không phải chờ nhau.

---

## 1. Sơ đồ Kiến trúc Tổng thể

```text
[SHT20 RS485 (T02)] ──┐
[BH1750 I2C] ─────────┼──► [Node 1: YoloUNO ESP32-S3] ──► [Local Webserver (T07)]
[Soil ADC v1.2] ──────┘          │           ▲
[Relay Pump/Fan/LED] ◄───────────┘           │
                                             │ ESP-NOW 2-Way (T06)
                                             ▼
                           [Node 2: ESP32-S3 DevKit CAM]
                             │                       │
                 USB-UART (115200)          Wi-Fi HTTP (/capture)
                             ▼                       ▼
                    ┌──────────────────────────────────────────┐
                    │       PC IoT GATEWAY (Python - T08)      │
                    │  • Serial Bridge + Telemetry Aggregator  │
                    │  • YOLOv8n Vision AI Runner (T09)        │
                    │  • FastAPI Local UI (T10) + Event DB(N06)│
                    │  • Gemini LLM Virtual Assistant (N01)    │
                    └────────────────────┬─────────────────────┘
                                         │ MQTT Gateway API (T15)
                                         ▼
                    ┌──────────────────────────────────────────┐
                    │            SERVER COREIOT                │
                    │  • Gateway Device & Sub-devices (T15)    │
                    │  • Template & Remote Dashboard (T11)     │
                    │  • RuleChain Smart Automation (T12)      │
                    │  • Threshold & AI Notifications (T13)    │
                    └──────────────────────────────────────────┘
```

---

## 2. Giao thức từng lớp (Data Contracts)

### 2.1. Cảm biến SHT20 Modbus RS485 (`T02`)
- **Thông số mặc định:** Slave ID = `0x01`, Baudrate = `9600`, Frame = `8N1`.
- **Thanh ghi chuẩn (kiểm tra lại theo datasheet mẫu SHT20 thực tế của nhóm ở Stage 1):**
  - Function Code `0x04` (Read Input Registers):
    - Register `0x0001`: Nhiệt độ (`raw / 10.0` → °C, có dấu `int16_t`).
    - Register `0x0002`: Độ ẩm (`raw / 10.0` → %RH, không dấu `uint16_t`).
  - *(Một số model dùng Function Code `0x03` tại `0x0000` & `0x0001` — cần test ở Stage 1 bằng tool/sketch đọc thanh ghi trước khi cố định).*

### 2.2. Giao thức ESP-NOW (`T06`) — Node 1 ↔ Node 2
Định nghĩa đồng bộ trong `firmware/node_greenhouse/include/protocol.h` và `firmware/node_vision_bridge/include/protocol.h`:
- `TelemetryPacket` (`MSG_TELEMETRY = 0x01`): chứa `node_id`, `seq_id`, `uptime_ms`, `temperature`, `humidity`, `lux`, `soil_moisture`, trạng thái `pump_state`, `fan_state`, `led_state`, `mode`, `sensor_status`.
- `CommandPacket` (`MSG_COMMAND = 0x02`): chứa `target_node`, `cmd_id`, `actuator` (`1=PUMP`, `2=FAN`, `3=LED`, `4=BUZZER`, `5=MODE`), `value`, `duration_sec`.
- `AckPacket` (`MSG_ACK = 0x03`): xác nhận thực thi lệnh kèm `cmd_id` và trạng thái mới nhất (dùng để đo độ trễ điều khiển Chương 4).

> **Quy tắc kênh Wi-Fi:** Cả Node 1 và Node 2 kết nối vào cùng một mạng Wi-Fi (Router hoặc Hotspot của PC Gateway) ở chế độ `WIFI_STA` để tự động đồng bộ cùng 1 Wi-Fi channel cho ESP-NOW.

### 2.3. Giao thức USB-UART giữa Node 2 và Gateway PC (NDJSON — 1 JSON/dòng, 115200 baud)

**Node 2 → Gateway PC (Telemetry):**
```json
{"type":"telemetry","node_id":1,"seq_id":104,"uptime_ms":520410,"temp":29.4,"hum":68.2,"lux":412.5,"soil":54,"pump":0,"fan":1,"led":0,"mode":"AUTO","sensor_status":7}
```

**Node 2 → Gateway PC (Command ACK):**
```json
{"type":"ack","node_id":1,"cmd_id":42,"status":"ok","pump":1,"fan":0,"led":0,"mode":"MANUAL"}
```

**Gateway PC → Node 2 (Command):**
```json
{"type":"cmd","target_node":1,"cmd_id":42,"actuator":"pump","value":1,"duration_sec":10}
```

### 2.4. Giao thức MQTT giữa Gateway PC và CoreIOT (`T15`)
Sử dụng **CoreIOT / ThingsBoard Gateway MQTT API** với 1 Access Token duy nhất của thiết bị Gateway (`Greenhouse_PC_Gateway`, tick *"Is Gateway"*):

| Mục đích | MQTT Topic | Payload mẫu |
| :--- | :--- | :--- |
| Khai báo thiết bị con online | `v1/gateway/connect` | `{"device": "Greenhouse_Node1", "type": "GreenhouseFieldNode"}` |
| Đẩy Telemetry cảm biến | `v1/gateway/telemetry` | `{"Greenhouse_Node1": [{"ts": 1733740000000, "values": {"temperature": 29.4, "humidity": 68.2, "lux": 412.5, "soil_moisture": 54, "pump_state": 0, "fan_state": 1, "mode": "AUTO", "espnow_seq": 104}}]}` |
| Đẩy kết quả AI Camera | `v1/gateway/telemetry` | `{"Greenhouse_CamNode": [{"ts": 1733740000000, "values": {"ai_label": "diseased_leaf", "ai_confidence": 0.87, "disease_detected": true, "inference_ms": 42.3}}]}` |
| Cập nhật thuộc tính | `v1/gateway/attributes` | `{"Greenhouse_Node1": {"pump_state": 1, "fan_state": 0, "mode": "MANUAL"}}` |
| Nhận RPC điều khiển (Subscribe) | `v1/gateway/rpc` | `{"device": "Greenhouse_Node1", "data": {"id": 12, "method": "setPump", "params": {"state": true, "duration": 10}}}` |
| Phản hồi kết quả RPC | `v1/gateway/rpc` | `{"device": "Greenhouse_Node1", "id": 12, "data": {"success": true, "pump_state": 1}}` |

### 2.5. Local Gateway REST & WebSocket API (`T10`, `N01`, `N06`)
- `GET /health` — Kiểm tra trạng thái sống của Gateway.
- `GET /api/state` — Trả về trạng thái mới nhất của cảm biến, actuators, AI detection và kết nối CoreIOT.
- `POST /api/control` — Gửi lệnh điều khiển thủ công (`{"actuator": "pump", "value": 1, "duration_sec": 10}`).
- `GET /api/events?limit=50&event_type=all` — Lấy danh sách nhật ký sự kiện đã ghi nhận (`N06`).
- `GET /api/events/{event_id}/image` — Lấy ảnh bằng chứng có vẽ bounding box của sự kiện.
- `POST /api/chat` — Gửi câu hỏi/lệnh tiếng Việt tới **Trợ lý ảo Gemini LLM (`N01`)** (`{"message": "Nhiệt độ hiện tại bao nhiêu? Bật quạt giúp tôi"}`).
- `WS /ws/live` — Luồng đẩy telemetry & kết quả AI realtime lên giao diện Web Local (`T10`).

### 2.6. Lược đồ SQLite lưu log sự kiện (`N06` + dữ liệu cho `N01`)
Bảng `events`:
- `id` (INTEGER PK), `timestamp` (TEXT ISO-8601), `source` (`SENSOR` / `AI_VISION` / `USER_CONTROL` / `LLM_ASSISTANT` / `COREIOT_RPC`), `event_type` (`TEMP_HIGH`, `SOIL_DRY`, `DISEASE_DETECTED`, `ACTUATOR_CHANGED`, ...), `severity` (`INFO` / `WARNING` / `CRITICAL`), `summary` (TEXT), `payload_json` (TEXT), `image_path` (TEXT nullable).

Bảng `telemetry_history`:
- `id` (INTEGER PK), `timestamp` (TEXT), `node_id` (INT), `seq_id` (INT), `temp` (REAL), `hum` (REAL), `lux` (REAL), `soil` (INT), `pump` (INT), `fan` (INT), `led` (INT), `mode` (TEXT).

### 2.7. Danh sách Tools cho Trợ lý ảo Gemini LLM (`N01`)
1. `get_current_greenhouse_status()` — Đọc nhiệt độ, độ ẩm, ánh sáng, độ ẩm đất, trạng thái bơm/quạt và kết quả AI camera mới nhất.
2. `get_recent_events(limit: int, severity: str)` — Truy vấn nhật ký sự kiện bất thường gần đây từ SQLite.
3. `control_actuator(actuator: str, state: bool, duration_sec: int)` — Điều khiển `pump`, `fan`, `led`, `buzzer` hoặc chuyển `mode` (gửi qua Gateway → ESP-NOW → YoloUNO và ghi log sự kiện `LLM_ASSISTANT`).
4. `get_telemetry_summary(minutes: int)` — Thống kê trung bình/min/max cảm biến trong N phút gần nhất để LLM tư vấn chăm sóc cây.
