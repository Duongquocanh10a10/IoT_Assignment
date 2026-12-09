# Hướng dẫn Hiện thực Theo Từng Giai đoạn (INSTRUCTIONS.md)

Tài liệu hướng dẫn chi tiết từng **Stage (Stage 0 → Stage 6)** cho dự án **Nhà kính Thông minh (Smart Greenhouse IoT)**. Mỗi Stage đều nêu rõ **Mục tiêu**, **Người phụ trách**, **Các bước làm cụ thể**, và **Tiêu chí hoàn thành (Definition of Done – DoD)** để nhóm kiểm soát tiến độ và gom minh chứng báo cáo ngay trong quá trình làm.

---

## Tổng quan Lộ trình các Stage

| Stage | Tên giai đoạn | Mục tiêu công nghệ | Phụ trách chính | Thời gian dự kiến |
| :---: | :--- | :--- | :---: | :---: |
| **Stage 0** | Thiết lập dự án, Git & Môi trường | Nền tảng làm việc nhóm | Cả 3 TV | Tuần 10 |
| **Stage 1** | Phần cứng cơ bản & Test đơn lẻ từng cảm biến/camera | `T02` (RS485), Camera, Relays | TV1 (chính), TV2 | Tuần 10–11 |
| **Stage 2** | Mạng cục bộ ESP-NOW 2 chiều & Webserver trên YoloUNO | `T06`, `T07` | TV1 | Tuần 11–12 |
| **Stage 3** | IoT Gateway PC & Đồng bộ CoreIOT Gateway | `T08`, `T15` | TV2, TV3 | Tuần 12–13 |
| **Stage 4** | AI Vision trên Gateway, Local Web UI & Event Recording | `T09`, `T10`, `N06` | TV2 (chính), TV3 | Tuần 13–14 |
| **Stage 5** | CoreIOT Dashboard, RuleChain, Notification & Trợ lý ảo LLM | `T11`, `T12`, `T13`, `N01` | TV3 (chính), TV2 | Tuần 14–15 |
| **Stage 6** | Đo đạc Chương 4, Tích hợp toàn hệ thống, Báo cáo & Video Demo | Báo cáo (2.0đ) + Demo | Cả 3 TV | Tuần 15–16 |

---

## STAGE 0 — Thiết lập Môi trường, Git & Kế hoạch (Tuần 10)

### 0.1. Cài đặt công cụ (Cả 3 thành viên)
1. Cài đặt **VS Code** + extension **PlatformIO IDE** (cho TV1, khuyến khích cả nhóm cài).
2. Cài đặt **Python 3.11+**, **Git**, và driver USB-UART (**CH340 / CP210x** nếu máy Windows chưa tự nhận cổng COM).
3. Clone repository của nhóm và tạo môi trường ảo Python:
   ```powershell
   git clone https://github.com/Duongquocanh10a10/IoT_Assignment.git
   cd IoT_Assignment
   python -m venv .venv
   .\.venv\Scripts\Activate.ps1
   pip install -r gateway/requirements.txt
   ```
4. Tạo file cấu hình cục bộ từ file mẫu (tuyệt đối **không commit** file thật):
   - `firmware/node_greenhouse/include/config.example.h` → `config.h`
   - `firmware/node_vision_bridge/include/config.example.h` → `config.h`
   - `gateway/.env.example` → `.env`
   - `gateway/config.example.yaml` → `config.yaml`

### 0.2. Quy ước Git (Bắt buộc cho chấm điểm đóng góp cá nhân)
- Không push trực tiếp code đang dở lên `main`. Mỗi người làm trên nhánh riêng:
  - `feat/tv1-firmware-stage1`
  - `feat/tv2-gateway-ai`
  - `feat/tv3-coreiot-llm`
- Commit theo chuẩn: `feat(t02): read SHT20 via Modbus RS485`, `fix(t06): sync WiFi channel for ESP-NOW`, `docs(report): add stage 1 wiring photo`.
- Merge vào `main` qua Pull Request sau khi hoàn thành mỗi Stage.

