#pragma once

#include <Arduino.h>
#include <Arduino_GFX_Library.h>

#include "secrets.h"

enum class AgentState : uint8_t {
  Boot,
  WifiConnecting,
  Ready,
  Thinking,
  Speaking,
  Error,
};

struct UiModel {
  AgentState state = AgentState::Boot;
  String status;
  String prompt;
  String reply;
  int scroll = 0;
  int promptIndex = 0;
  float batteryV = 0.0f;
  bool wifiOk = false;
};

void uiBegin(Arduino_GFX *gfx);
void uiDraw(Arduino_GFX *gfx, const UiModel &model);
void uiDrawBoot(Arduino_GFX *gfx);
String wrapText(const String &text, int maxCharsPerLine);
