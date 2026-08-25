#include "ui.h"

namespace {

constexpr uint16_t COL_BG     = 0x0841;  // near-black blue
constexpr uint16_t COL_PANEL  = 0x1082;
constexpr uint16_t COL_ACCENT = 0x07E0;  // green
constexpr uint16_t COL_WARN   = 0xFDA0;  // amber
constexpr uint16_t COL_ERR    = 0xF800;
constexpr uint16_t COL_TEXT   = 0xEF7D;
constexpr uint16_t COL_MUTED  = 0x8410;
constexpr uint16_t COL_LINE   = 0x2945;

const char *stateLabel(AgentState s) {
  switch (s) {
    case AgentState::Boot:           return "BOOT";
    case AgentState::WifiConnecting: return "WIFI";
    case AgentState::Ready:          return "READY";
    case AgentState::Thinking:       return "THINK";
    case AgentState::Speaking:       return "REPLY";
    case AgentState::Error:          return "ERROR";
  }
  return "?";
}

uint16_t stateColor(AgentState s) {
  switch (s) {
    case AgentState::Ready:
    case AgentState::Speaking:
      return COL_ACCENT;
    case AgentState::Thinking:
    case AgentState::WifiConnecting:
    case AgentState::Boot:
      return COL_WARN;
    case AgentState::Error:
      return COL_ERR;
  }
  return COL_MUTED;
}

void drawHeader(Arduino_GFX *gfx, const UiModel &m) {
  gfx->fillRect(0, 0, gfx->width(), 28, COL_PANEL);
  gfx->drawFastHLine(0, 28, gfx->width(), COL_LINE);

  gfx->setTextSize(2);
  gfx->setTextColor(COL_ACCENT);
  gfx->setCursor(6, 6);
  gfx->print(AGENT_NAME);

  gfx->setTextSize(1);
  gfx->setTextColor(stateColor(m.state));
  gfx->setCursor(90, 4);
  gfx->print(stateLabel(m.state));

  gfx->setTextColor(COL_MUTED);
  gfx->setCursor(90, 16);
  if (m.wifiOk) {
    gfx->print("wifi");
  } else {
    gfx->print("offline");
  }

  if (m.batteryV > 0.5f) {
    gfx->setCursor(gfx->width() - 42, 10);
    gfx->printf("%.1fV", m.batteryV);
  }
}

void drawFooter(Arduino_GFX *gfx) {
  const int y = gfx->height() - 16;
  gfx->fillRect(0, y, gfx->width(), 16, COL_PANEL);
  gfx->drawFastHLine(0, y, gfx->width(), COL_LINE);
  gfx->setTextSize(1);
  gfx->setTextColor(COL_MUTED);
  gfx->setCursor(6, y + 4);
  gfx->print("BOOT ask/hold scroll  IO14 next");
}

void drawBody(Arduino_GFX *gfx, const UiModel &m) {
  const int top = 32;
  const int bottom = gfx->height() - 18;
  const int bodyH = bottom - top;
  gfx->fillRect(0, top, gfx->width(), bodyH, COL_BG);

  gfx->setTextSize(1);
  gfx->setTextColor(COL_MUTED);
  gfx->setCursor(6, top);
  gfx->print("Q:");

  gfx->setTextColor(COL_TEXT);
  String q = m.prompt;
  if (q.length() > 48) {
    q = q.substring(0, 45) + "...";
  }
  gfx->setCursor(22, top);
  gfx->print(q);

  gfx->drawFastHLine(6, top + 12, gfx->width() - 12, COL_LINE);

  const String body = (m.state == AgentState::Error && m.status.length())
                          ? m.status
                          : (m.reply.length() ? m.reply : m.status);

  String wrapped = wrapText(body, 52);
  int lineY = top + 18;
  int line = 0;
  int start = 0;
  const int maxVisible = 8;
  int drawn = 0;

  while (start <= (int)wrapped.length() && drawn < maxVisible) {
    int nl = wrapped.indexOf('\n', start);
    if (nl < 0) nl = wrapped.length();
    if (line >= m.scroll) {
      String row = wrapped.substring(start, nl);
      gfx->setCursor(6, lineY);
      if (m.state == AgentState::Error) {
        gfx->setTextColor(COL_ERR);
      } else if (m.state == AgentState::Thinking) {
        gfx->setTextColor(COL_WARN);
      } else {
        gfx->setTextColor(COL_TEXT);
      }
      gfx->print(row);
      lineY += 12;
      drawn++;
    }
    line++;
    start = nl + 1;
    if (nl >= (int)wrapped.length()) break;
  }

  if (m.state == AgentState::Thinking) {
    static uint8_t tick = 0;
    tick = (tick + 1) % 4;
    gfx->setCursor(6, bottom - 14);
    gfx->setTextColor(COL_WARN);
    gfx->print("inferring");
    for (uint8_t i = 0; i < tick; i++) gfx->print('.');
  }
}

}  // namespace

String wrapText(const String &text, int maxCharsPerLine) {
  if (text.length() == 0) return "";
  String out;
  out.reserve(text.length() + 32);
  int col = 0;
  for (size_t i = 0; i < text.length(); i++) {
    char c = text[i];
    if (c == '\r') continue;
    if (c == '\n') {
      out += '\n';
      col = 0;
      continue;
    }
    if (col >= maxCharsPerLine) {
      out += '\n';
      col = 0;
    }
    out += c;
    col++;
  }
  return out;
}

void uiBegin(Arduino_GFX *gfx) {
  gfx->fillScreen(COL_BG);
}

void uiDrawBoot(Arduino_GFX *gfx) {
  gfx->fillScreen(COL_BG);
  gfx->setTextSize(3);
  gfx->setTextColor(COL_ACCENT);
  gfx->setCursor(18, 50);
  gfx->print(AGENT_NAME);

  gfx->setTextSize(1);
  gfx->setTextColor(COL_TEXT);
  gfx->setCursor(18, 90);
  gfx->print("T-Display-S3 inference agent");
  gfx->setCursor(18, 106);
  gfx->setTextColor(COL_MUTED);
  gfx->print("170x320 · ESP32-S3 · WiFi");
}

void uiDraw(Arduino_GFX *gfx, const UiModel &model) {
  drawHeader(gfx, model);
  drawBody(gfx, model);
  drawFooter(gfx);
}
