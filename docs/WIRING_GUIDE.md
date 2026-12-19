# Sơ đồ Chân & Hướng dẫn Nối dây Toàn bộ Hệ thống — Smart Greenhouse IoT

Tài liệu tổng hợp **100% sơ đồ chân đã kiểm chứng thực tế trên firmware** (đồng bộ với `firmware/node_greenhouse/include/config.h` và `firmware/node_vision_bridge/`).

---

## 1. Bảng Tổng hợp Chân trên Node 1 — OhStem Yolo UNO (ESP32-S3)

> **Lưu ý:** Tất cả các chân dưới đây đã được bố trí tách biệt, **không trùng chân**, không chạm chân strapping hay USB.

| Cổng / Header trên Yolo UNO | GPIO ESP32-S3 | Thiết bị / Ngoại vi | Kiểu kết nối | Ghi chú quan trọng |
| :--- | :---: | :--- | :--- | :--- |
| **`A0`** (Grove `A0–A1`) | `GPIO1` | **Cảm biến Độ ẩm đất** (OhStem) | Cáp Grove 4 chân | ADC1_CH0 (`DRY=0`, `WET=3200`) |
| **`A1`** (Grove `A1–A2`) | `GPIO2` | **Cảm biến Ánh sáng GL5528** (OhStem) | Cáp Grove 4 chân | ADC1_CH1 (`0–4095` → `0–100%`) |
| **`A2` & `A3`** (Grove `A2–A3`) | `GPIO3`, `GPIO4` | **Relay Quạt làm mát (Fan)** | Cáp Grove 4 chân | `RELAY_ACTIVE_LOW = 1`, nguồn tải riêng |
| **`D2`** | `GPIO5` | **Còi Buzzer chủ động 5V** | Dây đơn (2 dây) | Chân `+` → `D2`, chân `-` → `GND` |
| **`D3`** (Grove `D3–D4`) | `GPIO6` | **Relay Máy bơm (Pump)** | Cáp Grove 4 chân | `RELAY_ACTIVE_LOW = 1`, tự ngắt tối đa 15s |
| **`D5`** | `GPIO8` | **TFT 1.8" ST7735** → `SCK / SCL` | SoftSPI | Nguồn TFT dùng **`3.3V`** |
| **`D6`** | `GPIO9` | **TFT 1.8" ST7735** → `SDA / MOSI` | SoftSPI | |
| **`D7`** | `GPIO10` | **TFT 1.8" ST7735** → `RES / RST` | SoftSPI | |
| **`D8`** | `GPIO17` | **Module TTL-RS485** → `TXD` | UART1 (9600, 8N1) | Nối thẳng `D8 → TXD` (mạch XY-017/XY-485) |
| **`D9`** | `GPIO18` | **Module TTL-RS485** → `RXD` | UART1 (9600, 8N1) | Nối thẳng `D9 → RXD` |
| **`D10`** | `GPIO21` | **TFT 1.8" ST7735** → `DC / A0 / RS` | SoftSPI | |
| **`D11`** | `GPIO38` | **TFT 1.8" ST7735** → `CS` | SoftSPI | |
| **`D12`** | `GPIO47` | **TFT 1.8" ST7735** → `BLK / LED` | SoftSPI | Điều khiển đèn nền (hoặc nối thẳng `3.3V`) |
| **`D13`** | `GPIO48` | **Relay 3 chân Đèn LED Vin** → `IN / SIG` | Digital Out | `LED_RELAY_ACTIVE_LOW = 1` (đổi `0` nếu kích mức cao) |
| `A4 (SDA)`, `A5 (SCL)` | `GPIO11`, `GPIO12` | *(Trống — dự phòng I2C)* | — | Không cắm |
| `D0`, `D1` | `GPIO44`, `GPIO43` | *(UART0 USB — không dùng)* | — | Để trống |

---

## 2. Hướng dẫn Nối dây Chi tiết từng Cụm Thiết bị

### 2.1. Cảm biến công nghiệp SHT20 Modbus RS485 (`T02`) ↔ Module TTL-RS485 ↔ Yolo UNO
- **Phía Yolo UNO ↔ Module TTL-RS485 (4 chân lẻ `VCC, GND, RXD, TXD`):**
  - `3.3V` hoặc `5V` (Yolo UNO) → **`VCC`** (Module RS485) *(ưu tiên `3.3V` để mức logic UART an toàn cho ESP32-S3)*
  - `GND` (Yolo UNO) → **`GND`** (Module RS485)
  - **`D8` (`GPIO17`)** → **`TXD`** (Module RS485) *(lưu ý mạch tự động đảo chiều XY-017/XY-485 nối thẳng TX-TX, RX-RX)*
  - **`D9` (`GPIO18`)** → **`RXD`** (Module RS485)
- **Phía Module TTL-RS485 (`A+`, `B-`) ↔ Dây SHT20 Modbus RS485:**
  - Domino **`A+`** ↔ dây **Vàng** (`RS485-A` / `A+`) của SHT20
  - Domino **`B-`** ↔ dây **Trắng** (hoặc **Xanh lá**, tùy lô — xem nhãn `B-`) của SHT20
- **Nguồn nuôi 12V cho SHT20:**
  - **Nguồn 12V `+` (Đỏ)** ↔ dây **Đỏ / Nâu** (`V+`, DC 5V–30V) của SHT20
  - **Nguồn 12V `-` (Đen)** ↔ dây **Đen / Xanh dương** (`GND`) của SHT20 **và nối chung vào `GND` của mạch RS485 / Yolo UNO**.

