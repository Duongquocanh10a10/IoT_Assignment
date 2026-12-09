"""Smart Greenhouse Local IoT Gateway (T08, T09, T10, T15, N01, N06).

Entrypoint scaffold — implement Stage 3 (Serial + CoreIOT Gateway MQTT),
Stage 4 (AI Vision + Local Web UI + Event Recording), and Stage 5 (LLM Assistant)
by following `docs/INSTRUCTIONS.md`.
"""

from fastapi import FastAPI

app = FastAPI(
    title="Smart Greenhouse IoT Gateway",
    description="Local IoT Gateway + AI Vision + Event Logger + Gemini LLM Assistant",
    version="0.1.0",
)


@app.get("/health")
async def health_check() -> dict:
    return {"status": "ok", "service": "smart-greenhouse-gateway"}
