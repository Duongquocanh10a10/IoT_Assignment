# Kịch bản Quay Video Demo (5–10 phút) — Smart Greenhouse IoT

**Đề tài:** Hệ thống Giám sát, Điều khiển & Chẩn đoán Cây trồng trong Nhà kính Thông minh  
**Nhóm thực hiện:** Dương Quốc Anh (`2410053`, Leader) · Nguyễn Huỳnh Gia Bửu (`2410364`) · Trần Ngọc Hùng Anh (`2410151`)  
**Thời lượng mục tiêu:** ~8 phút 30 giây (đạt chuẩn 5–10 phút, quay rõ cả **phần cứng chạy thật** lẫn **màn hình máy tính & điện thoại**).

---

## Chuẩn bị trước khi bấm máy (Pre-flight Checklist)
1. Bật **Mobile Hotspot `QuocAnh PC` (2.4 GHz)** trên Laptop (tắt chế độ tiết kiệm pin của Hotspot).
2. Cấp nguồn **12V** cho cảm biến công nghiệp **SHT20**, nguồn **5V ngoài** cho **Relay Bơm & Quạt**, cắm USB **Node 1 (Yolo UNO)** & **Node 2 (ESP32-S3 OV5640 CAM `COM8`)**.
3. Khởi chạy PC IoT Gateway:
   ```powershell
   cd gateway
   .\.venv\Scripts\python.exe -m app.main
   ```
4. Mở sẵn 4 cửa sổ/thiết bị:
   - Tab 1 (Chrome/Edge): **`http://127.0.0.1:8000/`** (Gateway Control Center `T10` + AI `T09` + Chat & Mic `N01` + Event Log `N06`).
   - Tab 2: **`http://192.168.137.115/`** (Local Webserver offline trên Yolo UNO `T07`).
   - Tab 3: **`https://app.coreiot.io/`** (Dashboard `T11` + RuleChain `T12/T13` + Thiết bị `Greenhouse_Node1` & `Greenhouse_CamNode`).
   - Điện thoại: mở sẵn **Telegram `@SmartgreenhouseIoTbot`** (`T13`).
5. Chuẩn bị 2 mẫu vật demo: 1 cốc nước nhỏ (để nhúng cảm biến độ ẩm đất) + 1 lá cây xanh khỏe & 1 lá úa vàng/đốm bệnh (hoặc ảnh lá bệnh in rõ).

---

## Bảng phân cảnh & Timestamp chi tiết (điền trực tiếp vào Bảng tự đánh giá Báo cáo)

