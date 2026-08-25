#pragma once

#include <Arduino.h>

struct AgentResult {
  bool ok = false;
  String content;
  String error;
  int httpCode = 0;
  uint32_t latencyMs = 0;
};

bool wifiConnect(const char *ssid, const char *password, uint32_t timeoutMs);
AgentResult agentChat(const String &userPrompt);
float readBatteryVolts();
