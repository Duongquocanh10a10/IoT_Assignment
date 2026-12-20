# Kịch bản Lời nói & Hướng dẫn Quay Video Demo — Smart Greenhouse IoT (Đồng bộ 100% Báo cáo Nhóm TEAM01)

- **Đề tài:** Hệ thống Giám sát, Điều khiển và Chẩn đoán Cây trồng trong Nhà kính Thông minh (*Smart Greenhouse IoT*)
- **Lớp / Nhóm:** `L01` — `TEAM01` | **GVHD:** TS. Lê Trọng Nhân
- **Thành viên:**
  1. **Dương Quốc Anh** (`2410053`, Leader — TV1): Phần 1, Phần 2 (`T02`, `T06`, `AUTO`, nhắc gọn `T07`)
  2. **Nguyễn Huỳnh Gia Bửu** (`2410364` — TV2): Phần 3 (`T08`, `T10`, `T09`, `N06`)
  3. **Trần Ngọc Hùng Anh** (`2410151` — TV3): Phần 4, Phần 5, Phần 6, Phần 7 (`T15`, `T11`, `T12`, `T13`, `N01`, `N02`, Chương 4–5)
- **Thời lượng chuẩn:** **~7 phút 50 giây** *(gọn, mạch lạc, demo trực tiếp trên **Smart Greenhouse IoT Control Center** `http://127.0.0.1:8000/` và **CoreIOT** `app.coreiot.io`, đã lược bỏ thao tác dài trên Local IP Node 1 để dòng demo liền mạch không ngắt quãng)*.

---

## PHẦN A — CHUẨN BỊ & SETUP GÓC QUAY (TRƯỚC KHI BẤM RECORD)

### 1. Bố cục khung hình OBS Studio (1920×1080, 30 FPS — "2 trong 1")
- **Nền chính (100% màn hình):** `Display Capture` ghi màn hình Laptop.
- **Khung PiP góc dưới bên phải (~32–35% màn hình):** Webcam điện thoại (qua app **Iriun Webcam** hoặc **Camo** nối USB) đặt trên giá đỡ góc 35–45°, nhìn rõ **mô hình nhà kính 30×30×40 cm** qua tấm Mica trong suốt:
  - **Khoang Cây (trái):** Chậu cây thật (`Ø13,4×35 cm`), Quạt 5V (dán 1 mẩu giấy nhỏ ở cánh quạt để thấy rõ lúc quay), ly nước + bơm chìm, đầu dò **SHT20** treo cao 22 cm, **Đèn LED Vin**, và **Node 2 ESP32-S3 CAM** gắn mép trên-trước nghiêng 25°.
  - **Khoang Khô (phải):** Bo **Yolo UNO**, **màn hình TFT 1.8"** (hướng thẳng ra camera để đọc rõ chữ số `TEMP / HUM / SOIL / LIGHT / AUTO / LED ON / FAN ON`) và **3 Relay**.
- **Âm thanh trong OBS:** Bật cả **Mic** lẫn **Desktop Audio** để thu rõ giọng đọc tiếng Việt TTS (`N02`) của Trợ lý ảo Gemini.

### 2. Chỉ cần mở sẵn đúng 3 Tab trình duyệt (rất gọn!)
1. **Tab 1:** `http://127.0.0.1:8000/` — **Smart Greenhouse IoT Control Center** *(dùng xuyên suốt cho `T02`, `T06`, `T08`, `T09`, `T10`, `N06`, `N01`, `N02` — kiểm tra cả 5 đèn xanh: `WS: LIVE`, `Serial COM8: OK`, `CoreIOT: SYNCED`, `Telegram: OK`, `AI: YOLOv8n`)*.
2. **Tab 2:** `https://app.coreiot.io/` — **CoreIOT Cloud** *(mở sẵn trang Thiết bị / Dashboard `Smart Greenhouse Monitor & Control` / RuleChain cho `T15`, `T11`, `T12`, `T13`)*.
3. **Tab 3:** Thư mục `benchmarks/charts/` mở sẵn 4 biểu đồ 300 DPI (`fig4_1` → `fig4_4`).
- *(Mở thêm trên điện thoại hoặc cửa sổ phụ)*: **Telegram `@SmartgreenhouseIoTbot`** (`T13`).
- *(Tùy chọn 10 giây cho `T07` — nếu muốn giữ trọn minh chứng hình ảnh khớp Bảng A Báo cáo)*: Mở sẵn một tab nhỏ `http://<IP-Node1>/` ở cuối cùng, chỉ cần lướt qua 5–10 giây khi giới thiệu cơ chế dự phòng mất Internet, **không cần thao tác lặp lại**.

