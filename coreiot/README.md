# CoreIOT Configurations (`T11`, `T12`, `T13`, `T15`)

Lưu các file JSON export từ nền tảng **CoreIOT** để phục vụ chấm điểm và tái lập hệ thống ở **Chương 6**:

- `dashboard_greenhouse.json` — Export Dashboard chính (`T11`)
- `rulechain_greenhouse.json` — Export RuleChain tự động hóa tưới tiêu, quạt làm mát và lọc cảnh báo (`T12`, `T13`)
- `device_profile_field_node.json` — Device Profile & Alarm Rules cho `Greenhouse_Node1` (`T11`, `T13`)
- `device_profile_vision_node.json` — Device Profile cho `Greenhouse_CamNode` (`T11`, `T13`)

> **Bảo mật:** Kiểm tra kỹ các file JSON sau khi export để đảm bảo không chứa Access Token thật hoặc Telegram Bot Token thật trước khi commit.
