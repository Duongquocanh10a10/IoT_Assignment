"""Smart Greenhouse Local IoT Gateway (Stages 3–4: T08, T09, T10, T15, N06).

Run with:
    cd gateway
    .\\.venv\\Scripts\\python.exe -m app.main
"""

from __future__ import annotations

import asyncio
import logging
import threading
import time
from contextlib import asynccontextmanager
from pathlib import Path
from typing import Any

import httpx
import uvicorn
from fastapi import FastAPI, File, HTTPException, UploadFile, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
from fastapi.responses import FileResponse, JSONResponse, Response
from pydantic import BaseModel, Field

from app.config import GATEWAY_ROOT, GatewaySettings, load_settings
from app.coreiot.client import CoreIOTGatewayClient
from app.coreiot.notifier import TelegramNotifier
from app.llm.assistant import GreenhouseAssistant
from app.serial_bridge.bridge import SerialBridge
from app.storage.database import GreenhouseDatabase
from app.vision.engine import VisionEngine

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s | %(levelname)-7s | %(name)s | %(message)s",
)
logger = logging.getLogger("gateway.main")


class ControlRequest(BaseModel):
    actuator: str = Field(..., description="pump | fan | led | buzzer | mode")
    value: int = Field(..., description="0/1 for pump/fan/buzzer/mode, 0..4 for led")
    duration_sec: int = Field(0, ge=0, le=60)
    target_node: int = Field(1, ge=1, le=255)


class VisionConfigRequest(BaseModel):
    source: str | None = Field(None, description="esp32_cam | webcam | paused")
    capture_url: str | None = None
    capture_interval_sec: float | None = Field(None, ge=0.5, le=30.0)


class ChatRequest(BaseModel):
    message: str = Field(..., min_length=1, max_length=2000)


