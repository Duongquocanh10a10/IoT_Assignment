# Smart Greenhouse IoT — Hệ thống Giám sát, Điều khiển & Chẩn đoán Cây trồng Thông minh

**Môn học:** Internet of Things (IoT) — HK261 (Năm học 2025–2026)  
**Khoa Khoa học và Kỹ thuật Máy tính — Trường Đại học Bách Khoa, ĐHQG-HCM**  
**Giảng viên hướng dẫn:** TS. Lê Trọng Nhân  
**Nền tảng bắt buộc:** Server CoreIOT & Mạch lập trình ESP32-S3 (YoloUNO)

---

## 1. Giới thiệu nhanh

Dự án xây dựng hệ thống **Nhà kính thông minh đa thiết bị** theo mô hình **IoT Gateway kết hợp điều khiển cục bộ**, sử dụng cảm biến công nghiệp **SHT20 Modbus RS485**, truyền thông không dây **ESP-NOW 2 chiều**, **AI Computer Vision (YOLOv8n)** chẩn đoán sức khỏe lá cây trên Gateway, nền tảng **CoreIOT (Gateway Sync, Dashboard, RuleChain, Notification)**, cùng **Trợ lý ảo LLM (Gemini Function Calling)** tích hợp ghi nhận lịch sử sự kiện.

### Tài liệu quan trọng cho thành viên nhóm (Đọc trước khi code)
- **[docs/INSTRUCTIONS.md](docs/INSTRUCTIONS.md)** — Hướng dẫn chi tiết từng giai đoạn **Stage 0 → Stage 6** & tiêu chí hoàn thành (DoD).
- **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)** — Đặc tả kiến trúc, struct ESP-NOW, JSON USB-UART, MQTT CoreIOT Gateway API, REST/WS & LLM Tools.
- **[docs/BOM.md](docs/BOM.md)** & **[docs/BOM.csv](docs/BOM.csv)** — Danh sách thiết bị đã có & linh kiện cần mua kèm ước tính chi phí.
- **[docs/TASKS.md](docs/TASKS.md)** — Bảng phân công 3 thành viên, quy ước nhánh Git & checklist tiến độ.

---

## 2. Danh mục Công nghệ Đăng ký

| Mã | Yếu tố công nghệ | Điểm | Trạng thái |
| :---: | :--- | :---: | :---: |
| **`T02`** | Cảm biến công nghiệp SHT20 sử dụng giao tiếp **Modbus RS485** | 1.0 | Planned (Stage 1) |
| **`T06`** | Giao tiếp không dây 2 chiều sử dụng **ESP-NOW** (kèm `seq_id` & `ACK`) | 1.5 | Planned (Stage 2) |
| **`T07`** | **Webserver trên thiết bị** (tự hiện thực trên YoloUNO – hiển thị & điều khiển local) | 1.0 | Planned (Stage 2) |
| **`T08`** | **IoT Gateway trên PC** tổng hợp dữ liệu, đẩy CoreIOT & phân phối lệnh RPC | 1.0 | Planned (Stage 3) |
| **`T09`** | **AI chạy trên IoT Gateway local** (YOLOv8n nhận diện lá khỏe/bệnh từ ESP32-S3 CAM) | 1.0 | Planned (Stage 4) |
| **`T10`** | **Giao diện giám sát – điều khiển** trên IoT Gateway local (FastAPI + WebSocket) | 1.0 | Planned (Stage 4) |
| **`T11`** | Template & **Dashboard** giám sát, điều khiển từ xa trên CoreIOT | 1.0 | Planned (Stage 5) |
| **`T12`** | **RuleChain** tự động hóa làm mát, tưới tiêu & xử lý cảnh báo AI | 1.0 | Planned (Stage 5) |
| **`T13`** | Gửi **Notification** cảnh báo khi dữ liệu vượt ngưỡng / AI phát hiện bệnh | 0.5 | Planned (Stage 5) |
| **`T15`** | **IoT Gateway trên CoreIOT** đồng bộ chuẩn với IoT Gateway local | 2.0 | Planned (Stage 3) |
| **`N01`** | *(Nâng cao chính)* **Trợ lý ảo – LLM** (Gemini Function Calling hỏi đáp & điều khiển) | 1.0 | Planned (Stage 5) |
| **`N06`** | *(Tích hợp thêm)* Dashboard tự động phát hiện & **ghi nhận (record) sự kiện** + ảnh bằng chứng | *(1.0)* | Planned (Stage 4) |

> **Tổng điểm mục tiêu:** Công nghệ `min(8, 11.0) = 8.0/8.0` + Nâng cao `min(1, 1.0) = 1.0/1.0` + Báo cáo `≤ 2.0`.

---

## 3. Cấu trúc Thư mục Dự án

