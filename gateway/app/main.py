"""Smart Greenhouse Local IoT Gateway (Stage 3: T08, T15 + SQLite N06 foundation).

Run with:
    cd gateway
    .\\.venv\\Scripts\\python.exe -m app.main
"""

from __future__ import annotations

import asyncio
import logging
import time
from contextlib import asynccontextmanager
from pathlib import Path
from typing import Any

import uvicorn
from fastapi import FastAPI, HTTPException, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
from fastapi.responses import FileResponse, JSONResponse
from pydantic import BaseModel, Field

from app.config import GATEWAY_ROOT, GatewaySettings, load_settings
from app.coreiot.client import CoreIOTGatewayClient
from app.serial_bridge.bridge import SerialBridge
from app.storage.database import GreenhouseDatabase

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


class GatewayRuntime:
    """Coordinates SerialBridge (Node 2), CoreIOT MQTT Gateway (T15), SQLite & WS clients."""

    def __init__(self, settings: GatewaySettings) -> None:
        self.settings = settings
        self.db = GreenhouseDatabase(settings.sqlite_db_path, settings.event_cooldown_sec)
        self.latest_telemetry: dict[str, Any] = {}
        self.latest_vision: dict[str, Any] = {
            "status": "stage4_pending",
            "ai_label": "unknown",
            "ai_confidence": 0.0,
            "disease_detected": False,
        }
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

    def start(self, loop: asyncio.AbstractEventLoop) -> None:
        self._loop = loop
        self.serial_bridge.start()
        self.coreiot.start()
        self.db.insert_event(
            source="GATEWAY",
            event_type="GATEWAY_STARTED",
            severity="INFO",
            summary=f"Gateway started on {self.settings.serial_port} -> CoreIOT {self.settings.coreiot_host}",
            payload={"serial_port": self.settings.serial_port, "coreiot_host": self.settings.coreiot_host},
        )

    def stop(self) -> None:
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
            self.db.insert_event(
                source="SENSOR",
                event_type="TEMP_HIGH",
                severity="WARNING",
                summary=f"Nhiệt độ nhà kính cao: {temp:.1f}°C (ngưỡng {self.settings.temp_high_c}°C)",
                payload={"temp": temp, "hum": data.get("hum"), "seq_id": data.get("seq_id")},
                respect_cooldown=True,
            )

        soil = data.get("soil")
        if soil is not None and int(soil) < self.settings.soil_low_pct:
            self.db.insert_event(
                source="SENSOR",
                event_type="SOIL_DRY",
                severity="WARNING",
                summary=f"Độ ẩm đất thấp: {soil}% (ngưỡng {self.settings.soil_low_pct}%)",
                payload={"soil": soil, "pump": data.get("pump"), "seq_id": data.get("seq_id")},
                respect_cooldown=True,
            )

        # 4. Push realtime update to WebSocket dashboard clients
        self._broadcast_ws({"type": "telemetry", "data": data})

    def _on_serial_ack(self, ack: dict[str, Any]) -> None:
        # Update cached actuator state immediately so getters/UI reflect truth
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
        self.db.insert_event(
            source=source,
            event_type="ACTUATOR_CHANGED",
            severity="INFO" if res.get("ok") else "WARNING",
            summary=f"[{source}] {actuator_norm} -> {value} (dur={duration_sec}s) | ok={res.get('ok')} ({res.get('rtt_ms')} ms)",
            payload={"actuator": actuator_norm, "value": value, "duration_sec": duration_sec, "result": res},
        )
        return res

    @staticmethod
    def _parse_bool_or_int(params: Any, default_on: int = 1) -> tuple[int, int]:
        """Parse CoreIOT RPC params (bool, int, string, or dict {state, duration})."""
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
        """Translate CoreIOT Dashboard Switch/RPC calls into ESP-NOW commands."""
        m = method.strip()
        ml = m.lower()
        cur = self.latest_telemetry

        # Read-only getters for CoreIOT Switch widgets ("Get value method")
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
                "serial_connected": self.serial_bridge.connected,
            }

        # Write commands -> ESP-NOW -> Node 1 Yolo UNO
        if ml == "setpump":
            val, dur = self._parse_bool_or_int(params, default_on=1)
            res = self.execute_control("pump", 1 if val else 0, dur, source="COREIOT_RPC")
        elif ml == "setfan":
            val, dur = self._parse_bool_or_int(params, default_on=1)
            res = self.execute_control("fan", 1 if val else 0, dur, source="COREIOT_RPC")
        elif ml == "setled":
            val, dur = self._parse_bool_or_int(params, default_on=4)  # default GROW_LIGHT when bool True
            res = self.execute_control("led", max(0, min(4, val)), dur, source="COREIOT_RPC")
        elif ml in {"setbuzzer", "beepbuzzer"}:
            val, dur = self._parse_bool_or_int(params, default_on=1)
            res = self.execute_control("buzzer", 1, dur or 3, source="COREIOT_RPC")
        elif ml == "setmode":
            val, _ = self._parse_bool_or_int(params, default_on=1)  # 0=AUTO, 1=MANUAL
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
            "stage": 3,
            "telemetry": self.latest_telemetry,
            "vision": self.latest_vision,
            "thresholds": {
                "temp_high_c": self.settings.temp_high_c,
                "soil_low_pct": self.settings.soil_low_pct,
            },
            "serial_bridge": self.serial_bridge.get_status(),
            "coreiot": self.coreiot.get_status(),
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
    description="Local IoT Gateway (T08) + CoreIOT MQTT Sync (T15) + Event Recorder (N06)",
    version="0.3.0",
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
