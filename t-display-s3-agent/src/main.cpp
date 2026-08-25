#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <WiFi.h>

#include "agent_client.h"
#include "pins.h"
#include "secrets.h"
#include "ui.h"

namespace {

Arduino_DataBus *bus = new Arduino_ESP32PAR8Q(
    PIN_LCD_DC, PIN_LCD_CS, PIN_LCD_WR, PIN_LCD_RD,
    PIN_LCD_D0, PIN_LCD_D1, PIN_LCD_D2, PIN_LCD_D3,
    PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7);

Arduino_GFX *gfx = new Arduino_ST7789(
    bus, PIN_LCD_RST, 0 /* rotation */, true /* IPS */,
    LCD_WIDTH, LCD_HEIGHT,
    35 /* col offset 1 */, 0 /* row offset 1 */,
    35 /* col offset 2 */, 0 /* row offset 2 */);

UiModel model;

const char *kPrompts[] = {
    "Summarize what inference engineering optimizes for in one sentence.",
    "What is KV cache and why does it matter for TTFT?",
    "Give one practical tip to raise GPU utilization on a vLLM server.",
    "Explain continuous batching like I'm flashing an ESP32.",
    "Status check: invent a short healthy cluster report for spark-01.",
};
constexpr int kPromptCount = sizeof(kPrompts) / sizeof(kPrompts[0]);

bool bootWasDown = false;
bool userWasDown = false;
uint32_t lastBootMs = 0;
uint32_t lastUserMs = 0;
uint32_t lastUiMs = 0;
uint32_t bootDownAt = 0;

void powerOnDisplay() {
  pinMode(PIN_LCD_POWER, OUTPUT);
  digitalWrite(PIN_LCD_POWER, HIGH);
  delay(20);
  pinMode(PIN_LCD_BL, OUTPUT);
  digitalWrite(PIN_LCD_BL, HIGH);
}

void refreshBattery() {
  model.batteryV = readBatteryVolts();
}

void setPrompt(int idx) {
  model.promptIndex = (idx % kPromptCount + kPromptCount) % kPromptCount;
  model.prompt = kPrompts[model.promptIndex];
  model.scroll = 0;
}

void askAgent() {
  if (model.state == AgentState::Thinking) return;
  if (!model.wifiOk) {
    model.state = AgentState::Error;
    model.status = "WiFi offline — cannot ask";
    uiDraw(gfx, model);
    return;
  }

  model.state = AgentState::Thinking;
  model.status = "Calling inference API...";
  model.reply = "";
  model.scroll = 0;
  uiDraw(gfx, model);

  AgentResult r = agentChat(model.prompt);
  if (r.ok) {
    model.state = AgentState::Speaking;
    model.reply = r.content;
    model.status = String(r.latencyMs) + " ms · HTTP " + String(r.httpCode);
  } else {
    model.state = AgentState::Error;
    model.status = r.error.length() ? r.error : "Request failed";
    model.reply = "";
  }
  uiDraw(gfx, model);
}

void handleButtons() {
  const bool bootDown = digitalRead(PIN_BTN_BOOT) == LOW;
  const bool userDown = digitalRead(PIN_BTN_USER) == LOW;
  const uint32_t now = millis();

  // BOOT: short press = ask; hold >700ms while speaking = scroll
  if (bootDown && !bootWasDown) {
    bootDownAt = now;
  }
  if (!bootDown && bootWasDown && (now - lastBootMs > 250)) {
    lastBootMs = now;
    const uint32_t held = now - bootDownAt;
    if (held >= 700 &&
        (model.state == AgentState::Speaking || model.state == AgentState::Error)) {
      model.scroll += 4;
      uiDraw(gfx, model);
    } else if (model.state != AgentState::Thinking &&
               model.state != AgentState::WifiConnecting &&
               model.state != AgentState::Boot) {
      askAgent();
    }
  }
  bootWasDown = bootDown;

  // IO14: next canned prompt
  if (userDown && !userWasDown && (now - lastUserMs > 250)) {
    lastUserMs = now;
    if (model.state == AgentState::Thinking) {
      // ignore while in flight
    } else {
      setPrompt(model.promptIndex + 1);
      model.state = AgentState::Ready;
      model.status =
          "Prompt " + String(model.promptIndex + 1) + "/" + String(kPromptCount);
      model.reply = "";
      uiDraw(gfx, model);
    }
  }
  userWasDown = userDown;
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== T-Display-S3 Inference Agent ===");

  pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
  pinMode(PIN_BTN_USER, INPUT_PULLUP);
  analogReadResolution(12);

  powerOnDisplay();

  if (!gfx->begin()) {
    Serial.println("Display begin failed");
  }
  gfx->setRotation(1);  // landscape 320×170
  uiBegin(gfx);
  uiDrawBoot(gfx);
  delay(900);

  model.state = AgentState::WifiConnecting;
  model.status = String("Connecting to ") + WIFI_SSID;
  setPrompt(0);
  refreshBattery();
  uiDraw(gfx, model);

  model.wifiOk = wifiConnect(WIFI_SSID, WIFI_PASSWORD, WIFI_TIMEOUT_MS);
  if (model.wifiOk) {
    Serial.printf("WiFi OK · IP %s\n", WiFi.localIP().toString().c_str());
    model.state = AgentState::Ready;
    model.status = String("IP ") + WiFi.localIP().toString() + " · BOOT to ask";
  } else {
    Serial.println("WiFi failed");
    model.state = AgentState::Error;
    model.status = "WiFi failed — check agent_config.h";
  }
  refreshBattery();
  uiDraw(gfx, model);
}

void loop() {
  handleButtons();

  if (millis() - lastUiMs > 2000) {
    lastUiMs = millis();
    refreshBattery();
    model.wifiOk = WiFi.status() == WL_CONNECTED;
    if (model.state != AgentState::Thinking) {
      uiDraw(gfx, model);
    }
  }

  delay(20);
}
