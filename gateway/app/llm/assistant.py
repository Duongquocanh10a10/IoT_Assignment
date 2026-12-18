"""Gemini LLM Virtual Assistant with Function Calling for Smart Greenhouse (N01).

Uses the official `google-genai` SDK with `gemini-4-hydrogen` and 5 real-time IoT tools:
1. get_current_greenhouse_status()
2. get_recent_events(limit, severity)
3. control_actuator(actuator, state, duration_sec, led_mode)
4. get_telemetry_summary(minutes)
5. capture_and_diagnose_plant()
"""

from __future__ import annotations

import logging
import threading
import time
from typing import Any, Callable

from google import genai
from google.genai import types

from app.config import GatewaySettings

logger = logging.getLogger("gateway.llm")

SYSTEM_INSTRUCTION = """Bạn là Trợ lý Ảo AI Nông nghiệp Thông minh của hệ thống Smart Greenhouse IoT (Đại học Bách Khoa TP.HCM - HCMUT).

Nhiệm vụ của bạn:
1. Trả lời bằng tiếng Việt ngắn gọn, rõ ràng, thân thiện, dựa trên SỐ LIỆU THỰC TẾ từ các công cụ (tools) chứ KHÔNG tự bịa số liệu cảm biến hay trạng thái thiết bị.
2. Khi người dùng hỏi tình trạng hiện tại (nhiệt độ, độ ẩm, ánh sáng, độ ẩm đất, bơm, quạt, đèn, tình trạng lá), luôn gọi `get_current_greenhouse_status`.
3. Khi người dùng hỏi lịch sử cảnh báo / nhật ký sự kiện / bệnh lá gần đây, luôn gọi `get_recent_events`.
4. Khi người dùng hỏi thống kê / xu hướng trong N phút qua hoặc xin lời khuyên chăm sóc cây, gọi `get_telemetry_summary` kết hợp `get_current_greenhouse_status`.
5. Khi người dùng ra lệnh bật/tắt máy bơm (`pump`), quạt (`fan`), đèn LED (`led`), còi (`buzzer`), hoặc đổi chế độ (`mode`), gọi ngay `control_actuator` rồi báo rõ kết quả thực thi và độ trễ ACK (ms).
   - Lưu ý an toàn: máy bơm (`pump`) luôn giới hạn tối đa 15 giây mỗi lần bật (nếu người dùng không nêu thời gian, mặc định `duration_sec=5`).
   - Với đèn LED (`led`): khi bật mặc định dùng `led_mode=4` (GROW_LIGHT), khi tắt dùng `state=False` (`led_mode=0`).
   - Với chế độ (`mode`): `state=False` là `AUTO`, `state=True` là `MANUAL`.
6. Khi người dùng yêu cầu chụp ảnh kiểm tra lá cây ngay lúc này, gọi `capture_and_diagnose_plant`.
"""


