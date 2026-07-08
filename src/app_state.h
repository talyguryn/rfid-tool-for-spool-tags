#pragma once

#include <Arduino.h>
#include <Arduino_GFX_Library.h>

#include "AES/AES.h"
#include "MFRC522/MFRC522.h"
#include "app_constants.h"

extern Arduino_DataBus *displayBus;
extern Arduino_GFX *tft;
extern MFRC522 mfrc522;
extern MFRC522::MIFARE_Key key;
extern MFRC522::MIFARE_Key ekey;
extern AES aes;

extern const uint8_t kLegacyDataKey[16];

extern ActiveField activeField;
extern uint8_t selectedType;
extern uint8_t selectedColor;
extern String statusLine;
extern String uiTypeText;
extern String uiColorText;
extern String buttonDiagLine;
extern uint16_t uiRingColor;
extern bool uiDirty;

extern bool btnWasDown;
extern bool consumeButtonRelease;
extern bool btnLongHandled;
extern bool buttonArmed;
extern unsigned long btnDownMs;
extern unsigned long lastBtnEdgeMs;

extern unsigned long lastTagPollMs;
extern unsigned long lastTagPresenceCheckMs;
extern unsigned long lastRfidInitMs;
extern unsigned long lastUidSeenMs;
extern unsigned long lastTagDetectMs;
extern unsigned long tagNearbySinceMs;
extern String lastUidSeen;
extern bool rfidOnline;
extern bool tagNearby;
extern bool tagWriteDone;
extern bool tagProfileReady;
extern String tagTypeText;
extern String tagBrandText;
extern String tagWeightText;
extern String tagColorText;
extern uint16_t tagRingColor;
extern unsigned long lastBeepMs;

extern bool countdownUiPrepared;
extern uint16_t countdownLastDeg;
extern int countdownLastSecs;
