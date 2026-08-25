# T-Display-S3 Inference Agent

Physical edge agent for the **LILYGO T-Display-S3** (ESP32-S3 · 170×320 ST7789).  
It joins Wi‑Fi, calls an OpenAI-compatible chat API (vLLM / SGLang / bridge), and renders short replies on the badge display.

```
┌─────────────┐   Wi‑Fi    ┌──────────────┐   HTTP    ┌─────────────────┐
│ T-Display-S3│ ─────────► │ optional     │ ────────► │ vLLM / SGLang   │
│ SPARK agent │            │ host/bridge  │           │ spark-01 :8000  │
└─────────────┘            └──────────────┘           └─────────────────┘
```

## Controls

| Button | Action |
|--------|--------|
| **BOOT** (GPIO0) | Ask the current prompt |
| **BOOT hold** (~0.7s) | Scroll a long reply |
| **IO14** | Cycle canned prompts |

## Flash (PlatformIO)

```bash
cd t-display-s3-agent
cp include/agent_config.example.h include/agent_config.h
# edit Wi‑Fi + AGENT_API_URL in include/agent_config.h
pio run -t upload
pio device monitor
```

`include/agent_config.h` is gitignored. Without it, firmware builds against `agent_config.example.h` placeholders.

### Required `agent_config.h` knobs

| Define | Example |
|--------|---------|
| `WIFI_SSID` / `WIFI_PASSWORD` | home lab SSID |
| `AGENT_API_URL` | `http://192.168.1.76:8000/v1/chat/completions` |
| `AGENT_API_KEY` | empty for local vLLM, or Bearer token |
| `AGENT_MODEL` | model id your server expects |
| `AGENT_NAME` | shown in the header (default `SPARK`) |

## Optional host bridge

Trims replies for the tiny panel and forwards to your real inference server:

```bash
cd t-display-s3-agent
python3 -m venv .venv && source .venv/bin/activate
pip install -r host/requirements.txt
export UPSTREAM_URL=http://192.168.1.76:8000/v1/chat/completions
uvicorn host.bridge:app --host 0.0.0.0 --port 8787
```

Then set on-device `AGENT_API_URL` to `http://<bridge-host>:8787/v1/chat/completions`.

## Hardware notes

- **GPIO15 must be HIGH** before the LCD works (handled in firmware).
- Landscape UI is 320×170 via `setRotation(1)`.
- Battery sense uses GPIO4 (≈2× divider).
- Prefer a USB‑A → USB‑C data cable for flash/serial.

## Layout

```
t-display-s3-agent/
  platformio.ini
  include/          pins, config, UI + HTTP client headers
  src/              main, ui, agent_client
  host/bridge.py    optional OpenAI-compatible proxy
```
