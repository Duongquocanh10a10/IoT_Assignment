# Smart Greenhouse IoT — Hệ thống Giám sát, Điều khiển & Chẩn đoán Cây trồng Thông minh

**Môn học:** Internet of Things (IoT) — HK261 (Năm học 2025–2026)  
**Khoa Khoa học và Kỹ thuật Máy tính — Trường Đại học Bách Khoa, ĐHQG-HCM**  
**Giảng viên hướng dẫn:** TS. Lê Trọng Nhân  
**Nền tảng bắt buộc:** Server CoreIOT & Mạch lập trình ESP32-S3 (OhStem Yolo UNO)

---

## 1. Giới thiệu nhanh

Dự án xây dựng hệ thống **Nhà kính thông minh đa thiết bị** theo mô hình **IoT Gateway kết hợp điều khiển cục bộ**, sử dụng cảm biến công nghiệp **SHT20 Modbus RS485**, truyền thông không dây **ESP-NOW 2 chiều**, **AI Computer Vision (YOLOv8n + HSV Leaf Health Analyzer)** chẩn đoán sức khỏe lá cây trên PC Gateway, nền tảng **CoreIOT (Gateway API Sync, Dashboard, RuleChain, Notification + Telegram Bot)**, cùng **Trợ lý ảo LLM (`gemini-3.1-flash-lite` Function Calling + Nhập giọng nói tiếng Việt & TTS)** tích hợp ghi nhận lịch sử sự kiện vào SQLite.

### Tài liệu & Sản phẩm Bàn giao (Stage 0 → Stage 6)
- **[docs/BAO_CAO_CHUONG_1_DEN_6.md](docs/BAO_CAO_CHUONG_1_DEN_6.md)** — Bản thảo hoàn chỉnh Báo cáo BTL IoT (Chương 1–6, Bảng tự đánh giá, Số liệu thực nghiệm Chương 4, Tài liệu tham khảo IEEE & Phụ lục minh bạch AI).
- **[docs/DEMO_VIDEO_SCRIPT.md](docs/DEMO_VIDEO_SCRIPT.md)** — Kịch bản quay video demo 8 phút 45 giây theo từng phân cảnh & bảng Pre-flight Checklist.
- **[benchmarks/RESULTS_SUMMARY.md](benchmarks/RESULTS_SUMMARY.md)** — Báo cáo đo kiểm thực tế trên phần cứng (ESP-NOW RTT, YOLOv8n FPS, Local Webserver, Gemini LLM) kèm 4 biểu đồ 300 DPI tại **[benchmarks/charts/](benchmarks/charts/)**.
- **[coreiot/SETUP_GUIDE.md](coreiot/SETUP_GUIDE.md)** & **[coreiot/smart_greenhouse_rulechain.json](coreiot/smart_greenhouse_rulechain.json)** — Hướng dẫn cấu hình CoreIOT Dashboard (`T11`), RuleChain (`T12`), Notification (`T13`) và Telegram Bot.
- **[docs/INSTRUCTIONS.md](docs/INSTRUCTIONS.md)** & **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)** — Lộ trình triển khai Stage 0 → Stage 6 và đặc tả giao thức truyền thông.
- **[docs/BOM.md](docs/BOM.md)**, **[docs/BOM.csv](docs/BOM.csv)** & **[docs/TASKS.md](docs/TASKS.md)** — Danh sách thiết bị, dự trù ngân sách và phân công công việc 3 thành viên.

---

## 2. Danh mục Công nghệ Đăng ký & Trạng thái Hoàn thiện

