#include "firmware_ui.h"

void markUiDirty() { uiDirty = true; }

void updateStatus(const String &text) {
  statusLine = text;
  markUiDirty();
}

void updateSelectHint() {
  updateStatus((activeField == FIELD_TYPE) ? "select type" : "select color");
}

void beep(MessageTone toneType) {
  unsigned long now = millis();

  if (toneType == TONE_BOOT) {
    tone(BUZZER_PIN, 1700, 120);
    lastBeepMs = now;
    return;
  }

  if (toneType == TONE_DETECT && (now - lastBeepMs) < 160) return;
  if (toneType == TONE_ERROR && (now - lastBeepMs) < 450) return;

  if (toneType == TONE_OK) {
    tone(BUZZER_PIN, 1900, 70);
    lastBeepMs = now;
    return;
  }
  if (toneType == TONE_DETECT) {
    tone(BUZZER_PIN, 1100, 35);
    lastBeepMs = now;
    return;
  }
  tone(BUZZER_PIN, 450, 170);
  lastBeepMs = now;
}

void selectDisplayBus() {
  digitalWrite(RFID_SS_PIN, HIGH);
}

void selectRfidBus() {
  digitalWrite(TFT_CS_PIN, HIGH);
}

void drawCenteredText(const String &text, int16_t y, uint8_t size, uint16_t color) {
  int16_t x1, y1;
  uint16_t w, h;
  tft->setTextSize(size);
  tft->getTextBounds(text.c_str(), 0, y, &x1, &y1, &w, &h);
  int16_t x = UI_CENTER_X - (w / 2);
  tft->setCursor(x, y);
  tft->setTextColor(color);
  tft->print(text);
}

void drawFullyCenteredText(const String &text, uint8_t size, uint16_t color) {
  int16_t x1, y1;
  uint16_t w, h;
  tft->setTextSize(size);
  tft->getTextBounds(text.c_str(), 0, 0, &x1, &y1, &w, &h);
  int16_t cx = UI_CENTER_X - w / 2 - x1;
  int16_t cy = UI_CENTER_Y - h / 2 - y1;
  tft->setCursor(cx, cy);
  tft->setTextColor(color);
  tft->print(text);
}

static void drawActiveFieldMarker() {
  if (activeField == FIELD_TYPE) {
    tft->fillTriangle(UI_ARROW_TIP_X, UI_TYPE_Y + 4 + 5,
                      UI_ARROW_BASE_X, UI_TYPE_Y + 4,
                      UI_ARROW_BASE_X, UI_TYPE_Y + 4 + 10,
                      COLOR_WHITE);
  } else {
    tft->fillTriangle(UI_ARROW_TIP_X, UI_COLOR_Y + 5,
                      UI_ARROW_BASE_X, UI_COLOR_Y,
                      UI_ARROW_BASE_X, UI_COLOR_Y + 10,
                      COLOR_WHITE);
  }
}

static void drawUiRing(uint16_t color) {
  if (color == COLOR_BLACK) {
    tft->fillArc(UI_CENTER_X, UI_CENTER_Y, UI_RING_INNER_R, UI_RING_OUTER_R,
                 0.0f, 360.0f, COLOR_MUTED);
    tft->fillArc(UI_CENTER_X, UI_CENTER_Y, UI_RING_INNER_R + 1, UI_RING_OUTER_R - 1,
                 0.0f, 360.0f, COLOR_BLACK);
    return;
  }

  tft->fillArc(UI_CENTER_X, UI_CENTER_Y, UI_RING_INNER_R, UI_RING_OUTER_R,
               0.0f, 360.0f, color);
}

void drawUiFull() {
  selectDisplayBus();
  tft->fillScreen(COLOR_BLACK);

  drawUiRing(uiRingColor);

  drawCenteredText("GENERIC", UI_GENERIC_Y, 1, COLOR_MUTED);
  drawCenteredText(uiTypeText, UI_TYPE_Y, 3, COLOR_WHITE);
  drawCenteredText(uiColorText, UI_COLOR_Y, 2, COLOR_WHITE);
  drawCenteredText(statusLine, UI_STATUS_Y, 1, COLOR_CYAN);
  if (buttonDiagLine.length() > 0) drawCenteredText(buttonDiagLine, 224, 1, COLOR_MUTED);
  drawActiveFieldMarker();
}