### 3. Đạo cụ để sẵn ngay cạnh mô hình
- **1 ly nước nhỏ** (hoặc rút nhẹ cảm biến đất ra không khí để kích độ ẩm thấp, rồi cắm lại vào đất ẩm/nước).
- **1 lá xanh khỏe** (cây thật trong chậu) + **1 lá úa vàng/đốm nâu** (hoặc ảnh in lá bệnh đốm lá sắc nét để đưa trước camera OV5640).
- **Bàn tay** (che cảm biến ánh sáng GL5528) & **máy sấy tóc mini / hơi thở ấm** (tăng nhiệt độ đầu dò SHT20 — hoặc minh họa qua ngưỡng AUTO).

---

## PHẦN B — KỊCH BẢN LỜI NÓI CHI TIẾT TỪNG PHẦN (KHỚP 100% BÁO CÁO)

---

### PHẦN 1: GIỚI THIỆU NHÓM, MÔ HÌNH VẬT LÝ & KIẾN TRÚC 3 TẦNG (`00:00 – 00:55`)

- **Ánh xạ Báo cáo:** Trang bìa, Mục 1.5 (Mô hình 30×30×40 cm), Mục 2.1 (Hình 2.1 — Kiến trúc 3 tầng).
- **Góc quay & Thao tác:**
  - Để **Tab 1 (`Smart Greenhouse IoT Control Center`)** trên màn hình chính; phóng to khung camera quay cận cảnh toàn bộ **mô hình nhà kính 30×30×40 cm**, tay chỉ rõ 2 khoang: **Khoang Cây** (bên trái, vách Mica trong suốt) và **Khoang Khô** (bên phải, chứa mạch Yolo UNO, TFT, 3 Relay, nguồn rời).
- **Lời nói mẫu (TV1 — Dương Quốc Anh):**
  > "Xin chào thầy Lê Trọng Nhân. Chúng em là **Nhóm TEAM01 — Lớp L01**, gồm 3 thành viên: **Dương Quốc Anh**, **Nguyễn Huỳnh Gia Bửu** và **Trần Ngọc Hùng Anh**. Hôm nay nhóm xin demo thực tế Bài tập lớn môn Internet of Things với đề tài: **Hệ thống Giám sát, Điều khiển và Chẩn đoán Cây trồng trong Nhà kính Thông minh — Smart Greenhouse IoT**.
  >
  > Trước mặt thầy là mô hình nhà kính thực tế kích thước **30 × 30 × 40 cm** bằng Formex 5 mm và Mica trong suốt, được thiết kế tách biệt **2 khoang chống nước**:
  > - **Khoang Cây** bên trái bố trí chậu cây thật, hệ thống tưới bơm chìm 5V, quạt thông gió, đèn chiếu sáng LED, cảm biến công nghiệp **SHT20** treo cao 22 cm và **Node 2 — ESP32-S3 OV5640 Camera** gắn ở mép trên nghiêng 25 độ nhìn thẳng xuống tán lá.
  > - **Khoang Khô** bên phải chứa **Node 1 — OhStem Yolo UNO**, màn hình **TFT 1.8 inch**, 3 kênh Relay và nguồn rời 12V/5V nối chung mass chống sụt áp.
  >
  > Toàn bộ hệ thống vận hành theo **kiến trúc 3 tầng**: tầng thiết bị biên **Node 1 & Node 2** giao tiếp không dây **ESP-NOW hai chiều (`T06`)** → tầng **PC IoT Gateway FastAPI (`T08`)** chạy AI **YOLOv8n (`T09`)**, WebSocket UI (`T10`) và SQLite (`N06`) → và tầng **CoreIOT Cloud (`T15`, `T11`, `T12`, `T13`)** cùng **Trợ lý ảo Gemini giọng nói tiếng Việt (`N01`, `N02`)**. Sau đây nhóm xin demo trực tiếp toàn bộ tính năng."

---

### PHẦN 2: CẢM BIẾN CÔNG NGHIỆP (`T02`), ESP-NOW (`T06`) & CHẾ ĐỘ `AUTO` TẠI CHỖ (`00:55 – 02:20`)

