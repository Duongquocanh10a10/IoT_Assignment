# Danh sách Thiết bị & Linh kiện — Bill of Materials (BOM)

**Đề tài:** Hệ thống Giám sát, Điều khiển & Chẩn đoán Cây trồng trong Nhà kính Thông minh (*Smart Greenhouse IoT*)  
**File bảng tính đi kèm:** [`docs/BOM.csv`](./BOM.csv) (mở trực tiếp bằng Excel / Google Sheets để theo dõi mua sắm).

---

## 1. Thiết bị ĐÃ CÓ SẴN (Không tốn chi phí)

| STT | Thiết bị / Linh kiện | Giao tiếp | SL | Trạng thái | Vai trò trong hệ thống |
| :-: | :--- | :--- | :-: | :---: | :--- |
| 1 | **YoloUNO (ESP32-S3)** *(mượn phòng Lab)* | Wi-Fi, ESP-NOW, UART, I2C, ADC | 1 | Đã có | **Node 1 (Field Node):** Đọc SHT20 RS485 (`T02`), BH1750, ẩm đất; điều khiển Relay bơm/quạt; truyền ESP-NOW (`T06`); chạy Webserver local (`T07`). |
| 2 | **ESP32-S3 N16R8 CAM** *(Flash 16MB, PSRAM 8MB, 2× USB-C, Camera OV3660/OV5660)* | Wi-Fi, ESP-NOW, USB-UART | 1 | Đã có | **Node 2 (Vision & Bridge Node):** Thu/phát ESP-NOW (`T06`) nối tiếp USB-UART với Gateway PC; cung cấp ảnh `/capture` cho AI Vision (`T09`). |
| 3 | **Cảm biến công nghiệp Nhiệt độ – Độ ẩm SHT20** *(DC 5V–30V, truyền ~1000m)* | Modbus RTU / RS485 | 1 | Đã có | Đo nhiệt độ & độ ẩm không khí chính xác cao cho nhà kính (`T02`). Hỗ trợ cấp nguồn trực tiếp **5V DC** chung với hệ thống! |
| 4 | **Laptop / PC cá nhân** | USB-UART, Wi-Fi | 1 | Đã có | **IoT Gateway PC:** Tổng hợp dữ liệu (`T08`), AI Vision YOLOv8n (`T09`), Local Web UI (`T10`), Đồng bộ CoreIOT Gateway (`T15`), Trợ lý ảo LLM (`N01`) & Event Logger (`N06`). |

---

## 2. Linh kiện CẦN MUA THÊM (Bắt buộc)

| STT | Thiết bị / Linh kiện | Giao tiếp / Thông số | SL | Đơn giá dự kiến (VNĐ) | Thành tiền (VNĐ) | Lưu ý chọn mua & Kỹ thuật |
| :-: | :--- | :--- | :-: | --: | --: | :--- |
| 1 | **Mạch chuyển UART TTL ↔ RS485 tự động chuyển hướng** *(XY-017 / XY-485)* | UART 3.3V–5V ↔ RS485 (A+, B-) | 1 | 30.000 | 30.000 | **Ưu tiên loại Auto-direction** (chỉ 2 dây TX/RX, tương thích trực tiếp logic 3.3V của ESP32-S3, không cần chân DE/RE). |
| 2 | **Cảm biến độ ẩm đất điện dung v1.2** *(Capacitive Soil Moisture v1.2)* | Analog 3.3V–5V | 1 | 30.000 | 30.000 | Chọn bản **điện dung màu đen v1.2**, KHÔNG mua loại 2 càng kim loại màu xanh dễ ăn mòn & nhiễu. |
| 3 | **Cảm biến cường độ ánh sáng BH1750** *(GY-302)* | I2C (3.3V–5V) | 1 | 30.000 | 30.000 | Đo Lux chính xác cho tính năng giám sát ánh sáng / đèn quang hợp. |
| 4 | **Module Relay 2 kênh 5V** *(có opto cách ly, jumper chọn kích H/L)* | Digital GPIO + 5V | 1 | 35.000 | 35.000 | Kênh 1: Bơm tưới nước; Kênh 2: Quạt làm mát. |
| 5 | **Máy bơm chìm mini 5V + 1m ống silicon** | DC 5V (qua Relay CH1) | 1 | 40.000 | 40.000 | Dùng cho kịch bản tưới nước thực tế khi quay video demo. |
| 6 | **Quạt tản nhiệt mini 5V (40×40mm hoặc 50×50mm)** | DC 5V (qua Relay CH2) | 1 | 25.000 | 25.000 | Dùng cho kịch bản tự động làm mát khi nhiệt độ SHT20 > 35°C. |
| 7 | **Còi Buzzer chủ động 5V** *(Active Buzzer module)* | Digital GPIO | 1 | 10.000 | 10.000 | Cảnh báo âm thanh tại chỗ khi nhiệt độ quá cao / phát hiện bệnh lá. |
| 8 | **Adapter nguồn 5V 2A–3A + Jack DC cái ra Domino** | DC 5V (nguồn chung cho SHT20 + Relay + Bơm + Quạt) | 1 | 45.000 | 45.000 | **Tối ưu:** Vì SHT20 hỗ trợ **DC 5V–30V**, chỉ cần **1 Adapter 5V 2A–3A duy nhất** cấp chung cho SHT20, Relay, Bơm và Quạt (tách khỏi USB YoloUNO để chống sụt áp)! |
| 9 | **Breadboard 830 lỗ + Dây Jumper (Đ-Đ, Đ-C, C-C) + Dây điện nối** | Phụ kiện đấu nối | 1 bộ | 45.000 | 45.000 | Dùng để lắp mạch gọn, dễ tháo lắp khi mang lên lớp demo. |
| 10 | **Cáp USB Type-C truyền dữ liệu tốt (1m)** *(nếu chưa đủ 2 sợi)* | USB Data | 2 | 25.000 | 50.000 | Cần 2 sợi tốt cho YoloUNO và ESP32-S3 N16R8 CAM (cáp chỉ sạc sẽ không nhận cổng COM). |