void clearCenteredTextArea(const String &oldText,
                           const String &newText,
                           int16_t y,
                           uint8_t size,
                           uint8_t padX,
                           uint8_t padY) {
  int16_t x1a, y1a, x1b, y1b;
  uint16_t wa, ha, wb, hb;
  tft->setTextSize(size);
  tft->getTextBounds(oldText.c_str(), 0, y, &x1a, &y1a, &wa, &ha);
  tft->getTextBounds(newText.c_str(), 0, y, &x1b, &y1b, &wb, &hb);
  int16_t xa = UI_CENTER_X - (wa / 2);
  int16_t xb = UI_CENTER_X - (wb / 2);

  int16_t left = min(xa, xb) - (int16_t)padX;
  int16_t right = max((int16_t)(xa + wa), (int16_t)(xb + wb)) + (int16_t)padX;
  int16_t top = y - (int16_t)padY;
  int16_t height = max((uint16_t)(ha + (padY * 2)), (uint16_t)(hb + (padY * 2)));

  if (left < 0) left = 0;
  if (right > 239) right = 239;
  if (top < 0) top = 0;
  tft->fillRect(left, top, right - left + 1, height, COLOR_BLACK);
}

void clearCenteredTextLine(const String &text, int16_t y, uint8_t size, uint8_t padX, uint8_t padY) {
  int16_t x1, y1;
  uint16_t w, h;
  tft->setTextSize(size);
  tft->getTextBounds(text.c_str(), 0, y, &x1, &y1, &w, &h);
  int16_t x = UI_CENTER_X - (w / 2);
  int16_t left = x - (int16_t)padX;
  int16_t top = y - (int16_t)padY;
  int16_t width = (int16_t)w + (int16_t)(padX * 2);
  int16_t height = (int16_t)h + (int16_t)(padY * 2);
  if (left < 0) left = 0;
  if (top < 0) top = 0;
  if (left + width > 240) width = 240 - left;
  if (top + height > 240) height = 240 - top;
  if (width > 0 && height > 0) tft->fillRect(left, top, width, height, COLOR_BLACK);
}

void drawTagFocusRing() {
  drawUiRing(tagRingColor);
}

void drawTagFocusUi() {
  selectDisplayBus();
  tft->fillScreen(COLOR_BLACK);
  drawTagFocusRing();

  if (tagBrandText.length() > 0) drawCenteredText(tagBrandText, UI_GENERIC_Y, 1, COLOR_MUTED);

  uint8_t textSize = 3;
  if (tagTypeText.length() <= 4) textSize = 4;
  drawFullyCenteredText(tagTypeText, textSize, COLOR_WHITE);

  if (tagWeightText.length() > 0) drawCenteredText(tagWeightText, UI_WEIGHT_Y, 1, COLOR_MUTED);

  String focusStatus = statusLine;
  if (focusStatus.length() == 0) focusStatus = "hold tag for writing";
  clearCenteredTextLine(focusStatus, UI_STATUS_Y, 1, 2, 1);
  drawCenteredText(focusStatus, UI_STATUS_Y, 1, COLOR_MUTED);
}

void resetCountdownUi() {
  countdownUiPrepared = false;
  countdownLastDeg = 0;
  countdownLastSecs = -1;
}

void drawCountdownBaseUi() {
  selectDisplayBus();
  if (tagNearby && tagProfileReady) {
    tft->fillRect(30, 74, 180, 96, COLOR_BLACK);
  } else {
    tft->fillScreen(COLOR_BLACK);
    drawUiRing(tagRingColor);
  }

  uint8_t textSize = 3;
  if (uiTypeText.length() <= 4) textSize = 4;
  drawFullyCenteredText(uiTypeText, textSize, COLOR_WHITE);

  clearCenteredTextLine("hold tag for writing", UI_STATUS_Y, 1, 2, 1);
  drawCenteredText("hold tag for writing", UI_STATUS_Y, 1, COLOR_MUTED);
  tft->fillRect(70, UI_COUNTDOWN_Y - 1, 100, 12, COLOR_BLACK);

  countdownUiPrepared = true;
  countdownLastDeg = 0;
  countdownLastSecs = -1;
}

void drawTagFocusProgress(float p) {
  if (!countdownUiPrepared) drawCountdownBaseUi();

  selectDisplayBus();

  uint16_t writeColor = kColors[selectedColor].rgb565;
  uint16_t targetDeg = (uint16_t)(p * 360.0f);
  if (targetDeg > 360) targetDeg = 360;
  if (targetDeg > countdownLastDeg) {
    if (writeColor == COLOR_BLACK) {
      tft->fillArc(UI_CENTER_X, UI_CENTER_Y, UI_RING_INNER_R, UI_RING_OUTER_R,
                   (float)countdownLastDeg, (float)targetDeg, COLOR_MUTED);
      tft->fillArc(UI_CENTER_X, UI_CENTER_Y, UI_RING_INNER_R + 1, UI_RING_OUTER_R - 1,
                   (float)countdownLastDeg, (float)targetDeg, COLOR_BLACK);
    } else {
      tft->fillArc(UI_CENTER_X, UI_CENTER_Y, UI_RING_INNER_R, UI_RING_OUTER_R,
                   (float)countdownLastDeg, (float)targetDeg, writeColor);
    }
    countdownLastDeg = targetDeg;
  }

  int secsLeft = (int)((1.0f - p) * TAG_AUTO_WRITE_DURATION_MS / 1000.0f) + 1;
  if (secsLeft < 1) secsLeft = 1;
  if (secsLeft != countdownLastSecs) {
    tft->fillRect(70, UI_COUNTDOWN_Y - 1, 100, 12, COLOR_BLACK);
    drawCenteredText(String(secsLeft) + "...", UI_COUNTDOWN_Y, 1, COLOR_WHITE);
    countdownLastSecs = secsLeft;
  }
}