- **Ánh xạ Báo cáo:** `F01–F05` · **`T02`** (SHT20 Modbus RS485 CRC-16 180 ms), **`T06`** (ESP-NOW 2 chiều 28B/10B/11B), **`AUTO` Hysteresis**, nhắc gọn **`T07`** (Webserver LittleFS dự phòng mất Internet).
- **Góc quay & Thao tác (ngay trên Tab 1 — `Smart Greenhouse IoT Control Center` + Góc phần cứng):**
  1. Chỉ 4 thẻ thông số thời gian thực trên **Smart Greenhouse IoT Control Center** (`Nhiệt độ`, `Độ ẩm không khí`, `Độ ẩm đất`, `Ánh sáng`) đang đồng bộ từng 3 giây với **màn hình TFT 1.8"** trong Khoang Khô.
  2. **Test `T02` (SHT20 RS485):** Hà hơi hoặc thổi nhẹ gió ấm vào đầu dò **SHT20** → chỉ nhiệt độ và độ ẩm lập tức nhảy đồng thời trên **TFT** và trên **Control Center**.
  3. **Test Độ ẩm đất (ADC1 A0):** Cắm cảm biến đất từ không khí vào đất ẩm / ly nước → thấy `% Độ ẩm đất` tăng vọt ngay trên TFT và Web.
  4. **Test Chế độ `AUTO` (Hysteresis — Đèn LED `D13` & Quạt `A2-A3`):**
     - Đảm bảo nút **`AUTO`** đang sáng xanh trên Control Center và TFT hiện `AUTO`.
     - **Dùng tay che kín cảm biến ánh sáng GL5528** → ánh sáng tụt dưới `30%` → **Relay 3 chân trên `D13` đóng tách, Đèn LED Vin bật sáng thật trong Khoang Cây**, màn TFT đổi nhãn **`LED ON`** và Control Center cập nhật `ON`! Bỏ tay ra để ánh sáng `≥ 40%` → **Đèn LED tự tắt** (trễ ngưỡng 10%).
     - *(Nếu có máy sấy mini / hơi ấm)*: Đưa nhẹ hơi ấm vào đầu dò SHT20 vượt `35°C` → **Quạt 5V tự động quay** (và tự tắt khi nguội dưới `33°C`, trễ ngưỡng 2°C). *(Nếu không dùng máy sấy, giải thích rõ cơ chế Hysteresis 35°C/33°C và bơm xung an toàn 5s khóa cứng 15s chống cháy bơm).*
  5. **Chỉ `T06` & nhắc gọn `T07`:**
     - Chỉ dòng **`ESP-NOW seq: ... | mất gói: 0`** trên thẻ Ánh sáng của Control Center → nhấn mạnh Node 1 không cắm dây nối sang Node 2 mà truyền gói nhị phân `TelemetryPacket` 28 byte không dây kênh 1 với **0% mất gói**.
     - *(Tùy chọn 5–10 giây)*: Nếu muốn chứng minh hình ảnh `T07` khớp Bảng A, click nhanh sang tab `http://<IP-Node1>/` 5 giây rồi quay lại ngay Tab 1.
- **Lời nói mẫu (TV1 — Dương Quốc Anh):**
  > "Đầu tiên là tầng cảm biến và điều khiển biên gồm **`T02`**, **`T06`** và cơ chế tự động **`AUTO`**.
  >
  > Trên bo Yolo UNO, nhóm kết nối cảm biến công nghiệp **SHT20 qua chuẩn Modbus RTU / RS485 (`T02`)** sử dụng module XY-017 tự đảo chiều. Nhóm tự viết driver đọc 2 thanh ghi `FC04` kèm kiểm tra **CRC-16** với timeout không chặn chỉ **180 ms** và cơ chế backoff 8 giây nếu mất nguồn 12V, nhờ đó vòng lặp chính không bao giờ bị treo. Như thầy thấy trên cả **màn hình TFT 1.8 inch** (vẽ vi sai `TftCache` chống nhấp nháy) lẫn giao diện **Smart Greenhouse IoT Control Center**, khi em hà hơi vào SHT20, nhiệt độ và độ ẩm phản hồi rất mượt; khi nhúng cảm biến độ ẩm đất vào nước, phần trăm độ ẩm đất nhảy tức thì.
  >
  > Toàn bộ dữ liệu này được Node 1 đóng gói nhị phân `TelemetryPacket` 28 byte kèm biến đếm `seq_id` và truyền không dây sang Node 2 qua **ESP-NOW hai chiều (`T06`)**. Trên giao diện đang hiển thị số gói liên tục tăng với **tỉ lệ mất gói bằng 0**.
  >
  > Khi ở chế độ **`AUTO`**, Node 1 tự bảo vệ cây trồng hoàn toàn độc lập tại biên với cơ chế **trễ ngưỡng Hysteresis** chống đóng cắt relay liên tục:
  > - Bây giờ em **che cảm biến ánh sáng GL5528** để cường độ tụt dưới `30%` — ngay lập tức **Relay 3 chân trên `D13` đóng bật Đèn LED chiếu sáng trong nhà kính**, màn TFT hiện `LED ON`. Khi em bỏ tay ra ánh sáng vượt `40%`, đèn tự động tắt.
  > - Tương tự, khi nhiệt độ SHT20 đạt từ `35°C` trở lên quạt sẽ tự bật làm mát và tự tắt khi giảm về `33°C`; khi độ ẩm đất dưới `40%`, máy bơm tưới xung an toàn `5 giây` và có khóa cứng tối đa `15 giây` chống cháy bơm.
  > - Ngoài ra, ngay trên Yolo UNO nhóm còn tích hợp sẵn **Local Webserver LittleFS (`T07`)** với cơ chế dự phòng Wi-Fi 3 tầng, cho phép truy cập điều khiển trực tiếp cả khi mất Internet và PC Gateway; trong buổi demo hôm nay nhóm thao tác tập trung ngay trên **Smart Greenhouse IoT Control Center** để thầy dễ theo dõi toàn chuỗi đồng bộ."