### 0.3. DoD Stage 0
- [ ] Cả 3 thành viên đã clone repo, tạo được ít nhất 1 commit đầu tiên trên nhánh cá nhân.
- [ ] Đã chốt danh sách mua linh kiện từ `docs/BOM.md` và đặt mua đủ phần cứng còn thiếu.
- [ ] TV3 đã tạo tài khoản/dự án trên **Server CoreIOT**, lấy được `COREIOT_GATEWAY_TOKEN` và tạo **Gemini API Key** (Google AI Studio).

---

## STAGE 1 — Phần cứng & Kiểm thử Đơn lẻ Từng Thiết bị (Tuần 10–11)

**Mục tiêu:** Đảm bảo 100% phần cứng hoạt động độc lập, không lỗi nguồn, không lỗi dây trước khi ghép mạng.

### 1.1. Đọc cảm biến công nghiệp SHT20 qua Modbus RS485 (`T02`) — `[TV1]`
1. Cấp nguồn **DC 5V** (từ Adapter 5V 2A–3A chung) cho cảm biến **SHT20 RS485** *(dải hoạt động DC 5V–30V)*, đấu dây A/B vào cổng A+/B- của mạch chuyển đổi TTL–RS485. Cấp VCC **3.3V** (từ chân `3V3` YoloUNO) cho phía TTL của mạch RS485 và nối chung `GND`.
2. Nối TX/RX của mạch RS485 vào chân UART1 trên **YoloUNO** (xem `config.example.h`), nối chung GND nếu không cách ly.
3. Viết test firmware trong `firmware/node_greenhouse/` sử dụng thư viện `ModbusMaster`:
   - Gọi `node.readInputRegisters(0x0001, 2)` (nếu lỗi `0xE2` timeout → kiểm tra đảo dây A/B, baudrate `9600`, hoặc thử `readHoldingRegisters(0x0000, 2)`).
   - Xác nhận in ra nhiệt độ (°C) và độ ẩm (%RH) chính xác trên Serial Monitor.
4. **Minh chứng cần chụp:** Ảnh đấu nối thực tế SHT20 + RS485 + YoloUNO và ảnh Serial Monitor đọc giá trị khi hơ ấm/thổi ẩm vào đầu dò.

### 1.2. Đọc cảm biến phụ trợ & Test Relay chấp hành — `[TV1]`
1. Đấu **BH1750** vào cổng I2C YoloUNO → test đọc cường độ sáng (Lux) khi che tay và khi chiếu đèn điện thoại.
2. Đấu **Cảm biến độ ẩm đất điện dung v1.2** vào chân ADC → đo giá trị `SOIL_ADC_DRY` (để khô ngoài không khí) và `SOIL_ADC_WET` (nhúng vào ly nước), cập nhật vào `config.h`, quy đổi ra 0–100%.
3. Đấu **Relay 2 kênh** cấp nguồn tải bằng **Adapter 5V 2A riêng** → test bật/tắt **Bơm mini**, **Quạt mini**, **Buzzer** và **LED RGB** (xác nhận YoloUNO **không bị reset** khi bơm/quạt khởi động).

### 1.3. Test ESP32-S3 N16R8 CAM & Lấy địa chỉ MAC — `[TV1 + TV2]`
1. Cắm cáp USB-C vào cổng **`UART/COM`** trên board **ESP32-S3 N16R8 CAM** (board có 2 cổng USB-C; cổng `UART/COM` ổn định nhất cho Serial cầu nối với Gateway, tương ứng `-DARDUINO_USB_CDC_ON_BOOT=0` trong `platformio.ini`).
2. Nạp sketch kiểm tra cho `firmware/node_vision_bridge/`:
   - In địa chỉ **Wi-Fi STA MAC** của cả Node 1 (YoloUNO) và Node 2 (ESP32-S3 N16R8 CAM) → điền chéo vào `config.h` của nhau.
   - Khởi tạo camera (**OV3660 / OV5660** tự nhận diện qua `esp_camera`, độ phân giải `VGA 640x480`, JPEG quality `12`, sử dụng 8MB OPI PSRAM; nếu dùng OV3660 bị ngược ảnh thì thêm `s->set_vflip(s, 1)`).
   - Mở endpoint `GET http://<CAM_IP>/capture` trả về ảnh `image/jpeg`.
