# Kịch bản Lời nói & Hướng dẫn Quay Video Demo Chi tiết — Smart Greenhouse IoT

**Đề tài:** Hệ thống Giám sát, Điều khiển & Chẩn đoán Cây trồng trong Nhà kính Thông minh  
**Nhóm thực hiện:** Dương Quốc Anh (`2410053`, Leader) · Nguyễn Huỳnh Gia Bửu (`2410364`) · Trần Ngọc Hùng Anh (`2410151`)  
**Thời lượng chuẩn:** **~8 phút 45 giây** (nằm đẹp trong khung 5–10 phút của BTL, chứng minh đủ **100% 10 tiêu chí cốt lõi + Nâng cao `N01` + Tích hợp `N06`**).

---

## PHẦN A — HƯỚNG DẪN SETUP QUAY ĐẸP & CHUYÊN NGHIỆP (KHÔNG CẦN DỰNG PHỨC TẠP)

### 1. Bố cục khung hình "2 trong 1" (Picture-in-Picture bằng OBS Studio)
Để giảng viên nhìn thấy **cùng lúc** thao tác bấm nút/nói giọng nói trên máy tính làm **Quạt quay, Bơm chạy, Đèn LED Vin sáng, màn TFT đổi số thật** mà không phải cắt ghép nhiều lần:
1. Tải **OBS Studio** (miễn phí) trên Laptop, tạo 1 Scene độ phân giải **1920×1080 (30 FPS)** gồm 2 nguồn (Sources):
   - **Lớp nền (100% màn hình):** `Display Capture` (quay màn hình Laptop).
   - **Lớp góc dưới bên phải (~32–35% màn hình):** `Video Capture Device` lấy hình từ **điện thoại đặt trên giá đỡ** (dùng app **Iriun Webcam** hoặc **Camo** nối USB vào Laptop cho hình nét 1080p, không trễ).
2. **Cách đặt điện thoại (góc quay phần cứng):**
   - Đặt xéo góc 35–45° nhìn rõ toàn bộ bàn mạch: **Yolo UNO + màn hình TFT 1.8" (đọc rõ chữ số)** + **3 Relay (Bơm, Quạt có cánh dán miếng giấy nhỏ để thấy rõ lúc quay, Đèn LED Vin)** + **đầu dò SHT20** + **cảm biến ánh sáng GL5528** + **cảm biến độ ẩm đất** + **Node 2 ESP32-S3 Camera hướng về chậu cây/lá mẫu**.
   - Giữ gọn dây nguồn và đảm bảo đủ ánh sáng phòng (tránh đèn chiếu thẳng làm lóa màn hình TFT).
3. **Âm thanh:** Dùng tai nghe/mic rời gần miệng, tắt quạt gió phòng để tiếng nói rõ ràng và **Web Speech API (Mic tiếng Việt `N01`)** nhận diện chuẩn 100%, đồng thời bật **Desktop Audio** trong OBS để thu luôn giọng đọc phản hồi **TTS tiếng Việt** của Trợ lý ảo Gemini!

### 2. Checklist chuẩn bị trước khi bấm Record (Pre-flight — 3 phút)
- [ ] Bật **Mobile Hotspot `QuocAnh PC` (băng tần 2.4 GHz)** trên Laptop.
- [ ] Cấp nguồn **12V** cho cảm biến **SHT20**, nguồn ngoài cho **Bơm / Quạt / Đèn LED Vin**, cắm USB **Node 1 (`COM20`)** & **Node 2 (`COM8`)**.
- [ ] Kiểm tra màn hình **TFT 1.8"** trên Yolo UNO hiện rõ số `TEMP`, `HUMIDITY`, `SOIL`, `LIGHT`, `AUTO`, IP và chấm xanh ESP-NOW.
- [ ] Mở PowerShell chạy PC IoT Gateway:
  ```powershell
  cd "c:\Users\QUOC ANH PC\Downloads\IoT_Assignment\gateway"
  .\.venv\Scripts\python.exe -m app.main
  ```