---

### PHẦN 3: PC IOT GATEWAY (`T08`), GIAO DIỆN LOCAL (`T10`), AI YOLOv8n (`T09`) & SỰ KIỆN SQLITE (`N06`) (`02:20 – 04:05`)

- **Ánh xạ Báo cáo:** `F06–F09` · **`T08`** (PC Gateway FastAPI + USB-UART NDJSON), **`T10`** (Zero-CDN WebSocket UI), **`T09`** (YOLOv8n + HSV 23,4 ms / 42,8 FPS), **`N06`** (Tự phát hiện & ghi nhận sự kiện SQLite WAL + ảnh bằng chứng).
- **Góc quay & Thao tác (ngay trên Tab 1 — `http://127.0.0.1:8000/`):**
  1. Chỉ chuột lên **5 đèn trạng thái xanh** trên thanh header: `WS: LIVE`, `Serial COM8: OK`, `CoreIOT: SYNCED`, `Telegram: OK`, `AI: YOLOv8n`.
  2. **Test điều khiển 2 chiều từ PC Gateway (`T08` + `T10` + `T06` ACK):**
     - Bấm nút **Bật Quạt** và **Bật Đèn LED** (rồi bấm **🔔 Bíp** còi Buzzer) ngay trong khung điều khiển của **Control Center**.
     - Chỉ phần cứng trong nhà kính bật Quạt quay, bật Đèn LED sáng, còi kêu bíp, màn TFT đổi sang `MAN` + `FAN ON` + `LED ON`, đồng thời trên Web báo nhận **gói `ACK` kèm độ trễ RTT thực tế**. Sau đó bấm tắt lại.
  3. **Test AI Vision `T09` — Trường hợp 1 (Lá xanh khỏe):**
     - Giữ camera **OV5640** hướng vào tán lá cây xanh thật trong chậu → bấm **`📸 Chụp & Chẩn đoán ngay`**.
     - Chỉ ảnh cập nhật với nhãn xanh **`healthy_leaf`**, chỉ số thời gian suy luận chỉ ~**23–35 ms** (đạt ~**42,8 FPS** trên CPU).
  4. **Test AI Vision `T09` + Ghi nhận sự kiện `N06` — Trường hợp 2 (Lá bệnh):**
     - Đưa **lá vàng/đốm bệnh** (hoặc ảnh in lá bệnh) vào trước camera OV5640 ở khoảng cách 16–25 cm → bấm **`📸 Chụp & Chẩn đoán ngay`**.
     - Chỉ ảnh AI tự động **khoanh khung hộp đỏ `LESION`** (vì tỉ lệ tổn thương `≥ 12%`), nhãn chuyển đỏ **`⚠️ PHÁT HIỆN BỆNH LÁ`** (`yellowing_chlorosis` hoặc `brown_spot_disease`).
     - Cuộn xuống bảng **Nhật ký Sự kiện (`N06`)**: chỉ dòng sự kiện mức **`CRITICAL`** (`DISEASE_DETECTED`) vừa được tự động ghi vào cơ sở dữ liệu **SQLite WAL** (kèm cơ chế chống lặp cooldown 15 giây) → bấm nút **`🖼️ Xem ảnh`** để bật ảnh bằng chứng đã vẽ khung nhận diện!