2. Mở trình duyệt trên laptop truy cập `http://<CAM_IP>/capture` xác nhận ảnh rõ nét, không vỡ hình, tốc độ trả ảnh < 300ms.
3. **Thu thập ảnh dữ liệu sớm cho TV2:** Chụp sẵn ~50–100 ảnh lá cây thật (lá khỏe, lá vàng/héo, hình ảnh lá bệnh) bằng chính camera này để đưa vào tập fine-tune AI ở Stage 4.

### 1.4. DoD Stage 1
- [ ] YoloUNO đọc ổn định SHT20 RS485 (`T02`), BH1750, độ ẩm đất và điều khiển được Relay bơm/quạt không sụt áp.
- [ ] ESP32-S3 CAM trả ảnh JPEG ổn định tại `/capture`.
- [ ] Đã lưu ảnh sơ đồ đấu nối & ảnh chụp mạch thực tế vào `docs/images/`.

---

## STAGE 2 — ESP-NOW 2 Chiều (`T06`) & Webserver Cục bộ (`T07`) (Tuần 11–12)

**Mục tiêu:** Hai mạch ESP32-S3 giao tiếp 2 chiều tin cậy; Node 1 có giao diện Web điều khiển độc lập; Node 2 đẩy được JSON chuẩn ra cổng USB-UART.

### 2.1. Hiện thực ESP-NOW 2 chiều (`T06`) — `[TV1]`
1. Sử dụng đúng cấu trúc gói tin `TelemetryPacket`, `CommandPacket`, `AckPacket` trong `include/protocol.h`.
2. Cho cả Node 1 và Node 2 kết nối vào **cùng 1 mạng Wi-Fi** trước khi gọi `esp_now_init()` để 2 mạch cùng Wi-Fi channel.
3. Trên **Node 1 (YoloUNO)**:
   - Mỗi 5 giây đọc toàn bộ cảm biến, tăng `seq_id++`, gửi `TelemetryPacket` sang Node 2.
   - Đăng ký callback `OnDataRecv`: khi nhận `CommandPacket` → điều khiển Relay/LED/Mode tương ứng (nếu có `duration_sec > 0`, thiết lập timer tự tắt bơm an toàn!), sau đó gửi ngay `AckPacket` trả về Node 2.
4. Trên **Node 2 (ESP32-S3 CAM — Bridge)**:
   - Khi nhận `TelemetryPacket` hoặc `AckPacket` qua ESP-NOW → serialize thành 1 dòng JSON (theo `docs/ARCHITECTURE.md` mục 2.3) và in ra `Serial`.
   - Trong `loop()`: đọc từng dòng JSON lệnh từ `Serial` (do Gateway PC gửi xuống) → đóng gói `CommandPacket` → gửi ESP-NOW sang Node 1.

### 2.2. Hiện thực Webserver Cục bộ trên YoloUNO (`T07`) — `[TV1]`
1. Thiết kế giao diện web gọn nhẹ trong `firmware/node_greenhouse/data/` (`index.html`, `style.css`, `app.js`) và nạp vào LittleFS bằng `pio run -t uploadfs`.
2. Trên YoloUNO dùng `ESPAsyncWebServer` cung cấp:
   - `GET /` — Trả giao diện giám sát & điều khiển local.
   - `GET /api/status` — Trả JSON realtime toàn bộ cảm biến + trạng thái bơm/quạt/đèn/chế độ Auto-Manual.
   - `POST /api/control` — Nhận lệnh bật/tắt bơm, quạt, đèn hoặc đổi chế độ Auto/Manual tại chỗ.
3. Chế độ **Auto Failsafe cục bộ**: Nếu Node 1 ở `MODE_AUTO` và nhiệt độ > ngưỡng an toàn hoặc ẩm đất quá khô kể cả khi mất Gateway, Node 1 vẫn có thể tự bảo vệ (hoặc nhường quyền điều khiển cho RuleChain khi Gateway online).