- [ ] Mở sẵn **4 Tab Chrome** (phóng to 100%, ẩn thanh bookmark cho gọn):
  - **Tab 1:** `http://192.168.137.115/` — **Local Webserver Yolo UNO (`T07`)** *(kiểm tra đúng IP hiện dưới góc trái màn TFT)*.
  - **Tab 2:** `http://127.0.0.1:8000/` — **PC IoT Gateway Control Center (`T08`, `T09`, `T10`, `N01`, `N06`)** — kiểm tra cả 5 đèn trạng thái màu xanh (`WS: LIVE`, `Serial COM8: OK`, `CoreIOT: SYNCED`, `Telegram: OK`, `AI: YOLOv8n`).
  - **Tab 3:** `https://app.coreiot.io/` — đăng nhập sẵn vào **CoreIOT** (`T15`, `T11`, `T12`, `T13`).
  - **Tab 4:** Thư mục ảnh `benchmarks/charts/` mở sẵn 4 biểu đồ 300 DPI.
- [ ] Mở sẵn **Telegram `@SmartgreenhouseIoTbot`** trên điện thoại (hoặc Telegram Desktop đặt gọn bên cạnh) để thấy tin nhắn + ảnh cảnh báo nhảy về ngay lập tức (`T13`).
- [ ] Chuẩn bị sẵn **đạo cụ demo** ngay tầm tay:
  1. **1 cốc nước nhỏ** (nhúng cảm biến độ ẩm đất).
  2. **1 lá xanh khỏe** và **1 lá vàng/đốm bệnh** (hoặc ảnh in rõ nét lá bị bệnh đốm lá).
  3. **Bàn tay** (che cảm biến ánh sáng GL5528) & **máy sấy tóc/hơi thở ấm** (hoặc chỉnh hạ ngưỡng nhiệt độ ngay trên Web `T07`).

---

## PHẦN B — KỊCH BẢN LỜI NÓI CHI TIẾT THEO TỪNG TÍNH NĂNG (ÁNH XẠ 1-1 VỚI MÃ CÔNG NGHỆ)

> **Gợi ý chia người nói (nếu cả 3 thành viên cùng thuyết trình):**
> - **Dương Quốc Anh (TV1):** Phần 1, Phần 2 (`T02`, `T06`, `T07`, `AUTO`).
> - **Nguyễn Huỳnh Gia Bửu (TV2):** Phần 3 (`T08`, `T09`, `T10`, `N06`).
> - **Trần Ngọc Hùng Anh (TV3):** Phần 4, Phần 5, Phần 6, Phần 7 (`T15`, `T11`, `T12`, `T13`, `N01`, Benchmark).
> *(Nếu 1 người thuyết trình xuyên suốt, cứ đọc liền mạch từ Phần 1 → Phần 7).*

---

### PHẦN 1: GIỚI THIỆU NHÓM & KIẾN TRÚC TỔNG THỂ (`00:00 – 00:55`)

- **Mã chứng minh:** Tổng quan kiến trúc hệ thống đa tầng (`Edge Field Node ↔ Vision/Bridge Node ↔ PC IoT Gateway ↔ CoreIOT Cloud & AI`).
- **Góc quay & Thao tác:**
  - Mở hình/slide sơ đồ kiến trúc (hoặc `README.md`) trên màn hình chính; phóng to nhẹ góc camera phần cứng, tay chỉ lần lượt vào **Node 1 (Yolo UNO + SHT20 + TFT + 3 Relay)** → **Node 2 (ESP32-S3 OV5640 CAM)** → **Laptop chạy PC Gateway**.
- **Lời nói mẫu:**
  > "Xin chào thầy Lê Trọng Nhân. Nhóm chúng em gồm 3 thành viên: Dương Quốc Anh, Nguyễn Huỳnh Gia Bửu và Trần Ngọc Hùng Anh. Hôm nay nhóm xin trình bày và demo thực tế Bài tập lớn môn Internet of Things với đề tài: **Hệ thống Giám sát, Điều khiển và Chẩn đoán Cây trồng trong Nhà kính Thông minh**.
  >
  > Về kiến trúc tổng thể, hệ thống được chia làm 3 tầng hoạt động đồng bộ theo thời gian thực:
  > - **Tầng Thiết bị biên (Field Layer)** gồm **Node 1 là mạch OhStem Yolo UNO ESP32-S3** kết nối cảm biến công nghiệp **SHT20 Modbus RS485**, cảm biến độ ẩm đất, cảm biến ánh sáng, màn hình **TFT 1.8 inch** hiển thị tại chỗ, còi báo động và **3 kênh Relay** điều khiển độc lập Máy bơm, Quạt làm mát và Đèn LED chiếu sáng.
  > - **Tầng Cầu nối & Thị giác (Vision Bridge)** là **Node 2 — ESP32-S3 N16R8 tích hợp camera OV5640**, vừa thu hình ảnh cây trồng qua Wi-Fi, vừa làm cầu nối không dây **ESP-NOW hai chiều** với Node 1 rồi truyền về máy tính qua USB-UART.
  > - **Tầng Gateway & Cloud** gồm **PC IoT Gateway viết bằng Python FastAPI** chạy trực tiếp mô hình **AI YOLOv8n** phát hiện bệnh lá, lưu nhật ký sự kiện vào **SQLite**, tích hợp **Trợ lý ảo Gemini LLM điều khiển bằng giọng nói tiếng Việt**, đồng thời đồng bộ hoàn toàn với nền tảng **CoreIOT** và **Telegram Bot**.
  >
  > Sau đây nhóm xin demo trực tiếp từng nhóm công nghệ đã hiện thực."