class GatewayRuntime:
    """Coordinates SerialBridge (Node 2), CoreIOT MQTT Gateway (T15), Vision (T09), SQLite (N06) & WS."""

    def __init__(self, settings: GatewaySettings) -> None:
        self.settings = settings
        self.db = GreenhouseDatabase(settings.sqlite_db_path, settings.event_cooldown_sec)
        self.latest_telemetry: dict[str, Any] = {}
        self._loop: asyncio.AbstractEventLoop | None = None
        self._ws_clients: set[WebSocket] = set()

        self.serial_bridge = SerialBridge(
            port=settings.serial_port,
            baudrate=settings.serial_baudrate,
            on_telemetry=self._on_serial_telemetry,
            on_ack=self._on_serial_ack,
        )
        self.coreiot = CoreIOTGatewayClient(
            settings=settings,
            on_rpc=self._handle_coreiot_rpc,
            on_shared_attributes=self._handle_coreiot_attributes,
        )
        self.vision = VisionEngine(
            settings=settings,
            on_result=self._on_vision_result,
        )
        self.telegram = TelegramNotifier(
            bot_token=settings.telegram_bot_token,
            chat_id=settings.telegram_chat_id,
            on_paired=self._format_telegram_welcome,
        )
        self.assistant = GreenhouseAssistant(
            settings=settings,
            tool_handlers={
                "get_current_greenhouse_status": self._tool_get_status,
                "get_recent_events": self._tool_get_events,
                "control_actuator": self._tool_control_actuator,
                "get_telemetry_summary": self._tool_get_summary,
                "capture_and_diagnose_plant": self._tool_capture_and_diagnose,
            },
        )

    def _format_telegram_welcome(self, _chat_id: str) -> str:
        t = self.latest_telemetry or {}
        temp = f"{t['temp']}°C" if (t.get("temp") is not None and float(t["temp"]) > -90) else "--"
        hum = f"{t['hum']}%" if (t.get("hum") is not None and float(t["hum"]) >= 0) else "--"
        return (
            "🌱 <b>Smart Greenhouse IoT Gateway đã kết nối Telegram!</b>\n"
            f"• Nhiệt độ: <b>{temp}</b> | Độ ẩm KK: <b>{hum}</b>\n"
            f"• Độ ẩm đất: <b>{t.get('soil', '--')}%</b> | Ánh sáng: <b>{t.get('lux', '--')} lx</b>\n"
            f"• Chế độ: <b>{t.get('mode', 'AUTO')}</b>\n"
            "Hệ thống sẽ tự động gửi cảnh báo nhiệt độ cao, đất khô và ảnh bằng chứng bệnh lá AI về đây."
        )

    def _notify_telegram_async(
        self,
        text: str,
        jpeg_bytes: bytes | None = None,
        key: str | None = None,
        cooldown_sec: int = 60,
    ) -> None:
        self.telegram.send_async(text, jpeg_bytes=jpeg_bytes, key=key, cooldown_sec=cooldown_sec)

    # ----- Gemini LLM Function Calling Tools (N01) -----
    def _tool_get_status(self) -> dict[str, Any]:
        return {
            "telemetry": self.latest_telemetry,
            "vision": {
                k: self.vision.get_status().get(k)
                for k in (
                    "status",
                    "ai_label",
                    "ai_confidence",
                    "disease_detected",
                    "inference_ms",
                    "green_ratio",
                    "lesion_ratio",
                    "timestamp",
                )
            },
            "thresholds": {
                "temp_high_c": self.settings.temp_high_c,
                "soil_low_pct": self.settings.soil_low_pct,
            },
            "serial_connected": self.serial_bridge.connected,
            "coreiot_connected": self.coreiot.connected,
        }

    def _tool_get_events(self, limit: int = 10, severity: str = "all") -> dict[str, Any]:
        items = self.db.get_recent_events(limit=max(1, min(int(limit), 30)), severity=str(severity))
        return {
            "count": len(items),
            "events": [
                {
                    "id": e["id"],
                    "timestamp": e["timestamp"],
                    "source": e["source"],
                    "event_type": e["event_type"],
                    "severity": e["severity"],
                    "summary": e["summary"],
                    "has_image": bool(e.get("image_path")),
                }
                for e in items
            ],
        }

    def _tool_control_actuator(
        self,
        actuator: str,
        state: bool,
        duration_sec: int = 0,
        led_mode: int | None = None,
    ) -> dict[str, Any]:
        act = str(actuator).strip().lower()
        dur = max(0, min(60, int(duration_sec or 0)))
        if act == "pump":
            val = 1 if state else 0
            if val == 1:
                dur = max(1, min(15, dur if dur > 0 else 5))
        elif act == "led":
            if not state:
                val = 0
            else:
                val = int(led_mode) if (led_mode is not None and 1 <= int(led_mode) <= 4) else 4
        elif act == "buzzer":
            val = 1 if state else 0
            dur = dur if dur > 0 else 3
        elif act in {"fan", "mode"}:
            val = 1 if state else 0
        else:
            return {"ok": False, "error": f"Thiết bị không hợp lệ: {actuator}"}

        return self.execute_control(act, val, dur, target_node=1, source="LLM_ASSISTANT")

    def _tool_get_summary(self, minutes: int = 30) -> dict[str, Any]:
        return self.db.get_telemetry_summary(minutes=max(1, min(int(minutes), 1440)))

    def _tool_capture_and_diagnose(self) -> dict[str, Any]:
        res, _ = self.vision.capture_once()
        if res is None:
            return {
                "ok": False,
                "error": self.vision.latest_result.get("last_error") or "Không thể chụp ảnh từ camera",
            }
        return {"ok": True, "vision": {k: v for k, v in res.items() if k != "detections"}}

    def start(self, loop: asyncio.AbstractEventLoop) -> None:
        self._loop = loop
        self.serial_bridge.start()
        self.coreiot.start()
        self.vision.start()
        self.telegram.start()
        self.db.insert_event(
            source="GATEWAY",
            event_type="GATEWAY_STARTED",
            severity="INFO",
            summary=f"Gateway started on {self.settings.serial_port} -> CoreIOT {self.settings.coreiot_host} (AI Vision T09 enabled)",
            payload={"serial_port": self.settings.serial_port, "coreiot_host": self.settings.coreiot_host},
        )

    def stop(self) -> None:
        self.telegram.stop()
        self.vision.stop()
        self.coreiot.stop()
        self.serial_bridge.stop()

    def _broadcast_ws(self, message: dict[str, Any]) -> None:
        if not self._loop or not self._ws_clients:
            return
        asyncio.run_coroutine_threadsafe(self._broadcast_ws_coro(message), self._loop)

    async def _broadcast_ws_coro(self, message: dict[str, Any]) -> None:
        dead: list[WebSocket] = []
        for ws in list(self._ws_clients):
            try:
                await ws.send_json(message)
            except Exception:
                dead.append(ws)
        for ws in dead:
            self._ws_clients.discard(ws)

    def _on_serial_telemetry(self, data: dict[str, Any]) -> None:
        data["received_at"] = time.time()
        self.latest_telemetry = data

        # 1. Persist locally in SQLite
        self.db.insert_telemetry(data)

        # 2. Forward to CoreIOT Gateway MQTT (T15)
        self.coreiot.publish_field_telemetry(data)

        # 3. Check environmental anomaly rules for local Event Recording (N06)
        temp = data.get("temp")
        if temp is not None and float(temp) > -90.0 and float(temp) >= self.settings.temp_high_c:
            snap = self._maybe_save_latest_frame("temp_high")
            ev_id = self.db.insert_event(
                source="SENSOR",
                event_type="TEMP_HIGH",
                severity="WARNING",
                summary=f"Nhiệt độ nhà kính cao: {temp:.1f}°C (ngưỡng {self.settings.temp_high_c}°C)",
                payload={"temp": temp, "hum": data.get("hum"), "seq_id": data.get("seq_id")},
                image_path=snap,
                respect_cooldown=True,
            )
            if ev_id:
                self._broadcast_ws({"type": "event", "event_id": ev_id})
                self._notify_telegram_async(
                    f"⚠️ <b>[Cảnh báo Nhiệt độ cao]</b>\nNhiệt độ nhà kính: <b>{temp:.1f}°C</b> (ngưỡng {self.settings.temp_high_c}°C)\nĐộ ẩm không khí: {data.get('hum')}%",
                    key="TEMP_HIGH",
                    cooldown_sec=60,
                )

        soil = data.get("soil")
        if soil is not None and int(soil) < self.settings.soil_low_pct:
            ev_id = self.db.insert_event(
                source="SENSOR",
                event_type="SOIL_DRY",
                severity="WARNING",
                summary=f"Độ ẩm đất thấp: {soil}% (ngưỡng {self.settings.soil_low_pct}%)",
                payload={"soil": soil, "pump": data.get("pump"), "seq_id": data.get("seq_id")},
                respect_cooldown=True,
            )
            if ev_id:
                self._broadcast_ws({"type": "event", "event_id": ev_id})
                self._notify_telegram_async(
                    f"💧 <b>[Cảnh báo Đất khô]</b>\nĐộ ẩm đất: <b>{soil}%</b> (ngưỡng {self.settings.soil_low_pct}%)\nChế độ: {data.get('mode', 'AUTO')} | Bơm: {'ON' if data.get('pump') else 'OFF'}",
                    key="SOIL_DRY",
                    cooldown_sec=180,
                )

        # 4. Push realtime update to WebSocket dashboard clients
        self._broadcast_ws({"type": "telemetry", "data": data})

    def _maybe_save_latest_frame(self, prefix: str) -> str | None:
        jpg = self.vision.get_latest_jpeg()
        if not jpg:
            return None
        try:
            return self.vision.save_snapshot(jpg, prefix=prefix)
        except Exception:
            return None

    def _on_vision_result(self, result: dict[str, Any], jpeg_bytes: bytes | None) -> None:
        # 1. Push AI Vision telemetry to CoreIOT Greenhouse_CamNode (T09 + T15)
        self.coreiot.publish_vision_telemetry(
            {
                "ai_label": result.get("ai_label", "unknown"),
                "ai_confidence": result.get("ai_confidence", 0.0),
                "disease_detected": bool(result.get("disease_detected", False)),
                "inference_ms": result.get("inference_ms", 0.0),
                "green_ratio": result.get("green_ratio", 0.0),
                "lesion_ratio": result.get("lesion_ratio", 0.0),
                "detections_count": result.get("detections_count", 0),
                "vision_source": result.get("source", "esp32_cam"),
            }
        )

        # 2. Event Recording with Annotated Snapshot (N06)
        is_disease = bool(result.get("disease_detected", False))
        is_manual_upload = result.get("source") == "upload"
        if is_disease or is_manual_upload:
            snap_name = self.vision.save_snapshot(jpeg_bytes, prefix="disease" if is_disease else "scan") if jpeg_bytes else None
            ev_type = "DISEASE_DETECTED" if is_disease else "AI_SCAN_COMPLETED"
            severity = "CRITICAL" if is_disease else "INFO"
            summary = (
                f"AI phát hiện dấu hiệu bệnh lá: {result.get('ai_label')} "
                f"({result.get('ai_confidence', 0) * 100:.0f}% | tổn thương {result.get('lesion_ratio', 0)}%)"
                if is_disease
                else f"Phân tích ảnh lá: {result.get('ai_label')} ({result.get('ai_confidence', 0) * 100:.0f}% | {result.get('inference_ms', 0)} ms)"
            )
            ev_id = self.db.insert_event(
                source="AI_VISION",
                event_type=ev_type,
                severity=severity,
                summary=summary,
                payload={k: v for k, v in result.items() if k != "detections"},
                image_path=snap_name,
                respect_cooldown=not is_manual_upload,
            )
            if ev_id:
                self._broadcast_ws({"type": "event", "event_id": ev_id})
                if is_disease:
                    self._notify_telegram_async(
                        f"🚨 <b>[AI Phát hiện Bệnh lá]</b>\n{summary}",
                        jpeg_bytes=jpeg_bytes,
                        key="DISEASE_DETECTED",
                        cooldown_sec=60,
                    )

        # 3. Push live AI result to WebSocket dashboard (T10)
        self._broadcast_ws({"type": "vision", "data": self.vision.get_status()})

    def _on_serial_ack(self, ack: dict[str, Any]) -> None:
        if self.latest_telemetry:
            for key in ("pump", "fan", "led", "mode"):
                if key in ack:
                    self.latest_telemetry[key] = ack[key]
        self.coreiot.publish_device_attributes(
            self.settings.field_device_name,
            {
                "pump_state": int(ack.get("pump", 0)),
                "fan_state": int(ack.get("fan", 0)),
                "led_state": int(ack.get("led", 0)),
                "mode": str(ack.get("mode", "AUTO")),
            },
        )
        self._broadcast_ws({"type": "ack", "data": ack})

    def execute_control(
        self,
        actuator: str,
        value: int,
        duration_sec: int = 0,
        target_node: int = 1,
        source: str = "USER_CONTROL",
    ) -> dict[str, Any]:
        actuator_norm = actuator.strip().lower()
        if actuator_norm not in {"pump", "fan", "led", "buzzer", "mode"}:
            return {"ok": False, "error": f"Unsupported actuator '{actuator}'"}

        res = self.serial_bridge.send_command(
            actuator=actuator_norm,
            value=value,
            duration_sec=duration_sec,
            target_node=target_node,
        )
        ev_id = self.db.insert_event(
            source=source,
            event_type="ACTUATOR_CHANGED",
            severity="INFO" if res.get("ok") else "WARNING",
            summary=f"[{source}] {actuator_norm} -> {value} (dur={duration_sec}s) | ok={res.get('ok')} ({res.get('rtt_ms')} ms)",
            payload={"actuator": actuator_norm, "value": value, "duration_sec": duration_sec, "result": res},
        )
        if ev_id:
            self._broadcast_ws({"type": "event", "event_id": ev_id})
        return res

    @staticmethod
    def _parse_bool_or_int(params: Any, default_on: int = 1) -> tuple[int, int]:
        duration = 0
        if isinstance(params, dict):
            duration = int(params.get("duration", params.get("duration_sec", 0)) or 0)
            raw = params.get("state", params.get("value", params.get("enabled", 0)))
        else:
            raw = params

        if isinstance(raw, bool):
            return (default_on if raw else 0), duration
        if isinstance(raw, (int, float)):
            return int(raw), duration
        if isinstance(raw, str):
            low = raw.strip().lower()
            if low in {"true", "on", "1", "manual"}:
                return default_on, duration
            if low in {"false", "off", "0", "auto"}:
                return 0, duration
            try:
                return int(low), duration
            except ValueError:
                return 0, duration
        return 0, duration

    def _handle_coreiot_rpc(self, device: str, method: str, params: Any) -> dict[str, Any]:
        ml = method.strip().lower()
        cur = self.latest_telemetry

        if ml == "getpump":
            return bool(cur.get("pump", 0))  # type: ignore[return-value]
        if ml == "getfan":
            return bool(cur.get("fan", 0))  # type: ignore[return-value]
        if ml == "getled":
            return bool(cur.get("led", 0))  # type: ignore[return-value]
        if ml == "getmode":
            return str(cur.get("mode", "AUTO")) == "MANUAL"  # type: ignore[return-value]
        if ml == "getstatus":
            return {
                "success": True,
                "device": device,
                "telemetry": cur,
                "vision": self.vision.get_status(),
                "serial_connected": self.serial_bridge.connected,
            }

        if ml == "setpump":
            val, dur = self._parse_bool_or_int(params, default_on=1)
            res = self.execute_control("pump", 1 if val else 0, dur, source="COREIOT_RPC")
        elif ml == "setfan":
            val, dur = self._parse_bool_or_int(params, default_on=1)
            res = self.execute_control("fan", 1 if val else 0, dur, source="COREIOT_RPC")
        elif ml == "setled":
            val, dur = self._parse_bool_or_int(params, default_on=4)
            res = self.execute_control("led", max(0, min(4, val)), dur, source="COREIOT_RPC")
        elif ml in {"setbuzzer", "beepbuzzer"}:
            val, dur = self._parse_bool_or_int(params, default_on=1)
            res = self.execute_control("buzzer", 1, dur or 3, source="COREIOT_RPC")
        elif ml == "setmode":
            val, _ = self._parse_bool_or_int(params, default_on=1)
            res = self.execute_control("mode", 1 if val else 0, 0, source="COREIOT_RPC")
        else:
            return {"success": False, "error": f"Unknown RPC method '{method}'"}

        ack = res.get("ack") or {}
        return {
            "success": bool(res.get("ok")),
            "cmd_id": res.get("cmd_id"),
            "rtt_ms": res.get("rtt_ms"),
            "pump_state": ack.get("pump", cur.get("pump", 0)),
            "fan_state": ack.get("fan", cur.get("fan", 0)),
            "led_state": ack.get("led", cur.get("led", 0)),
            "mode": ack.get("mode", cur.get("mode", "AUTO")),
            "error": res.get("error"),
        }

    def _handle_coreiot_attributes(self, device: str, data: dict[str, Any]) -> None:
        logger.info("CoreIOT shared attributes update for %s: %s", device, data)
        if "temp_high_c" in data:
            self.settings.temp_high_c = float(data["temp_high_c"])
        if "soil_low_pct" in data:
            self.settings.soil_low_pct = int(data["soil_low_pct"])
        self.db.insert_event(
            source="COREIOT_ATTR",
            event_type="THRESHOLD_UPDATED",
            severity="INFO",
            summary=f"CoreIOT updated thresholds: temp_high={self.settings.temp_high_c}C, soil_low={self.settings.soil_low_pct}%",
            payload=data,
        )

    def get_full_state(self) -> dict[str, Any]:
        return {
            "gateway": self.settings.gateway_name,
            "stage": 5,
            "telemetry": self.latest_telemetry,
            "vision": self.vision.get_status(),
            "llm": self.assistant.get_status(),
            "thresholds": {
                "temp_high_c": self.settings.temp_high_c,
                "soil_low_pct": self.settings.soil_low_pct,
            },
            "serial_bridge": self.serial_bridge.get_status(),
            "coreiot": self.coreiot.get_status(),
            "telegram": self.telegram.get_status(),
            "storage": self.db.get_counts(),
        }


