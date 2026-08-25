#pragma once

// Copy to agent_config.h and fill in your secrets.
// cp include/agent_config.example.h include/agent_config.h

#ifndef WIFI_SSID
#define WIFI_SSID "your-wifi-ssid"
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "your-wifi-password"
#endif

// OpenAI-compatible chat completions endpoint
// Examples:
//   http://192.168.1.76:8000/v1/chat/completions   (vLLM on spark-01)
//   https://api.openai.com/v1/chat/completions
#ifndef AGENT_API_URL
#define AGENT_API_URL "http://192.168.1.76:8000/v1/chat/completions"
#endif

#ifndef AGENT_API_KEY
#define AGENT_API_KEY ""
#endif

#ifndef AGENT_MODEL
#define AGENT_MODEL "default"
#endif

#ifndef AGENT_NAME
#define AGENT_NAME "SPARK"
#endif

#ifndef AGENT_SYSTEM_PROMPT
#define AGENT_SYSTEM_PROMPT \
  "You are SPARK, a tiny inference agent on a LILYGO T-Display-S3. " \
  "Reply in under 280 characters. Be concrete and useful."
#endif

// Max tokens returned to the 320×170 UI
#ifndef AGENT_MAX_TOKENS
#define AGENT_MAX_TOKENS 120
#endif

#ifndef AGENT_TEMPERATURE
#define AGENT_TEMPERATURE 0.4
#endif

// WiFi connect timeout (ms)
#ifndef WIFI_TIMEOUT_MS
#define WIFI_TIMEOUT_MS 20000
#endif

// HTTP request timeout (ms)
#ifndef HTTP_TIMEOUT_MS
#define HTTP_TIMEOUT_MS 45000
#endif
