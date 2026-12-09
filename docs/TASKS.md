# Bảng Phân công Công việc & Kế hoạch Thực hiện (TASKS.md)

> **Lưu ý:** Cập nhật đúng `Họ và tên`, `MSSV`, `GitHub Username` của 3 thành viên vào Bảng 1 ngay sau khi mọi người accept invite vào repo. Bảng này dùng trực tiếp cho **Bảng phân công công việc** ở trang đầu Báo cáo và là cơ sở đánh giá đóng góp cá nhân & vấn đáp.

---

## 1. Phân vai & Tỉ lệ đóng góp (3 Thành viên — Tổng 100%)

| Vai trò | Họ và tên | MSSV | GitHub Username | Nhánh làm việc chính | Phạm vi phụ trách & Mã công nghệ | Tỉ lệ đóng góp |
| :---: | :--- | :--- | :--- | :--- | :--- | :---: |
| **TV1** | **Dương Quốc Anh** *(Leader)* | `2410053` | `@Duongquocanh10a10` | `feat/tv1-firmware` | **Embedded & Phần cứng:** Đấu nối mạch, Node 1 YoloUNO (`T02` SHT20 RS485, BH1750, Soil, Relays, `T07` Local Webserver), Node 2 ESP32-S3 N16R8 CAM Bridge & giao tiếp ESP-NOW 2 chiều (`T06`), đo tỉ lệ mất gói ESP-NOW. | **33.3%** |
| **TV2** | **Nguyễn Huỳnh Gia Bửu** | `2410364` | `@[điền username]` | `feat/tv2-gateway-ai` | **IoT Gateway & AI Vision:** Gateway PC Python (`T08`), đồng bộ MQTT CoreIOT Gateway (`T15`), huấn luyện & tích hợp AI YOLOv8n (`T09`), Backend FastAPI + SQLite Event Recorder (`N06`) & Local Web UI (`T10`), đo hiệu năng AI & độ trễ Gateway. | **33.3%** |
| **TV3** | **Trần Ngọc Hùng Anh** | `2410151` | `@[điền username]` | `feat/tv3-coreiot-llm` | **CoreIOT Cloud, LLM & QA/Báo cáo:** CoreIOT Gateway Profile, Template & Dashboard (`T11`), RuleChain tự động hóa (`T12`), Notification & Telegram (`T13`), **Trợ lý ảo Gemini LLM (`N01`)**, kịch bản đo đạc Chương 4, tổng hợp Báo cáo & dựng Video Demo. | **33.4%** |

*(Ghi chú: Nhóm có thể điều chỉnh lại vai trò `TV1/TV2/TV3` giữa 3 thành viên tùy sở thích sau buổi họp Stage 0.)*

---

## 2. Bảng Phân rã Công việc Chi tiết theo Từng Stage

### Stage 0 — Khởi tạo & Chuẩn bị (Tuần 10)
- [ ] **[Cả 3 TV]** Clone repo, cài môi trường (PlatformIO / Python `.venv`), đọc kỹ `docs/ARCHITECTURE.md` và `docs/INSTRUCTIONS.md`.
- [ ] **[TV1]** Kiểm tra điện áp tem cảm biến SHT20 RS485, kiểm tra mã board ESP32-S3 CAM, chốt mua linh kiện theo `docs/BOM.md`.
- [ ] **[TV2]** Chốt danh sách nhãn AI (`healthy_leaf`, `diseased_leaf`, `yellowing_leaf`, ...), chuẩn bị Google Colab huấn luyện YOLOv8n.
- [ ] **[TV3]** Tạo thiết bị Gateway `Greenhouse_PC_Gateway` (tick *Is Gateway*) trên CoreIOT, lấy Access Token + Gemini API Key.

### Stage 1 — Phần cứng & Kiểm thử Đơn lẻ (Tuần 10–11)
- [ ] **[TV1]** Đọc thành công SHT20 qua Modbus RS485 (`T02`), BH1750 (I2C), độ ẩm đất điện dung v1.2 (hiệu chuẩn Dry/Wet).
- [ ] **[TV1]** Đấu nối Relay 2 kênh + nguồn 5V 2A riêng điều khiển Bơm, Quạt, Buzzer, LED RGB; xác nhận không brownout.
- [ ] **[TV1 + TV2]** Nạp test firmware Node 2 ESP32-S3 CAM, lấy địa chỉ MAC của cả 2 board, xác nhận endpoint `/capture` trả JPEG sắc nét.
- [ ] **[TV2]** Dùng ESP32-S3 CAM chụp 50–100 ảnh lá cây thật/lá bệnh trong ánh sáng phòng để gộp vào tập train AI.

