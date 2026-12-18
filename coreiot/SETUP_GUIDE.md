# Hướng dẫn cấu hình CoreIOT (T11, T12, T13, T15) — Smart Greenhouse IoT

Tài liệu này giúp nhóm thiết lập đầy đủ 4 tiêu chí CoreIOT trên **`https://app.coreiot.io`** trong vòng ~10 phút.

---

## 1. Gateway & Thiết bị con (`T15` — ĐÃ HOÀN TẤT)
- Thiết bị Gateway: **`Greenhouse_PC_Gateway`** *(đã tick `Là cổng kết nối / Is gateway`)*.
- 2 thiết bị con tự động sinh ra qua MQTT `v1/gateway/connect`:
  1. **`Greenhouse_Node1`** — telemetry cảm biến (`temperature`, `humidity`, `lux`, `soil_moisture`, `pump_state`, `fan_state`, `led_state`, `mode`, `espnow_seq`, `espnow_missed`) & RPC 2 chiều.
  2. **`Greenhouse_CamNode`** — telemetry AI YOLOv8n (`ai_label`, `ai_confidence`, `disease_detected`, `inference_ms`, `green_ratio`, `lesion_ratio`, `detections_count`).

---

## 2. Dựng Dashboard Giám sát & Điều khiển 2 chiều (`T11`)

1. Vào menu trái **`Bảng điều khiển` (*Dashboards*)** → bấm **`+`** → **`Tạo bảng điều khiển mới`** đặt tên **`Smart Greenhouse Monitor & Control`**.
2. Mở Dashboard vừa tạo → bấm nút **Cây bút (Chỉnh sửa)** góc dưới phải → mở **Bí danh thực thể (*Entity aliases*)** (biểu tượng `{}`) và tạo 2 bí danh:
   - Alias 1: Tên `FieldNode` → Loại bộ lọc `Một thực thể` (*Single entity*) → Thiết bị: **`Greenhouse_Node1`**.
   - Alias 2: Tên `VisionNode` → Loại bộ lọc `Một thực thể` (*Single entity*) → Thiết bị: **`Greenhouse_CamNode`**.
3. Thêm các Widget chuẩn chấm điểm `T11`:
   - **4 thẻ giá trị / Đồng hồ (`Cards → Value card` hoặc `Analogue gauges`):**
     - `FieldNode` → `temperature` (`°C`), `humidity` (`%RH`), `soil_moisture` (`%`), `lux` (`lx`).
   - **Biểu đồ đa chuỗi (`Charts → Time series chart`):**
     - `FieldNode` → `temperature`, `humidity`, `soil_moisture`.
   - **4 nút gạt điều khiển RPC 2 chiều (`Control widgets → Switch control`)** gắn thực thể **`FieldNode` (`Greenhouse_Node1`)**:
     | Nút điều khiển | Tab *Nâng cao* → `Get value method` | `Set value method` | Ghi chú |
     | :--- | :--- | :--- | :--- |
     | **💧 Máy bơm (`D3`)** | `getPump` | `setPump` | Tự tắt an toàn sau tối đa 15s |
     | **🌀 Quạt mát (`A2-A3`)** | `getFan` | `setFan` | Bật/tắt quạt qua Relay |
     | **💡 Đèn Grow LED** | `getLed` | `setLed` | Bật/tắt LED tím kích thích sinh trưởng |
     | **⚙️ Chế độ MANUAL** | `getMode` | `setMode` | `OFF = AUTO`, `ON = MANUAL` |
   - **Thẻ AI Camera (`Cards → Entities table` hoặc `Value card`):**
     - `VisionNode` (`Greenhouse_CamNode`) → `ai_label`, `ai_confidence`, `disease_detected`, `inference_ms`, `lesion_ratio`.
   - **Bảng cảnh báo (`Alarm widgets → Alarms table`):**
     - Nguồn: `FieldNode` và `VisionNode` → hiển thị cảnh báo từ RuleChain `T12`.
4. Bấm dấu **✓ Lưu** → thử gạt nút **Quạt / Đèn LED / Bơm** trên CoreIOT và quan sát Relay + Màn hình TFT trên Yolo UNO nhảy trạng thái trong < 200 ms!

---

## 3. Import RuleChain Tự động Cảnh báo (`T12`) & Notification (`T13`)

1. Vào menu trái **`Chuỗi quy tắc` (*Rule chains*)** → bấm **`+`** → **`Nhập chuỗi quy tắc` (*Import rule chain*)**.
2. Chọn file [`coreiot/smart_greenhouse_rulechain.json`](./smart_greenhouse_rulechain.json) → bấm **Nhập** (*Import*).
3. Mở chuỗi **`Smart Greenhouse Alert & Notification RuleChain (T12-T13)`**:
   - Nhấp đúp node **`Send CoreIOT Notification (T13)`**:
     - Chọn **Mẫu thông báo (*Template*)**: mẫu cảnh báo mặc định hoặc tạo mới (*"Cảnh báo Nhà kính: ${alarmType} trên ${entityName}"*).
     - Chọn **Người nhận (*Recipients*)**: `Tenant administrators` (Quản trị viên tenant).
   - Bấm dấu **✓ Lưu**.
4. Mở **`Root Rule Chain`**:
   - Kéo node **`Flow → Rule Chain`** đặt cạnh **`Save Timeseries`**, chọn đích là **`Smart Greenhouse Alert & Notification RuleChain (T12-T13)`**.
   - Nối nhánh **`Success`** của **`Save Timeseries`** → đầu vào node **`Rule Chain`** vừa kéo → bấm **✓ Lưu**.
5. **Kiểm thử `T12` + `T13`:**
   - Khi cảm biến đất khô (`soil_moisture < 40`), nhiệt độ `> 35°C`, hoặc AI phát hiện bệnh lá (`disease_detected == true`), CoreIOT sẽ tự sinh **Alarm `CRITICAL`** và bật **chuông thông báo đỏ** góc trên phải màn hình CoreIOT!
   - *(Mở rộng)*: Có thể điền thêm `TELEGRAM_BOT_TOKEN` và `TELEGRAM_CHAT_ID` trong `gateway/.env` để Gateway tự bắn song song thông báo tức thì về điện thoại qua Telegram!