---

### PHẦN 2: CẢM BIẾN CÔNG NGHIỆP (`T02`), ESP-NOW 2 CHIỀU (`T06`), WEBSERVER LOCAL (`T07`) & CHẾ ĐỘ `AUTO` (`00:55 – 02:35`)

- **Mã chứng minh:** **`T02`** (SHT20 RS485) · **`T06`** (ESP-NOW 2 chiều) · **`T07`** (Webserver trên Yolo UNO) · Logic **`AUTO`** cục bộ (ánh sáng thấp → bật Đèn LED, nhiệt độ cao → bật Quạt, đất khô → bật Bơm).
- **Góc quay & Thao tác:**
  1. Mở **Tab 1 (`http://192.168.137.115/`)** — giao diện Webserver chạy trực tiếp trên Yolo UNO (LittleFS).
  2. **(Test `T02` SHT20):** Dùng tay nắm nhẹ hoặc hà hơi gần đầu dò cảm biến **SHT20** → chỉ màn hình **TFT** và ô **Nhiệt độ / Độ ẩm** trên Web tăng theo thời gian thực.
  3. **(Test Cảm biến Đất):** Nhúng đầu cảm biến độ ẩm đất vào cốc nước → chỉ phần trăm trên TFT và Web vọt từ `0%` lên `> 80%`, rút ra lau khô.
  4. **(Test Chế độ `AUTO` — Ánh sáng & Nhiệt độ):**
     - Đảm bảo nút **`🤖 Tự động (AUTO)`** đang sáng xanh.
     - **Lấy tay che kín cảm biến ánh sáng GL5528** → chỉ `% Ánh sáng` tụt xuống dưới `30%` → **Relay `D13` đóng tách, Đèn LED Vin bật sáng thật** và ô `LED ON` trên màn TFT sáng vàng! Bỏ tay ra để ánh sáng `≥ 40%` → **Đèn LED tự tắt** (giải thích cơ chế Hysteresis chống nhấp nháy).
     - Trên Web `T07`, đổi ô **`Nhiệt độ bật quạt (°C)`** từ `35.0` xuống `24.0` (thấp hơn nhiệt độ phòng) → bấm **Lưu** → **Relay Quạt `A2-A3` tự động bật ngay lập tức**, quạt quay thật! Sau đó chỉnh lại về `35.0` → bấm **Lưu** → quạt tự tắt.
  5. **(Test `T07` Thủ công & `T06` ESP-NOW):**
     - Bấm nút **Bật Đèn / Bật Quạt / Bật Bơm / Kêu Còi** ngay trên Web `T07` → chỉ rõ mạch tự chuyển sang `MANUAL`, thiết bị đóng mở ngay lập tức **kể cả khi không cần Internet**.
     - Chỉ vào khung **Thống kê ESP-NOW (`T06`)** trên Web `T07`: số gói gửi `TX / OK / Lỗi`, **Tỉ lệ mất gói `0.0%`**, nhấn mạnh Node 1 và Node 2 không hề có dây nối giữa chúng.