### 2.3. DoD Stage 2
- [ ] Cắm Node 2 vào laptop mở Serial Monitor thấy dòng JSON telemetry từ YoloUNO đều đặn mỗi 5s, gửi thử 1 dòng JSON lệnh bơm qua Serial thấy Relay trên YoloUNO bật và trả về dòng JSON `ack`.
- [ ] Truy cập `http://<YOLOUNO_IP>/` bằng điện thoại/laptop xem được số liệu realtime và bấm bật/tắt quạt/bơm trực tiếp (`T07`).
- [ ] Lưu log test ESP-NOW và ảnh chụp giao diện Webserver local vào `docs/images/`.

---

## STAGE 3 — IoT Gateway PC (`T08`) & Đồng bộ CoreIOT Gateway (`T15`) (Tuần 12–13)

**Mục tiêu:** Dữ liệu từ 2 node chảy trọn vẹn qua PC Gateway lên Server CoreIOT dưới dạng **IoT Gateway + Sub-devices**, và lệnh RPC từ CoreIOT điều khiển được bơm/quạt thực tế.

### 3.1. Tạo Gateway Device trên CoreIOT (`T15`) — `[TV3]`
1. Trên giao diện quản trị CoreIOT → **Devices → Add new device**:
   - Tên: `Greenhouse_PC_Gateway`
   - Tick chọn **"Is gateway"** (bắt buộc để dùng MQTT Gateway API).
   - Copy **Access Token** và gửi cho TV2 điền vào `gateway/.env`.
2. Tạo sẵn 2 Device Profile: `GreenhouseFieldNode` và `GreenhouseVisionNode`.

### 3.2. Hiện thực Gateway Core & MQTT Sync (`T08`, `T15`) — `[TV2]`
1. Module `gateway/app/serial_bridge/bridge.py`:
   - Mở cổng `SERIAL_PORT` (`pyserial`), đọc liên tục từng dòng NDJSON từ Node 2 trong background thread/task.
   - Phát hiện mất gói ESP-NOW bằng cách theo dõi bước nhảy của `seq_id` (`missed = seq_id - last_seq_id - 1`) và ghi vào file log CSV cho Chương 4.
   - Cung cấp hàm `send_command(actuator, value, duration_sec)` sinh `cmd_id`, gửi JSON xuống Serial, chờ `AckPacket` và tính thời gian phản hồi (ms).
2. Module `gateway/app/coreiot/gateway_client.py`:
   - Kết nối MQTT tới `COREIOT_HOST:1883` bằng `username = COREIOT_GATEWAY_TOKEN`.
   - Khi kết nối thành công:
     - Publish `v1/gateway/connect` cho 2 thiết bị con: `Greenhouse_Node1` và `Greenhouse_CamNode`.
     - Subscribe `v1/gateway/rpc`.
   - Khi có telemetry từ Serial → publish lên `v1/gateway/telemetry` theo đúng định dạng `docs/ARCHITECTURE.md` mục 2.4.
   - Khi nhận RPC trên `v1/gateway/rpc` (ví dụ `setPump`, `setFan`, `setLed`, `setMode`) → gọi `serial_bridge.send_command(...)` → nhận ACK → gửi phản hồi RPC và cập nhật `v1/gateway/attributes`.
3. Lưu toàn bộ telemetry vào SQLite (`gateway/app/storage/db.py`).

### 3.3. DoD Stage 3
- [ ] Trên CoreIOT tự động xuất hiện 2 thiết bị con `Greenhouse_Node1` và `Greenhouse_CamNode` liên kết dưới `Greenhouse_PC_Gateway` (`T15`).
- [ ] Tab *Latest telemetry* của `Greenhouse_Node1` trên CoreIOT cập nhật số liệu SHT20/BH1750/Soil mỗi 5 giây.
- [ ] Gửi thử lệnh RPC từ CoreIOT (hoặc Debug RPC widget) → Relay trên YoloUNO bật/tắt thành công và trạng thái đồng bộ ngược lên CoreIOT.

---

