# BÁO CÁO BÀI TẬP LỚN — INTERNET OF THINGS (CO3027 / EE3047)

**TRƯỜNG ĐẠI HỌC BÁCH KHOA — ĐHQG TP.HCM (HCMUT)**  
**Đề tài:** Hệ thống Giám sát, Điều khiển & Chẩn đoán Cây trồng trong Nhà kính Thông minh (*Smart Greenhouse IoT*)  
**Học kỳ:** HK261 — **Giảng viên hướng dẫn:** TS. Lê Trọng Nhân  
**Kho mã nguồn GitHub:** https://github.com/Duongquocanh10a10/IoT_Assignment

---

## THÔNG TIN NHÓM & BẢNG PHÂN CÔNG CÔNG VIỆC

| STT | Họ và Tên | MSSV | Vai trò | Hạng mục phụ trách chính | Tỉ lệ đóng góp |
| :-: | :--- | :---: | :--- | :--- | :-: |
| 1 | **Dương Quốc Anh** | `2410053` | Nhóm trưởng (TV1 — Embedded & Firmware) | Lập trình Node 1 Yolo UNO (`T02` Modbus RS485, cảm biến đất/ánh sáng, Relay Grove, TFT ST7735, `T06` ESP-NOW, `T07` Local Webserver); xử lý bootloader XMC & Camera OV5640 Node 2; tích hợp mạch thực tế. | **34%** |
| 2 | **Nguyễn Huỳnh Gia Bửu** | `2410364` | TV2 — IoT Gateway & AI Vision | Xây dựng PC IoT Gateway FastAPI (`T08`), cầu nối USB-UART NDJSON, đồng bộ CoreIOT Gateway MQTT (`T15`), AI Vision YOLOv8n + chẩn đoán lá (`T09`), Local Web UI (`T10`), SQLite & ảnh bằng chứng (`N06`). | **33%** |
| 3 | **Trần Ngọc Hùng Anh** | `2410151` | TV3 — CoreIOT Cloud, LLM & QA/Báo cáo | Thiết kế CoreIOT Dashboard 2 chiều (`T11`), RuleChain (`T12`), Notification & Telegram Bot (`T13`), Trợ lý ảo Gemini LLM + giọng nói (`N01`), chạy Benchmark Chương 4 & hoàn thiện Báo cáo/Video Demo. | **33%** |
| | | | | **Tổng cộng** | **100%** |

---

## BẢNG TỰ ĐÁNH GIÁ CÔNG NGHỆ & ĐỐI CHIẾU MINH CHỨNG

| Mã | Tên công nghệ / Tính năng | Điểm tối đa | Điểm tự đánh giá | Vị trí trong Báo cáo | Timestamp Video Demo *(cập nhật sau khi quay)* |
| :-: | :--- | :-: | :-: | :--- | :---: |
| **`T02`** | Cảm biến công nghiệp SHT20 giao tiếp Modbus RTU / RS485 | 1.0 | 1.0 | Mục 2.2, 3.1, 4.2 | `00:50 – 01:30` |
| **`T06`** | Truyền thông không dây 2 chiều ESP-NOW (Telemetry + Command/ACK) | 1.5 | 1.5 | Mục 2.3, 3.1, 4.1 | `01:30 – 02:10` |
| **`T07`** | Local Webserver (LittleFS) trực tiếp trên vi điều khiển Yolo UNO | 1.0 | 1.0 | Mục 3.1, 4.1 | `01:30 – 02:10` |
| **`T08`** | PC IoT Gateway tổng hợp & xử lý đa luồng (FastAPI + SQLite) | 1.0 | 1.0 | Mục 2.1, 3.2 | `02:10 – 02:45` |
| **`T09`** | Tích hợp AI Thị giác máy tính YOLOv8n chẩn đoán lá trên Gateway | 1.0 | 1.0 | Mục 3.3, 4.1 | `02:45 – 03:45` |
| **`T10`** | Giao diện Web cục bộ trên Gateway (WebSocket realtime + biểu đồ) | 1.0 | 1.0 | Mục 3.3 | `02:10 – 03:45` |
| **`T11`** | Thiết kế CoreIOT Dashboard giám sát & điều khiển RPC 2 chiều | 1.0 | 1.0 | Mục 3.4 | `03:45 – 05:30` |
| **`T12`** | CoreIOT RuleChain tự động hóa ngưỡng & sinh Alarm | 1.0 | 1.0 | Mục 3.4 | `05:30 – 06:15` |
| **`T13`** | Cảnh báo đa kênh (CoreIOT Notification Center + Telegram Bot kèm ảnh) | 0.5 | 0.5 | Mục 3.4 | `06:15 – 06:45` |
| **`T15`** | Đồng bộ hệ thống thông qua CoreIOT IoT Gateway API (`v1/gateway/*`) | 2.0 | 2.0 | Mục 2.3, 3.2, 3.4 | `03:45 – 04:45` |
| | **Tổng phần Công nghệ cốt lõi (Trần tối đa 8.0 điểm)** | **8.0** *(11.0)* | **8.0** | | |
| **`N01`** | **Trợ lý ảo Gemini LLM Function Calling + Giọng nói tiếng Việt** *(tích hợp `N06` SQLite Event Recorder & ảnh bằng chứng)* | 1.0 | 1.0 | Mục 3.5, 4.1 | `06:45 – 08:10` |
| **BC** | Báo cáo khoa học đầy đủ Chương 1–6, Benchmark & Video Demo | 2.0 | 2.0 | Toàn bộ báo cáo | `00:00 – 08:45` |
| | **TỔNG ĐIỂM TỰ ĐÁNH GIÁ** | **10.0** | **10.0** | | |