- **Lời nói mẫu:**
  > "Đầu tiên là nhóm công nghệ tầng nhúng gồm **`T02`**, **`T06`** và **`T07`**.
  >
  > Đối với **`T02`**, nhóm sử dụng cảm biến công nghiệp **SHT20 giao tiếp Modbus RTU qua chuẩn RS485** cấp nguồn 12V. Thay vì dùng thư viện chặn vòng lặp lâu, nhóm tự viết driver Modbus CRC-16 với timeout 180 ms giúp mạch không bao giờ bị treo. Như thầy thấy, khi em hà hơi vào đầu dò SHT20, nhiệt độ và độ ẩm lập tức tăng trên cả **màn hình TFT 1.8 inch** lẫn giao diện Web. Tương tự, khi nhúng cảm biến độ ẩm đất vào nước, giá trị nhảy ngay lên hơn 80%.
  >
  > Trên màn hình hiện tại là **`T07` — Webserver cục bộ** chạy trực tiếp trong bộ nhớ LittleFS của Yolo UNO, hoạt động hoàn toàn độc lập ngay cả khi nhà kính mất Internet.
  >
  > Ở chế độ **`AUTO`**, mạch tự động bảo vệ cây trồng bằng cơ chế trễ ngưỡng Hysteresis chống đóng cắt relay liên tục:
  > - Khi em **dùng tay che cảm biến ánh sáng** làm độ sáng tụt xuống dưới ngưỡng `30%`, **Relay 3 chân trên chân `D13` lập tức đóng bật Đèn LED chiếu sáng**, đồng thời màn hình TFT báo `LED ON`. Khi em bỏ tay ra ánh sáng vượt `40%`, đèn tự động tắt.
  > - Tương tự với quạt làm mát theo nhiệt độ SHT20: để demo nhanh, em hạ ngưỡng bật quạt trên giao diện từ `35°C` xuống `24°C` và bấm Lưu — ngay lập tức **Quạt làm mát tự động quay**. Em đặt lại ngưỡng `35°C` thì quạt tự ngắt.
  > - Khi người dùng chủ động bấm điều khiển thủ công Bơm, Quạt, Đèn hay Còi trên Web `T07`, mạch tự chuyển sang chế độ **`MANUAL`** để ưu tiên lệnh người dùng.
  >
  > Song song đó, ở khung dưới bên phải là **`T06` — Giao tiếp không dây ESP-NOW hai chiều**: toàn bộ gói dữ liệu telemetry gắn `seq_id` từ Node 1 đều được truyền không dây sang Node 2 và nhận gói xác nhận `ACK` ngược lại với **tỉ lệ mất gói đo thực tế là 0%**."

---

### PHẦN 3: PC IOT GATEWAY (`T08`), LOCAL WEB UI (`T10`), AI VISION YOLOv8n (`T09`) & GHI NHẬN SỰ KIỆN (`N06`) (`02:35 – 04:20`)

- **Mã chứng minh:** **`T08`** (PC IoT Gateway) · **`T10`** (Web UI trên Gateway) · **`T09`** (AI YOLOv8n trên Gateway) · **`N06`** (Ghi nhận sự kiện bất thường + ảnh bằng chứng trong SQLite).
- **Góc quay & Thao tác:**
  1. Chuyển sang **Tab 2 (`http://127.0.0.1:8000/`)** — Giao diện **Smart Greenhouse Control Center (`T10`)**.
  2. Chỉ chuột lần lượt lên 5 trạng thái xanh trên thanh header: `WS: LIVE`, `Serial COM8: OK`, `CoreIOT: SYNCED`, `Telegram: OK`, `AI: YOLOv8n`.
  3. Chỉ 4 thẻ KPI thời gian thực + biểu đồ lịch sử đang chạy mượt qua **WebSocket** mà không cần reload trang.
  4. Bấm nút **Bật Đèn / Tắt Đèn** hoặc **Bật Quạt** ngay trên Gateway `T10` → chỉ dòng log/toast báo `ACK` trong vài trăm mili-giây và phần cứng thật bật/tắt theo (chứng minh luồng **Gateway `T08` → USB-UART `COM8` → Node 2 → ESP-NOW `T06` → Node 1 → ACK ngược về**).
  5. **Demo AI Vision `T09` (Trường hợp 1 — Lá khỏe):**
     - Đưa **lá cây xanh khỏe** trước camera **ESP32-S3 OV5640** → bấm **`📸 Chụp & Chẩn đoán ngay`** (hoặc đợi auto-poll) → khung ảnh hiện kết quả màu xanh **`healthy_leaf`**, chỉ rõ thời gian suy luận chỉ ~**23–35 ms**.
  6. **Demo AI Vision `T09` + Ghi nhận sự kiện `N06` (Trường hợp 2 — Lá bị bệnh):**
     - Đưa **lá vàng/đốm bệnh** trước camera OV5640 → bấm **`📸 Chụp & Chẩn đoán ngay`** (có thể dùng thêm nút tải ảnh mẫu lá bệnh nếu cần so sánh rõ).
     - Chỉ khung ảnh AI vẽ hộp khoanh vùng **`LESION`**, đổi nhãn đỏ **`⚠️ PHÁT HIỆN BỆNH LÁ`**.
     - Kéo xuống bảng **Nhật ký Sự kiện (`N06` — SQLite)**: chỉ dòng sự kiện mức **`CRITICAL`** (`DISEASE_DETECTED`) vừa tự động được ghi nhận kèm thời gian → bấm nút **`🖼️ Xem ảnh`** để mở ảnh bằng chứng có sẵn khung nhận diện!