### Stage 2 — Mạng cục bộ ESP-NOW & Webserver (Tuần 11–12)
- [ ] **[TV1]** Hiện thực ESP-NOW 2 chiều (`T06`) đúng struct `include/protocol.h` giữa Node 1 và Node 2, có `seq_id` và `AckPacket`.
- [ ] **[TV1]** Hiện thực cầu nối USB-UART NDJSON trên Node 2 (Telemetry/ACK → Serial; Serial Command → ESP-NOW).
- [ ] **[TV1]** Hiện thực Webserver cục bộ trên YoloUNO (`T07`) bằng `ESPAsyncWebServer` + LittleFS (`GET /`, `/api/status`, `POST /api/control`).
- [ ] **[TV3]** Phối hợp chuẩn bị Đề cương BTL (mô tả F01–F10 & ánh xạ T02–T15, N01) cho Tuần 12–13.

### Stage 3 — IoT Gateway PC & Đồng bộ CoreIOT Gateway (Tuần 12–13)
- [ ] **[TV2]** Hiện thực `serial_bridge` đọc NDJSON từ Node 2, tính ESP-NOW packet loss & gửi lệnh có `cmd_id` đo độ trễ ACK (`T08`).
- [ ] **[TV2]** Hiện thực `coreiot/gateway_client.py` đồng bộ chuẩn CoreIOT Gateway MQTT API (`v1/gateway/connect`, `telemetry`, `attributes`, `rpc`) (`T15`).
- [ ] **[TV2]** Tạo cơ sở dữ liệu SQLite (`telemetry_history` & `events`).
- [ ] **[TV3]** Cấu hình Device Profiles (`GreenhouseFieldNode`, `GreenhouseVisionNode`) trên CoreIOT và xác nhận Sub-devices tự sinh dưới Gateway.

### Stage 4 — AI Vision, Local Dashboard & Event Recording (Tuần 13–14)
- [ ] **[TV2]** Fine-tune YOLOv8n trên Colab, export `best.pt`, lưu Confusion Matrix & PR curve vào `ai/eval/` (`T09`).
- [ ] **[TV2]** Tích hợp `vision/detector.py` gọi `/capture` định kỳ, suy luận AI, vẽ bounding box, đẩy telemetry lên `Greenhouse_CamNode`.
- [ ] **[TV2 + TV3]** Hiện thực **Event Recorder** lưu sự kiện bất thường + ảnh bằng chứng vào SQLite/`gateway/data/events/` (`N06`) và giao diện **Local Web UI** (`T10`) dùng FastAPI + WebSocket.

### Stage 5 — CoreIOT Thông minh & Trợ lý ảo LLM (Tuần 14–15)
- [ ] **[TV3]** Thiết kế CoreIOT Dashboard đầy đủ biểu đồ, trạng thái AI, widget điều khiển RPC (`T11`) và export JSON vào `coreiot/`.
- [ ] **[TV3]** Thiết kế CoreIOT RuleChain tự động hóa quạt/bơm theo ngưỡng + cảnh báo AI (`T12`) và Notification CoreIOT + Telegram (`T13`), export JSON.
- [ ] **[TV3 + TV2]** Hiện thực **Trợ lý ảo Gemini LLM (`N01`)** với Function Calling (`get_current_greenhouse_status`, `get_recent_events`, `control_actuator`, `get_telemetry_summary`) và tích hợp khung chat lên Local Web UI.

### Stage 6 — Đo đạc Chương 4, Báo cáo & Video Demo (Tuần 15–16)
- [ ] **[TV1]** Đo tỉ lệ mất gói ESP-NOW (2m, 5m, 10m có vật cản), test kịch bản ngắt Internet kiểm chứng Webserver `T07`; viết Mục 3.1, 3.2, 3.3 của báo cáo.
- [ ] **[TV2]** Đo độ trễ đầu-cuối, độ trễ điều khiển RPC, độ chính xác & thời gian suy luận AI, xuất bảng & biểu đồ vào `benchmarks/`; viết Mục 3.4, 3.5 của báo cáo.
- [ ] **[TV3]** Tổng hợp Chương 1, 2, 3.6, 3.7, 4, 5, 6 (≥ 5 tài liệu tham khảo IEEE + Phụ lục khai báo AI); chủ trì quay & dựng Video Demo 5–10 phút có timestamp khớp Bảng tự đánh giá.
- [ ] **[Cả 3 TV]** Rà soát bảo mật GitHub (không leak token/password), tổng duyệt demo & chuẩn bị vấn đáp phần việc mình phụ trách.

---

## 3. Quy định Đồng bộ Nhóm (Weekly Sync)

1. **Họp nhanh 15 phút mỗi cuối tuần (hoặc cuối mỗi Stage)** để merge các nhánh tính năng vào `main` và test tích hợp chéo.
2. **Mỗi khi hoàn thành 1 hạng mục có mã `T0x`/`N0x`:** Người phụ trách **chụp ngay ảnh minh chứng + lưu log** vào `docs/images/` (đặt tên rõ ràng, VD: `t02_sht20_serial_log.png`, `t12_rulechain_overview.png`) để không phải chạy lại lúc viết báo cáo.
3. **Commit đều tay:** Mỗi thành viên duy trì commit đều đặn xuyên suốt các tuần 10–16 để lịch sử GitHub phản ánh đúng đóng góp thực tế.
