#include "app_state.h"

Arduino_DataBus *displayBus = new Arduino_HWSPI(TFT_DC_PIN, TFT_CS_PIN);
Arduino_GFX *tft = new Arduino_GC9A01(displayBus, TFT_RST_PIN, 0, true);
MFRC522 mfrc522(RFID_SS_PIN, RFID_RST_PIN);
MFRC522::MIFARE_Key key;
MFRC522::MIFARE_Key ekey;
AES aes;

const uint8_t kLegacyDataKey[16] = {
  72, 64, 67, 70, 107, 82, 110, 122,
  64, 75, 65, 116, 66, 74, 112, 50
};

ActiveField activeField = FIELD_TYPE;
uint8_t selectedType = 0;
uint8_t selectedColor = 0;
String statusLine = "Ready";
String uiTypeText = "PETG";
String uiColorText = "Yellow";
String buttonDiagLine = "";
uint16_t uiRingColor = 0xFFE0;
bool uiDirty = true;

bool btnWasDown = false;
bool consumeButtonRelease = false;
bool btnLongHandled = false;
bool buttonArmed = false;
unsigned long btnDownMs = 0;
unsigned long lastBtnEdgeMs = 0;

unsigned long lastTagPollMs = 0;
unsigned long lastTagPresenceCheckMs = 0;
unsigned long lastRfidInitMs = 0;
unsigned long lastUidSeenMs = 0;
unsigned long lastTagDetectMs = 0;
unsigned long tagNearbySinceMs = 0;
String lastUidSeen;
bool rfidOnline = false;
bool tagNearby = false;
bool tagWriteDone = false;
bool tagProfileReady = false;
String tagTypeText;
String tagBrandText;
String tagWeightText;
String tagColorText;
uint16_t tagRingColor = COLOR_WHITE;
unsigned long lastBeepMs = 0;

bool countdownUiPrepared = false;
uint16_t countdownLastDeg = 0;
int countdownLastSecs = -1;