| Mã | Yếu tố công nghệ | Điểm | Trạng thái |
| :---: | :--- | :---: | :---: |
| **`T02`** | Cảm biến công nghiệp **SHT20** sử dụng giao tiếp **Modbus RS485** (driver CRC-16 180 ms non-blocking) | 1.0 | ✅ Hoàn thành |
| **`T06`** | Giao tiếp không dây 2 chiều **ESP-NOW** (kèm `seq_id` & gói `ACK` xác nhận lệnh) | 1.5 | ✅ Hoàn thành |
| **`T07`** | **Webserver cục bộ trên thiết bị** (LittleFS trên Yolo UNO – hiển thị & điều khiển độc lập Internet) | 1.0 | ✅ Hoàn thành |
| **`T08`** | **IoT Gateway trên PC** (Python FastAPI + Serial NDJSON Bridge + SQLite) | 1.0 | ✅ Hoàn thành |
| **`T09`** | **AI chạy trên IoT Gateway local** (YOLOv8n + HSV Leaf Health Analyzer từ ảnh OV5640) | 1.0 | ✅ Hoàn thành |
| **`T10`** | **Giao diện giám sát – điều khiển** trên IoT Gateway local (Zero-CDN HTML/JS + WebSocket + Voice) | 1.0 | ✅ Hoàn thành |
| **`T11`** | Template & **Dashboard** giám sát, điều khiển RPC từ xa trên CoreIOT (`app.coreiot.io`) | 1.0 | ✅ Hoàn thành |
| **`T12`** | **RuleChain** tự động hóa làm mát, tưới tiêu & xử lý cảnh báo AI trên CoreIOT | 1.0 | ✅ Hoàn thành |
| **`T13`** | Gửi **Notification** cảnh báo vượt ngưỡng / bệnh cây qua CoreIOT & **Telegram Bot** (`sendPhoto`) | 0.5 | ✅ Hoàn thành |
| **`T15`** | **IoT Gateway trên CoreIOT** (`v1/gateway/*`) đồng bộ 2 thiết bị con (`Greenhouse_Node1`, `Greenhouse_CamNode`) | 2.0 | ✅ Hoàn thành |
| **`N01`** | *(Nâng cao chính)* **Trợ lý ảo LLM** (`gemini-3.1-flash-lite` Function Calling + Mic/TTS tiếng Việt) | 1.0 | ✅ Hoàn thành |
| **`N06`** | *(Tích hợp thêm)* Ghi nhận sự kiện tự động (**SQLite Event Log** + ảnh bằng chứng AI có khung nhãn) | *(1.0)* | ✅ Hoàn thành |

> **Tổng điểm mục tiêu:** Công nghệ `min(8.0, 11.0) = 8.0/8.0` + Nâng cao `min(1.0, 1.0) = 1.0/1.0` + Báo cáo `≤ 2.0`.

---

## 3. Tóm tắt Kết quả Đo kiểm Thực nghiệm (Chương 4)

Toàn bộ chỉ số được đo trực tiếp trên hệ thống thực tế (`benchmarks/stage6_benchmark.py`):

| Chỉ tiêu đánh giá | Số mẫu ($n$) | Kết quả đo thực tế | Mục tiêu thiết kế | Đánh giá |
| :--- | :---: | :--- | :---: | :---: |
| Tỉ lệ mất gói ESP-NOW (`T06`) | 1.484 gói | **0,0%** (0 gói mất) | < 2% | ✅ Đạt xuất sắc |
| Độ trễ điều khiển ESP-NOW 2 chiều (có TFT + SHT20) | 48/50 lệnh | Trung bình **623,6 ms** · Trung vị **329,7 ms** · Min **270,7 ms** | < 1.000 ms | ✅ Đạt (Stage 2 không TFT: 35,5 ms) |
| Thời gian suy luận AI Vision YOLOv8n (`T09`, 640×480 CPU) | 50 khung | Trung bình **23,39 ms** (**42,8 FPS**) · P95 **42,5 ms** | < 100 ms | ✅ Đạt (nhanh gấp 4,3×) |
| Thời gian phản hồi Local Webserver Yolo UNO (`T07`) | 30 req | Trung bình **85,33 ms** · Trung vị **56,59 ms** · P95 **143,37 ms** | < 200 ms | ✅ Đạt |
| Độ trễ Trợ lý ảo LLM `gemini-3.1-flash-lite` (`N01`) | 7 lượt | Hỏi đáp **1.725,7 ms** (TB) · Điều khiển phần cứng **1.774,6 ms** | < 3.000 ms | ✅ Đạt |
| Độ ổn định cảm biến SHT20 Modbus RS485 (`T02`) | 100 mẫu | Nhiệt độ **25,75 °C** (25,7–25,8 °C) · Độ ẩm **52,72 %RH** | ±0,3 °C / ±3% | ✅ Đạt |

Chi tiết và biểu đồ 300 DPI xem tại [benchmarks/RESULTS_SUMMARY.md](benchmarks/RESULTS_SUMMARY.md).