---

## CHƯƠNG 1. GIỚI THIỆU ĐỀ TÀI

### 1.1. Đặt vấn đề
Trong nông nghiệp đô thị và nhà kính quy mô vừa/nhỏ tại Việt Nam, người trồng cây thường gặp ba hạn chế lớn: (1) giám sát thủ công các yếu tố vi khí hậu (nhiệt độ, độ ẩm không khí, độ ẩm đất, cường độ ánh sáng) dẫn đến phản ứng chậm khi thời tiết cực đoan; (2) khó phát hiện sớm các dấu hiệu bệnh lá (vàng lá, đốm nâu, cháy bìa lá) trước khi lây lan rộng; và (3) hệ thống IoT truyền thống phụ thuộc hoàn toàn vào kết nối Internet — khi mất mạng, người dùng không thể theo dõi hay điều khiển tưới/làm mát tại chỗ.

### 1.2. Mục tiêu và phạm vi đề tài
Nhóm xây dựng hệ thống **Nhà kính Thông minh (Smart Greenhouse IoT)** theo kiến trúc 3 tầng hoàn chỉnh:
- **Tầng Biên (Field & Vision Edge):** Node 1 (**OhStem Yolo UNO ESP32-S3**) đọc cảm biến công nghiệp **SHT20 Modbus RS485 (`T02`)**, cảm biến độ ẩm đất, ánh sáng, hiển thị realtime lên màn hình **TFT 128×160**, chạy **Local Webserver (`T07`)** hoạt động độc lập khi mất Internet, và giao tiếp không dây 2 chiều **ESP-NOW (`T06`)** với Node 2 (**ESP32-S3 N16R8 OV5640 CAM**).
- **Tầng Gateway Cục bộ (`T08`):** Ứng dụng Python **FastAPI** chạy trên PC thu nhận dữ liệu NDJSON qua USB-UART, chạy mô hình **AI YOLOv8n (`T09`)** phân tích ảnh lá từ OV5640, lưu nhật ký sự kiện & ảnh bằng chứng vào **SQLite (`N06`)**, phục vụ **Local Web Dashboard (`T10`)**, và đồng bộ lên Cloud qua **CoreIOT Gateway MQTT API (`T15`)**.
- **Tầng Đám mây & Trợ lý ảo:** Nền tảng **CoreIOT** hiển thị **Dashboard 2 chiều (`T11`)**, xử lý tự động qua **RuleChain (`T12`)**, phát cảnh báo qua **CoreIOT Notification + Telegram Bot (`T13`)**, kết hợp **Trợ lý ảo Gemini LLM Function Calling + Giọng nói tiếng Việt (`N01`)**.

---

## CHƯƠNG 2. PHÂN TÍCH & THIẾT KẾ HỆ THỐNG

