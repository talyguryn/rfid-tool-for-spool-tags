#include <Arduino.h>

#include "app_constants.h"
#include "app_state.h"
#include "firmware_input.h"
#include "firmware_rfid.h"
#include "firmware_ui.h"

void setup() {
  Serial.begin(115200);
  delay(120);
  Serial.println("[BOOT] Serial monitor online");

  pinMode(BTN_PIN, INPUT_PULLUP);
  initButtonInput();
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(RFID_SS_PIN, OUTPUT);
  pinMode(RFID_RST_PIN, OUTPUT);
  pinMode(TFT_CS_PIN, OUTPUT);
  digitalWrite(RFID_SS_PIN, HIGH);
  digitalWrite(RFID_RST_PIN, HIGH);
  digitalWrite(TFT_CS_PIN, HIGH);

  SPI.begin(RFID_SCK_PIN, RFID_MISO_PIN, RFID_MOSI_PIN, RFID_SS_PIN);

  selectDisplayBus();
  tft->begin();
  tft->setRotation(0);
  tft->fillScreen(COLOR_BLACK);
  drawCenteredText("ESP MODE", 110, 2, COLOR_WHITE);
  delay(70);

  uiTypeText = getSelectableTypeOption(selectedType).name;
  uiColorText = kColors[selectedColor].name;
  uiRingColor = kColors[selectedColor].rgb565;

  updateStatus("Booting...");
  renderUiIfNeeded();

  lastRfidInitMs = millis();
  initRfid();

  beep(TONE_BOOT);
  if (rfidOnline) updateSelectHint();
}

void loop() {
  const unsigned long now = millis();

  refreshTagPresence();

  bool newNearby = (lastTagDetectMs > 0) && ((now - lastTagDetectMs) < TAG_NEARBY_TIMEOUT_MS);
  if (newNearby != tagNearby) {
    tagNearby = newNearby;
    if (!tagNearby) {
      tagWriteDone = false;
      tagProfileReady = false;
      tagNearbySinceMs = 0;
      resetCountdownUi();
    }
    markUiDirty();
  }

  handleButton();
  pollCard();

  const unsigned long nowAfterPoll = millis();

  if (tagNearby && tagProfileReady && !tagWriteDone) {
    if (tagNearbySinceMs == 0) tagNearbySinceMs = nowAfterPoll;
    unsigned long elapsed = nowAfterPoll - tagNearbySinceMs;
    const unsigned long writeAt = TAG_AUTO_WRITE_DELAY_MS + TAG_AUTO_WRITE_DURATION_MS;

    if (elapsed >= writeAt) {
      writeToTagNow();
      tagWriteDone = true;
    } else if (elapsed >= TAG_AUTO_WRITE_DELAY_MS) {
      if (uiDirty) {
        drawCountdownBaseUi();
        uiDirty = false;
      }
      static unsigned long lastArcMs = 0;
      if (nowAfterPoll - lastArcMs >= 80) {
        lastArcMs = nowAfterPoll;
        float p = (float)(elapsed - TAG_AUTO_WRITE_DELAY_MS) / (float)TAG_AUTO_WRITE_DURATION_MS;
        drawTagFocusProgress(p);
      }
      return;
    }
  }

  renderUiIfNeeded();
}
