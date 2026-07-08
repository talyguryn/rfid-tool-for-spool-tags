#pragma once

#include "app_state.h"

void markUiDirty();
void updateStatus(const String &text);
void updateSelectHint();
void beep(MessageTone toneType);
void selectDisplayBus();
void selectRfidBus();
void drawUiFull();
void drawTagFocusRing();
void drawTagFocusUi();
void resetCountdownUi();
void drawCountdownBaseUi();
void drawTagFocusProgress(float p);
void renderUiIfNeeded();
void drawCenteredText(const String &text, int16_t y, uint8_t size, uint16_t color);
void drawFullyCenteredText(const String &text, uint8_t size, uint16_t color);
void clearCenteredTextLine(const String &text, int16_t y, uint8_t size, uint8_t padX, uint8_t padY);
void updateButtonDiagnostics();