settings = load_settings()
runtime = GatewayRuntime(settings)


@asynccontextmanager
async def lifespan(_app: FastAPI):
    loop = asyncio.get_running_loop()
    runtime.start(loop)
    try:
        yield
    finally:
        runtime.stop()


app = FastAPI(
    title="Smart Greenhouse IoT Gateway",
    description="Local IoT Gateway (T08) + AI Vision YOLOv8n (T09) + Local UI (T10) + CoreIOT MQTT Sync (T15) + Event Recorder (N06)",
    version="0.4.0",
    lifespan=lifespan,
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_methods=["*"],
    allow_headers=["*"],
)


@app.get("/", include_in_schema=False)
async def serve_dashboard():
    index_path = Path(GATEWAY_ROOT) / "web" / "index.html"
    if index_path.exists():
        return FileResponse(index_path)
    return JSONResponse(runtime.get_full_state())


@app.get("/health")
async def health_check() -> dict[str, Any]:
    return {
        "status": "ok",
        "service": "smart-greenhouse-gateway",
        "serial_connected": runtime.serial_bridge.connected,
        "coreiot_connected": runtime.coreiot.connected,
        "vision_ready": runtime.vision.model_ready,
    }


@app.get("/api/state")
async def api_state() -> dict[str, Any]:
    return runtime.get_full_state()


