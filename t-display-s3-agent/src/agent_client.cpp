#include "agent_client.h"
#include "pins.h"
#include "secrets.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

bool wifiConnect(const char *ssid, const char *password, uint32_t timeoutMs) {
  if (WiFi.status() == WL_CONNECTED) return true;

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(ssid, password);

  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (millis() - start > timeoutMs) return false;
    delay(200);
  }
  return true;
}

float readBatteryVolts() {
  // T-Display-S3 battery ADC on GPIO4 with ~2× divider
  const int raw = analogRead(PIN_BAT_ADC);
  const float v = (raw / 4095.0f) * 3.3f * 2.0f;
  return v;
}

static bool isHttps(const String &url) {
  return url.startsWith("https://");
}

AgentResult agentChat(const String &userPrompt) {
  AgentResult result;
  const uint32_t t0 = millis();

  if (WiFi.status() != WL_CONNECTED) {
    result.error = "WiFi not connected";
    return result;
  }

  JsonDocument req;
  req["model"] = AGENT_MODEL;
  req["temperature"] = AGENT_TEMPERATURE;
  req["max_tokens"] = AGENT_MAX_TOKENS;
  JsonArray messages = req["messages"].to<JsonArray>();
  JsonObject sys = messages.add<JsonObject>();
  sys["role"] = "system";
  sys["content"] = AGENT_SYSTEM_PROMPT;
  JsonObject user = messages.add<JsonObject>();
  user["role"] = "user";
  user["content"] = userPrompt;

  String body;
  serializeJson(req, body);

  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  http.setConnectTimeout(10000);

  WiFiClientSecure secure;
  WiFiClient plain;
  bool begun = false;

  if (isHttps(AGENT_API_URL)) {
    secure.setInsecure();  // lab / self-signed friendly
    begun = http.begin(secure, AGENT_API_URL);
  } else {
    begun = http.begin(plain, AGENT_API_URL);
  }

  if (!begun) {
    result.error = "HTTP begin failed";
    return result;
  }

  http.addHeader("Content-Type", "application/json");
  if (strlen(AGENT_API_KEY) > 0) {
    String auth = "Bearer ";
    auth += AGENT_API_KEY;
    http.addHeader("Authorization", auth);
  }

  const int code = http.POST(body);
  result.httpCode = code;
  result.latencyMs = millis() - t0;

  if (code <= 0) {
    result.error = http.errorToString(code);
    http.end();
    return result;
  }

  String payload = http.getString();
  http.end();

  if (code < 200 || code >= 300) {
    result.error = "HTTP " + String(code) + ": " + payload.substring(0, 120);
    return result;
  }

  JsonDocument res;
  const DeserializationError err = deserializeJson(res, payload);
  if (err) {
    result.error = String("JSON: ") + err.c_str();
    return result;
  }

  const char *content = res["choices"][0]["message"]["content"];
  if (!content) {
    // Some servers stream-style fields or use "text"
    content = res["choices"][0]["text"];
  }
  if (!content) {
    result.error = "No content in response";
    return result;
  }

  result.ok = true;
  result.content = String(content);
  result.content.trim();
  return result;
}