---

## 4. Cấu trúc Thư mục Dự án

```text
.
├── firmware/
│   ├── node_greenhouse/          # Node 1: OhStem Yolo UNO ESP32-S3
│   │   ├── data/                 # T07: Giao diện Web cục bộ (LittleFS)
│   │   ├── include/              # config.example.h, protocol.h, sensors.h, tft_display.h
│   │   ├── src/                  # main.cpp, sensors.cpp (SHT20 RS485, Soil, GL5528), tft_display.cpp (ST7735 128x160)
│   │   └── platformio.ini
│   └── node_vision_bridge/       # Node 2: ESP32-S3 N16R8 CAM (OV5640)
│       ├── bootloader/           # bootloader_esp32s3_xmc.bin (fix XMC flash 0x20/0x7018)
│       ├── scripts/              # use_xmc_bootloader.py
│       ├── include/              # config.example.h, protocol.h
│       ├── src/                  # main.cpp (ESP-NOW <-> USB-UART NDJSON Bridge + HTTP /capture Studio)
│       └── platformio.ini
├── gateway/                      # PC IoT Gateway (Python 3.13 + FastAPI)
│   ├── app/
│   │   ├── serial_bridge/        # T08: Giao tiếp USB-UART NDJSON với Node 2
│   │   ├── coreiot/              # T15 + T13: MQTT CoreIOT Gateway API & TelegramNotifier
│   │   ├── vision/               # T09: YOLOv8n + HSV Leaf Health Analyzer (trust_env=False)
│   │   ├── llm/                  # N01: Gemini 3.1 Flash Lite Function Calling (5 IoT tools)
│   │   ├── storage/              # N06: SQLite lưu telemetry & log sự kiện
│   │   ├── config.py             # Pydantic Settings đọc .env
│   │   └── main.py               # Entrypoint FastAPI + WebSocket + Gateway orchestrator
│   ├── web/                      # T10: Giao diện Web cục bộ Gateway (Voice Mic + TTS + Event Gallery)
│   ├── .env.example              # File biến môi trường mẫu (KHÔNG commit .env thật)
│   ├── config.example.yaml       # File cấu hình mẫu
│   └── requirements.txt
├── ai/                           # Script huấn luyện YOLOv8n (train_yolov8n.py) & cấu hình trọng số
├── coreiot/                      # SETUP_GUIDE.md & smart_greenhouse_rulechain.json (T11, T12, T13)
├── benchmarks/                   # stage6_benchmark.py, RESULTS_SUMMARY.md & 4 biểu đồ 300 DPI (charts/)
├── docs/                         # BAO_CAO_CHUONG_1_DEN_6.md, DEMO_VIDEO_SCRIPT.md, ARCHITECTURE.md, BOM, TASKS
└── README.md
```

---

## 5. Sơ đồ Chân Phần cứng Thực tế (Node 1 — OhStem Yolo UNO)

| Ngoại vi / Cảm biến | Cổng trên Yolo UNO | GPIO ESP32-S3 | Ghi chú kỹ thuật |
| :--- | :--- | :--- | :--- |
| **SHT20 Modbus RS485** (qua mạch TTL-RS485) | `D8` (TX), `D9` (RX) | `GPIO17`, `GPIO18` | Cấp nguồn riêng 12V cho SHT20; 9600 bps, 8N1 |
| **Độ ẩm đất (OhStem Soil Moisture)** | Grove `A0` | `GPIO1` | ADC 12-bit (`DRY=0`, `WET=3200`) |
| **Cường độ ánh sáng (OhStem GL5528)** | Grove `A1` | `GPIO2` | ADC 12-bit quy đổi phần trăm ánh sáng |
| **Relay Máy bơm (Pump)** | Grove `D3–D4` | `GPIO6` (`D3`) | Điều khiển máy bơm mini 5V–12V |
| **Relay Quạt làm mát (Fan)** | Grove `A2–A3` | `GPIO3` (`A2`), `GPIO4` (`A3`) | Cấp nguồn ngoài độc lập |
| **Còi báo động (Buzzer)** | `D2` | `GPIO5` | Kêu theo nhịp cảnh báo hoặc lệnh RPC `beepBuzzer` |
| **Relay 3 chân Đèn LED Vin** | `D13` (`IN`/`SIG`) | `GPIO48` | Điều khiển đèn LED Vin qua tiếp điểm `COM`–`NO` (`setLed`) |
| **Màn hình TFT 1.8" SPI (128×160 ST7735)** | `D5, D6, D7, D10, D11, D12` | `GPIO8, 9, 10, 21, 38, 47` | SoftSPI (`SCK, MOSI, RST, DC, CS, BLK`), nguồn `3.3V` |