- **Lời nói mẫu:**
  > "Tiếp theo là tầng **PC IoT Gateway** gồm các tiêu chí **`T08`**, **`T09`**, **`T10`** và tính năng tích hợp **`N06`**.
  >
  > Đây là giao diện giám sát và điều khiển cục bộ **`T10`** chạy trên **PC Gateway FastAPI (`T08`)** tại cổng `8000`. Trên thanh trạng thái, toàn bộ 5 kênh kết nối đều đang hoạt động xanh: WebSocket realtime, cầu nối Serial `COM8` với Node 2, đồng bộ Cloud CoreIOT, Bot Telegram và bộ máy AI YOLOv8n.
  >
  > Khi em bấm bật đèn hoặc quạt từ PC Gateway, lệnh được đóng gói NDJSON qua USB xuống Node 2, bắn qua sóng ESP-NOW tới Node 1 để đóng relay, và Node 1 trả gói `ACK` xác nhận ngược về Gateway gần như tức thì.
  >
  > Điểm nổi bật của Gateway là công nghệ **`T09` — AI Computer Vision chạy hoàn toàn cục bộ trên PC Gateway** kết hợp **YOLOv8n** và bộ phân tích vùng tổn thương lá theo không gian màu **HSV**:
  > - Đầu tiên, khi em đưa **chiếc lá xanh khỏe** trước ống kính camera **ESP32-S3 OV5640** và bấm chụp, Gateway kéo ảnh qua LAN và suy luận chỉ mất khoảng **23 đến 35 mili-giây** (tương đương hơn **42 FPS**), kết luận trạng thái **`healthy_leaf`**.
  > - Bây giờ em thay bằng **lá bị úa vàng / đốm bệnh**. Ngay lập tức mô hình AI khoanh vùng tổn thương `LESION`, bật cảnh báo đỏ **Phát hiện bệnh lá**.
  > - Đồng thời, hệ thống tự động kích hoạt tính năng **`N06` — Ghi nhận sự kiện**: một bản ghi mức **`CRITICAL`** lập tức được lưu bền vững vào cơ sở dữ liệu **SQLite** cùng ảnh chụp đã vẽ khung bằng chứng. Khi bấm **Xem ảnh**, người vận hành có thể truy xuất lại chính xác thời điểm và hình ảnh lá bệnh."

---

### PHẦN 4: ĐỒNG BỘ COREIOT GATEWAY API (`T15`) & DASHBOARD ĐIỀU KHIỂN 2 CHIỀU (`T11`) (`04:20 – 05:45`)

- **Mã chứng minh:** **`T15`** (IoT Gateway trên CoreIOT quản lý đa thiết bị con) · **`T11`** (Template & Dashboard giám sát, điều khiển RPC từ xa trên CoreIOT).
- **Góc quay & Thao tác:**
  1. Chuyển sang **Tab 3 (`https://app.coreiot.io/`)**.
  2. Vào mục **Thực thể → Thiết bị (Devices)**:
     - Chỉ rõ 3 thực thể: **`Greenhouse_PC_Gateway`** (có tick **`Là cổng kết nối / Is gateway`**) tự động quản lý và đồng bộ 2 thiết bị con là **`Greenhouse_Node1`** (cảm biến & relay) và **`Greenhouse_CamNode`** (kết quả AI Vision).
     - Mở nhanh tab **Telemetry mới nhất** của `Greenhouse_Node1` và `Greenhouse_CamNode` cho thấy số liệu đang nhảy từng giây qua giao thức MQTT Gateway API (`v1/gateway/telemetry`).
  3. Mở **CoreIOT Dashboard (`T11`)**:
     - Chỉ các đồng hồ đo (Temperature, Humidity, Soil Moisture, Light), biểu đồ chuỗi thời gian và trạng thái AI Vision.
     - **Demo điều khiển RPC 2 chiều từ Cloud xuống phần cứng thật:** Gạt nút **Switch Control** bật **Đèn LED (`setLed`)** và bật **Quạt (`setFan`)** trên CoreIOT Dashboard → giữ mắt ở góc camera phần cứng để thấy **Relay Đèn sáng thật, Quạt quay thật, màn TFT đổi nhãn ngay lập tức**! Sau đó gạt tắt lại.
