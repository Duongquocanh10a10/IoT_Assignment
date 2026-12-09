# Chapter 4 Benchmarks & Evaluation (`Chương 4`)

Thư mục lưu kịch bản đo đạc, script vẽ biểu đồ và báo cáo số liệu thực nghiệm (Mean, Min, Max) cho **Bảng 4.1 & Hình 4.1**:

1. **Độ trễ đầu-cuối (Sensor → CoreIOT Dashboard)** (ms) — lặp tối thiểu 50–100 mẫu.
2. **Độ trễ điều khiển 2 chiều (CoreIOT / LLM → Relay Bơm/Quạt bật thực tế)** (ms) — đo bằng `cmd_id` và `AckPacket`.
3. **Tỉ lệ mất gói ESP-NOW (%)** — tính từ `seq_id` bị thiếu ở các cự ly 2m, 5m, 10m và có vật cản.
4. **Hiệu năng mô hình AI trên Gateway (`T09`)** — Precision, Recall, mAP@50 và thời gian suy luận (ms/frame).
5. **Độ trễ phản hồi Trợ lý ảo LLM (`N01`)** & **thời gian gửi Notification (`T13`)**.
