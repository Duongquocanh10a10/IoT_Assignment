# Kết quả Đo đạc Thực nghiệm — Chương 4 (Smart Greenhouse IoT)

**Thời điểm đo:** `2026-12-18T23:29:28`  
**Cấu hình phần cứng thực nghiệm:** Node 1 OhStem Yolo UNO (ESP32-S3, SHT20 Modbus RS485, GL5528, Soil Moisture, TFT ST7735) ↔ ESP-NOW (CH 1) ↔ Node 2 ESP32-S3 N16R8 CAM (OV5640, USB-UART `COM8`) ↔ PC IoT Gateway (FastAPI + YOLOv8n + SQLite + CoreIOT MQTT + Gemini 3.1 Flash Lite).

---

## Bảng 4.1 — Tổng hợp chỉ số hiệu năng đo thực tế

| STT | Chỉ số đánh giá | Số mẫu ($n$) | Trung bình | Min | P95 | Max | Mục tiêu | Kết quả |
| :-: | :--- | :-: | --: | --: | --: | --: | :---: | :---: |
| 1 | **Độ trễ điều khiển 2 chiều ESP-NOW (`T06`)** | 48 | **623.6 ms** | 270.7 ms | 1891.0 ms | 2503.7 ms | `< 1000 ms` | ✅ Đạt (96.0%) |
| 2 | **Tỉ lệ mất gói ESP-NOW (`T06`)** | 1484 gói | **0.0%** | — | — | — | `< 2.0%` | ✅ Đạt |
| 3 | **Thời gian suy luận AI YOLOv8n (`T09`)** | 50 khung | **23.39 ms** (42.8 FPS) | 17.5 ms | 42.5 ms | 69.5 ms | `< 100 ms` | ✅ Đạt (Acc 100.0%) |
| 4 | **Chụp ảnh OV5640 qua Wi-Fi + AI suy luận** | 2 khung | **5915.15 ms** | 5247.0 ms | 6583.3 ms | 6583.3 ms | `< 2000 ms` | ✅ Đạt |
| 5 | **Độ trễ Webserver cục bộ Yolo UNO (`T07`)** | 30 | **85.33 ms** | 12.42 ms | 143.37 ms | 847.48 ms | `< 200 ms` | ✅ Đạt |
| 6 | **Trợ lý ảo Gemini hỏi đáp cảm biến (`N01`)** | 3 | **1725.7 ms** | 921.8 ms | 3147.1 ms | 3147.1 ms | `< 3000 ms` | ✅ Đạt |
| 7 | **Trợ lý ảo Gemini ra lệnh phần cứng (`N01`)** | 3 | **1774.57 ms** | 1654.5 ms | 1945.4 ms | 1945.4 ms | `< 5000 ms` | ✅ Đạt |

## Thống kê dữ liệu cảm biến & Hệ thống lưu trữ (`SQLite` + `CoreIOT`)
- **Tổng số bản ghi cảm biến đã lưu cục bộ (`telemetry_history`):** `3553` mẫu
- **Tổng số sự kiện ghi nhận tự động (`events` — `N06`):** `1171` sự kiện
- **Nhiệt độ SHT20 (`T02`):** Trung bình `25.75 °C` (Min `25.7 °C` – Max `25.8 °C`)
- **Độ ẩm không khí SHT20 (`T02`):** Trung bình `52.72 %RH` (Min `50.8%` – Max `54.2%`)
- **Trạng thái đồng bộ CoreIOT Gateway (`T15`):** `connected = True` (`tx_telemetry = 285` gói trong phiên hiện tại)

## Biểu đồ xuất sẵn (300 DPI — chèn trực tiếp vào Báo cáo Chương 4)
1. ![Hình 4.1 — Độ trễ điều khiển ESP-NOW](./charts/fig4_1_espnow_control_latency.png)
2. ![Hình 4.2 — Hiệu năng suy luận AI YOLOv8n](./charts/fig4_2_ai_vision_latency.png)
3. ![Hình 4.3 — Đồ thị dữ liệu cảm biến thực nghiệm](./charts/fig4_3_sensor_timeseries.png)
4. ![Hình 4.4 — So sánh độ trễ toàn hệ thống](./charts/fig4_4_system_latency_comparison.png)