- **Lời nói mẫu:**
  > "Bây giờ nhóm xin chuyển sang nền tảng bắt buộc **CoreIOT** với hai tiêu chí **`T15`** và **`T11`**.
  >
  > Đối với **`T15` — Đồng bộ IoT Gateway trên CoreIOT**: Thay vì để từng vi điều khiển mở kết nối MQTT riêng lẻ, PC Gateway của nhóm kết nối một phiên duy nhất tới `app.coreiot.io` dưới danh nghĩa **`Greenhouse_PC_Gateway`** được bật cờ *Is Gateway*. Thông qua chuẩn MQTT Gateway API (`v1/gateway/connect`, `v1/gateway/telemetry` và `v1/gateway/rpc`), hệ thống tự động tạo và đồng bộ chuẩn hai thiết bị con là **`Greenhouse_Node1`** chứa thông số môi trường và **`Greenhouse_CamNode`** chứa trạng thái chẩn đoán bệnh lá từ AI.
  >
  > Mở **Dashboard giám sát và điều khiển từ xa (`T11`)**: Toàn bộ chỉ số nhiệt độ, độ ẩm, độ ẩm đất, ánh sáng và biểu đồ lịch sử đều được cập nhật trực tuyến theo thời gian thực.
  >
  > Bây giờ em sẽ demo điều khiển hai chiều qua **CoreIOT RPC**: khi em gạt công tắc bật **Đèn LED** và **Quạt** trên trình duyệt CoreIOT, lệnh RPC đi từ Cloud về PC Gateway, qua Serial sang Node 2 và truyền không dây ESP-NOW xuống Node 1. Như thầy quan sát ở góc phần cứng, **Đèn LED bật sáng và Quạt quay ngay tức thì**, đồng thời trạng thái `ACK` được đồng bộ ngược lên màn hình TFT và CoreIOT."

---

### PHẦN 5: RULECHAIN TỰ ĐỘNG HÓA (`T12`) & CẢNH BÁO TỨC THÌ COREIOT + TELEGRAM (`T13`) (`05:45 – 06:50`)

- **Mã chứng minh:** **`T12`** (RuleChain trên CoreIOT) · **`T13`** (Notification trên CoreIOT + Telegram Bot `@SmartgreenhouseIoTbot` gửi tin nhắn & ảnh về điện thoại).
- **Góc quay & Thao tác:**
  1. Trên CoreIOT, mở mục **Chuỗi quy tắc (Rule Chains)**:
     - Mở nhanh **`Root Rule Chain`** chỉ nhánh `Save Timeseries --(Success)--> Smart Greenhouse Alerts` vừa nối.
     - Mở **`Smart Greenhouse Alert & Notification RuleChain (T12-T13)`**: chỉ rõ luồng node **`Filter Script`** (`temp > 35 || soil < 40 || disease_detected == true`) → **`Create Alarm (CRITICAL)`** → **`Send Notification`**.
  2. Bấm vào biểu tượng **Chuông thông báo đỏ** ở góc trên phải màn hình CoreIOT (và tab **Cảnh báo / Alarms**) để chứng minh các cảnh báo `CRITICAL` đã sinh tự động khi đất khô / phát hiện lá bệnh (`T13`).
  3. Chuyển về **Tab 2 (`http://127.0.0.1:8000/`)** bấm nút **`📨 Telegram`** (hoặc giữ nguyên cảnh báo AI lá bệnh vừa phát hiện ở Phần 3) → **giơ điện thoại vào camera** (hoặc mở Telegram Desktop) hiển thị rõ tin nhắn cảnh báo từ **`@SmartgreenhouseIoTbot`** kèm **ảnh chụp thực tế từ camera OV5640**!