@app.get("/api/telemetry")
async def api_telemetry(limit: int = 100) -> dict[str, Any]:
    return {"items": runtime.db.get_recent_telemetry(limit=limit)}


@app.get("/api/events")
async def api_events(limit: int = 50, event_type: str = "all", severity: str = "all") -> dict[str, Any]:
    return {"items": runtime.db.get_recent_events(limit=limit, event_type=event_type, severity=severity)}


@app.get("/api/events/{event_id}/image")
async def api_event_image(event_id: int):
    ev = runtime.db.get_event_by_id(event_id)
    if not ev or not ev.get("image_path"):
        raise HTTPException(status_code=404, detail="No snapshot image for this event")
    img_path = (Path(settings.event_snapshot_dir) / Path(ev["image_path"]).name).resolve()
    if not img_path.exists():
        raise HTTPException(status_code=404, detail="Snapshot file missing on disk")
    return FileResponse(img_path, media_type="image/jpeg")


@app.get("/api/vision/latest.jpg")
async def api_vision_latest():
    jpg = runtime.vision.get_latest_jpeg()
    if not jpg:
        raise HTTPException(status_code=404, detail="No frame captured yet")
    return Response(content=jpg, media_type="image/jpeg", headers={"Cache-Control": "no-store"})


@app.post("/api/vision/config")
async def api_vision_config(req: VisionConfigRequest) -> dict[str, Any]:
    status = runtime.vision.configure(
        source=req.source,
        capture_url=req.capture_url,
        capture_interval_sec=req.capture_interval_sec,
    )
    return {"ok": True, "vision": status}