void renderUiIfNeeded() {
  bool tagFocusMode = tagNearby;
  if (!uiDirty) return;

  static bool firstFrame = true;
  static bool prevTagFocusMode = false;
  static uint16_t prevRingColor = 0;
  static String prevTypeText;
  static String prevColorText;
  static String prevStatus;
  static ActiveField prevField = FIELD_TYPE;

  if (tagFocusMode) {
    if (tagProfileReady) {
      drawTagFocusUi();
    } else {
      selectDisplayBus();
      tft->fillScreen(COLOR_BLACK);
      drawUiRing(COLOR_MUTED);
      drawCenteredText("Reading tag...", UI_CENTER_Y - 4, 1, COLOR_WHITE);
      drawCenteredText("hold steady", UI_STATUS_Y, 1, COLOR_MUTED);
    }
    firstFrame = false;
    prevTagFocusMode = true;
    prevRingColor = uiRingColor;
    prevTypeText = uiTypeText;
    prevColorText = uiColorText;
    prevStatus = statusLine;
    prevField = activeField;
    uiDirty = false;
    return;
  }

  if (firstFrame || prevTagFocusMode || uiRingColor != prevRingColor) {
    drawUiFull();
    firstFrame = false;
    prevTagFocusMode = false;
    prevRingColor = uiRingColor;
    prevTypeText = uiTypeText;
    prevColorText = uiColorText;
    prevStatus = statusLine;
    prevField = activeField;
    uiDirty = false;
    return;
  }

  if (statusLine != prevStatus) {
    drawUiFull();
    prevRingColor = uiRingColor;
    prevTypeText = uiTypeText;
    prevColorText = uiColorText;
    prevStatus = statusLine;
    prevField = activeField;
    prevTagFocusMode = false;
    uiDirty = false;
    return;
  }

  if (activeField != prevField) {
    drawUiFull();
    prevRingColor = uiRingColor;
    prevTypeText = uiTypeText;
    prevColorText = uiColorText;
    prevStatus = statusLine;
    prevField = activeField;
    prevTagFocusMode = false;
    uiDirty = false;
    return;
  }

  selectDisplayBus();

  if (uiTypeText != prevTypeText) {
    clearCenteredTextArea(prevTypeText, uiTypeText, UI_TYPE_Y, 3, 4, 2);
    drawCenteredText(uiTypeText, UI_TYPE_Y, 3, COLOR_WHITE);
    if (activeField == FIELD_TYPE) {
      tft->fillRect(UI_ARROW_BASE_X - 2, UI_TYPE_Y - 1, 16, 14, COLOR_BLACK);
      drawActiveFieldMarker();
    }
  }

  if (uiColorText != prevColorText) {
    clearCenteredTextArea(prevColorText, uiColorText, UI_COLOR_Y, 2, 4, 2);
    drawCenteredText(uiColorText, UI_COLOR_Y, 2, COLOR_WHITE);
    if (activeField == FIELD_COLOR) {
      tft->fillRect(UI_ARROW_BASE_X - 2, UI_COLOR_Y - 1, 16, 14, COLOR_BLACK);
      drawActiveFieldMarker();
    }
  }

  prevRingColor = uiRingColor;
  prevTypeText = uiTypeText;
  prevColorText = uiColorText;
  prevStatus = statusLine;
  prevField = activeField;
  if (buttonDiagLine.length() > 0) drawCenteredText(buttonDiagLine, 224, 1, COLOR_MUTED);
  prevTagFocusMode = false;
  uiDirty = false;
}

void updateButtonDiagnostics() {
  static String prevDiag;
  static unsigned long lastDiagMs = 0;
  const unsigned long now = millis();
  if ((now - lastDiagMs) < 100) return;
  lastDiagMs = now;

  bool rawDown = (digitalRead(BTN_PIN) == LOW);
  String diag = String("BTN ") + (rawDown ? "LOW" : "HIGH") +
                String(" armed=") + (buttonArmed ? "1" : "0") +
                String(" pressed=") + (btnWasDown ? "1" : "0");

  if (diag != prevDiag) {
    prevDiag = diag;
    buttonDiagLine = diag;
    markUiDirty();
    Serial.println(diag);
  }
}