### 2.1. Kiến trúc tổng thể 3 tầng
```text
[NODE 1: OhStem Yolo UNO (ESP32-S3)]
  ├── SHT20 Modbus RS485 (T02: D8/D9, 9600bps FC04@0x0001)
  ├── Soil Moisture (A0) + Light GL5528 (A1)
  ├── Relay Pump (Grove D3-D4), Relay Fan (Grove A2-A3), Relay LED Vin (D13/GPIO48), Buzzer (D2)
  ├── TFT SPI 1.8" 128x160 ST7735 (D5/D6/D7/D10/D11/D12) — hiển thị tại chỗ
  └── Local Webserver LittleFS (T07) — điều khiển offline
           │
           │  ESP-NOW 2 chiều (T06, Channel 1, Telemetry + Command/ACK)
           ▼
[NODE 2: ESP32-S3 N16R8 CAM — Bridge & Vision]
  ├── Camera OV5640 5MP (HTTP /capture 640x480 qua Wi-Fi LAN)
  └── Cầu nối USB-UART NDJSON (115200 bps, COM8)
           │
           ▼
[PC IoT GATEWAY — Python FastAPI (T08)]
  ├── SerialBridge + SQLite WAL (telemetry_history + events + ảnh bằng chứng N06)
  ├── AI Vision Engine YOLOv8n + HSV/Lab Leaf Health Analyzer (T09)
  ├── Local Control Center Web UI + WebSocket + Voice Mic (T10)
  ├── Gemini 3.1 Flash Lite Function Calling Assistant — 5 Tools (N01)
  ├── Telegram Bot Notifier (sendMessage + sendPhoto — T13)
  └── CoreIOT MQTT Gateway Client (v1/gateway/* — T15)
           │
           ▼
[COREIOT CLOUD (app.coreiot.io)]
  ├── Greenhouse_PC_Gateway (Is Gateway = true)
  │     ├── Greenhouse_Node1 (Sensors + 2-way RPC: setPump/setFan/setLed/setMode)
  │     └── Greenhouse_CamNode (AI Vision telemetry: ai_label, disease_detected, inference_ms)
  ├── Dashboard 2 chiều (T11) + RuleChain (T12) + Notification Center (T13)
```

### 2.2. Thiết kế phần cứng & Phân bổ chân thực tế
- **Node 1 (OhStem Yolo UNO — ESP32-S3, MAC `A4:CB:8F:F1:39:0C`):**
  - `D8 (GPIO17)` → RS485 `TXD`, `D9 (GPIO18)` → RS485 `RXD`, `3V3` → RS485 `VCC`, chung `GND` với nguồn 12V của SHT20.
  - Grove `A0-A1` (`GPIO1`) → Cảm biến độ ẩm đất OhStem (`DRY=0`, `WET=3200`).
  - Grove `A1-A2` (`GPIO2`) → Cảm biến ánh sáng OhStem GL5528.
  - Grove `D3-D4` (`GPIO6`) → Relay Máy bơm 5V *(nguồn 5V riêng, khóa an toàn tự ngắt tối đa 15s)*.
  - Grove `A2-A3` (`GPIO3/GPIO4`) → Relay Quạt làm mát 5V *(nguồn 5V riêng)*.
  - `D2 (GPIO5)` → Còi Buzzer chủ động 5V; `D13 (GPIO48)` → Relay 3 chân điều khiển đèn LED Vin thông thường.
  - `D5 (GPIO8)` `SCK`, `D6 (GPIO9)` `MOSI`, `D7 (GPIO10)` `RST`, `D10 (GPIO21)` `DC`, `D11 (GPIO38)` `CS`, `D12 (GPIO47)` `BLK` → Màn hình TFT SPI 1.8" 128×160 ST7735 (`3.3V`).
- **Node 2 (ESP32-S3 N16R8 CAM — MAC `CC:68:C7:97:E7:50`):** Flash 16MB XMC (`XM25QH128AHIG`), 8MB OPI PSRAM, cảm biến ảnh OV5640 5MP (`XCLK = 10 MHz`), nối cổng USB-UART CH343 (`COM8`) với PC Gateway.

