# AI Vision Module (`T09`)

Thư mục này chứa mã nguồn huấn luyện, đánh giá và hướng dẫn tải mô hình AI nhận diện tình trạng cây trồng cho **Smart Greenhouse**.

## Cấu trúc dự kiến
- `notebooks/`: Google Colab / Jupyter notebook fine-tune `YOLOv8n` (`train_greenhouse_yolo.ipynb`).
- `models/`: Lưu trọng số đã export (`best.pt` / `best.onnx` — file `.pt` lớn không commit trực tiếp hoặc chia sẻ link Drive nếu > 50MB).
- `eval/`: Biểu đồ kết quả huấn luyện cho **Mục 3.5 & Chương 4** (`confusion_matrix.png`, `PR_curve.png`, `results.png`, bảng thời gian suy luận).

## Các lớp nhận diện đề xuất (4 lớp)
1. `healthy_leaf`: Lá cây khỏe mạnh bình thường
2. `diseased_leaf`: Lá có đốm bệnh / nấm / cháy lá
3. `yellowing_leaf`: Lá úa vàng / thiếu nước / thiếu dinh dưỡng
4. `pest_or_intruder`: Sâu hại lớn hoặc xâm nhập bất thường (tùy chọn)

> **Lưu ý:** Thu thập thêm tối thiểu **50–100 ảnh chụp trực tiếp từ ESP32-S3 Camera** trong điều kiện ánh sáng phòng học/lab để fine-tune chung với tập dữ liệu mở (PlantDoc / Roboflow) nhằm đạt độ chính xác > 90% khi demo thực tế.