## STAGE 4 — AI Vision (`T09`), Local Gateway Dashboard (`T10`) & Event Recorder (`N06`) (Tuần 13–14)

**Mục tiêu:** AI chạy trên PC Gateway phát hiện tình trạng lá cây từ ESP32-S3 Camera, hiển thị trực quan trên giao diện Gateway cục bộ và tự động ghi nhận sự kiện + ảnh bằng chứng.

### 4.1. Huấn luyện & Tích hợp mô hình AI (`T09`) — `[TV2]`
1. Mở Google Colab (lưu notebook vào `ai/notebooks/train_greenhouse_yolo.ipynb`), fine-tune **YOLOv8n** với bộ dữ liệu lá cây (PlantDoc / Roboflow + ảnh chụp thật từ ESP32-S3 CAM ở Stage 1) gồm 3–4 lớp (`healthy_leaf`, `diseased_leaf`, `yellowing_leaf`, tùy chọn `pest_or_intruder`).
2. Xuất model `best.pt` vào `ai/models/` và lưu toàn bộ biểu đồ (`confusion_matrix.png`, `results.png`, `PR_curve.png`) vào `ai/eval/` cho Mục 3.5 của báo cáo.
3. Viết `gateway/app/vision/detector.py`:
   - Định kỳ mỗi `2.0s` gọi `GET CAMERA_CAPTURE_URL` lấy ảnh JPEG từ ESP32-S3 CAM.
   - Chạy YOLOv8n inference, đo thời gian suy luận (`inference_ms`), vẽ bounding box + nhãn + độ tin cậy lên frame.
   - Đẩy kết quả (`ai_label`, `ai_confidence`, `disease_detected`, `inference_ms`) lên CoreIOT qua `Greenhouse_CamNode` (`v1/gateway/telemetry`).

### 4.2. Ghi nhận sự kiện tự động (`N06`) & Giao diện Local Gateway (`T10`) — `[TV2 + TV3]`
1. **Event Recorder (`gateway/app/storage/events.py`):**
   - Bất cứ khi nào: (a) AI phát hiện `diseased_leaf` / `yellowing_leaf` với `confidence >= 0.65` (có cooldown 15s tránh spam), (b) cảm biến vượt ngưỡng nguy hiểm, hoặc (c) có thao tác điều khiển bơm/quạt → tự động lưu 1 dòng vào bảng `events` của SQLite và lưu ảnh JPEG đã vẽ bounding box vào `gateway/data/events/`.
2. **Local Web UI (`gateway/web/` + FastAPI WebSocket):**
   - Khu vực 1: **Live AI Camera** hiển thị ảnh mới nhất kèm bounding box và thời gian suy luận (ms).
   - Khu vực 2: **Thẻ thông số & Biểu đồ realtime** (Nhiệt độ, Độ ẩm, Ánh sáng, Ẩm đất).
   - Khu vực 3: **Bảng điều khiển nhanh** (Bơm, Quạt, Đèn, Buzzer, Chế độ Auto/Manual) + chỉ báo trạng thái kết nối ESP-NOW & CoreIOT.
   - Khu vực 4: **Nhật ký Sự kiện (Event History)** — liệt kê sự kiện theo thời gian, click vào từng dòng để xem lại ảnh bằng chứng đã chụp, lọc theo mức độ và xuất CSV.

### 4.3. DoD Stage 4
- [ ] Đưa lá khỏe / lá úa vàng / ảnh lá bệnh trước ESP32-S3 CAM → Local Dashboard hiện bounding box đúng lớp, độ tin cậy > 0.70, kết quả đồng bộ lên CoreIOT (`Greenhouse_CamNode`).
- [ ] Khi phát hiện bệnh hoặc nhiệt độ vượt ngưỡng, sự kiện tự động xuất hiện trong tab Event History kèm ảnh chụp lưu trên đĩa.

---

## STAGE 5 — CoreIOT Dashboard (`T11`), RuleChain (`T12`), Notification (`T13`) & Trợ lý ảo LLM (`N01`) (Tuần 14–15)