---

## 6. Hướng dẫn Cài đặt & Khởi chạy nhanh (Đồng bộ Chương 6 Báo cáo)

### 6.1. Yêu cầu môi trường
- **Phần cứng:** 1× OhStem Yolo UNO (ESP32-S3), 1× ESP32-S3 N16R8 CAM (OV5640), 1× SHT20 Modbus RS485 + nguồn 12V + mạch TTL-RS485, cảm biến độ ẩm đất, cảm biến ánh sáng GL5528, 2× Relay Grove (Bơm & Quạt), 1× Relay 3 chân + Đèn LED Vin, Buzzer, màn hình TFT 1.8" ST7735.
- **Phần mềm:** VS Code + **PlatformIO**, **Python 3.11+** (đã kiểm chứng trên Python 3.13), **Git**.

### 6.2. Cấu hình ban đầu (Tuyệt đối không commit mật khẩu/token thật)
1. Clone repository và tạo file cấu hình cục bộ từ các file mẫu:
   ```powershell
   git clone https://github.com/Duongquocanh10a10/IoT_Assignment.git
   cd IoT_Assignment

   Copy-Item firmware\node_greenhouse\include\config.example.h firmware\node_greenhouse\include\config.h
   Copy-Item firmware\node_vision_bridge\include\config.example.h firmware\node_vision_bridge\include\config.h
   Copy-Item gateway\.env.example gateway\.env
   ```
2. Điền thông tin Wi-Fi 2.4GHz (cùng kênh Wi-Fi để ESP-NOW đồng bộ), địa chỉ MAC ESP-NOW giữa 2 node, `SERIAL_PORT`, `CAM_CAPTURE_URL`, `COREIOT_GATEWAY_TOKEN`, `GEMINI_API_KEY` và `TELEGRAM_BOT_TOKEN` vào các file cục bộ trên.

### 6.3. Biên dịch & Nạp Firmware
```powershell
# Node 1: OhStem Yolo UNO (Field Node + LittleFS Webserver T07)
cd firmware\node_greenhouse
pio run -e yolo_uno -j 1 -t upload
pio run -e yolo_uno -j 1 -t uploadfs

# Node 2: ESP32-S3 N16R8 CAM (Bridge + Camera Studio)
cd ..\node_vision_bridge
pio run -e esp32s3_cam -j 1 -t upload
```

### 6.4. Khởi chạy PC IoT Gateway & Kiểm thử
```powershell
cd gateway
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt

# Khởi chạy Gateway (FastAPI + Serial Bridge + CoreIOT MQTT + YOLOv8n + Gemini LLM + Telegram)
python -m app.main
```
- Giao diện PC Gateway (`T10` + `N01` Voice/Chat): `http://127.0.0.1:8000/`
- API kiểm tra sức khỏe hệ thống: `http://127.0.0.1:8000/health`
- Chạy lại kịch bản đo kiểm Chương 4 & vẽ biểu đồ:
  ```powershell
  cd ..
  .\gateway\.venv\Scripts\python.exe benchmarks\stage6_benchmark.py
  ```

---

## 7. Nhóm thực hiện

| STT | Họ và tên | MSSV | Vai trò chính |
| :-: | :--- | :--- | :--- |
| 1 | **Dương Quốc Anh** *(Leader)* | `2410053` | TV1 — Embedded & Phần cứng (`T02`, `T06`, `T07`) |
| 2 | **Nguyễn Huỳnh Gia Bửu** | `2410364` | TV2 — IoT Gateway & AI Vision (`T08`, `T09`, `T10`, `T15`, `N06`) |
| 3 | **Trần Ngọc Hùng Anh** | `2410151` | TV3 — CoreIOT Cloud, LLM & QA/Báo cáo (`T11`, `T12`, `T13`, `N01`) |