- **Lời nói mẫu (TV2 — Nguyễn Huỳnh Gia Bửu):**
  > "Tiếp theo em xin trình bày tầng **PC IoT Gateway** tương ứng các tiêu chí **`T08`**, **`T09`**, **`T10`** và tính năng nâng cao tích hợp **`N06`**.
  >
  > Giao diện thầy đang thấy tại `http://127.0.0.1:8000/` là **Smart Greenhouse IoT Control Center (`T10`)**, viết thuần HTML/CSS/JS Zero-CDN cập nhật thời gian thực qua WebSocket từ **PC IoT Gateway Python FastAPI (`T08`)**. Trên thanh tiêu đề, cả 5 phân hệ đều đang hoạt động ổn định gồm WebSocket, cầu nối Serial `COM8` nhận NDJSON từ Node 2, kết nối MQTT CoreIOT, Bot Telegram và bộ máy AI YOLOv8n.
  >
  > Khi em bấm điều khiển **Quạt**, **Đèn LED** hay **Còi Buzzer** trực tiếp trên Gateway, trình điều phối sẽ gán một mã `cmd_id` duy nhất, đẩy qua USB-UART sang Node 2 để bắn gói `CommandPacket` 10 byte qua ESP-NOW xuống Node 1. Sau khi đóng relay, Node 1 phản hồi gói `AckPacket` 11 byte giúp Gateway xác nhận chính xác trạng thái và đo độ trễ khứ hồi RTT.
  >
  > Điểm nhấn của tầng Gateway là công nghệ **`T09` — AI Thị giác máy tính chạy cục bộ ngay trên PC Gateway**, kết hợp mô hình phát hiện đối tượng **YOLOv8n** (`imgsz = 416`) với bộ phân tích diệp lục và vùng tổn thương trong không gian màu **HSV** (ngưỡng bệnh `≥ 12%` diện tích lá):
  > - Đầu tiên, khi camera **OV5640** chụp tán lá cây xanh thật trong chậu, mô hình suy luận trên CPU chỉ mất khoảng **23 đến 35 mili-giây** — tương đương hơn **42 khung hình/giây** — và chẩn đoán đúng **`healthy_leaf`**.
  > - Bây giờ em đưa **mẫu lá bị vàng / đốm nâu hoại tử** vào trước camera và bấm chẩn đoán. Ngay lập tức hệ thống khoanh vùng hộp đỏ **`LESION`** và bật cảnh báo đỏ **Phát hiện bệnh lá**.
  > - Đồng thời, tính năng **`N06` — Tự động phát hiện và ghi nhận sự kiện** lập tức lưu bản ghi mức **`CRITICAL`** vào cơ sở dữ liệu **SQLite chạy chế độ WAL** không khóa luồng, kèm đường dẫn ảnh bằng chứng. Khi bấm **Xem ảnh**, người vận hành xem lại được đúng bức ảnh đã đánh dấu vùng bệnh."

---

### PHẦN 4: ĐỒNG BỘ COREIOT GATEWAY (`T15`) & DASHBOARD ĐIỀU KHIỂN RPC (`T11`) (`04:05 – 05:25`)

- **Ánh xạ Báo cáo:** `F10–F11` · **`T15`** (CoreIOT IoT Gateway API `v1/gateway/*` quản lý 2 sub-device), **`T11`** (CoreIOT Dashboard `Smart Greenhouse Monitor & Control` + 4 công tắc RPC 2 chiều).
- **Góc quay & Thao tác (Chuyển sang Tab 2 — `https://app.coreiot.io/`):**
  1. Vào **Thực thể → Thiết bị (Devices)**:
     - Chỉ rõ 3 thực thể: **`Greenhouse_PC_Gateway`** (đã bật cờ **`Là cổng kết nối / Is Gateway`**) tự động khởi tạo và đồng bộ **2 thiết bị con** là **`Greenhouse_Node1`** (cảm biến & relay) và **`Greenhouse_CamNode`** (kết quả AI Vision `ai_label`, `disease_detected`, `inference_ms`).
     - Mở nhanh **Telemetry mới nhất** của 1 trong 2 thiết bị con để thấy số liệu đang cập nhật theo từng giây.
  2. Mở Dashboard **`Smart Greenhouse Monitor & Control` (`T11`)**:
     - Chỉ các thẻ chỉ số tức thời, biểu đồ lịch sử 4 đại lượng môi trường, thẻ trạng thái AI và **4 công tắc Switch Control RPC 2 chiều** (`setPump`, `setFan`, `setLed`, `setMode`, đã tối ưu RPC timeout `5000 ms`).
     - **Demo điều khiển RPC 2 chiều từ Cloud xuống phần cứng thật:** Gạt công tắc bật **Quạt (`setFan`)** và bật **Đèn LED (`setLed`)** trên CoreIOT → nhìn khung PiP thấy **Quạt trong mô hình quay thật, Đèn LED bật sáng thật, màn hình TFT đổi trạng thái ngay lập tức**! Sau đó gạt tắt lại.