**Mục tiêu:** Hoàn thiện nền tảng CoreIOT thông minh và tích hợp Trợ lý ảo Gemini LLM hỗ trợ hỏi đáp & điều khiển bằng tiếng Việt.

### 5.1. CoreIOT Dashboard & Template (`T11`) — `[TV3]`
1. Thiết kế Dashboard `Smart Greenhouse Monitor & Control` trên CoreIOT gồm:
   - Analog/Digital gauges cho Nhiệt độ SHT20, Độ ẩm SHT20, Ánh sáng Lux, Độ ẩm đất %.
   - Timeseries chart lịch sử 24h cho 4 đại lượng môi trường.
   - Bảng/Thẻ hiển thị trạng thái AI Camera (`ai_label`, `ai_confidence`, `inference_ms`).
   - Switch/Button RPC điều khiển từ xa: Bơm nước, Quạt, Đèn, chuyển Auto/Manual.
   - Bảng Alarm hiển thị cảnh báo đang kích hoạt.
2. Export Dashboard ra `coreiot/dashboard_greenhouse.json`.

### 5.2. RuleChain thông minh (`T12`) & Notification (`T13`) — `[TV3]`
1. Thiết kế RuleChain `Smart Greenhouse Automation` trên CoreIOT:
   - **Nhánh 1 — Tự động làm mát:** Nếu `mode == "AUTO"` và `temperature > 35.0` → tạo Alarm `High Temperature` + gửi **RPC `setFan(ON)`** xuống Gateway + gửi **Notification** (`T13`). Khi `temperature < 32.0` → Clear Alarm + gửi `setFan(OFF)`.
   - **Nhánh 2 — Tự động tưới tiêu:** Nếu `mode == "AUTO"` và `soil_moisture < 40` → tạo Alarm `Low Soil Moisture` + gửi **RPC `setPump(ON, duration=10)`** + gửi **Notification**.
   - **Nhánh 3 — Cảnh báo AI bệnh lá:** Nhận telemetry từ `Greenhouse_CamNode`, nếu `disease_detected == true && ai_confidence >= 0.65` → tạo Alarm `Plant Disease Detected` + gửi **Notification** (CoreIOT Notification Center + REST API Call node đẩy tin nhắn tới **Telegram Bot**).
2. Export RuleChain ra `coreiot/rulechain_greenhouse.json` và chụp ảnh sơ đồ RuleChain đầy đủ.

### 5.3. Trợ lý ảo LLM — Gemini Function Calling (`N01`) — `[TV3 + TV2]`
1. Viết `gateway/app/llm/assistant.py` dùng SDK `google-genai` (`gemini-2.5-flash`) với 4 tools định nghĩa tại `docs/ARCHITECTURE.md` mục 2.7:
   - `get_current_greenhouse_status`
   - `get_recent_events`
   - `control_actuator`
   - `get_telemetry_summary`
2. Gắn khung chat **Trợ lý Nhà kính AI** trực tiếp trên giao diện Web Local (`T10`) gọi `POST /api/chat`.
3. Kiểm thử 4 kịch bản hội thoại thực tế:
   - Hỏi trạng thái hiện tại: *"Nhà kính hiện tại nhiệt độ và độ ẩm đất thế nào?"*
   - Tư vấn chăm sóc: *"Cây đang có vấn đề gì bất thường từ camera không?"*
   - Ra lệnh điều khiển: *"Bật bơm tưới nước trong 5 giây và bật quạt làm mát giúp tôi."*
   - Tra cứu lịch sử sự kiện: *"Trong 1 giờ qua có cảnh báo nào không?"*

### 5.4. DoD Stage 5
- [ ] CoreIOT Dashboard hiển thị đầy đủ và điều khiển được thiết bị từ xa qua 4G/mạng ngoài (`T11`).
- [ ] Hơ nóng SHT20 > 35°C hoặc rút cảm biến đất ra khỏi đất ẩm → RuleChain tự bật quạt/bơm và điện thoại nhận được Notification trong < 5 giây (`T12`, `T13`).
- [ ] Chat tiếng Việt với Trợ lý ảo LLM trả lời đúng số liệu thật và bật/tắt được bơm/quạt thực tế (`N01`).

