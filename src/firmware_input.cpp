#include "firmware_input.h"

#include "firmware_ui.h"

static void onShortPressNoTag() {
  if (activeField == FIELD_TYPE) {
    selectedType = (selectedType + 1) % kTypeCount;
    uiTypeText = getSelectableTypeOption(selectedType).name;
  } else {
    selectedColor = (selectedColor + 1) % kColorCount;
    uiColorText = kColors[selectedColor].name;
    uiRingColor = kColors[selectedColor].rgb565;
  }
  updateSelectHint();
}

static void onLongPressNoTag() {
  activeField = (activeField == FIELD_TYPE) ? FIELD_COLOR : FIELD_TYPE;
  updateSelectHint();
}

void initButtonInput() {
  const unsigned long now = millis();
  buttonArmed = false;
  btnWasDown = (digitalRead(BTN_PIN) == LOW);
  btnDownMs = now;
  lastBtnEdgeMs = now;
  btnLongHandled = false;
  consumeButtonRelease = false;

  if (!btnWasDown) {
    buttonArmed = true;
  }
}

void handleButton() {
  const unsigned long now = millis();
  bool down = (digitalRead(BTN_PIN) == LOW);

  if (!buttonArmed) {
    if (down) {
      btnWasDown = true;
      btnDownMs = now;
      lastBtnEdgeMs = now;
      return;
    }

    if (btnWasDown && (now - lastBtnEdgeMs) >= BTN_DEBOUNCE_MS) {
      btnWasDown = false;
      btnLongHandled = false;
      consumeButtonRelease = false;
      buttonArmed = true;
      lastBtnEdgeMs = now;
    }
    return;
  }

  if (down && btnWasDown && !tagNearby && !btnLongHandled && (now - btnDownMs) >= LONG_PRESS_MS) {
    onLongPressNoTag();
    btnLongHandled = true;
    consumeButtonRelease = true;
    return;
  }

  if (down != btnWasDown && (now - lastBtnEdgeMs) >= BTN_DEBOUNCE_MS) {
    lastBtnEdgeMs = now;

    if (down) {
      btnDownMs = now;
      btnWasDown = true;
      btnLongHandled = false;
    } else {
      btnWasDown = false;
      if (consumeButtonRelease) {
        consumeButtonRelease = false;
        btnLongHandled = false;
        return;
      }
      if (!tagNearby) {
        unsigned long heldMs = now - btnDownMs;
        if (!btnLongHandled && heldMs >= SHORT_PRESS_MIN_MS) onShortPressNoTag();
      }
      btnLongHandled = false;
    }
  }
}