| Timestamp | Phân cảnh | Mã tiêu chí chứng minh | Hành động thực tế & Lời dẫn ngắn gọn |
| :---: | :--- | :---: | :--- |
| **`00:00 – 00:50`** | **1. Giới thiệu nhóm & Tổng quan phần cứng** | Kiến trúc tổng thể | Quay cận cảnh mô hình phần cứng: **Node 1 Yolo UNO** (SHT20 Modbus RS485, Ánh sáng GL5528, Độ ẩm đất, Relay Bơm `D3`, Relay Quạt `A2-A3`, Còi `D2`, màn hình **TFT 128×160 realtime**), **Node 2 ESP32-S3 N16R8 OV5640 CAM**, và **PC IoT Gateway**. Nêu rõ 10 tiêu chí cốt lõi + Nâng cao `N01` (+ `N06`). |
| **`00:50 – 02:10`** | **2. Cảm biến công nghiệp & Giao tiếp ESP-NOW + Webserver Local** | **`T02`**, **`T06`**, **`T07`** | - **T02:** Hà hơi/chạm tay gần đầu dò SHT20 RS485 → chỉ trực tiếp nhiệt độ & độ ẩm nhảy realtime trên **màn hình TFT** và Serial Monitor (`Modbus RTU FC04`). Nhúng đầu cảm biến đất vào nước → `%` tăng ngay.<br>- **T07:** Mở **`http://192.168.137.115/`** (chạy trực tiếp trên Yolo UNO không cần Internet), bấm chuyển `MANUAL` → bật/tắt **Bơm**, **Quạt**, **Grow LED** → quay thấy Relay đóng tách & màn TFT đổi trạng thái tức thì.<br>- **T06:** Chỉ rõ Node 1 truyền không dây sang Node 2 (`ESP-NOW Loss = 0.0%`). |
| **`02:10 – 03:45`** | **3. PC IoT Gateway, Local Web UI & AI Vision YOLOv8n** | **`T08`**, **`T09`**, **`T10`**, **`N06`** | - Mở **`http://127.0.0.1:8000/`**: chỉ 5 đèn trạng thái xanh (`WS: LIVE`, `Serial COM8: OK`, `CoreIOT: SYNCED`, `Telegram: OK`, `AI: YOLOv8n`).<br>- **T09 (Lá khỏe):** Đưa lá xanh khỏe trước camera **ESP32-S3 OV5640** → khung AI hiển thị `healthy_leaf`, thời gian suy luận ~25–50 ms.<br>- **T09 + N06 (Lá bệnh):** Đưa lá vàng/đốm bệnh (hoặc tải ảnh lá bệnh) → AI khoanh vùng `LESION`, đổi badge đỏ **`⚠️ PHÁT HIỆN BỆNH LÁ`**, tự động lưu dòng `CRITICAL` vào bảng **Nhật ký Sự kiện (SQLite)** → bấm **`🖼️ Xem ảnh`** mở ảnh bằng chứng đã vẽ khung! |
| **`03:45 – 05:30`** | **4. Đồng bộ CoreIOT Gateway, Dashboard & Điều khiển 2 chiều** | **`T15`**, **`T11`** | - Mở CoreIOT → **`Thiết bị`**: chỉ rõ **`Greenhouse_PC_Gateway`** (có tick *Is gateway*) tự quản lý 2 thiết bị con **`Greenhouse_Node1`** & **`Greenhouse_CamNode`** (`T15`).<br>- Mở **CoreIOT Dashboard (`T11`)**: chỉ các đồng hồ đo & biểu đồ lịch sử nhảy realtime.<br>- Gạt nút **Switch Control (`setFan` / `setLed` / `setPump`)** trên CoreIOT → quay song song phần cứng Yolo UNO bật Quạt/LED ngay lập tức và màn TFT cập nhật theo! |
| **`05:30 – 06:45`** | **5. RuleChain tự động hóa & Cảnh báo tức thì** | **`T12`**, **`T13`** | - Mở sơ đồ **`Smart Greenhouse Alert & Notification RuleChain`** trên CoreIOT giải thích nhánh lọc `temp > 35 || soil < 40 || disease_detected == true` → `Create Alarm` → `Send Notification` (`T12`).<br>- Chỉ **Alarm `CRITICAL`** & chuông thông báo trên CoreIOT + giơ màn hình **điện thoại nhận tin nhắn & ảnh chụp AI từ Telegram Bot `@SmartgreenhouseIoTbot`** (`T13`). |
| **`06:45 – 08:10`** | **6. Trợ lý ảo Gemini LLM & Điều khiển bằng Giọng nói tiếng Việt** | **`N01`** *(Chính)* | - Tại khung **🤖 Trợ lý ảo AI Nhà kính** trên `http://127.0.0.1:8000/`, bật **`🔊 Đang bật đọc`**.<br>- Bấm **`🎙️ Nói`** và hỏi bằng giọng nói: *"Nhiệt độ và độ ẩm hiện tại của nhà kính là bao nhiêu?"* → Gemini trả lời trong **< 1 giây** đúng số liệu SHT20 và đọc to tiếng Việt!<br>- Bấm **`🎙️ Nói`** ra lệnh: *"Bật quạt làm mát và đèn Grow LED giúp tôi"* → hiển thị badge **`🔧 control_actuator(...)`**, Quạt & LED trên mạch Yolo UNO bật thật ngay lập tức!<br>- Nói tiếp: *"Tắt quạt, tắt đèn và chuyển về chế độ tự động giúp tôi"* → chứng minh hiểu ngữ cảnh đa lượt! |
| **`08:10 – 08:45`** | **7. Tổng kết Benchmark Chương 4 & Kết thúc** | Chương 4 | Chiếu nhanh 4 biểu đồ thực nghiệm (`benchmarks/charts/fig4_1..4.png`) nêu các con số ấn tượng (ESP-NOW loss ~0%, độ trễ điều khiển ~35–200 ms, AI suy luận < 50 ms, Gemini Q&A < 1s). Cảm ơn giảng viên! |

---

## Mẹo quay đẹp & ăn điểm tối đa
- Dùng **OBS Studio** ghi màn hình 1080p kết hợp 1 góc webcam/điện thoại chiếu trực tiếp vào **Yolo UNO + Màn TFT + Relay Quạt/Bơm** để giảng viên thấy rõ **thao tác trên Web/CoreIOT/Giọng nói làm phần cứng chạy thật** cùng một khung hình!
- Xuất video `.mp4` (H.264), upload **YouTube Unlisted** (Không công khai) và gắn link + bảng timestamp chính xác vào Báo cáo PDF.