- **Lời nói mẫu (TV3 — Trần Ngọc Hùng Anh):**
  > "Tiếp theo em xin demo phần đồng bộ với nền tảng bắt buộc **CoreIOT** qua hai yếu tố **`T15`** và **`T11`**.
  >
  > Đối với **`T15` — Đồng bộ chuẩn IoT Gateway trên CoreIOT**: Thay vì để từng vi điều khiển mở kết nối riêng lên Cloud, PC Gateway duy trì đúng một phiên MQTT duy nhất tới `app.coreiot.io` dưới danh nghĩa **`Greenhouse_PC_Gateway`** bật cờ *Is Gateway*. Thông qua bộ topic chuẩn `v1/gateway/connect`, `v1/gateway/telemetry` và `v1/gateway/rpc`, hệ thống tự động đồng bộ hai thiết bị con là **`Greenhouse_Node1`** và **`Greenhouse_CamNode`** trên cùng một Access Token.
  >
  > Mở **Dashboard giám sát và điều khiển từ xa (`T11`)**: Toàn bộ số liệu nhiệt độ, độ ẩm, độ ẩm đất, ánh sáng, biểu đồ chuỗi thời gian và kết quả AI đều hiển thị trực tuyến.
  >
  > Bây giờ em thực hiện điều khiển **RPC hai chiều từ CoreIOT**: khi em gạt công tắc bật **Quạt** và **Đèn LED** trên trình duyệt Cloud, yêu cầu RPC đi qua `v1/gateway/rpc` về PC Gateway, xuống Node 2 và qua ESP-NOW tới Node 1. Như thầy quan sát ở góc mô hình nhà kính, **Quạt quay và Đèn LED sáng ngay lập tức**, đồng thời trạng thái `ACK` được đồng bộ ngược về giao diện."

---

### PHẦN 5: RULECHAIN TỰ ĐỘNG HÓA (`T12`) & CẢNH BÁO ĐA KÊNH COREIOT + TELEGRAM (`T13`) (`05:25 – 06:25`)

- **Ánh xạ Báo cáo:** `F11`, Mục 3.6.2 (Hình 3.4) · **`T12`** (`Smart Greenhouse Alert & Notification RuleChain`), **`T13`** (CoreIOT Notification Bell + Telegram Bot `@SmartgreenhouseIoTbot` gửi ảnh AI).
- **Góc quay & Thao tác (Tab 2 CoreIOT + Điện thoại Telegram):**
  1. Vào **Chuỗi quy tắc (Rule Chains)**:
     - Mở nhanh **`Root Rule Chain`** chỉ nhánh `Save Timeseries --(Success)--> Smart Greenhouse Alerts`.
     - Mở **`Smart Greenhouse Alert & Notification RuleChain`**: chỉ rõ 4 khối chính: `TbJsFilterNode` (`temperature > 35.0 || soil_moisture < 40 || disease_detected === true`) → nhánh **True** đi tới `TbCreateAlarmNode` (`CRITICAL`) → `TbNotificationNode` (`T13`); nhánh **False** đi tới `TbClearAlarmNode` (tự xóa cảnh báo khi về ngưỡng an toàn).
  2. Bấm vào **biểu tượng Chuông thông báo đỏ** góc trên phải CoreIOT để cho thấy danh sách thông báo `Greenhouse Anomaly Alert` đã tự động sinh ra.
  3. **Chứng minh kênh Telegram Bot (`T13`):** Giơ điện thoại mở **`@SmartgreenhouseIoTbot`** vào camera (hoặc bấm nút **`📨 Telegram`** trên Control Center) cho thấy tin nhắn cảnh báo tức thì **kèm ảnh chụp tán lá đã khoanh khung từ camera OV5640**!
- **Lời nói mẫu (TV3 — Trần Ngọc Hùng Anh):**
  > "Về khả năng xử lý thông minh và cảnh báo tức thì, nhóm hiện thực **`T12` — RuleChain** và **`T13` — Notification đa kênh**.
  >
  > Trong **Root Rule Chain** trên CoreIOT, nhánh `Success` sau khối `Save Timeseries` chuyển tiếp dữ liệu sang chuỗi **`Smart Greenhouse Alert & Notification RuleChain`**. Tại đây, node lọc kịch bản kiểm tra đồng thời ba điều kiện: nhiệt độ trên `35°C`, độ ẩm đất dưới `40%`, hoặc cờ `disease_detected` bằng `true` từ AI. Khi phát hiện bất thường, hệ thống tự động tạo **Alarm mức `CRITICAL`** và đẩy thông báo tới **chuông cảnh báo trên CoreIOT**; ngược lại khi mọi thông số trở về mức an toàn, nhánh `False` tự gọi `Clear Alarm` để dọn cảnh báo cũ.
  >
  > Song song với CoreIOT Notification, Gateway còn đẩy cảnh báo tức thì về điện thoại qua **Telegram Bot `@SmartgreenhouseIoTbot`**. Như thầy thấy trên màn hình điện thoại, người quản lý nhận được ngay thông báo chi tiết **kèm trực tiếp ảnh chụp tán lá từ camera OV5640**."