---

## STAGE 6 — Đo đạc Thực nghiệm (Chương 4), Báo cáo & Video Demo (Tuần 15–16)

### 6.1. Chạy kịch bản đo đạc Chương 4 (`benchmarks/`) — `[Cả 3 TV]`
Thu thập tối thiểu **50 mẫu/chỉ số** (tính Trung bình, Min, Max và vẽ biểu đồ bằng `matplotlib`):
1. **Độ trễ đầu-cuối (Sensor → Gateway → CoreIOT Dashboard)** (ms) — Mục tiêu `< 1500 ms`.
2. **Độ trễ điều khiển 2 chiều (CoreIOT / LLM → ACK từ YoloUNO)** (ms) — Mục tiêu `< 1000 ms`.
3. **Tỉ lệ mất gói ESP-NOW (%)** ở 3 mốc: `2m (không vật cản)`, `5m (không vật cản)`, `10m (có 1 vách tường)` (gửi 200 gói/mốc) — Mục tiêu `< 2%`.
4. **Độ chính xác & Thời gian suy luận AI (`T09`)**: mAP@50, Precision, Recall, Confusion Matrix và Inference time (ms/frame) — Mục tiêu `> 90%`, `< 100 ms`.
5. **Độ ổn định vận hành liên tục** (ví dụ chạy thử liên tục 2–6 giờ hoặc mô phỏng ngắt Wi-Fi/mất Internet kiểm tra Webserver local `T07` vẫn hoạt động).

### 6.2. Hoàn thiện Báo cáo & GitHub — `[Cả 3 TV]`
1. Trình bày báo cáo theo đúng [BaoCaoMau_BaiTapLon_IoT (2).docx](file:///c:/Users/QUOC%20ANH%20PC/Downloads/IoT_Assignment/BaoCaoMau_BaiTapLon_IoT%20(2).docx), xuất PDF đặt tên: `[MaLop]_[MaNhom]_BaoCaoIoT.pdf`.
2. Kiểm tra đủ:
   - Bảng phân công công việc (tổng 100%).
   - **Bảng tự đánh giá công nghệ** điền đủ mã `T02, T06, T07, T08, T09, T10, T11, T12, T13, T15` và `N01` (+ `N06`), gắn chính xác Mục báo cáo & Timestamp video demo.
   - Tối thiểu **5 tài liệu tham khảo chuẩn IEEE**.
   - **Phụ lục khai báo phạm vi sử dụng công cụ AI** theo đúng quy định môn học.
3. Kiểm tra bảo mật GitHub lần cuối: tuyệt đối không có `.env`, `config.h`, mật khẩu Wi-Fi hay Access Token thật trong git history.

### 6.3. Quay Video Demo (5–10 phút) — `[Cả 3 TV]`
Cấu trúc kịch bản video đề xuất (ghi rõ timestamp vào Bảng tự đánh giá):
- `00:00 – 01:00`: Giới thiệu nhóm, mô hình phần cứng thực tế & kiến trúc hệ thống.
- `01:00 – 02:30`: Demo Node 1 đọc SHT20 RS485 (`T02`), ESP-NOW (`T06`), và Webserver local (`T07`) khi ngắt mạng ngoài.
- `02:30 – 04:30`: Demo PC Gateway (`T08`), đồng bộ CoreIOT Gateway (`T15`), AI Camera nhận diện lá khỏe/lá bệnh (`T09`) & Local Dashboard + Event History (`T10`, `N06`).
- `04:30 – 06:30`: Demo CoreIOT Dashboard (`T11`), RuleChain tự bật quạt/bơm khi vượt ngưỡng (`T12`) & Notification nhảy về điện thoại (`T13`).
- `06:30 – 08:30`: Demo **Trợ lý ảo LLM (`N01`)** hỏi đáp tình trạng nhà kính và ra lệnh bật bơm/quạt bằng tiếng Việt.
- `08:30 – 09:30`: Tổng kết số liệu đo đạc Chương 4.
