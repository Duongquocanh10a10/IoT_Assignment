"""Thread-safe SQLite storage for telemetry history & event recording (N06)."""

from __future__ import annotations

import json
import sqlite3
import threading
import time
from datetime import datetime, timedelta, timezone
from pathlib import Path
from typing import Any


def utc_now_iso() -> str:
    return datetime.now(timezone.utc).astimezone().isoformat(timespec="seconds")


class GreenhouseDatabase:
    """Manages `telemetry_history` and `events` tables per docs/ARCHITECTURE.md §2.6."""

    def __init__(self, db_path: Path, event_cooldown_sec: int = 15) -> None:
        self.db_path = Path(db_path)
        self.db_path.parent.mkdir(parents=True, exist_ok=True)
        self.event_cooldown_sec = event_cooldown_sec
        self._lock = threading.Lock()
        self._last_event_ts: dict[str, float] = {}
        self._init_schema()

    def _connect(self) -> sqlite3.Connection:
        conn = sqlite3.connect(self.db_path, timeout=10.0)
        conn.row_factory = sqlite3.Row
        return conn

    def _init_schema(self) -> None:
        with self._lock, self._connect() as conn:
            conn.execute("PRAGMA journal_mode=WAL;")
            conn.execute(
                """
                CREATE TABLE IF NOT EXISTS telemetry_history (
                    id        INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp TEXT    NOT NULL,
                    node_id   INTEGER NOT NULL,
                    seq_id    INTEGER NOT NULL,
                    temp      REAL,
                    hum       REAL,
                    lux       REAL,
                    soil      INTEGER,
                    pump      INTEGER,
                    fan       INTEGER,
                    led       INTEGER,
                    mode      TEXT
                );
                """
            )
            conn.execute(
                """
                CREATE INDEX IF NOT EXISTS idx_telemetry_ts
                ON telemetry_history(timestamp DESC);
                """
            )
            conn.execute(
                """
                CREATE TABLE IF NOT EXISTS events (
                    id           INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp    TEXT NOT NULL,
                    source       TEXT NOT NULL,
                    event_type   TEXT NOT NULL,
                    severity     TEXT NOT NULL,
                    summary      TEXT NOT NULL,
                    payload_json TEXT,
                    image_path   TEXT
                );
                """
            )
            conn.execute(
                """
                CREATE INDEX IF NOT EXISTS idx_events_ts
                ON events(timestamp DESC);
                """
            )
            conn.commit()

    def insert_telemetry(self, data: dict[str, Any]) -> int:
        temp = data.get("temp")
        hum = data.get("hum")
        if temp is not None and float(temp) <= -90.0:
            temp = None
        if hum is not None and float(hum) < 0.0:
            hum = None

        with self._lock, self._connect() as conn:
            cur = conn.execute(
                """
                INSERT INTO telemetry_history
                    (timestamp, node_id, seq_id, temp, hum, lux, soil, pump, fan, led, mode)
                VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
                """,
                (
                    utc_now_iso(),
                    int(data.get("node_id", 1)),
                    int(data.get("seq_id", 0)),
                    temp,
                    hum,
                    float(data.get("lux", 0.0)),
                    int(data.get("soil", 0)),
                    int(data.get("pump", 0)),
                    int(data.get("fan", 0)),
                    int(data.get("led", 0)),
                    str(data.get("mode", "AUTO")),
                ),
            )
            conn.commit()
            return int(cur.lastrowid or 0)

    def insert_event(
        self,
        source: str,
        event_type: str,
        severity: str,
        summary: str,
        payload: dict[str, Any] | None = None,
        image_path: str | None = None,
        respect_cooldown: bool = False,
    ) -> int | None:
        now = time.monotonic()
        with self._lock:
            if respect_cooldown:
                last = self._last_event_ts.get(event_type, 0.0)
                if now - last < self.event_cooldown_sec:
                    return None
            self._last_event_ts[event_type] = now

            with self._connect() as conn:
                cur = conn.execute(
                    """
                    INSERT INTO events
                        (timestamp, source, event_type, severity, summary, payload_json, image_path)
                    VALUES (?, ?, ?, ?, ?, ?, ?)
                    """,
                    (
                        utc_now_iso(),
                        source,
                        event_type,
                        severity,
                        summary,
                        json.dumps(payload or {}, ensure_ascii=False),
                        image_path,
                    ),
                )
                conn.commit()
                return int(cur.lastrowid or 0)

    def get_recent_telemetry(self, limit: int = 100) -> list[dict[str, Any]]:
        with self._lock, self._connect() as conn:
            rows = conn.execute(
                """
                SELECT id, timestamp, node_id, seq_id, temp, hum, lux, soil, pump, fan, led, mode
                FROM telemetry_history
                ORDER BY id DESC
                LIMIT ?
                """,
                (max(1, min(limit, 2000)),),
            ).fetchall()
        return [dict(r) for r in reversed(rows)]

    def get_recent_events(
        self,
        limit: int = 50,
        event_type: str | None = None,
        severity: str | None = None,
    ) -> list[dict[str, Any]]:
        clauses: list[str] = []
        params: list[Any] = []
        if event_type and event_type.lower() != "all":
            clauses.append("event_type = ?")
            params.append(event_type)
        if severity and severity.lower() != "all":
            clauses.append("severity = ?")
            params.append(severity.upper())

        where = ("WHERE " + " AND ".join(clauses)) if clauses else ""
        params.append(max(1, min(limit, 500)))

        with self._lock, self._connect() as conn:
            rows = conn.execute(
                f"""
                SELECT id, timestamp, source, event_type, severity, summary, payload_json, image_path
                FROM events
                {where}
                ORDER BY id DESC
                LIMIT ?
                """,
                params,
            ).fetchall()

        results: list[dict[str, Any]] = []
        for r in rows:
            item = dict(r)
            try:
                item["payload"] = json.loads(item.pop("payload_json") or "{}")
            except json.JSONDecodeError:
                item["payload"] = {}
            results.append(item)
        return results

    def get_event_by_id(self, event_id: int) -> dict[str, Any] | None:
        with self._lock, self._connect() as conn:
            row = conn.execute(
                """
                SELECT id, timestamp, source, event_type, severity, summary, payload_json, image_path
                FROM events
                WHERE id = ?
                """,
                (event_id,),
            ).fetchone()
        if not row:
            return None
        item = dict(row)
        try:
            item["payload"] = json.loads(item.pop("payload_json") or "{}")
        except json.JSONDecodeError:
            item["payload"] = {}
        return item

    def get_telemetry_summary(self, minutes: int = 30) -> dict[str, Any]:
        cutoff = (datetime.now(timezone.utc).astimezone() - timedelta(minutes=minutes)).isoformat(
            timespec="seconds"
        )
        with self._lock, self._connect() as conn:
            row = conn.execute(
                """
                SELECT
                    COUNT(*) AS samples,
                    ROUND(AVG(temp), 2) AS avg_temp,
                    ROUND(MIN(temp), 2) AS min_temp,
                    ROUND(MAX(temp), 2) AS max_temp,
                    ROUND(AVG(hum), 2)  AS avg_hum,
                    ROUND(AVG(lux), 1)  AS avg_lux,
                    ROUND(AVG(soil), 1) AS avg_soil,
                    MIN(soil)           AS min_soil,
                    MAX(soil)           AS max_soil
                FROM telemetry_history
                WHERE timestamp >= ?
                """,
                (cutoff,),
            ).fetchone()
        return {"window_minutes": minutes, **(dict(row) if row else {})}

    def get_counts(self) -> dict[str, int]:
        with self._lock, self._connect() as conn:
            tele = conn.execute("SELECT COUNT(*) FROM telemetry_history").fetchone()[0]
            ev = conn.execute("SELECT COUNT(*) FROM events").fetchone()[0]
        return {"telemetry_rows": int(tele), "event_rows": int(ev)}