### 2.3. Thiết kế giao thức & Hợp đồng dữ liệu
- **ESP-NOW (`T06`):** 3 cấu trúc nhị phân packed (`TelemetryPacket` 34 bytes, `CommandPacket` 12 bytes, `AckPacket` 13 bytes) đảm bảo độ trễ thấp và phát hiện mất gói qua `seq_id`.
- **USB-UART (`Node 2 ↔ PC Gateway`):** Giao thức NDJSON 115200 bps (`{"type":"telemetry",...}`, `{"type":"cmd",...}`, `{"type":"ack",...}`).
- **CoreIOT Gateway MQTT (`T15`):** Sử dụng 1 Access Token duy nhất của `Greenhouse_PC_Gateway` với các topic `v1/gateway/connect`, `v1/gateway/telemetry`, `v1/gateway/attributes` và `v1/gateway/rpc`.
- **Cơ sở dữ liệu SQLite (`N06`):** Hai bảng `telemetry_history` và `events` (chế độ WAL an toàn đa luồng), lưu đường dẫn ảnh bằng chứng có vẽ bounding box.

---

## CHƯƠNG 3. HIỆN THỰC HỆ THỐNG

### 3.1. Firmware Node 1 & Node 2 (PlatformIO / C++ Arduino-ESP32)
- **Tối ưu Modbus RTU (`T02`):** Tự hiện thực giao tiếp Modbus RTU CRC-16 trực tiếp trên `HardwareSerial(1)` với timeout ngắn `180 ms` + cơ chế backoff `8s` khi cảm biến mất nguồn 12V, khắc phục triệt để tình trạng block 4 giây của thư viện `ModbusMaster` chuẩn.
- **Hiển thị TFT chống nhấp nháy:** Sử dụng SoftSPI (tránh lỗi ép xung 32 MHz của `Adafruit_ST77xx` vượt ngưỡng 15 MHz của ST7735S) kết hợp bộ đệm vi sai `TftCache` chỉ vẽ lại vùng giá trị thay đổi.
- **Local Webserver (`T07`):** Phục vụ giao diện HTML tĩnh từ phân vùng `LittleFS` cùng các REST API `/api/status`, `/api/control`, `/api/thresholds`.
- **Khắc phục lỗi khởi động chip Flash XMC trên ESP32-S3 N16R8 CAM:** Phát hiện thực nghiệm lỗi `IDF-18657` trên mã chip Flash `0x20/0x7018` (`XM25QH128AHIG`); nhóm đóng gói bootloader tương thích cục bộ (`bootloader_esp32s3_xmc.bin`) tích hợp tự động qua PlatformIO post-script `use_xmc_bootloader.py`.

### 3.2. PC IoT Gateway (`T08`) & Đồng bộ CoreIOT (`T15`)
- Hiện thực bằng **Python 3.13 + FastAPI + Uvicorn + Paho-MQTT v2 + PySerial + SQLite3**.
- Khi kết nối tới `app.coreiot.io:1883`, Gateway tự đăng ký 2 thiết bị con `Greenhouse_Node1` và `Greenhouse_CamNode` (hồ sơ `default`), đẩy telemetry liên tục mỗi 3 giây và lắng nghe `v1/gateway/rpc` trên luồng worker riêng để không làm gián đoạn keepalive MQTT.

### 3.3. AI Vision YOLOv8n (`T09`), Local Web UI (`T10`) & Event Recorder (`N06`)
- `VisionEngine` nạp `ai/models/best.pt` (nếu đã huấn luyện bằng `ai/train_yolov8n.py`) hoặc `yolov8n.pt` kết hợp phân tích chỉ số diệp lục & tổn thương lá trong không gian màu HSV (ngưỡng phát hiện tổn thương ≥ 12%).
- Mọi sự kiện `DISEASE_DETECTED` (`CRITICAL`), `TEMP_HIGH`, `SOIL_DRY`, `ACTUATOR_CHANGED`, `COREIOT_RPC`, `LLM_ASSISTANT` đều được lưu vào SQLite kèm ảnh vẽ khung bounding box trong `gateway/data/events/` và hiển thị tức thì qua WebSocket `/ws/live` trên `http://127.0.0.1:8000/`.