- **Lời nói mẫu:**
  > "Tiếp theo là **`T12` — RuleChain tự động hóa** và **`T13` — Hệ thống cảnh báo thông minh**.
  >
  > Trong **Root Rule Chain** trên CoreIOT, nhánh `Success` sau khối `Save Timeseries` được nối sang chuỗi **`Smart Greenhouse Alert & Notification RuleChain`**. Tại đây, node lọc kịch bản kiểm tra đồng thời các điều kiện bất thường như nhiệt độ vượt 35°C, độ ẩm đất dưới 40% hoặc cờ `disease_detected` từ AI YOLOv8n. Ngay khi có sự cố, RuleChain tự động sinh **Alarm mức `CRITICAL`** và đẩy **Notification** lên biểu tượng chuông thông báo trên CoreIOT.
  >
  > Không chỉ dừng ở web CoreIOT, nhóm còn tích hợp thêm kênh đẩy cảnh báo song song về điện thoại qua **Telegram Bot `@SmartgreenhouseIoTbot`**. Như thầy thấy trên điện thoại của em, khi hệ thống phát hiện bất thường hoặc bệnh lá, Telegram lập tức gửi tin nhắn kèm **ảnh chụp bằng chứng từ camera** để người quản lý nhà kính xử lý kịp thời dù đang ở bất cứ đâu."

---

### PHẦN 6: NÂNG CAO CHÍNH `N01` — TRỢ LÝ ẢO GEMINI LLM + ĐIỀU KHIỂN GIỌNG NÓI TIẾNG VIỆT (`06:50 – 08:10`)

- **Mã chứng minh:** **`N01`** *(Tính năng nâng cao chính)* — Trợ lý ảo LLM (`gemini-3.1-flash-lite` Function Calling 5 công cụ IoT + Nhập giọng nói Mic tiếng Việt + Đọc phản hồi TTS).
- **Góc quay & Thao tác:**
  1. Quay lại **Tab 2 (`http://127.0.0.1:8000/`)**, tập trung vào khung **🤖 Trợ lý ảo AI Nhà kính** bên phải.
  2. Bấm nút **`🔇 Tắt đọc`** chuyển thành **`🔊 Đang bật đọc`** (để OBS thu tiếng giọng đọc tiếng Việt).
  3. **Lượt 1 — Hỏi đáp số liệu thời gian thực bằng giọng nói:**
     - Bấm **`🎙️ Nói`** và nói rõ: *"Nhiệt độ, độ ẩm không khí và tình trạng hiện tại của nhà kính là bao nhiêu?"*
     - Chờ **~1 giây** → Gemini trả lời chính xác từng con số SHT20/Soil/Light/AI hiện tại và đọc to bằng tiếng Việt!
  4. **Lượt 2 — Ra lệnh điều khiển phần cứng thật bằng giọng nói (Function Calling):**
     - Bấm **`🎙️ Nói`** và nói rõ: *"Bật quạt làm mát và bật đèn LED chiếu sáng giúp tôi."*
     - Chỉ khung chat hiện badge gọi hàm **`🔧 control_actuator(...)`** → **nhìn góc camera phần cứng thấy Quạt quay thật, Đèn LED Vin bật sáng thật và màn TFT hiện `FAN ON` + `LED ON`!**
  5. **Lượt 3 — Đa lượt & chuyển về tự động:**
     - Bấm **`🎙️ Nói`** và nói: *"Tắt quạt, tắt đèn và chuyển hệ thống về chế độ tự động giúp tôi."*
     - Phần cứng tắt sạch, màn TFT chuyển về **`AUTO`**!
- **Lời nói mẫu:**
  > "Cuối cùng là tính năng nâng cao chính **`N01` — Trợ lý ảo AI Nhà kính sử dụng Gemini LLM với cơ chế Function Calling** kết hợp nhập và đọc **giọng nói tiếng Việt**.
  >
  > Điểm tối ưu của nhóm là nhúng trực tiếp bản chụp trạng thái thời gian thực vào ngữ cảnh cho mô hình **`gemini-3.1-flash-lite`** với cấu hình suy luận tối giản, giúp tốc độ phản hồi chỉ còn khoảng **1 đến 1,7 giây**, đồng thời kết nối **5 công cụ IoT thật** để LLM vừa tra cứu lịch sử SQLite, vừa gọi camera chẩn đoán lá, vừa trực tiếp điều khiển phần cứng qua ESP-NOW.
  >
  > Bây giờ em bật chế độ đọc giọng nói và thao tác trực tiếp bằng micro:"
  > *(Thực hiện 3 lượt nói demo ở trên — để AI trả lời và phần cứng chạy thật khoảng 45–50 giây).*
  > "Như thầy thấy, Trợ lý ảo không chỉ trả lời đúng số liệu cảm biến thực tế mà còn tự động gọi hàm `control_actuator` điều khiển chính xác phần cứng thật và hiểu ngữ cảnh đa lượt."

