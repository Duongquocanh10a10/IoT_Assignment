"""Telegram Bot Alert Mirror for Smart Greenhouse (T13 Notification).

Features:
- Auto-discovers `chat_id` the instant the user sends `/start` to the bot, and persists
  it into local gitignored `gateway/.env`.
- Sends crisp text alerts (`sendMessage`) and annotated AI evidence photos (`sendPhoto`).
- Per-event cooldown prevents phone notification spam during continuous desk testing.
"""

from __future__ import annotations

import logging
import threading
import time
from pathlib import Path
from typing import Any, Callable

import httpx

from app.config import GATEWAY_ROOT

logger = logging.getLogger("gateway.telegram")


class TelegramNotifier:
    def __init__(
        self,
        bot_token: str,
        chat_id: str = "",
        on_paired: Callable[[str], str] | None = None,
    ) -> None:
        self.bot_token = bot_token.strip()
        self.chat_id = chat_id.strip()
        self.on_paired = on_paired

        self._lock = threading.Lock()
        self._stop_event = threading.Event()
        self._thread: threading.Thread | None = None
        self._last_sent_by_key: dict[str, float] = {}

        self.bot_username: str | None = None
        self.sent_count: int = 0
        self.last_error: str | None = None
        self.last_sent_ts: float | None = None

    @property
    def configured(self) -> bool:
        return bool(self.bot_token)

    @property
    def ready(self) -> bool:
        return bool(self.bot_token and self.chat_id)

    def _api_url(self, method: str) -> str:
        return f"https://api.telegram.org/bot{self.bot_token}/{method}"

    def start(self) -> None:
        if not self.configured:
            return
        if self._thread and self._thread.is_alive():
            return
        self._stop_event.clear()
        self._thread = threading.Thread(target=self._bootstrap_loop, name="TelegramBotThread", daemon=True)
        self._thread.start()

    def stop(self) -> None:
        self._stop_event.set()
        if self._thread:
            self._thread.join(timeout=2.0)

    def _persist_chat_id(self, chat_id: str) -> None:
        env_path = Path(GATEWAY_ROOT) / ".env"
        if not env_path.exists():
            return
        try:
            lines = env_path.read_text(encoding="utf-8").splitlines()
            updated = False
            out: list[str] = []
            for line in lines:
                if line.startswith("TELEGRAM_CHAT_ID="):
                    out.append(f"TELEGRAM_CHAT_ID={chat_id}")
                    updated = True
                else:
                    out.append(line)
            if not updated:
                out.append(f"TELEGRAM_CHAT_ID={chat_id}")
            env_path.write_text("\n".join(out) + "\n", encoding="utf-8")
            logger.info("Saved discovered TELEGRAM_CHAT_ID into local gateway/.env")
        except Exception as exc:
            logger.warning("Could not persist TELEGRAM_CHAT_ID: %s", exc)

    def discover_chat_id_once(self) -> str | None:
        if not self.configured:
            return None
        try:
            with httpx.Client(timeout=6.0) as client:
                if not self.bot_username:
                    me = client.get(self._api_url("getMe")).json()
                    if me.get("ok"):
                        self.bot_username = (me.get("result") or {}).get("username")

                upd = client.get(self._api_url("getUpdates")).json()
                if not upd.get("ok"):
                    return None
                for item in reversed(upd.get("result", [])):
                    msg = item.get("message") or item.get("edited_message") or {}
                    chat = msg.get("chat") or {}
                    cid = chat.get("id")
                    if cid is not None:
                        cid_str = str(cid)
                        with self._lock:
                            self.chat_id = cid_str
                            self.last_error = None
                        self._persist_chat_id(cid_str)
                        logger.info("Paired Telegram Bot @%s with chat_id=%s", self.bot_username, cid_str)
                        return cid_str
        except Exception as exc:
            self.last_error = str(exc)
        return None

    def _bootstrap_loop(self) -> None:
        # Resolve bot username and auto-pair chat_id if not yet configured
        while not self._stop_event.is_set():
            if not self.bot_username or not self.chat_id:
                found = self.discover_chat_id_once()
                if found and self.on_paired:
                    try:
                        welcome = self.on_paired(found)
                        if welcome:
                            self.send_text(welcome, key=None)
                    except Exception:
                        pass
            if self.chat_id and self.bot_username:
                break
            self._stop_event.wait(4.0)

    def _can_send(self, key: str | None, cooldown_sec: int) -> bool:
        if not key or cooldown_sec <= 0:
            return True
        now = time.monotonic()
        with self._lock:
            last = self._last_sent_by_key.get(key, 0.0)
            if now - last < cooldown_sec:
                return False
            self._last_sent_by_key[key] = now
            return True

    def send_text(self, text: str, key: str | None = None, cooldown_sec: int = 60) -> dict[str, Any]:
        if not self.configured:
            return {"ok": False, "error": "TELEGRAM_BOT_TOKEN chưa được cấu hình"}
        if not self.chat_id:
            self.discover_chat_id_once()
        if not self.chat_id:
            return {
                "ok": False,
                "error": f"Chưa có chat_id — hãy mở Telegram @{self.bot_username or 'SmartgreenhouseIoTbot'} và bấm START!",
            }
        if not self._can_send(key, cooldown_sec):
            return {"ok": True, "skipped": "cooldown"}

        try:
            with httpx.Client(timeout=8.0) as client:
                resp = client.post(
                    self._api_url("sendMessage"),
                    json={"chat_id": self.chat_id, "text": text, "parse_mode": "HTML"},
                ).json()
            if resp.get("ok"):
                self.sent_count += 1
                self.last_sent_ts = time.time()
                self.last_error = None
                return {"ok": True, "chat_id": self.chat_id}
            self.last_error = str(resp.get("description") or resp)
            return {"ok": False, "error": self.last_error}
        except Exception as exc:
            self.last_error = str(exc)
            logger.warning("Telegram sendMessage failed: %s", exc)
            return {"ok": False, "error": self.last_error}

    def send_photo(
        self,
        caption: str,
        jpeg_bytes: bytes,
        key: str | None = None,
        cooldown_sec: int = 60,
    ) -> dict[str, Any]:
        if not self.configured:
            return {"ok": False, "error": "TELEGRAM_BOT_TOKEN chưa được cấu hình"}
        if not self.chat_id:
            self.discover_chat_id_once()
        if not self.chat_id:
            return {
                "ok": False,
                "error": f"Chưa có chat_id — hãy mở Telegram @{self.bot_username or 'SmartgreenhouseIoTbot'} và bấm START!",
            }
        if not self._can_send(key, cooldown_sec):
            return {"ok": True, "skipped": "cooldown"}

        try:
            with httpx.Client(timeout=12.0) as client:
                resp = client.post(
                    self._api_url("sendPhoto"),
                    data={"chat_id": self.chat_id, "caption": caption[:1000], "parse_mode": "HTML"},
                    files={"photo": ("greenhouse_alert.jpg", jpeg_bytes, "image/jpeg")},
                ).json()
            if resp.get("ok"):
                self.sent_count += 1
                self.last_sent_ts = time.time()
                self.last_error = None
                return {"ok": True, "chat_id": self.chat_id, "with_photo": True}
            self.last_error = str(resp.get("description") or resp)
            return {"ok": False, "error": self.last_error}
        except Exception as exc:
            self.last_error = str(exc)
            logger.warning("Telegram sendPhoto failed: %s", exc)
            return {"ok": False, "error": self.last_error}

    def send_async(
        self,
        text: str,
        jpeg_bytes: bytes | None = None,
        key: str | None = None,
        cooldown_sec: int = 60,
    ) -> None:
        if not self.configured:
            return

        def _worker() -> None:
            if jpeg_bytes:
                self.send_photo(text, jpeg_bytes, key=key, cooldown_sec=cooldown_sec)
            else:
                self.send_text(text, key=key, cooldown_sec=cooldown_sec)

        threading.Thread(target=_worker, name="TelegramSend", daemon=True).start()

    def get_status(self) -> dict[str, Any]:
        return {
            "configured": self.configured,
            "paired": self.ready,
            "bot_username": self.bot_username,
            "chat_id": self.chat_id or None,
            "sent_count": self.sent_count,
            "last_sent_ts": self.last_sent_ts,
            "last_error": self.last_error,
        }