@app.post("/api/vision/capture")
async def api_vision_capture() -> dict[str, Any]:
    res, _ = await asyncio.to_thread(runtime.vision.capture_once)
    if res is None:
        raise HTTPException(status_code=503, detail=runtime.vision.latest_result.get("last_error") or "Camera capture failed")
    return {"ok": True, "vision": res}


@app.post("/api/vision/analyze")
async def api_vision_analyze(file: UploadFile = File(...)) -> dict[str, Any]:
    raw = await file.read()
    if not raw or len(raw) > 15 * 1024 * 1024:
        raise HTTPException(status_code=400, detail="Invalid image size (max 15MB)")
    try:
        res, _ = await asyncio.to_thread(runtime.vision.analyze_jpeg_bytes, raw, "upload")
        return {"ok": True, "vision": res}
    except ValueError as exc:
        raise HTTPException(status_code=400, detail=str(exc))


@app.post("/api/control")
async def api_control(req: ControlRequest) -> dict[str, Any]:
    res = await asyncio.to_thread(
        runtime.execute_control,
        req.actuator,
        req.value,
        req.duration_sec,
        req.target_node,
        "USER_CONTROL",
    )
    if not res.get("ok"):
        raise HTTPException(status_code=502, detail=res.get("error", "Control command failed"))
    return res