class GreenhouseAssistant:
    """Stateful multi-turn Gemini 4 Hydrogen assistant with explicit IoT tool dispatch."""

    def __init__(
        self,
        settings: GatewaySettings,
        tool_handlers: dict[str, Callable[..., dict[str, Any]]],
    ) -> None:
        self.settings = settings
        self.tool_handlers = tool_handlers
        self._lock = threading.Lock()
        self._client: genai.Client | None = None
        self._history: list[types.Content] = []
        self._model = settings.gemini_model or "gemini-4-hydrogen"

        self.ready: bool = False
        self.last_error: str | None = None
        self.total_chats: int = 0
        self.total_tool_calls: int = 0

        if settings.gemini_api_key and "YOUR_" not in settings.gemini_api_key:
            try:
                self._client = genai.Client(api_key=settings.gemini_api_key)
                self.ready = True
                logger.info("Gemini LLM Assistant initialized (model=%s)", self._model)
            except Exception as exc:
                self.last_error = str(exc)
                logger.error("Failed to initialize Gemini client: %s", exc)
        else:
            self.last_error = "GEMINI_API_KEY not configured in gateway/.env"
            logger.warning(self.last_error)

    def _build_tool_declarations(self) -> list[types.Tool]:
        decls = [
            types.FunctionDeclaration(
                name="get_current_greenhouse_status",
                description="Đọc trạng thái thời gian thực của nhà kính: nhiệt độ, độ ẩm không khí SHT20, ánh sáng, độ ẩm đất, trạng thái bơm/quạt/đèn/mode, ESP-NOW, CoreIOT và kết quả AI chẩn đoán lá gần nhất.",
                parameters=types.Schema(type=types.Type.OBJECT, properties={}),
            ),
            types.FunctionDeclaration(
                name="get_recent_events",
                description="Truy vấn nhật ký sự kiện bất thường và lịch sử thao tác gần đây từ SQLite (TEMP_HIGH, SOIL_DRY, DISEASE_DETECTED, ACTUATOR_CHANGED, COREIOT_RPC, LLM_ASSISTANT).",
                parameters=types.Schema(
                    type=types.Type.OBJECT,
                    properties={
                        "limit": types.Schema(type=types.Type.INTEGER, description="Số sự kiện tối đa cần lấy (1-30, mặc định 10)."),
                        "severity": types.Schema(type=types.Type.STRING, description="Lọc mức độ: all | INFO | WARNING | CRITICAL."),
                    },
                ),
            ),
            types.FunctionDeclaration(
                name="control_actuator",
                description="Điều khiển thiết bị phần cứng trên Yolo UNO qua ESP-NOW: pump (bơm nước), fan (quạt làm mát), led (đèn RGB/Grow Light), buzzer (còi cảnh báo), hoặc mode (chế độ AUTO/MANUAL).",
                parameters=types.Schema(
                    type=types.Type.OBJECT,
                    properties={
                        "actuator": types.Schema(
                            type=types.Type.STRING,
                            description="Tên thiết bị: pump | fan | led | buzzer | mode",
                        ),
                        "state": types.Schema(
                            type=types.Type.BOOLEAN,
                            description="true = BẬT (hoặc MANUAL nếu actuator='mode'); false = TẮT (hoặc AUTO nếu actuator='mode').",
                        ),
                        "duration_sec": types.Schema(
                            type=types.Type.INTEGER,
                            description="Thời gian tự tắt theo giây (0 = giữ nguyên; với pump khuyến nghị 5-15 giây).",
                        ),
                        "led_mode": types.Schema(
                            type=types.Type.INTEGER,
                            description="Chỉ dùng cho led: 0=OFF, 1=RED, 2=GREEN, 3=BLUE, 4=GROW_LIGHT.",
                        ),
                    },
                    required=["actuator", "state"],
                ),
            ),
            types.FunctionDeclaration(
                name="get_telemetry_summary",
                description="Tính thống kê trung bình, min, max của nhiệt độ, độ ẩm không khí, ánh sáng và độ ẩm đất trong N phút gần nhất từ cơ sở dữ liệu SQLite.",
                parameters=types.Schema(
                    type=types.Type.OBJECT,
                    properties={
                        "minutes": types.Schema(type=types.Type.INTEGER, description="Khoảng thời gian thống kê tính bằng phút (mặc định 30)."),
                    },
                ),
            ),
            types.FunctionDeclaration(
                name="capture_and_diagnose_plant",
                description="Chụp một ảnh mới ngay lập tức từ camera ESP32-S3 OV5640 (hoặc nguồn camera hiện tại) và chạy mô hình AI YOLOv8n phân tích sức khỏe lá cây.",
                parameters=types.Schema(type=types.Type.OBJECT, properties={}),
            ),
        ]
        return [types.Tool(function_declarations=decls)]

    def reset_history(self) -> None:
        with self._lock:
            self._history.clear()

    def chat(self, user_message: str) -> dict[str, Any]:
        text = user_message.strip()
        if not text:
            return {"ok": False, "error": "Tin nhắn không được để trống."}
        if not self.ready or self._client is None:
            return {"ok": False, "error": self.last_error or "Gemini LLM chưa được cấu hình."}

        t_start = time.perf_counter()
        executed_tools: list[dict[str, Any]] = []

        with self._lock:
            # Keep bounded recent conversation context (last 16 turns)
            if len(self._history) > 32:
                self._history = self._history[-24:]

            working_contents = list(self._history)
            working_contents.append(types.Content(role="user", parts=[types.Part.from_text(text=text)]))

            config = types.GenerateContentConfig(
                system_instruction=SYSTEM_INSTRUCTION,
                tools=self._build_tool_declarations(),
                temperature=0.3,
                automatic_function_calling=types.AutomaticFunctionCallingConfig(disable=True),
            )

            try:
                response = None
                for _round in range(5):
                    response = self._client.models.generate_content(
                        model=self._model,
                        contents=working_contents,
                        config=config,
                    )

                    candidate = response.candidates[0] if response.candidates else None
                    model_content = candidate.content if candidate else None
                    if model_content is not None:
                        working_contents.append(model_content)

                    fn_calls = list(response.function_calls or [])
                    if not fn_calls:
                        break

                    tool_response_parts: list[types.Part] = []
                    for fc in fn_calls:
                        name = fc.name or ""
                        args = dict(fc.args or {})
                        handler = self.tool_handlers.get(name)
                        t_tool = time.perf_counter()
                        if handler is None:
                            tool_result: dict[str, Any] = {"ok": False, "error": f"Unknown tool: {name}"}
                        else:
                            try:
                                tool_result = handler(**args)
                            except Exception as exc:
                                logger.exception("Tool '%s' raised error: %s", name, exc)
                                tool_result = {"ok": False, "error": str(exc)}

                        tool_ms = round((time.perf_counter() - t_tool) * 1000.0, 1)
                        self.total_tool_calls += 1
                        executed_tools.append(
                            {
                                "name": name,
                                "args": args,
                                "result": tool_result,
                                "elapsed_ms": tool_ms,
                            }
                        )
                        tool_response_parts.append(
                            types.Part.from_function_response(
                                name=name,
                                response={"result": tool_result},
                            )
                        )

                    working_contents.append(types.Content(role="user", parts=tool_response_parts))

                reply_text = (response.text or "").strip() if response else ""
                if not reply_text:
                    reply_text = "Đã thực thi xong yêu cầu của bạn."

                self._history = working_contents
                self.total_chats += 1
                self.last_error = None
                total_ms = round((time.perf_counter() - t_start) * 1000.0, 1)

                return {
                    "ok": True,
                    "model": self._model,
                    "reply": reply_text,
                    "tool_calls": executed_tools,
                    "latency_ms": total_ms,
                }
            except Exception as exc:
                self.last_error = str(exc)
                logger.exception("Gemini chat failed: %s", exc)
                return {
                    "ok": False,
                    "model": self._model,
                    "error": f"Lỗi gọi Gemini API: {exc}",
                    "tool_calls": executed_tools,
                }

    def get_status(self) -> dict[str, Any]:
        return {
            "ready": self.ready,
            "model": self._model,
            "total_chats": self.total_chats,
            "total_tool_calls": self.total_tool_calls,
            "history_items": len(self._history),
            "last_error": self.last_error,
        }