### 2.2. Hai cảm biến Analog OhStem (Độ ẩm đất & Ánh sáng GL5528)
- **Cảm biến Độ ẩm đất (OhStem Soil Moisture):** cắm trực tiếp cáp Grove vào cổng **`A0–A1`** trên Yolo UNO.
- **Cảm biến Ánh sáng (OhStem GL5528):** cắm trực tiếp cáp Grove vào cổng **`A1–A2`** trên Yolo UNO.

### 2.3. Hai Relay Grove (Máy bơm & Quạt làm mát)
- **Relay Máy bơm (Pump):** cắm cáp Grove vào cổng **`D3–D4`** (`GPIO6`).
  - Domino tiếp điểm: **`+5V/12V` nguồn ngoài → `COM`** | **`NO` → dây `+` Máy bơm** | **dây `-` Máy bơm → `GND` nguồn ngoài**.
- **Relay Quạt làm mát (Fan):** cắm cáp Grove vào cổng **`A2–A3`** (`GPIO3` & `GPIO4` đồng bộ).
  - Domino tiếp điểm: **`+5V/12V` nguồn ngoài → `COM`** | **`NO` → dây `+` Quạt** | **dây `-` Quạt → `GND` nguồn ngoài**.

### 2.4. Relay 3 chân + Đèn LED Vin (`D13`)
- **Phía 3 chân điều khiển (cắm từ Yolo UNO / nguồn 5V):**
  - **`IN` / `SIG` / `S`** → **`D13` (`GPIO48`)** trên Yolo UNO
  - **`VCC` / `+`** → **`5V`** (khuyến nghị lấy từ nguồn 5V ngoài chung với các relay để không sụt áp màn TFT)
  - **`GND` / `-`** → **`GND`** chung với Yolo UNO
- **Phía Domino 3 chân đóng cắt tải (`COM`, `NO`, `NC`):**
  - **`Vin+` (nguồn nuôi đèn 5V hoặc 12V)** → **`COM`**
  - **`NO` (Normally Open)** → chân **Dương (`+`) Đèn LED** *(nếu dùng LED rời 5mm chưa có trở, nối nối tiếp thêm điện trở 220 Ω–330 Ω với nguồn 5V)*
  - Chân **Âm (`-`) Đèn LED** → **`GND` của nguồn `Vin`**.
- **Lưu ý mức kích:** Firmware đang đặt `LED_RELAY_ACTIVE_LOW = 1`. Nếu khi bấm Bật mà đèn tắt (module 3 chân loại kích mức CAO như KY-019), sửa `#define LED_RELAY_ACTIVE_LOW 0` trong `firmware/node_greenhouse/include/config.h` và nạp lại.

### 2.5. Còi Buzzer chủ động 5V (`D2`)
- Chân dài / dấu **`+`** của Buzzer → **`D2` (`GPIO5`)**
- Chân ngắn / dấu **`-`** của Buzzer → **`GND`**

### 2.6. Màn hình TFT SPI 1.8" 128×160 (IC ST7735, PCB Đỏ 8 chân)
> **Bắt buộc:** Hàn chắc dải header 8 chân lên mạch TFT trước khi cắm breadboard/dây jumper để tránh màn trắng do lỏng tiếp xúc.

| Thứ tự chân trên TFT 1.8" | Nối tới Yolo UNO | GPIO |
| :--- | :--- | :---: |
| **`GND`** | `GND` | — |
| **`VCC`** | **`3.3V`** *(ổn định nhất, không dùng 5V)* | — |
| **`SCL` / `SCK`** | **`D5`** | `GPIO8` |
| **`SDA` / `MOSI`** | **`D6`** | `GPIO9` |
| **`RES` / `RST`** | **`D7`** | `GPIO10` |
| **`DC` / `A0` / `RS`** | **`D10`** | `GPIO21` |
| **`CS`** | **`D11`** | `GPIO38` |
| **`BLK` / `LED`** | **`D12`** *(hoặc nối thẳng `3.3V`)* | `GPIO47` |

---

## 3. Kết nối Node 2 — ESP32-S3 N16R8 CAM (OV5640) & PC Gateway

- **Camera OV5640:** Gắn cáp bẹ (FPC) vào khe camera tích hợp trên bo ESP32-S3 N16R8 CAM (mặt tiếp điểm đồng úp đúng chiều vào chân socket, ấn chốt khóa đen xuống chắc chắn).
- **Kết nối PC Gateway (`T08` + `T06`):** Dùng **1 dây cáp USB-C truyền dữ liệu** cắm từ cổng **UART / USB-Serial (CH343 — `COM8`)** trên Node 2 vào cổng USB của Laptop chạy PC Gateway.
- **Không cần nối dây giữa Node 1 và Node 2:** Hai mạch giao tiếp hoàn toàn không dây qua **ESP-NOW 2 chiều (`T06`)** trên cùng kênh Wi-Fi 2.4 GHz (Mobile Hotspot `QuocAnh PC`).

---

## 4. Nguyên tắc Cấp nguồn An toàn (Tránh reset mạch / nhiễu TFT)

```text
[Laptop USB] ──► Node 2 (ESP32-S3 CAM, COM8)  [Wi-Fi + ESP-NOW]
[Laptop USB / 5V] ──► Node 1 (Yolo UNO, COM20) ──► TFT 1.8" (3.3V), GL5528, Soil, RS485 (3.3V), Buzzer
[Nguồn 12V ngoài] ──► SHT20 Modbus RS485 (+12V / GND)
[Nguồn 5V–12V ngoài] ──► Tải Quạt + Tải Bơm + Tải Đèn LED Vin (qua tiếp điểm COM–NO của 3 Relay)
                                │
                  ⚠️ BẮT BUỘC NỐI CHUNG GND (Common Ground)
                  giữa Yolo UNO, Module RS485, 3 Relay và nguồn 12V/5V!
```