**Tổng chi phí dự kiến (Bắt buộc):** **~340.000 VNĐ** *(~113.000 VNĐ / thành viên — tiết kiệm được cục nguồn 12V nhờ SHT20 chạy được từ DC 5V!)*.

---

## 3. Linh kiện TÙY CHỌN (Không bắt buộc — tăng tính thẩm mỹ / mở rộng)

| STT | Thiết bị / Linh kiện | Giao tiếp | SL | Giá dự kiến (VNĐ) | Công dụng |
| :-: | :--- | :--- | :-: | --: | :--- |
| 1 | **Màn hình OLED 0.96" SSD1306** | I2C (chung bus BH1750) | 1 | 50.000 | Hiển thị IP của Local Webserver (`T07`) và nhiệt/ẩm ngay trên mô hình khi demo. |
| 2 | **Chậu cây thật nhỏ (cây ớt/trầu bà/cải) + Hộp/khung mica hoặc bìa mô hình nhà kính** | Vật tư demo | 1 | 60.000 | Làm mô hình trực quan cho cảm biến đất, ống tưới và AI Camera nhận diện lá. |
| 3 | **Adapter nguồn 12V 1A** *(chỉ mua nếu kéo dây SHT20 dài > 5m)* | Nguồn phụ | 1 | 45.000 | Không cần trong phòng lab vì SHT20 đã hỗ trợ DC 5V–30V. |

---

## 4. Lưu ý An toàn Phần cứng Trước Khi Cấp Nguồn

1. **Nối chung Mass (GND):** Khi dùng nguồn Adapter 5V 2A–3A riêng cấp cho SHT20 RS485, Relay, Bơm và Quạt, bắt buộc nối chung chân `GND` với YoloUNO (để tín hiệu RS485 & Relay có chung mức tham chiếu).
2. **Bảo vệ chân GPIO 3.3V của ESP32-S3:** Không bao giờ đưa trực tiếp tín hiệu 5V vào chân GPIO/RX/ADC của YoloUNO. Luôn cấp VCC cho mạch chuyển đổi TTL–RS485 và cảm biến độ ẩm đất ở mức **3.3V** (lấy từ chân `3V3` của YoloUNO).
3. **2 cổng USB Type-C trên ESP32-S3 N16R8 CAM:** Board có 2 cổng (`UART/COM` qua chip cầu USB-Serial và `USB/OTG` nối trực tiếp ESP32-S3). Khuyên cắm cổng **`UART/COM`** khi nối vào Laptop Gateway để truyền Serial ổn định và không bị mất cổng COM khi reset.
4. **Chống cháy bơm chìm 5V:** Không chạy khô máy bơm chìm quá 10 giây; luôn cài đặt `duration_sec` tự tắt an toàn trong firmware YoloUNO (tối đa 15 giây/lần tưới khi demo).