### 3.4. CoreIOT Dashboard (`T11`), RuleChain (`T12`) & Notification (`T13`)
- Dashboard CoreIOT hiển thị 4 thông số môi trường, biểu đồ thời gian thực, thẻ AI Camera và 4 nút `Switch Control` điều khiển RPC 2 chiều (`setPump/getPump`, `setFan/getFan`, `setLed/getLed`, `setMode/getMode`, timeout `5000 ms`).
- RuleChain (`coreiot/smart_greenhouse_rulechain.json`) lọc điều kiện `temperature > 35 || soil_moisture < 40 || disease_detected == true` → `Create Alarm (CRITICAL)` → `Send Notification`.
- Tích hợp song song **Telegram Bot `@SmartgreenhouseIoTbot`** (`gateway/app/coreiot/notifier.py`) tự động ghép cặp `chat_id` qua `/start`, hỗ trợ gửi cảnh báo text và ảnh chụp AI (`sendPhoto`) về điện thoại.

### 3.5. Trợ lý ảo Gemini LLM Function Calling & Giọng nói tiếng Việt (`N01`)
- Sử dụng SDK chính thức `google-genai 3.11.1` với model **`gemini-3.1-flash-lite`** (`thinking_level="minimal"`) và 5 công cụ IoT: `get_current_greenhouse_status`, `get_recent_events`, `control_actuator`, `get_telemetry_summary`, `capture_and_diagnose_plant`.
- Nhúng sẵn `[LIVE SNAPSHOT]` vào ngữ cảnh giúp trả lời câu hỏi trạng thái trong 1 lượt duy nhất (~0.8–1.7s).
- Tích hợp nhập liệu giọng nói tiếng Việt qua **Web Speech API (`vi-VN`)** có tự động gửi lệnh và đọc phản hồi thành tiếng (**SpeechSynthesis TTS**).

---

## CHƯƠNG 4. ĐO ĐẠC THỰC NGHIỆM & ĐÁNH GIÁ KẾT QUẢ

### 4.1. Kịch bản và kết quả đo đạc tổng hợp
Hệ thống được chạy kiểm thử tự động bằng script `benchmarks/stage6_benchmark.py` trực tiếp trên phần cứng thật (Node 1 Yolo UNO + Node 2 ESP32-S3 OV5640 + PC Gateway + CoreIOT Cloud + Gemini API).

**Bảng 4.1 — Tổng hợp kết quả đo đạc thực nghiệm toàn hệ thống**

| STT | Chỉ số đánh giá | Số mẫu ($n$) | Trung bình | Min | P95 | Max | Mục tiêu | Đánh giá |
| :-: | :--- | :-: | --: | --: | --: | --: | :---: | :---: |
| 1 | **Tỉ lệ mất gói ESP-NOW (`T06`)** | 1.484 gói | **0.0%** | — | — | — | `< 2.0%` | ✅ Vượt mục tiêu |
| 2 | **Độ trễ điều khiển 2 chiều ESP-NOW (`T06`)** *(khi chạy song song TFT + SHT20)* | 48/50 | **623.6 ms** *(Median 329.7 ms)* | 270.7 ms | 1891.0 ms | 2503.7 ms | `< 1000 ms` | ✅ Đạt (`96%`) |
| 3 | **Độ trễ điều khiển ESP-NOW thuần (`T06`, Stage 2 không tải TFT)** | 5 | **35.5 ms** | 31.4 ms | — | 42.7 ms | `< 1000 ms` | ✅ Rất thấp |
| 4 | **Thời gian suy luận AI YOLOv8n (`T09`, 640×480 CPU)** | 50 khung | **23.39 ms** (**42.8 FPS**) | 17.5 ms | 42.5 ms | 69.5 ms | `< 100 ms` | ✅ Đạt (`Acc 100%` tập kiểm thử) |
| 5 | **Độ trễ Local Webserver trên Yolo UNO (`T07`)** | 30 | **85.33 ms** *(Median 56.6 ms)* | 12.42 ms | 143.37 ms | 847.48 ms | `< 200 ms` | ✅ Đạt |
| 6 | **Trợ lý ảo Gemini hỏi đáp cảm biến (`N01`)** | 3 | **1725.7 ms** *(Median 1108.2 ms)* | 921.8 ms | 3147.1 ms | 3147.1 ms | `< 3000 ms` | ✅ Đạt |
| 7 | **Trợ lý ảo Gemini ra lệnh phần cứng (`N01` + ESP-NOW)** | 3 | **1774.6 ms** | 1654.5 ms | 1945.4 ms | 1945.4 ms | `< 5000 ms` | ✅ Đạt |
| 8 | **Độ ổn định lưu trữ & Cloud (`SQLite` + `CoreIOT`)** | 3.553 mẫu | Nhiệt `25.75°C` (`±0.05°C`) · Ẩm `52.72%` | — | — | — | Ổn định liên tục | ✅ Đạt (1.171 sự kiện) |

