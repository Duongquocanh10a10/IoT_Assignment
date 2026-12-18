"""Configuration loader for the Smart Greenhouse Local IoT Gateway."""

from __future__ import annotations

import os
from dataclasses import dataclass
from pathlib import Path
from typing import Any

import yaml
from dotenv import load_dotenv

GATEWAY_ROOT = Path(__file__).resolve().parent.parent


@dataclass(slots=True)
class GatewaySettings:
    # CoreIOT MQTT Gateway (T15)
    coreiot_host: str = "app.coreiot.io"
    coreiot_mqtt_port: int = 1883
    coreiot_gateway_token: str = ""
    gateway_name: str = "Greenhouse_PC_Gateway"

    # Managed child devices on CoreIOT (auto-provisioned via v1/gateway/connect)
    field_device_name: str = "Greenhouse_Node1"
    field_device_type: str = "GreenhouseFieldNode"
    field_node_id: int = 1
    vision_device_name: str = "Greenhouse_CamNode"
    vision_device_type: str = "GreenhouseVisionNode"

    # Serial Bridge to Node 2 (ESP32-S3 N16R8 CAM)
    serial_port: str = "COM8"
    serial_baudrate: int = 115200
    camera_capture_url: str = "http://192.168.4.1/capture"

    # Local Webserver (T10)
    web_host: str = "0.0.0.0"
    web_port: int = 8000

    # Local SQLite & Event Recording (N06)
    sqlite_db_path: Path = GATEWAY_ROOT / "data" / "greenhouse.db"
    event_snapshot_dir: Path = GATEWAY_ROOT / "data" / "events"
    event_cooldown_sec: int = 15

    # Environmental alert thresholds
    temp_high_c: float = 35.0
    hum_low_pct: float = 40.0
    soil_low_pct: int = 40
    lux_low: float = 200.0

    # AI / LLM placeholders (Stages 4 & 5)
    yolo_model_path: str = "../ai/models/best.pt"
    yolo_conf_threshold: float = 0.55
    gemini_api_key: str = ""
    gemini_model: str = "gemini-3.1-flash-lite"
    telegram_bot_token: str = ""
    telegram_chat_id: str = ""

    @property
    def coreiot_configured(self) -> bool:
        tok = self.coreiot_gateway_token.strip()
        return bool(tok) and "PASTE_YOUR" not in tok and "YOUR_" not in tok


def _load_yaml() -> dict[str, Any]:
    for filename in ("config.yaml", "config.example.yaml"):
        path = GATEWAY_ROOT / filename
        if path.exists():
            with path.open("r", encoding="utf-8") as fh:
                return yaml.safe_load(fh) or {}
    return {}


def load_settings() -> GatewaySettings:
    load_dotenv(GATEWAY_ROOT / ".env", override=False)
    cfg = _load_yaml()

    gw = cfg.get("gateway", {})
    devs = cfg.get("devices", {})
    field = devs.get("field_node", {})
    vision = devs.get("vision_node", {})
    th = cfg.get("thresholds", {})
    ev = cfg.get("event_recording", {})

    db_rel = gw.get("sqlite_db_path", "data/greenhouse.db")
    snap_rel = gw.get("event_snapshot_dir", "data/events")

    db_path = (GATEWAY_ROOT / db_rel).resolve()
    snap_dir = (GATEWAY_ROOT / snap_rel).resolve()
    db_path.parent.mkdir(parents=True, exist_ok=True)
    snap_dir.mkdir(parents=True, exist_ok=True)

    return GatewaySettings(
        coreiot_host=os.getenv("COREIOT_HOST", "app.coreiot.io").strip(),
        coreiot_mqtt_port=int(os.getenv("COREIOT_MQTT_PORT", "1883")),
        coreiot_gateway_token=os.getenv("COREIOT_GATEWAY_TOKEN", "").strip(),
        gateway_name=gw.get("name", "Greenhouse_PC_Gateway"),
        field_device_name=field.get("coreiot_device_name", "Greenhouse_Node1"),
        field_device_type=field.get("device_type", "GreenhouseFieldNode"),
        field_node_id=int(field.get("node_id", 1)),
        vision_device_name=vision.get("coreiot_device_name", "Greenhouse_CamNode"),
        vision_device_type=vision.get("device_type", "GreenhouseVisionNode"),
        serial_port=os.getenv("SERIAL_PORT", "COM8").strip(),
        serial_baudrate=int(os.getenv("SERIAL_BAUDRATE", "115200")),
        camera_capture_url=os.getenv("CAMERA_CAPTURE_URL", "http://192.168.4.1/capture").strip(),
        web_host=os.getenv("GATEWAY_WEB_HOST", "0.0.0.0").strip(),
        web_port=int(os.getenv("GATEWAY_WEB_PORT", "8000")),
        sqlite_db_path=db_path,
        event_snapshot_dir=snap_dir,
        event_cooldown_sec=int(ev.get("cooldown_sec", 15)),
        temp_high_c=float(th.get("temp_high_c", 35.0)),
        hum_low_pct=float(th.get("hum_low_pct", 40.0)),
        soil_low_pct=int(th.get("soil_low_pct", 40)),
        lux_low=float(th.get("lux_low", 200.0)),
        yolo_model_path=os.getenv("YOLO_MODEL_PATH", "../ai/models/best.pt").strip(),
        yolo_conf_threshold=float(os.getenv("YOLO_CONF_THRESHOLD", "0.55")),
        gemini_api_key=os.getenv("GEMINI_API_KEY", "").strip(),
        gemini_model=os.getenv("GEMINI_MODEL", "gemini-3.1-flash-lite").strip(),
        telegram_bot_token=os.getenv("TELEGRAM_BOT_TOKEN", "").strip(),
        telegram_chat_id=os.getenv("TELEGRAM_CHAT_ID", "").strip(),
    )