---

### PHẦN 6: NÂNG CAO CHÍNH `N01` (TRỢ LÝ ẢO GEMINI LLM) & TÍCH HỢP GIỌNG NÓI TIẾNG VIỆT `N02` (`06:25 – 07:25`)

- **Ánh xạ Báo cáo:** `F12`, Mục 3.7 (Bảng 3.3 — 5 công cụ Function Calling) · **`N01`** (`gemini-3.1-flash-lite` + `[LIVE SNAPSHOT]`) & **`N02`** (Web Speech API `vi-VN` + TTS đọc phản hồi).
- **Góc quay & Thao tác (Quay về Tab 1 — `http://127.0.0.1:8000/`, khung 🤖 Trợ lý ảo AI Nhà kính):**
  1. Bấm nút **`🔇 Tắt đọc`** chuyển sang **`🔊 Đang bật đọc`** (để OBS ghi lại tiếng giọng đọc tiếng Việt `N02`).
  2. **Lượt 1 — Hỏi đáp trạng thái thời gian thực (~1 giây):**
     - Bấm **`🎙️ Nói`** và nói rõ: *"Nhiệt độ, độ ẩm hiện tại của nhà kính và tình trạng lá cây thế nào?"*
     - Chờ **~1 giây** → Gemini dựa trên `[LIVE SNAPSHOT]` trả lời đúng số liệu thật và đọc to tiếng Việt!
  3. **Lượt 2 — Ra lệnh điều khiển phần cứng thật bằng Function Calling:**
     - Bấm **`🎙️ Nói`** và nói rõ: *"Bật quạt làm mát và bật đèn LED chiếu sáng giúp tôi."*
     - Chỉ khung chat hiện badge gọi hàm **`🔧 control_actuator(...)`** → **khung PiP thấy Quạt quay thật, Đèn LED bật sáng thật, màn TFT cập nhật `FAN ON` + `LED ON`!**
  4. **Lượt 3 — Đa lượt & đưa về chế độ tự động:**
     - Bấm **`🎙️ Nói`** và nói: *"Tắt quạt, tắt đèn và chuyển hệ thống về chế độ tự động."*
     - Quạt & Đèn tắt sạch, TFT quay về **`AUTO`**!
- **Lời nói mẫu (TV3 — Trần Ngọc Hùng Anh):**
  > "Phần nổi bật tiếp theo là tính năng nâng cao chính **`N01` — Trợ lý ảo AI sử dụng Google Gemini 3.1 Flash-Lite Function Calling** kết hợp tích hợp **`N02` — Điều khiển và phản hồi bằng giọng nói tiếng Việt** qua Web Speech API và SpeechSynthesis TTS.
  >
  > Nhóm đăng ký sẵn **5 công cụ IoT thật** cho mô hình gồm: đọc trạng thái nhà kính, truy vấn lịch sử sự kiện SQLite, thống kê dữ liệu, gọi camera chụp chẩn đoán lá, và `control_actuator` để điều khiển phần cứng qua ESP-NOW. Đồng thời nhờ kỹ thuật nhúng khối `[LIVE SNAPSHOT]` kèm cấu hình suy luận tối giản, tốc độ phản hồi chỉ còn khoảng **1 đến 1,7 giây**. Em xin bật chế độ đọc giọng nói và thao tác trực tiếp bằng micro:"
  > *(Thực hiện 3 lượt nói demo ở trên — để AI trả lời, đọc giọng nói và phần cứng chạy thật).*
  > "Như thầy thấy, Trợ lý ảo vừa trả lời chính xác dữ liệu cảm biến thật, vừa trực tiếp gọi hàm điều khiển phần cứng và hiểu ngữ cảnh hội thoại nhiều lượt."

---

### PHẦN 7: TỔNG KẾT SỐ LIỆU THỰC NGHIỆM CHƯƠNG 4, HẠN CHẾ & KẾT THÚC (`07:25 – 07:55`)