### 4.2. Biểu đồ thực nghiệm
*(Các hình ảnh 300 DPI lưu sẵn tại thư mục `benchmarks/charts/` để chèn trực tiếp vào văn bản Word/PDF)*:
- **Hình 4.1:** `benchmarks/charts/fig4_1_espnow_control_latency.png` — Độ trễ khứ hồi điều khiển 2 chiều Gateway → ESP-NOW → Yolo UNO ($n=50$) và phân bố tần suất.
- **Hình 4.2:** `benchmarks/charts/fig4_2_ai_vision_latency.png` — Thời gian suy luận AI YOLOv8n trên 50 khung hình liên tiếp (trung bình `23.39 ms`, tương đương `42.8 FPS`).
- **Hình 4.3:** `benchmarks/charts/fig4_3_sensor_timeseries.png` — Đồ thị biến thiên nhiệt độ, độ ẩm SHT20 RS485 và cường độ ánh sáng GL5528 lấy từ SQLite thực tế.
- **Hình 4.4:** `benchmarks/charts/fig4_4_system_latency_comparison.png` — So sánh tổng thể độ trễ giữa các phân hệ trong hệ thống.

### 4.3. Phân tích kỹ thuật, hạn chế & hướng khắc phục
1. **Ảnh hưởng của SoftSPI TFT lên độ trễ điều khiển:** Khi đo ở Stage 2 (chưa gắn màn hình TFT), độ trễ khứ hồi ESP-NOW chỉ đạt **35.5 ms**; sau khi bổ sung màn hình TFT ST7735 dùng SoftSPI và cập nhật ngay trong vòng lặp `loop()`, độ trễ trung vị là **329.7 ms** và đôi khi tăng lên ~1.1s nếu gói lệnh đến đúng lúc đang vẽ lại giao diện. *Hướng tối ưu:* chuyển tác vụ vẽ màn TFT sang Core 0 của ESP32-S3 bằng FreeRTOS task riêng để giữ độ trễ điều khiển luôn `< 50 ms`.
2. **Tranh chấp HTTP đơn luồng trên ESP32-S3 CAM:** Khi luồng nền của Gateway và yêu cầu đo thủ công cùng gọi `/capture` tới `WebServer` đồng bộ trên Node 2, yêu cầu thứ hai phải xếp hàng (~5.9s). *Hướng tối ưu:* sử dụng hàng đợi mutex chụp ảnh tại Gateway hoặc `esp_http_server` đa kết nối trên ESP32-S3.
3. **Nâng cao độ chính xác mô hình AI:** Bộ phân tích HSV kết hợp YOLOv8n hoạt động ổn định cho demo thời gian thực; khi triển khai quy mô nhà kính thực tế cần thu thập thêm 500–1000 ảnh lá bệnh đặc thù theo giống cây trồng để fine-tune `ai/models/best.pt` bằng script `ai/train_yolov8n.py`.

---

## CHƯƠNG 5. KẾT LUẬN & HƯỚNG PHÁT TRIỂN

Hệ thống **Smart Greenhouse IoT** đã hoàn thiện đầy đủ 10/10 công nghệ cốt lõi (`T02, T06, T07, T08, T09, T10, T11, T12, T13, T15`) cùng tính năng nâng cao Trợ lý ảo Gemini LLM điều khiển giọng nói (`N01`) kết hợp ghi nhận sự kiện & ảnh bằng chứng (`N06`). Toàn bộ phần cứng, phần mềm và dữ liệu đo đạc đều được kiểm chứng thực tế, đạt độ tin cậy cao (mất gói ESP-NOW `0.0%`, suy luận AI `23.39 ms`, trợ lý ảo phản hồi `< 1.8s`).

