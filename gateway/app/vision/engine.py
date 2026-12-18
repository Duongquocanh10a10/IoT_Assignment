"""AI Computer Vision Engine on IoT Gateway (T09 — YOLOv8n + Leaf Health Analysis).

Supports:
1. Custom fine-tuned YOLOv8n model (`ai/models/best.pt`) when present.
2. Official pretrained `yolov8n.pt` (auto-downloaded on first run) combined with
   HSV/Lab leaf chlorophyll & lesion analysis so disease/stress detection works
   out of the box for real greenhouse demo & Chapter 4 latency benchmarking.
3. Three input sources:
   - `esp32_cam`: HTTP JPEG polling from Node 2 OV5640 `/capture` endpoint.
   - `webcam`: Local USB/Laptop webcam (OpenCV VideoCapture).
   - `manual` / `paused`: On-demand capture or uploaded leaf image analysis.
"""

from __future__ import annotations

import logging
import threading
import time
from datetime import datetime
from pathlib import Path
from typing import Any, Callable

import cv2
import httpx
import numpy as np

from app.config import GATEWAY_ROOT, GatewaySettings

logger = logging.getLogger("gateway.vision")


class VisionEngine:
    """Runs YOLOv8n + leaf lesion analysis and emits annotated frames & results."""

    def __init__(
        self,
        settings: GatewaySettings,
        on_result: Callable[[dict[str, Any], bytes | None], None] | None = None,
    ) -> None:
        self.settings = settings
        self.on_result = on_result

        self._lock = threading.Lock()
        self._stop_event = threading.Event()
        self._thread: threading.Thread | None = None

        self.source: str = "esp32_cam"  # esp32_cam | webcam | paused
        self.capture_url: str = settings.camera_capture_url
        self.capture_interval_sec: float = 2.5
        self.conf_threshold: float = settings.yolo_conf_threshold

        self._model: Any = None
        self.model_name: str = "unloaded"
        self.is_custom_model: bool = False
        self.model_ready: bool = False
        self.model_error: str | None = None

        self.latest_result: dict[str, Any] = {
            "status": "initializing",
            "model": "yolov8n",
            "source": self.source,
            "ai_label": "no_frame",
            "ai_confidence": 0.0,
            "disease_detected": False,
            "inference_ms": 0.0,
            "green_ratio": 0.0,
            "lesion_ratio": 0.0,
            "detections": [],
            "timestamp": None,
            "last_error": None,
        }
        self._latest_jpeg: bytes | None = None
        self.frames_processed: int = 0
        self.capture_failures: int = 0

    def _load_model(self) -> None:
        try:
            from ultralytics import YOLO

            custom_path = (GATEWAY_ROOT / self.settings.yolo_model_path).resolve()
            if custom_path.exists():
                logger.info("Loading custom YOLOv8n leaf model: %s", custom_path)
                self._model = YOLO(str(custom_path))
                self.model_name = custom_path.name
                self.is_custom_model = True
            else:
                # Store official yolov8n.pt in ai/models/ so it stays organized
                fallback_path = (GATEWAY_ROOT.parent / "ai" / "models" / "yolov8n.pt").resolve()
                fallback_path.parent.mkdir(parents=True, exist_ok=True)
                logger.info("Custom best.pt not found — loading YOLOv8n (%s) + Leaf Health Analyzer", fallback_path)
                self._model = YOLO(str(fallback_path))
                self.model_name = "yolov8n.pt + leaf_hsv"
                self.is_custom_model = False

            # Warmup inference on a tiny blank frame so first real frame latency is accurate
            dummy = np.zeros((320, 320, 3), dtype=np.uint8)
            self._model.predict(dummy, imgsz=320, verbose=False)
            self.model_ready = True
            self.model_error = None
            logger.info("YOLOv8n Vision Engine ready (%s)", self.model_name)
        except Exception as exc:
            self.model_ready = False
            self.model_error = str(exc)
            logger.error("Failed to load YOLOv8n model: %s", exc)

    def start(self) -> None:
        if self._thread and self._thread.is_alive():
            return
        self._stop_event.clear()
        self._thread = threading.Thread(target=self._run_loop, name="VisionEngineThread", daemon=True)
        self._thread.start()
        logger.info("VisionEngine background worker started (source=%s, url=%s)", self.source, self.capture_url)

    def stop(self) -> None:
        self._stop_event.set()
        if self._thread:
            self._thread.join(timeout=3.0)
        logger.info("VisionEngine stopped.")

    def configure(
        self,
        source: str | None = None,
        capture_url: str | None = None,
        capture_interval_sec: float | None = None,
    ) -> dict[str, Any]:
        with self._lock:
            if source in {"esp32_cam", "webcam", "paused"}:
                self.source = source
            if capture_url is not None and capture_url.strip():
                url = capture_url.strip()
                if not url.startswith(("http://", "https://")):
                    url = "http://" + url
                # Auto-append /capture when user enters bare ESP32-CAM base IP
                if url.rstrip("/").count("/") == 2:
                    url = url.rstrip("/") + "/capture"
                self.capture_url = url
            if capture_interval_sec is not None:
                self.capture_interval_sec = max(0.5, min(30.0, float(capture_interval_sec)))
            self.latest_result["source"] = self.source
        return self.get_status()

    def _grab_esp32_frame(self) -> np.ndarray | None:
        try:
            # trust_env=False ensures local LAN hotspot/router IPs bypass any system HTTP_PROXY
            with httpx.Client(timeout=5.0, trust_env=False) as client:
                resp = client.get(self.capture_url)
                if resp.status_code != 200 or not resp.content:
                    self.capture_failures += 1
                    self._set_capture_error(f"HTTP {resp.status_code} from {self.capture_url}")
                    return None
                arr = np.frombuffer(resp.content, dtype=np.uint8)
                frame = cv2.imdecode(arr, cv2.IMREAD_COLOR)
                if frame is None:
                    self.capture_failures += 1
                    self._set_capture_error("Invalid JPEG from ESP32-CAM")
                    return None
                return frame
        except Exception as exc:
            self.capture_failures += 1
            self._set_capture_error(f"Camera unreachable ({self.capture_url}): {type(exc).__name__}")
            return None

    def _grab_webcam_frame(self) -> np.ndarray | None:
        cap = cv2.VideoCapture(0, cv2.CAP_DSHOW)
        if not cap.isOpened():
            cap = cv2.VideoCapture(0)
        if not cap.isOpened():
            self.capture_failures += 1
            self._set_capture_error("Cannot open PC webcam (index 0)")
            return None
        try:
            # Discard 2 warmup frames for exposure stability
            frame = None
            for _ in range(3):
                ok, frm = cap.read()
                if ok and frm is not None:
                    frame = frm
            if frame is None:
                self._set_capture_error("Webcam returned empty frame")
            return frame
        finally:
            cap.release()

    def _set_capture_error(self, msg: str) -> None:
        with self._lock:
            self.latest_result["status"] = "camera_offline"
            self.latest_result["last_error"] = msg

    def _analyze_leaf_health(self, bgr: np.ndarray, roi: tuple[int, int, int, int] | None = None) -> dict[str, Any]:
        """Compute healthy chlorophyll ratio vs chlorosis/necrosis lesion ratio in HSV space."""
        h, w = bgr.shape[:2]
        if roi is not None:
            x1, y1, x2, y2 = roi
            x1, y1 = max(0, x1), max(0, y1)
            x2, y2 = min(w, x2), min(h, y2)
            crop = bgr[y1:y2, x1:x2] if (x2 - x1 > 16 and y2 - y1 > 16) else bgr
        else:
            # Center 70% region avoids desk edges
            mx, my = int(w * 0.15), int(h * 0.15)
            crop = bgr[my : h - my, mx : w - mx] if (w > 40 and h > 40) else bgr

        hsv = cv2.cvtColor(crop, cv2.COLOR_BGR2HSV)
        total_px = float(crop.shape[0] * crop.shape[1]) or 1.0

        # Healthy green foliage (H: 35..85, S >= 40, V >= 35)
        green_mask = cv2.inRange(hsv, np.array([35, 40, 35]), np.array([85, 255, 255]))
        # Yellowing / chlorosis leaf stress (H: 18..34, S >= 55, V >= 60)
        yellow_mask = cv2.inRange(hsv, np.array([18, 55, 60]), np.array([34, 255, 255]))
        # Brown necrotic spots / blight lesions (H: 6..17, S >= 60, V: 30..180)
        brown_mask = cv2.inRange(hsv, np.array([6, 60, 30]), np.array([17, 255, 180]))

        green_px = float(cv2.countNonZero(green_mask))
        yellow_px = float(cv2.countNonZero(yellow_mask))
        brown_px = float(cv2.countNonZero(brown_mask))
        foliage_px = green_px + yellow_px + brown_px

        green_ratio = round((green_px / total_px) * 100.0, 1)
        lesion_px = yellow_px + brown_px
        lesion_of_foliage = round((lesion_px / foliage_px) * 100.0, 1) if foliage_px > 0 else 0.0

        # Find largest lesion contour for visual bounding box overlay
        lesion_mask = cv2.bitwise_or(yellow_mask, brown_mask)
        lesion_boxes: list[tuple[int, int, int, int]] = []
        off_x = roi[0] if roi else (int(w * 0.15) if w > 40 else 0)
        off_y = roi[1] if roi else (int(h * 0.15) if h > 40 else 0)
        if foliage_px / total_px >= 0.08:
            kernel = np.ones((5, 5), np.uint8)
            cleaned = cv2.morphologyEx(lesion_mask, cv2.MORPH_OPEN, kernel)
            contours, _ = cv2.findContours(cleaned, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
            for cnt in sorted(contours, key=cv2.contourArea, reverse=True)[:3]:
                if cv2.contourArea(cnt) >= max(120.0, total_px * 0.006):
                    bx, by, bw, bh = cv2.boundingRect(cnt)
                    lesion_boxes.append((off_x + bx, off_y + by, off_x + bx + bw, off_y + by + bh))

        if (foliage_px / total_px) < 0.08:
            return {
                "label": "no_plant_detected",
                "confidence": 0.50,
                "disease_detected": False,
                "green_ratio": green_ratio,
                "lesion_ratio": 0.0,
                "lesion_boxes": [],
            }

        if lesion_of_foliage >= 12.0:
            label = "brown_spot_disease" if brown_px >= yellow_px * 0.45 else "yellowing_chlorosis"
            conf = round(min(0.97, 0.65 + (lesion_of_foliage / 100.0) * 0.65), 2)
            return {
                "label": label,
                "confidence": conf,
                "disease_detected": True,
                "green_ratio": green_ratio,
                "lesion_ratio": lesion_of_foliage,
                "lesion_boxes": lesion_boxes,
            }

        conf = round(min(0.96, 0.72 + (green_ratio / 100.0) * 0.25), 2)
        return {
            "label": "healthy_leaf",
            "confidence": conf,
            "disease_detected": False,
            "green_ratio": green_ratio,
            "lesion_ratio": lesion_of_foliage,
            "lesion_boxes": [],
        }

    def analyze_bgr(self, frame: np.ndarray, source_label: str = "esp32_cam") -> tuple[dict[str, Any], bytes]:
        """Run YOLOv8n + leaf diagnostics on a BGR frame, return (metrics_dict, annotated_jpeg)."""
        if not self.model_ready:
            self._load_model()

        annotated = frame.copy()
        h, w = annotated.shape[:2]
        t0 = time.perf_counter()

        detections: list[dict[str, Any]] = []
        plant_roi: tuple[int, int, int, int] | None = None
        custom_disease = False
        custom_top_label: str | None = None
        custom_top_conf = 0.0

        if self.model_ready and self._model is not None:
            results = self._model.predict(
                frame,
                imgsz=416,
                conf=max(0.25, self.conf_threshold - 0.15),
                verbose=False,
            )
            if results:
                res0 = results[0]
                names = res0.names or {}
                for box in res0.boxes:
                    cls_id = int(box.cls[0])
                    conf = round(float(box.conf[0]), 3)
                    label = str(names.get(cls_id, f"class_{cls_id}"))
                    x1, y1, x2, y2 = [int(v) for v in box.xyxy[0].tolist()]
                    greenhouse_coco = {"potted plant", "vase", "person", "apple", "orange", "broccoli", "carrot", "bottle"}
                    if not self.is_custom_model and label.lower() not in greenhouse_coco:
                        continue

                    detections.append(
                        {"label": label, "confidence": conf, "bbox": [x1, y1, x2, y2]}
                    )

                    is_disease_cls = any(
                        kw in label.lower() for kw in ("disease", "blight", "spot", "wilt", "pest", "yellow", "mold")
                    )
                    if self.is_custom_model and conf >= self.conf_threshold:
                        if conf > custom_top_conf:
                            custom_top_conf = conf
                            custom_top_label = label
                        if is_disease_cls:
                            custom_disease = True

                    if label.lower() in {"potted plant", "plant", "leaf", "healthy_leaf", "diseased_leaf"}:
                        if plant_roi is None:
                            plant_roi = (x1, y1, x2, y2)

                    color = (0, 60, 255) if is_disease_cls else (34, 197, 94)
                    cv2.rectangle(annotated, (x1, y1), (x2, y2), color, 2)
                    tag = f"{label} {conf * 100:.0f}%"
                    cv2.rectangle(annotated, (x1, max(0, y1 - 20)), (min(w, x1 + len(tag) * 8 + 10), y1), color, -1)
                    cv2.putText(annotated, tag, (x1 + 4, max(14, y1 - 5)), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1, cv2.LINE_AA)

        leaf = self._analyze_leaf_health(frame, plant_roi)
        inference_ms = round((time.perf_counter() - t0) * 1000.0, 1)

        if self.is_custom_model and custom_top_label is not None:
            ai_label = custom_top_label
            ai_conf = round(custom_top_conf, 2)
            disease_detected = custom_disease
        else:
            ai_label = leaf["label"]
            ai_conf = leaf["confidence"]
            disease_detected = leaf["disease_detected"]
            for lx1, ly1, lx2, ly2 in leaf["lesion_boxes"]:
                cv2.rectangle(annotated, (lx1, ly1), (lx2, ly2), (0, 80, 255), 2)
                cv2.putText(
                    annotated,
                    "LESION",
                    (lx1 + 2, max(14, ly1 - 4)),
                    cv2.FONT_HERSHEY_SIMPLEX,
                    0.48,
                    (0, 140, 255),
                    1,
                    cv2.LINE_AA,
                )

        # Draw crisp HUD banner on top of annotated frame
        banner_col = (24, 34, 185) if disease_detected else (20, 95, 55)
        cv2.rectangle(annotated, (0, 0), (w, 30), banner_col, -1)
        hud = f"AI: {ai_label} ({ai_conf * 100:.0f}%) | {inference_ms:.1f}ms | Green:{leaf['green_ratio']}% Lesion:{leaf['lesion_ratio']}%"
        cv2.putText(annotated, hud[:78], (8, 20), cv2.FONT_HERSHEY_SIMPLEX, 0.48, (255, 255, 255), 1, cv2.LINE_AA)

        ok, enc = cv2.imencode(".jpg", annotated, [int(cv2.IMWRITE_JPEG_QUALITY), 85])
        jpeg_bytes = enc.tobytes() if ok else b""

        result = {
            "status": "ok",
            "model": self.model_name,
            "source": source_label,
            "ai_label": ai_label,
            "ai_confidence": ai_conf,
            "disease_detected": bool(disease_detected),
            "inference_ms": inference_ms,
            "green_ratio": leaf["green_ratio"],
            "lesion_ratio": leaf["lesion_ratio"],
            "detections_count": len(detections),
            "detections": detections[:10],
            "frame_size": f"{w}x{h}",
            "timestamp": datetime.now().isoformat(timespec="seconds"),
            "last_error": None,
        }

        with self._lock:
            self.latest_result = result
            self._latest_jpeg = jpeg_bytes
            self.frames_processed += 1

        if self.on_result:
            try:
                self.on_result(result, jpeg_bytes)
            except Exception as exc:
                logger.exception("on_result callback error: %s", exc)

        return result, jpeg_bytes

    def analyze_jpeg_bytes(self, raw_bytes: bytes, source_label: str = "upload") -> tuple[dict[str, Any], bytes]:
        arr = np.frombuffer(raw_bytes, dtype=np.uint8)
        frame = cv2.imdecode(arr, cv2.IMREAD_COLOR)
        if frame is None:
            raise ValueError("Uploaded file is not a valid image (JPEG/PNG)")
        return self.analyze_bgr(frame, source_label=source_label)

    def capture_once(self) -> tuple[dict[str, Any] | None, bytes | None]:
        src = self.source
        if src == "webcam":
            frame = self._grab_webcam_frame()
        else:
            frame = self._grab_esp32_frame()
        if frame is None:
            return None, None
        return self.analyze_bgr(frame, source_label=src)

    def save_snapshot(self, jpeg_bytes: bytes, prefix: str = "event") -> str:
        snap_dir = Path(self.settings.event_snapshot_dir)
        snap_dir.mkdir(parents=True, exist_ok=True)
        fname = f"{prefix}_{datetime.now().strftime('%Y%m%d_%H%M%S_%f')[:19]}.jpg"
        out_path = snap_dir / fname
        out_path.write_bytes(jpeg_bytes)
        return fname

    def get_latest_jpeg(self) -> bytes | None:
        with self._lock:
            return self._latest_jpeg

    def get_status(self) -> dict[str, Any]:
        with self._lock:
            return {
                **self.latest_result,
                "model_ready": self.model_ready,
                "model_error": self.model_error,
                "capture_url": self.capture_url,
                "capture_interval_sec": self.capture_interval_sec,
                "frames_processed": self.frames_processed,
                "capture_failures": self.capture_failures,
                "has_frame": self._latest_jpeg is not None,
            }

    def _run_loop(self) -> None:
        self._load_model()
        while not self._stop_event.is_set():
            src = self.source
            if src == "paused":
                self._stop_event.wait(0.5)
                continue

            frame = self._grab_webcam_frame() if src == "webcam" else self._grab_esp32_frame()
            if frame is not None:
                try:
                    self.analyze_bgr(frame, source_label=src)
                except Exception as exc:
                    logger.exception("Vision inference error: %s", exc)
            self._stop_event.wait(self.capture_interval_sec)
