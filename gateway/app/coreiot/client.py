"""CoreIOT (ThingsBoard) MQTT Gateway API client (T15 — 2-way sync & RPC)."""

from __future__ import annotations

import json
import logging
import threading
import time
from typing import Any, Callable

import paho.mqtt.client as mqtt

from app.config import GatewaySettings

logger = logging.getLogger("gateway.coreiot")


class CoreIOTGatewayClient:
    """Implements ThingsBoard / CoreIOT Gateway MQTT API:
    - v1/gateway/connect
    - v1/gateway/disconnect
    - v1/gateway/telemetry
    - v1/gateway/attributes
    - v1/gateway/rpc (2-way command & response)
    """

    def __init__(
        self,
        settings: GatewaySettings,
        on_rpc: Callable[[str, str, Any], dict[str, Any]] | None = None,
        on_shared_attributes: Callable[[str, dict[str, Any]], None] | None = None,
    ) -> None:
        self.settings = settings
        self.on_rpc = on_rpc
        self.on_shared_attributes = on_shared_attributes

        self._client: mqtt.Client | None = None
        self._lock = threading.Lock()
        self._last_attr_snapshot: dict[str, Any] = {}

        # Runtime stats
        self.connected: bool = False
        self.last_error: str | None = None
        self.tx_telemetry_count: int = 0
        self.tx_attr_count: int = 0
        self.rx_rpc_count: int = 0
        self.last_sync_ts: float | None = None
        self.last_connect_ts: float | None = None

    def start(self) -> bool:
        if not self.settings.coreiot_configured:
            self.last_error = "COREIOT_GATEWAY_TOKEN is not configured in gateway/.env"
            logger.warning(self.last_error)
            return False

        client = mqtt.Client(
            callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
            client_id=f"{self.settings.gateway_name}_{int(time.time()) % 10000}",
            protocol=mqtt.MQTTv311,
        )
        client.username_pw_set(username=self.settings.coreiot_gateway_token)
        client.reconnect_delay_set(min_delay=2, max_delay=30)

        client.on_connect = self._on_connect
        client.on_disconnect = self._on_disconnect
        client.on_message = self._on_message

        self._client = client
        try:
            client.connect_async(
                self.settings.coreiot_host,
                self.settings.coreiot_mqtt_port,
                keepalive=60,
            )
            client.loop_start()
            logger.info(
                "CoreIOT MQTT Gateway connecting to %s:%d as '%s'...",
                self.settings.coreiot_host,
                self.settings.coreiot_mqtt_port,
                self.settings.gateway_name,
            )
            return True
        except Exception as exc:
            self.last_error = str(exc)
            logger.error("Failed to start CoreIOT MQTT client: %s", exc)
            return False

    def stop(self) -> None:
        client = self._client
        self._client = None
        if client is not None:
            try:
                if self.connected:
                    self._publish_json(
                        client,
                        "v1/gateway/disconnect",
                        {"device": self.settings.field_device_name},
                    )
                    self._publish_json(
                        client,
                        "v1/gateway/disconnect",
                        {"device": self.settings.vision_device_name},
                    )
                client.disconnect()
                client.loop_stop()
            except Exception:
                pass
        self.connected = False
        logger.info("CoreIOT MQTT Gateway stopped.")

    def _publish_json(self, client: mqtt.Client, topic: str, payload: dict[str, Any], qos: int = 1) -> bool:
        try:
            info = client.publish(topic, json.dumps(payload, separators=(",", ":")), qos=qos)
            return info.rc == mqtt.MQTT_ERR_SUCCESS
        except Exception as exc:
            self.last_error = str(exc)
            logger.error("MQTT publish error (%s): %s", topic, exc)
            return False

    def _on_connect(self, client: mqtt.Client, userdata: Any, flags: Any, reason_code: Any, properties: Any) -> None:
        if reason_code == 0 or getattr(reason_code, "value", 1) == 0:
            self.connected = True
            self.last_error = None
            self.last_connect_ts = time.time()
            logger.info("Connected to CoreIOT (%s:%d)!", self.settings.coreiot_host, self.settings.coreiot_mqtt_port)

            client.subscribe("v1/gateway/rpc", qos=1)
            client.subscribe("v1/gateway/attributes", qos=1)

            # Register / auto-provision child devices under this Gateway (T15).
            # Omit custom "type" so CoreIOT student/tenant accounts use the existing
            # "default" device profile without requiring Device Profile creation rights.
            self._publish_json(
                client,
                "v1/gateway/connect",
                {"device": self.settings.field_device_name},
            )
            self._publish_json(
                client,
                "v1/gateway/connect",
                {"device": self.settings.vision_device_name},
            )
            # Also push Gateway own status telemetry so Greenhouse_PC_Gateway shows Active immediately
            self._publish_json(
                client,
                "v1/devices/me/telemetry",
                {
                    "gateway_online": 1,
                    "managed_devices": 2,
                    "serial_port": self.settings.serial_port,
                },
            )
            logger.info(
                "Registered child devices on CoreIOT (default profile): %s, %s",
                self.settings.field_device_name,
                self.settings.vision_device_name,
            )
        else:
            self.connected = False
            self.last_error = f"MQTT connect refused: {reason_code}"
            logger.error(self.last_error)

    def _on_disconnect(
        self, client: mqtt.Client, userdata: Any, disconnect_flags: Any, reason_code: Any, properties: Any
    ) -> None:
        self.connected = False
        if reason_code != 0:
            self.last_error = f"Disconnected (rc={reason_code})"
            logger.warning("CoreIOT MQTT disconnected unexpectedly: %s", reason_code)

    def _on_message(self, client: mqtt.Client, userdata: Any, msg: mqtt.MQTTMessage) -> None:
        topic = msg.topic
        try:
            payload = json.loads(msg.payload.decode("utf-8", errors="replace"))
        except json.JSONDecodeError:
            logger.warning("Invalid JSON on %s", topic)
            return

        if topic == "v1/gateway/rpc":
            self.rx_rpc_count += 1
            # Run RPC execution off the Paho network thread so ESP-NOW ACK wait never blocks MQTT
            threading.Thread(
                target=self._handle_rpc_async,
                args=(payload,),
                name="CoreIOT-RPC-Worker",
                daemon=True,
            ).start()
        elif topic == "v1/gateway/attributes":
            device = str(payload.get("device", ""))
            data = payload.get("data", {})
            if isinstance(data, dict) and self.on_shared_attributes:
                threading.Thread(
                    target=self.on_shared_attributes,
                    args=(device, data),
                    name="CoreIOT-Attr-Worker",
                    daemon=True,
                ).start()

    def _handle_rpc_async(self, payload: dict[str, Any]) -> None:
        device = str(payload.get("device", self.settings.field_device_name))
        data = payload.get("data", {}) if isinstance(payload.get("data"), dict) else {}
        req_id = data.get("id")
        method = str(data.get("method", ""))
        params = data.get("params")

        logger.info("CoreIOT RPC RX: device=%s id=%s method=%s params=%s", device, req_id, method, params)

        if self.on_rpc:
            try:
                result = self.on_rpc(device, method, params)
            except Exception as exc:
                logger.exception("RPC handler exception: %s", exc)
                result = {"success": False, "error": str(exc)}
        else:
            result = {"success": False, "error": "No RPC handler registered"}

        if req_id is not None and self._client is not None and self.connected:
            resp = {"device": device, "id": req_id, "data": result}
            self._publish_json(self._client, "v1/gateway/rpc", resp, qos=1)
            logger.info("CoreIOT RPC TX ACK: device=%s id=%s data=%s", device, req_id, result)

    def publish_field_telemetry(self, tele: dict[str, Any]) -> bool:
        """Push Node 1 telemetry to CoreIOT `v1/gateway/telemetry` & changed attributes."""
        if not self.connected or self._client is None:
            return False

        values: dict[str, Any] = {
            "lux": round(float(tele.get("lux", 0.0)), 1),
            "soil_moisture": int(tele.get("soil", 0)),
            "pump_state": int(tele.get("pump", 0)),
            "fan_state": int(tele.get("fan", 0)),
            "led_state": int(tele.get("led", 0)),
            "mode": str(tele.get("mode", "AUTO")),
            "espnow_seq": int(tele.get("seq_id", 0)),
            "espnow_missed": int(tele.get("espnow_missed", 0)),
        }

        # Avoid pushing sentinel -99 / -1 when SHT20 12V is temporarily off
        temp = tele.get("temp")
        hum = tele.get("hum")
        if temp is not None and float(temp) > -90.0:
            values["temperature"] = round(float(temp), 1)
        if hum is not None and float(hum) >= 0.0:
            values["humidity"] = round(float(hum), 1)

        ts_ms = int(time.time() * 1000)
        payload = {self.settings.field_device_name: [{"ts": ts_ms, "values": values}]}
        ok = self._publish_json(self._client, "v1/gateway/telemetry", payload, qos=1)
        if ok:
            self.tx_telemetry_count += 1
            self.last_sync_ts = time.time()

        # Sync state attributes on change so CoreIOT Switch widgets stay accurate
        attr_snap = {
            "pump_state": values["pump_state"],
            "fan_state": values["fan_state"],
            "led_state": values["led_state"],
            "mode": values["mode"],
        }
        with self._lock:
            changed = attr_snap != self._last_attr_snapshot
            if changed:
                self._last_attr_snapshot = dict(attr_snap)

        if changed:
            if self._publish_json(
                self._client,
                "v1/gateway/attributes",
                {self.settings.field_device_name: attr_snap},
                qos=1,
            ):
                self.tx_attr_count += 1

        return ok

    def publish_vision_telemetry(self, vision: dict[str, Any]) -> bool:
        """Push AI Vision inference metrics for Greenhouse_CamNode (Stage 4 - T09)."""
        if not self.connected or self._client is None:
            return False
        ts_ms = int(time.time() * 1000)
        payload = {self.settings.vision_device_name: [{"ts": ts_ms, "values": vision}]}
        ok = self._publish_json(self._client, "v1/gateway/telemetry", payload, qos=1)
        if ok:
            self.tx_telemetry_count += 1
            self.last_sync_ts = time.time()
        return ok

    def publish_device_attributes(self, device_name: str, attrs: dict[str, Any]) -> bool:
        if not self.connected or self._client is None:
            return False
        ok = self._publish_json(self._client, "v1/gateway/attributes", {device_name: attrs}, qos=1)
        if ok:
            self.tx_attr_count += 1
        return ok

    def get_status(self) -> dict[str, Any]:
        return {
            "host": self.settings.coreiot_host,
            "port": self.settings.coreiot_mqtt_port,
            "gateway_name": self.settings.gateway_name,
            "configured": self.settings.coreiot_configured,
            "connected": self.connected,
            "last_error": self.last_error,
            "tx_telemetry": self.tx_telemetry_count,
            "tx_attributes": self.tx_attr_count,
            "rx_rpc": self.rx_rpc_count,
            "last_sync_ts": self.last_sync_ts,
            "devices": [self.settings.field_device_name, self.settings.vision_device_name],
        }