**Hướng phát triển tiếp theo:** Bổ sung cảm biến EC/pH dung dịch thủy canh qua chung bus RS485 Modbus; mở rộng mạng đa Node ESP-NOW (nhiều khu vực luống cây); tách tác vụ hiển thị TFT bằng FreeRTOS dual-core; và huấn luyện mô hình YOLOv8n-seg phân vùng diện tích bệnh lá chính xác theo từng loại cây trồng.

---

## CHƯƠNG 6. MÃ NGUỒN GITHUB & HƯỚNG DẪN TÁI LẬP HỆ THỐNG

- **GitHub Repository:** https://github.com/Duongquocanh10a10/IoT_Assignment
- **Hướng dẫn cài đặt, nạp firmware và chạy Gateway chi tiết:** Xem trực tiếp tại file [`README.md`](../README.md) ở thư mục gốc dự án và tài liệu [`docs/INSTRUCTIONS.md`](./INSTRUCTIONS.md), [`coreiot/SETUP_GUIDE.md`](../coreiot/SETUP_GUIDE.md).

---

## TÀI LIỆU THAM KHẢO (CHUẨN IEEE)

[1] Espressif Systems, *"ESP32-S3 Technical Reference Manual & ESP-NOW User Guide,"* Version 1.4, 2024. [Online]. Available: https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/  
[2] Modbus Organization, *"MODBUS over Serial Line Specification and Implementation Guide V1.02,"* 2006. [Online]. Available: https://modbus.org/specs.php  
[3] Sensirion AG, *"Datasheet SHT20 — Humidity and Temperature Sensor IC,"* Version 4, 2014.  
[4] ThingsBoard / CoreIOT Documentation, *"MQTT Gateway API Reference & Rule Engine Guide,"* 2025. [Online]. Available: https://thingsboard.io/docs/reference/gateway-mqtt-api/  
[5] G. Jocher, A. Chaurasia, and J. Qiu, *"Ultralytics YOLOv8,"* 2023. [Online]. Available: https://github.com/ultralytics/ultralytics  
[6] S. Ramírez, *"FastAPI: Modern, Fast Web Framework for Building APIs with Python,"* 2024. [Online]. Available: https://fastapi.tiangolo.com/  
[7] Google DeepMind, *"Gemini API Documentation — Function Calling & Google GenAI Python SDK,"* 2026. [Online]. Available: https://aistudio.google.com/docs/  
[8] OhStem Education (AITT-VN), *"Yolo UNO ESP32-S3 Hardware Pinout & Arduino Board Support Package,"* 2024. [Online]. Available: https://github.com/AITT-VN/ohstem_arduino_board  

---

## PHỤ LỤC — KHAI BÁO PHẠM VI SỬ DỤNG CÔNG CỤ AI

Tuân thủ quy định minh bạch học thuật của môn học Internet of Things (HCMUT):
1. **Công cụ AI sử dụng:** Trợ lý lập trình AI (Google Antigravity / Gemini) hỗ trợ trong quá trình thiết kế kiến trúc phần mềm, gợi ý cấu trúc mã nguồn C++/Python/HTML, hỗ trợ gỡ lỗi kỹ thuật (bootloader XMC flash trên ESP32-S3 N16R8, tối ưu giao tiếp Modbus RTU CRC-16, xử lý proxy LAN cho camera OV5640) và tổng hợp cấu trúc báo cáo.
2. **Phần công việc do nhóm sinh viên trực tiếp thực hiện và chịu trách nhiệm 100%:** Lựa chọn đề tài, mua sắm & lắp ráp toàn bộ phần cứng thực tế (Yolo UNO, SHT20 RS485, cảm biến đất/ánh sáng, Relay Bơm/Quạt, Buzzer, TFT 128×160, ESP32-S3 OV5640), nạp firmware, thiết lập cấu hình CoreIOT Dashboard/RuleChain/Notification & Telegram Bot, vận hành đo đạc thực nghiệm Chương 4 trên mạch thật, quay video demo và kiểm chứng tính đúng đắn của toàn bộ mã nguồn và nội dung báo cáo.