- **Ánh xạ Báo cáo:** Chương 4 (Bảng 4.1, Hình 4.1–4.4, Mục 4.3) & Chương 5 (Bảng 5.1, Mục 5.2–5.3).
- **Góc quay & Thao tác (Chuyển sang Tab 3 — lướt nhanh 4 biểu đồ 300 DPI `fig4_1` → `fig4_4`):**
  - Mở `fig4_1` → `fig4_2` → `fig4_3` → `fig4_4` (mỗi hình ~5–6 giây).
- **Lời nói mẫu (TV3 — Trần Ngọc Hùng Anh):**
  > "Cuối cùng là kết quả đo kiểm định lượng trên phần cứng thật tại Chương 4 của báo cáo:
  > - Truyền thông không dây **ESP-NOW (`T06`)** đạt **0% mất gói** trên `1.484` gói liên tục; độ trễ điều khiển thuần đạt **35,5 ms** và khi chạy đầy đủ màn TFT đạt trung vị **329,7 ms** — đều dưới mục tiêu 1 giây.
  > - **AI YOLOv8n + HSV (`T09`)** suy luận chỉ **23,39 ms/khung hình** trên CPU, đạt **42,8 FPS**, nhanh gấp 4,3 lần mục tiêu.
  > - **Cảm biến SHT20 (`T02`)** ghi ổn định hơn `3.553` mẫu trong SQLite WAL (`±0,05°C`), và **Trợ lý ảo Gemini (`N01`)** hoàn tất cả hỏi đáp lẫn điều khiển phần cứng trong khoảng **1,7 giây**.
  >
  > Qua đo đạc, nhóm cũng chỉ rõ hai điểm cần tối ưu tiếp theo là tách tác vụ vẽ SoftSPI TFT sang nhân Core 0 bằng FreeRTOS và nâng cấp `esp_http_server` đa kết nối trên Node 2 để giảm độ trễ kéo ảnh khi đồng thời polling.
  >
  > Như vậy nhóm **TEAM01** đã hoàn thiện toàn bộ **12/12 tính năng**, bao phủ **10 yếu tố công nghệ cốt lõi** cùng nhóm tính năng nâng cao **`N01`, `N02`, `N06`**. Em xin cảm ơn thầy đã theo dõi phần demo của nhóm ạ!"

---

## PHẦN C — BẢNG TIMESTAMP MỚI ĐỂ CẬP NHẬT VÀO TRANG 3–4 BÁO CÁO PDF SAU KHI QUAY

*(Khi quay xong, thay đúng mốc `mm:ss` thực tế vào Bảng A & Bảng B của Báo cáo trước khi xuất PDF cuối cùng)*

| Mã | Yếu tố công nghệ / Nâng cao | Mốc dự kiến trong Video (~7m55s) |
| :---: | :--- | :---: |
| **`T02`** | Cảm biến công nghiệp SHT20 Modbus RS485 | `00:55 – 01:30` |
| **`T06`** | Giao tiếp không dây ESP-NOW 2 chiều (`0%` mất gói + `ACK`) | `01:30 – 02:20` & `02:45 – 03:10` |
| **`T07`** | Local Webserver LittleFS trên Yolo UNO *(nhắc gọn / lướt nhanh 10s)* | `02:05 – 02:20` |
| **`T08`** | PC IoT Gateway (FastAPI + USB-UART NDJSON) | `02:20 – 03:10` |
| **`T09`** | AI Vision YOLOv8n + HSV chẩn đoán bệnh lá (`23,4 ms / 42,8 FPS`) | `03:10 – 03:50` |
| **`T10`** | Giao diện Web cục bộ trên PC Gateway (WebSocket thời gian thực) | `02:20 – 04:05` |
| **`N06`** | Ghi nhận sự kiện tự động SQLite WAL + ảnh bằng chứng | `03:45 – 04:05` |
| **`T15`** | CoreIOT IoT Gateway API (`v1/gateway/*` quản lý 2 sub-device) | `04:05 – 04:45` |
| **`T11`** | CoreIOT Dashboard & điều khiển RPC 2 chiều | `04:45 – 05:25` |
| **`T12`** | CoreIOT RuleChain tự động sinh / xóa Alarm | `05:25 – 05:55` |
| **`T13`** | Cảnh báo Notification trên CoreIOT & Telegram Bot kèm ảnh | `05:55 – 06:25` |
| **`N01`** | Trợ lý ảo Gemini 3.1 Flash-Lite Function Calling (5 công cụ IoT) | `06:25 – 07:25` |
| **`N02`** | Giọng nói tiếng Việt (Web Speech API `vi-VN` + TTS đọc phản hồi) | `06:45 – 07:25` |
