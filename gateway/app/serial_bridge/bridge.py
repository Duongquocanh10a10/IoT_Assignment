"""USB-UART NDJSON bridge to Node 2 (ESP32-S3 N16R8 CAM — ESP-NOW Bridge)."""

from __future__ import annotations

import json
import logging
import threading
import time
from dataclasses import dataclass, field
from typing import Any, Callable

import serial

logger = logging.getLogger("gateway.serial_bridge")


@dataclass
class PendingAck:
    event: threading.Event = field(default_factory=threading.Event)
    ack_payload: dict[str, Any] | None = None
    sent_at: float = field(default_factory=time.perf_counter)
    rtt_ms: float | None = None


class SerialBridge:
    """Reads NDJSON telemetry/ACK lines from Node 2 and dispatches JSON commands."""

    def __init__(
        self,
        port: str,
        baudrate: int = 115200,
        on_telemetry: Callable[[dict[str, Any]], None] | None = None,
        on_ack: Callable[[dict[str, Any]], None] | None = None,
    ) -> None:
        self.port = port
        self.baudrate = baudrate
        self.on_telemetry = on_telemetry
        self.on_ack = on_ack

        self._ser: serial.Serial | None = None
        self._write_lock = threading.Lock()
        self._stop_event = threading.Event()
        self._thread: threading.Thread | None = None

        self._cmd_seq = int(time.time()) % 100000
        self._pending_lock = threading.Lock()
        self._pending_acks: dict[int, PendingAck] = {}

        # Runtime stats
        self.connected: bool = False
        self.last_error: str | None = None
        self.rx_telemetry_count: int = 0
        self.rx_ack_count: int = 0
        self.tx_cmd_count: int = 0
        self.last_rx_ts: float | None = None
        self.last_telemetry: dict[str, Any] | None = None

    def start(self) -> None:
        if self._thread and self._thread.is_alive():
            return
        self._stop_event.clear()
        self._thread = threading.Thread(target=self._run_loop, name="SerialBridgeThread", daemon=True)
        self._thread.start()
        logger.info("SerialBridge started for %s @ %d bps", self.port, self.baudrate)

    def stop(self) -> None:
        self._stop_event.set()
        self._close_serial()
        if self._thread:
            self._thread.join(timeout=2.0)
        logger.info("SerialBridge stopped.")

    def _open_serial(self) -> bool:
        try:
            ser = serial.Serial()
            ser.port = self.port
            ser.baudrate = self.baudrate
            ser.timeout = 0.25
            # Prevent auto-resetting ESP32-S3 CH343 bridge when opening COM port
            ser.dtr = False
            ser.rts = False
            ser.open()
            self._ser = ser
            self.connected = True
            self.last_error = None
            logger.info("Connected to Node 2 Bridge on %s", self.port)
            return True
        except Exception as exc:
            self.connected = False
            self.last_error = str(exc)
            logger.warning("Cannot open %s: %s (retrying in 3s)", self.port, exc)
            return False

    def _close_serial(self) -> None:
        self.connected = False
        ser = self._ser
        self._ser = None
        if ser is not None:
            try:
                ser.close()
            except Exception:
                pass

    def _run_loop(self) -> None:
        while not self._stop_event.is_set():
            if self._ser is None or not self._ser.is_open:
                if not self._open_serial():
                    self._stop_event.wait(3.0)
                    continue

            try:
                raw = self._ser.readline()
            except Exception as exc:
                logger.error("Serial read error on %s: %s", self.port, exc)
                self.last_error = str(exc)
                self._close_serial()
                self._stop_event.wait(2.0)
                continue

            if not raw:
                continue

            line = raw.decode("utf-8", errors="replace").strip()
            if not line or not line.startswith("{"):
                continue

            try:
                msg = json.loads(line)
            except json.JSONDecodeError:
                logger.debug("Ignoring malformed JSON line: %s", line[:120])
                continue

            self._handle_message(msg)

    def _handle_message(self, msg: dict[str, Any]) -> None:
        msg_type = msg.get("type")
        self.last_rx_ts = time.time()

        if msg_type == "telemetry":
            self.rx_telemetry_count += 1
            self.last_telemetry = msg
            if self.on_telemetry:
                try:
                    self.on_telemetry(msg)
                except Exception as exc:
                    logger.exception("on_telemetry callback error: %s", exc)

        elif msg_type == "ack":
            self.rx_ack_count += 1
            cmd_id = int(msg.get("cmd_id", -1))
            with self._pending_lock:
                pending = self._pending_acks.get(cmd_id)
                if pending is not None:
                    pending.ack_payload = msg
                    pending.rtt_ms = round((time.perf_counter() - pending.sent_at) * 1000.0, 1)
                    pending.event.set()
            if self.on_ack:
                try:
                    self.on_ack(msg)
                except Exception as exc:
                    logger.exception("on_ack callback error: %s", exc)

        elif msg_type == "error":
            logger.warning("Node 2 Bridge error frame: %s", msg)

    def send_command(
        self,
        actuator: str,
        value: int,
        duration_sec: int = 0,
        target_node: int = 1,
        wait_ack_sec: float = 2.5,
    ) -> dict[str, Any]:
        """Send an ESP-NOW actuator command through Node 2 and wait for Node 1 ACK."""
        if not self.connected or self._ser is None:
            return {"ok": False, "error": f"Serial bridge {self.port} is not connected"}

        with self._pending_lock:
            self._cmd_seq += 1
            cmd_id = self._cmd_seq
            pending = PendingAck()
            self._pending_acks[cmd_id] = pending

        payload = {
            "type": "cmd",
            "target_node": int(target_node),
            "cmd_id": cmd_id,
            "actuator": str(actuator).lower(),
            "value": int(value),
            "duration_sec": int(duration_sec),
        }
        wire = (json.dumps(payload, separators=(",", ":")) + "\n").encode("utf-8")

        try:
            with self._write_lock:
                self._ser.write(wire)
                self._ser.flush()
            self.tx_cmd_count += 1
        except Exception as exc:
            with self._pending_lock:
                self._pending_acks.pop(cmd_id, None)
            self.last_error = str(exc)
            return {"ok": False, "cmd_id": cmd_id, "error": f"Serial write failed: {exc}"}

        got_ack = pending.event.wait(timeout=wait_ack_sec)
        with self._pending_lock:
            self._pending_acks.pop(cmd_id, None)

        if got_ack and pending.ack_payload is not None:
            return {
                "ok": pending.ack_payload.get("status") == "ok",
                "cmd_id": cmd_id,
                "rtt_ms": pending.rtt_ms,
                "ack": pending.ack_payload,
            }
        return {
            "ok": False,
            "cmd_id": cmd_id,
            "error": f"Timeout ({wait_ack_sec}s) waiting for Node {target_node} ESP-NOW ACK",
        }

    def get_status(self) -> dict[str, Any]:
        return {
            "port": self.port,
            "baudrate": self.baudrate,
            "connected": self.connected,
            "last_error": self.last_error,
            "rx_telemetry": self.rx_telemetry_count,
            "rx_ack": self.rx_ack_count,
            "tx_cmd": self.tx_cmd_count,
            "last_rx_ts": self.last_rx_ts,
        }