```text
.
├── firmware/
│   ├── node_greenhouse/          # Node 1: YoloUNO ESP32-S3 (SHT20 RS485, BH1750, Soil, Relays, ESP-NOW, Webserver T07)
│   │   ├── data/                 # Giao diện Web cục bộ (LittleFS)
│   │   ├── include/              # config.example.h, protocol.h
│   │   ├── src/                  # main.cpp & các module cảm biến/mạng
│   │   └── platformio.ini
│   └── node_vision_bridge/       # Node 2: ESP32-S3 DevKit CAM (ESP-NOW <-> USB-UART Bridge + HTTP /capture)
│       ├── include/              # config.example.h, protocol.h
│       ├── src/                  # main.cpp
│       └── platformio.ini
├── gateway/                      # PC IoT Gateway (Python: Serial, CoreIOT Gateway MQTT, YOLOv8, FastAPI, LLM, SQLite)
│   ├── app/
│   │   ├── serial_bridge/        # T08: Giao tiếp USB-UART với Node 2
│   │   ├── coreiot/              # T15: Đồng bộ MQTT CoreIOT Gateway API
│   │   ├── vision/               # T09: Runner AI YOLOv8n
│   │   ├── llm/                  # N01: Trợ lý ảo Gemini Function Calling
│   │   ├── storage/              # N06: SQLite lưu telemetry & log sự kiện
│   │   └── main.py               # Entrypoint FastAPI + Gateway orchestrator
│   ├── web/                      # T10: Giao diện Web cục bộ Gateway
│   ├── .env.example              # File biến môi trường mẫu (KHÔNG commit .env thật)
│   ├── config.example.yaml       # File cấu hình mẫu
│   └── requirements.txt
├── ai/                           # Notebook Colab huấn luyện YOLOv8n, trọng số & biểu đồ đánh giá (T09)
├── coreiot/                      # File JSON export Dashboard, RuleChain, Device Profiles từ CoreIOT
├── benchmarks/                   # Script đo đạc & vẽ biểu đồ Chương 4 (latency, packet loss, AI metrics)
├── docs/
│   ├── ARCHITECTURE.md           # Đặc tả kiến trúc & giao thức dùng chung
│   ├── INSTRUCTIONS.md           # Hướng dẫn từng Stage (Stage 0 -> Stage 6)
│   ├── BOM.md / BOM.csv          # Danh sách thiết bị & dự trù ngân sách
│   ├── TASKS.md                  # Phân công 3 thành viên & tiến độ
│   └── images/                   # Sơ đồ, ảnh chụp phần cứng & minh chứng báo cáo
└── README.md
```

---

## 4. Hướng dẫn Cài đặt & Khởi chạy nhanh (Đồng bộ Chương 6 Báo cáo)

### 4.1. Yêu cầu môi trường
- **Phần cứng:** 1× YoloUNO (ESP32-S3), 1× ESP32-S3 N16R8 CAM (16MB Flash, 8MB PSRAM, OV3660/OV5660), 1× SHT20 Modbus RS485 (DC 5V–30V), mạch TTL-RS485, cảm biến phụ & Relay (chi tiết tại [docs/BOM.md](docs/BOM.md)).
- **Phần mềm:** VS Code + **PlatformIO**, **Python 3.11+**, **Git**.

### 4.2. Cấu hình ban đầu (Tuyệt đối không commit mật khẩu/token thật)
1. Clone repository và tạo file cấu hình từ các file mẫu:
   ```powershell
   git clone https://github.com/Duongquocanh10a10/IoT_Assignment.git
   cd IoT_Assignment

   # Tạo config cho 2 firmware
   Copy-Item firmware\node_greenhouse\include\config.example.h firmware\node_greenhouse\include\config.h
   Copy-Item firmware\node_vision_bridge\include\config.example.h firmware\node_vision_bridge\include\config.h

   # Tạo config cho PC Gateway
   Copy-Item gateway\.env.example gateway\.env
   Copy-Item gateway\config.example.yaml gateway\config.yaml
   ```
2. Điền thông tin Wi-Fi, địa chỉ MAC ESP-NOW, `COREIOT_GATEWAY_TOKEN`, `SERIAL_PORT` và `GEMINI_API_KEY` vào các file mới tạo.

### 4.3. Biên dịch & Nạp Firmware
```powershell
# Node 1: YoloUNO (Field Node)
cd firmware\node_greenhouse
pio run -e yolo_uno -t upload
pio run -e yolo_uno -t uploadfs

# Node 2: ESP32-S3 DevKit Camera (Vision & Bridge Node)
cd ..\node_vision_bridge
pio run -e esp32s3_cam -t upload
```

### 4.4. Khởi chạy PC IoT Gateway
```powershell
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r gateway\requirements.txt

cd gateway
uvicorn app.main:app --host 0.0.0.0 --port 8000 --reload
```
Truy cập giao diện cục bộ tại `http://localhost:8000` (hoặc `http://localhost:8000/health` để kiểm tra).

---

## 5. Nhóm thực hiện

| STT | Họ và tên | MSSV | Vai trò chính |
| :-: | :--- | :--- | :--- |
| 1 | **Dương Quốc Anh** *(Leader)* | `2410053` | TV1 — Embedded & Phần cứng (`T02`, `T06`, `T07`) |
| 2 | **Nguyễn Huỳnh Gia Bửu** | `2410364` | TV2 — IoT Gateway & AI Vision (`T08`, `T09`, `T10`, `T15`, `N06`) |
| 3 | **Trần Ngọc Hùng Anh** | `2410151` | TV3 — CoreIOT Cloud, LLM & QA/Báo cáo (`T11`, `T12`, `T13`, `N01`) |