@app.post("/api/chat")
async def api_chat(req: ChatRequest) -> dict[str, Any]:
    res = await asyncio.to_thread(runtime.assistant.chat, req.message)
    if not res.get("ok"):
        raise HTTPException(status_code=502, detail=res.get("error", "Gemini assistant error"))
    return res


@app.post("/api/chat/reset")
async def api_chat_reset() -> dict[str, Any]:
    runtime.assistant.reset_history()
    return {"ok": True, "message": "Đã làm mới hội thoại trợ lý ảo."}


@app.post("/api/telegram/test")
async def api_telegram_test() -> dict[str, Any]:
    t = runtime.latest_telemetry or {}
    v = runtime.vision.get_status()
    temp = f"{t['temp']}°C" if (t.get("temp") is not None and float(t["temp"]) > -90) else "--"
    hum = f"{t['hum']}%" if (t.get("hum") is not None and float(t["hum"]) >= 0) else "--"
    msg = (
        "📢 <b>[Smart Greenhouse — Báo cáo trực tiếp]</b>\n"
        f"• Nhiệt độ SHT20: <b>{temp}</b> | Độ ẩm KK: <b>{hum}</b>\n"
        f"• Độ ẩm đất: <b>{t.get('soil', '--')}%</b> | Ánh sáng: <b>{t.get('lux', '--')} lx</b>\n"
        f"• Bơm: <b>{'ON' if t.get('pump') else 'OFF'}</b> | Quạt: <b>{'ON' if t.get('fan') else 'OFF'}</b> | Mode: <b>{t.get('mode', 'AUTO')}</b>\n"
        f"• AI Camera: <b>{v.get('ai_label', 'unknown')}</b> ({int((v.get('ai_confidence') or 0) * 100)}%)"
    )
    jpg = runtime.vision.get_latest_jpeg()
    if jpg:
        res = await asyncio.to_thread(runtime.telegram.send_photo, msg, jpg, None, 0)
    else:
        res = await asyncio.to_thread(runtime.telegram.send_text, msg, None, 0)
    if not res.get("ok"):
        raise HTTPException(status_code=400, detail=res.get("error", "Không thể gửi Telegram"))
    return res


@app.websocket("/ws/live")
async def ws_live(websocket: WebSocket) -> None:
    await websocket.accept()
    runtime._ws_clients.add(websocket)
    try:
        await websocket.send_json({"type": "state", "data": runtime.get_full_state()})
        while True:
            await websocket.receive_text()
    except WebSocketDisconnect:
        runtime._ws_clients.discard(websocket)
    except Exception:
        runtime._ws_clients.discard(websocket)


def main() -> None:
    uvicorn.run(
        "app.main:app",
        host=settings.web_host,
        port=settings.web_port,
        reload=False,
        log_level="info",
    )


if __name__ == "__main__":
    main()
