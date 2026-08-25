#!/usr/bin/env python3
"""Minimal OpenAI-compatible bridge for the T-Display-S3 agent.

Use when you want the badge to hit a local URL while the real model lives
behind another process (vLLM, SGLang, OpenAI, etc.).

  pip install fastapi uvicorn httpx
  export UPSTREAM_URL=http://192.168.1.76:8000/v1/chat/completions
  export UPSTREAM_API_KEY=  # optional
  uvicorn host.bridge:app --host 0.0.0.0 --port 8787

Point AGENT_API_URL on the device at:
  http://<this-machine>:8787/v1/chat/completions
"""

from __future__ import annotations

import os
import time
from typing import Any

import httpx
from fastapi import FastAPI, HTTPException, Request
from fastapi.responses import JSONResponse

UPSTREAM_URL = os.environ.get(
    "UPSTREAM_URL", "http://192.168.1.76:8000/v1/chat/completions"
)
UPSTREAM_API_KEY = os.environ.get("UPSTREAM_API_KEY", "")
DEFAULT_MODEL = os.environ.get("DEFAULT_MODEL", "default")
MAX_CHARS = int(os.environ.get("MAX_CHARS", "280"))

app = FastAPI(title="T-Display-S3 Agent Bridge", version="0.1.0")


def _trim(text: str, limit: int = MAX_CHARS) -> str:
    text = " ".join(text.split())
    if len(text) <= limit:
        return text
    return text[: limit - 1].rstrip() + "…"


@app.get("/health")
def health() -> dict[str, Any]:
    return {
        "ok": True,
        "upstream": UPSTREAM_URL,
        "model_default": DEFAULT_MODEL,
        "max_chars": MAX_CHARS,
    }


@app.post("/v1/chat/completions")
async def chat_completions(request: Request) -> JSONResponse:
    payload = await request.json()
    if "model" not in payload or not payload["model"]:
        payload["model"] = DEFAULT_MODEL
    # Keep device replies short for the 320×170 panel
    payload.setdefault("max_tokens", 120)

    headers = {"Content-Type": "application/json"}
    if UPSTREAM_API_KEY:
        headers["Authorization"] = f"Bearer {UPSTREAM_API_KEY}"

    t0 = time.perf_counter()
    try:
        async with httpx.AsyncClient(timeout=60.0) as client:
            upstream = await client.post(UPSTREAM_URL, json=payload, headers=headers)
    except httpx.HTTPError as exc:
        raise HTTPException(status_code=502, detail=f"upstream error: {exc}") from exc

    latency_ms = int((time.perf_counter() - t0) * 1000)
    if upstream.status_code >= 400:
        return JSONResponse(
            status_code=upstream.status_code,
            content={
                "error": {
                    "message": upstream.text[:500],
                    "type": "upstream_error",
                    "latency_ms": latency_ms,
                }
            },
        )

    data = upstream.json()
    try:
        content = data["choices"][0]["message"]["content"]
        data["choices"][0]["message"]["content"] = _trim(str(content))
    except (KeyError, IndexError, TypeError):
        pass

    data.setdefault("bridge", {})
    data["bridge"]["latency_ms"] = latency_ms
    data["bridge"]["upstream"] = UPSTREAM_URL
    return JSONResponse(data)


if __name__ == "__main__":
    import uvicorn

    uvicorn.run(
        "bridge:app",
        host="0.0.0.0",
        port=int(os.environ.get("PORT", "8787")),
        reload=False,
    )