---

### PHẦN 7: TỔNG KẾT SỐ LIỆU THỰC NGHIỆM CHƯƠNG 4 & KẾT THÚC (`08:10 – 08:45`)

- **Mã chứng minh:** Chương 4 Báo cáo (Đánh giá định lượng trên phần cứng thật).
- **Góc quay & Thao tác:**
  - Chuyển sang **Tab 4** lướt nhanh qua 4 biểu đồ 300 DPI (`fig4_1` → `fig4_4` trong `benchmarks/charts/`).
- **Lời nói mẫu:**
  > "Để đánh giá khách quan độ tin cậy của hệ thống, nhóm đã viết kịch bản benchmark đo đạc trực tiếp trên phần cứng thật:
  > - Tỉ lệ mất gói **ESP-NOW** qua gần 1.500 gói đạt **0%**.
  > - Độ trễ điều khiển **ESP-NOW hai chiều** đạt trung bình **35,5 ms** ở cấu hình lõi và trung vị **329,7 ms** khi chạy đồng bộ cả màn hình TFT cùng cảm biến RS485 — đều dưới mục tiêu 1 giây.
  > - Thời gian suy luận **AI YOLOv8n** trên CPU chỉ **23,39 ms/khung hình**, đạt **42,8 FPS** — nhanh gấp 4,3 lần ngưỡng yêu cầu.
  > - Thời gian phản hồi **Webserver cục bộ Yolo UNO** đạt trung bình **85,3 ms**, và **Trợ lý ảo Gemini** phản hồi trong khoảng **1,7 giây**.
  >
  > Như vậy nhóm đã hoàn thiện đầy đủ **10 tiêu chí công nghệ cốt lõi**, tính năng nâng cao **`N01`** cùng tích hợp **`N06`**. Em xin cảm ơn thầy đã theo dõi phần trình bày và demo của nhóm ạ!"

---

## PHẦN C — BẢNG TIMESTAMP MẪU ĐỂ ĐIỀN VÀO BẢNG TỰ ĐÁNH GIÁ BÁO CÁO

*(Sau khi quay xong, bạn chỉ cần chỉnh lại đúng phút:giây thực tế của video rồi chép vào Bảng tự đánh giá trong Báo cáo)*

| Mã tiêu chí | Tên tính năng | Mốc thời gian dự kiến trong Video |
| :---: | :--- | :---: |
| **`T02`** | Cảm biến công nghiệp SHT20 Modbus RS485 | `00:55 – 01:30` |
| **`T06`** | Giao tiếp không dây ESP-NOW 2 chiều (0% loss + ACK) | `02:15 – 02:35` & xuyên suốt `03:00` |
| **`T07`** | Local Webserver trên Yolo UNO + Chế độ `AUTO` (Đèn/Quạt/Bơm) | `01:30 – 02:35` |
| **`T08`** | PC IoT Gateway Python FastAPI + Serial Bridge | `02:35 – 03:15` |
| **`T09`** | AI YOLOv8n + HSV nhận diện lá khỏe / lá bệnh cục bộ | `03:15 – 04:00` |
| **`T10`** | Giao diện Web cục bộ Gateway (WebSocket thời gian thực) | `02:35 – 04:20` |
| **`N06`** | Ghi nhận sự kiện tự động (SQLite) + Ảnh bằng chứng AI | `03:55 – 04:20` |
| **`T15`** | CoreIOT IoT Gateway đồng bộ 2 thiết bị con | `04:20 – 05:00` |
| **`T11`** | CoreIOT Dashboard giám sát & điều khiển RPC 2 chiều | `05:00 – 05:45` |
| **`T12`** | CoreIOT RuleChain lọc ngưỡng & tự sinh Alarm | `05:45 – 06:20` |
| **`T13`** | Cảnh báo Notification trên CoreIOT & Telegram Bot | `06:20 – 06:50` |
| **`N01`** | Trợ lý ảo Gemini LLM Function Calling + Voice tiếng Việt | `06:50 – 08:10` |
