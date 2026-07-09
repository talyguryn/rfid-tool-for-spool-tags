#if 0
#include <Arduino.h>
#include <SPI.h>
#include <Arduino_GFX_Library.h>
#include <mbedtls/aes.h>
#include "MFRC522/MFRC522.h"
#include "AES/AES.h"

// -----------------------------
// Hardware pins (ESP32)
// -----------------------------
#define RFID_SS_PIN 5
#define RFID_RST_PIN 21
#define RFID_SCK_PIN 18
#define RFID_MISO_PIN 19
#define RFID_MOSI_PIN 23
#define BUZZER_PIN 27
#define BTN_PIN 26

#define TFT_CS_PIN 15
#define TFT_DC_PIN 2
#define TFT_RST_PIN 4

// -----------------------------
// UI timing
// -----------------------------
#define BTN_DEBOUNCE_MS 50
#define SHORT_PRESS_MIN_MS 40
#define LONG_PRESS_MS 650
#define TAG_POLL_MS 40
#define TAG_PRESENCE_CHECK_MS 500
#define REPEAT_UID_COOLDOWN_MS 1200
#define RFID_REINIT_MS 3000
#define TAG_NEARBY_TIMEOUT_MS 8000
#define TAG_AUTO_WRITE_DELAY_MS 1000
#define TAG_AUTO_WRITE_DURATION_MS 3000

// -----------------------------
// Colors and layout
// -----------------------------
#define COLOR_BLACK 0x0000
#define COLOR_WHITE 0xFFFF
#define COLOR_CYAN 0x07FF
#define COLOR_MUTED 0x7BEF

#define UI_CENTER_X 120
#define UI_CENTER_Y 120
#define UI_RING_OUTER_R 115
#define UI_RING_INNER_R 110
#define UI_GENERIC_Y 56
#define UI_TYPE_Y 92
#define UI_COLOR_Y 134
#define UI_STATUS_Y 182
#define UI_WEIGHT_Y 198
#define UI_COUNTDOWN_Y 154
#define UI_ARROW_TIP_X 40
#define UI_ARROW_BASE_X 30

struct PlasticOption {
  const char *name;
  const char *code;
};

struct TypeReadAlias {
  const char *code;
  const char *brand;
  const char *materialType;
  const char *name;
};

struct ColorOption {
  const char *name;
  const char *hex;
  uint16_t rgb565;
};

struct WeightOption {
  const char *name;
  const char *code;
  uint16_t grams;
};

enum ActiveField {
  FIELD_TYPE = 0,
  FIELD_COLOR = 1
};

enum MessageTone {
  TONE_OK,
  TONE_ERROR,
  TONE_BOOT,
  TONE_DETECT
};

const PlasticOption kTypeDb[] = {
  {"PLA", "00001"},
  {"PLA-Silk", "00002"},
  {"PETG", "00003"},
  {"ABS", "00004"},
  {"TPU", "00005"},
  {"PLA-CF", "00006"},
  {"ASA", "00007"},
  {"PA", "00008"},
  {"PA-CF", "00009"},
  {"BVOH", "00010"},
  {"PVA", "00011"},
  {"HIPS", "00012"},
  {"PET-CF", "00013"},
  {"PETG-CF", "00014"},
  {"PA6-CF", "00015"},
  {"PAHT-CF", "00016"},
  {"PPS", "00017"},
  {"PPS-CF", "00018"},
  {"PP", "00019"},
  {"PET", "00020"},
  {"PC", "00021"}
};

// Additional mappings used only while reading existing tags.
// This does not affect selectable on-device options.
// Codes are matched by either full raw code or last 5 chars (e.g. T16001 -> 16001).
const TypeReadAlias kTypeReadMap[] = {
  // Generic materials
  {"00001", "Generic", "PLA", "Generic PLA"},
  {"00002", "Generic", "PLA", "Generic PLA-Silk"},
  {"00003", "Generic", "PETG", "Generic PETG"},
  {"00004", "Generic", "ABS", "Generic ABS"},
  {"00005", "Generic", "TPU", "Generic TPU"},
  {"00006", "Generic", "PLA-CF", "Generic PLA-CF"},
  {"00007", "Generic", "ASA", "Generic ASA"},
  {"00008", "Generic", "PA", "Generic PA"},
  {"00009", "Generic", "PA-CF", "Generic PA-CF"},
  {"00010", "Generic", "BVOH", "Generic BVOH"},
  {"00011", "Generic", "PVA", "Generic PVA"},
  {"00012", "Generic", "HIPS", "Generic HIPS"},
  {"00013", "Generic", "PET-CF", "Generic PET-CF"},
  {"00014", "Generic", "PETG-CF", "Generic PETG-CF"},
  {"00015", "Generic", "PA6-CF", "Generic PA6-CF"},
  {"00016", "Generic", "PAHT-CF", "Generic PAHT-CF"},
  {"00017", "Generic", "PPS", "Generic PPS"},
  {"00018", "Generic", "PPS-CF", "Generic PPS-CF"},
  {"00019", "Generic", "PP", "Generic PP"},
  {"00020", "Generic", "PET", "Generic PET"},
  {"00021", "Generic", "PC", "Generic PC"},
  {"00022", "Generic", "PA-CF", "Generic PA612-CF"},
  {"00023", "Generic", "PA", "Generic Support for PA"},
  {"00024", "Generic", "PLA", "Generic Support for PLA"},
  {"00025", "Generic", "PA-CF", "Generic PA12-CF"},
  {"00026", "Generic", "TPU", "Generic TPU 64D"},
  {"00027", "Generic", "PETG-GF", "Generic PETG-GF"},
  {"00031", "Generic", "PP-CF", "Generic PP-CF"},
  {"00032", "Generic", "PCTG", "Generic PCTG"},
  {"00033", "Generic", "ASA-CF", "Generic ASA-CF"},
  {"00034", "Generic", "PA-GF", "Generic PA6-GF"},

  // eSUN official materials
  {"00035", "eSUN", "PLA", "PLA-LW"},
  {"E1001", "eSUN", "PLA", "PLA+"},

  // Creality official materials
  {"01001", "Creality", "PLA", "Hyper PLA"},
  {"01002", "Creality", "PLA", "Hyper L-W PLA"},
  {"01004", "Creality", "PLA", "Hyper Stardust"},
  {"02001", "Creality", "PLA-CF", "Hyper PLA-CF"},
  {"06002", "Creality", "PETG", "Hyper PETG"},
  {"03001", "Creality", "ABS", "Hyper ABS"},
  {"09002", "Creality", "PLA", "ENDER FAST PLA"},
  {"04001", "Creality", "PLA", "CR-PLA"},
  {"05001", "Creality", "PLA", "CR-Silk"},
  {"06001", "Creality", "PETG", "CR-PETG"},
  {"06003", "Creality", "PETG-CF", "Hyper PETG-CF"},
  {"07001", "Creality", "ABS", "CR-ABS"},
  {"08001", "Creality", "PLA", "Ender-PLA"},
  {"09001", "Creality", "PLA", "EN-PLA+"},
  {"10001", "Creality", "TPU", "HP-TPU"},
  {"11001", "Creality", "PA", "CR-Nylon"},
  {"12002", "Creality", "PA-CF", "Hyper PPA-CF"},
  {"12003", "Creality", "PA-CF", "Hyper PAHT-CF"},
  {"12004", "Creality", "PA612-CF", "Hyper PA612-CF"},
  {"12005", "Creality", "PA6-CF", "Hyper PA6-CF"},
  {"13001", "Creality", "PLA-CF", "CR-PLA Carbon"},
  {"14001", "Creality", "PLA", "CR-PLA Matte"},
  {"15001", "Creality", "PLA", "CR-PLA Fluo"},
  {"16001", "Creality", "TPU", "CR-TPU"},
  {"17001", "Creality", "PLA", "CR-Wood"},
  {"18001", "Creality", "PLA", "HP Ultra PLA"},
  {"19001", "Creality", "ASA", "HP-ASA"},
  {"29001", "Creality", "PLA", "Hyper Marble"},

  // Polymaker official materials
  {"P1001", "Polymaker", "PLA", "Panchroma PLA Satin"},
  {"P1002", "Polymaker", "PLA", "PolySonic PLA Pro"},
  {"P1003", "Polymaker", "PLA", "Panchroma PLA Matte"}
};

// Subset available for on-device selection.
const uint8_t kSelectableTypeDbIdx[] = {0, 1, 2, 3, 4, 6};

// Add new color as: {"Name", "RRGGBB", 0xRGB565}
// Use https://rgbcolorpicker.com/565 to get correct RGB565
const ColorOption kColors[] = {
  {"Yellow", "FEFF01", 0xFFE0},
  {"White",  "FFFFFF", 0xFFFF},
  {"Black",  "000000", 0x0000},
  {"Red",    "EE301A", 0xE904},
  {"Green",  "52D048", 0x4E49},
  {"Blue",   "1200F6", 0x181F},
  {"Orange", "F38E24", 0xFC64},
  {"Gray",   "9C9E9C", 0x9CF3},
  {"Purple", "B700F3", 0xB01E},
  {"Cyan",   "00FEBE", 0x07F7},

  // gold, silver, copper - not actual brand colors but good approximations
  {"Gold",   "FFDB64", 0xFECC},
  {"Silver", "C0C0C0", 0xC618},
  {"Copper", "F08216", 0xEC03},
};

const WeightOption kWeightOptions[] = {
  {"1kg", "0330", 1000},
  {"750g", "0247", 750},
  {"600g", "0198", 600},
  {"500g", "0165", 500},
  {"250g", "0082", 250},
};

const uint8_t kTypeDbCount = sizeof(kTypeDb) / sizeof(kTypeDb[0]);
const uint8_t kTypeCount = sizeof(kSelectableTypeDbIdx) / sizeof(kSelectableTypeDbIdx[0]);
const uint8_t kColorCount = sizeof(kColors) / sizeof(kColors[0]);
const uint8_t kTypeReadMapCount = sizeof(kTypeReadMap) / sizeof(kTypeReadMap[0]);

const PlasticOption &getSelectableTypeOption(uint8_t selectableIdx) {
  if (selectableIdx >= kTypeCount) selectableIdx = 0;
  return kTypeDb[kSelectableTypeDbIdx[selectableIdx]];
}

int8_t hexCharToNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
  if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
  return -1;
}

bool parseTagHexToRgb565(const String &hex7, uint16_t &rgb565Out) {
  if (hex7.length() < 7) return false;

  int8_t n0 = hexCharToNibble(hex7[1]);
  int8_t n1 = hexCharToNibble(hex7[2]);
  int8_t n2 = hexCharToNibble(hex7[3]);
  int8_t n3 = hexCharToNibble(hex7[4]);
  int8_t n4 = hexCharToNibble(hex7[5]);
  int8_t n5 = hexCharToNibble(hex7[6]);
  if (n0 < 0 || n1 < 0 || n2 < 0 || n3 < 0 || n4 < 0 || n5 < 0) return false;

  uint8_t r = (uint8_t)((n0 << 4) | n1);
  uint8_t g = (uint8_t)((n2 << 4) | n3);
  uint8_t b = (uint8_t)((n4 << 4) | n5);

  rgb565Out = (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
  return true;
}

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
uint16_t uiRingColor = 0xFFE0;
bool uiDirty = true;

bool btnWasDown = false;
bool consumeButtonRelease = false;
bool btnLongHandled = false;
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
String tagTypeText = "";
String tagBrandText = "";
String tagWeightText = "";
String tagColorText = "";
uint16_t tagRingColor = COLOR_WHITE;
unsigned long lastBeepMs = 0;

bool countdownUiPrepared = false;
uint16_t countdownLastDeg = 0;
int countdownLastSecs = -1;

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

// Center text both horizontally and vertically around UI_CENTER_X / UI_CENTER_Y.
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

void drawActiveFieldMarker() {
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

void drawUiRing(uint16_t color) {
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
  // If tag focus screen is already visible, keep the ring and refresh only inner text.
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

// Draw tag focus screen with a color progress arc (0.0 - 1.0) filling the ring.
void drawTagFocusProgress(float p) {
  if (!countdownUiPrepared) drawCountdownBaseUi();

  selectDisplayBus();

  uint16_t writeColor = kColors[selectedColor].rgb565;
  uint16_t targetDeg = (uint16_t)(p * 360.0f);
  if (targetDeg > 360) targetDeg = 360;
  if (targetDeg > countdownLastDeg) {
    // Draw only the new arc segment; base ring is static to avoid flicker.
    tft->fillArc(UI_CENTER_X, UI_CENTER_Y, UI_RING_INNER_R, UI_RING_OUTER_R,
                 (float)countdownLastDeg, (float)targetDeg, writeColor);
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
    // Status strip intersects ring at this Y; full redraw avoids black cuts.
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
    // Full redraw avoids ring artifacts around the selector marker.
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
  prevTagFocusMode = false;
  uiDirty = false;
}

bool initRfid() {
  selectRfidBus();
  SPI.begin(RFID_SCK_PIN, RFID_MISO_PIN, RFID_MOSI_PIN, RFID_SS_PIN);
  pinMode(RFID_RST_PIN, OUTPUT);
  digitalWrite(RFID_RST_PIN, LOW);
  delay(2);
  digitalWrite(RFID_RST_PIN, HIGH);
  delay(2);
  mfrc522.PCD_Reset();
  delay(5);
  mfrc522.PCD_Init();
  mfrc522.PCD_SetAntennaGain(MFRC522::RxGain_max);
  mfrc522.PCD_AntennaOn();

  byte version = mfrc522.PCD_ReadRegister(MFRC522::VersionReg);
  if (version == 0x00 || version == 0xFF) {
    rfidOnline = false;
    updateStatus("RFID not found");
    return false;
  }

  for (byte i = 0; i < 6; i++) key.keyByte[i] = 0xFF;

  rfidOnline = true;
  updateStatus("RFID v" + String(version, HEX));
  return true;
}

void createDerivedKeyFromUid() {
  byte uidBuf[16];
  byte outBuf[16];
  byte x = 0;
  for (byte i = 0; i < 16; i++) {
    // Keep legacy ESP32 behavior: derive key from the first 4 UID bytes only.
    if (x >= 4) x = 0;
    uidBuf[i] = mfrc522.uid.uidByte[x++];
  }
  aes.encrypt(0, uidBuf, outBuf);
  for (byte i = 0; i < 6; i++) ekey.keyByte[i] = outBuf[i];
}

bool authenticateBlock(byte block) {
  (void)block;
  const byte authBlock = 7;  // Legacy ESP flow authenticates trailer block for sector 1.

  MFRC522::StatusCode status = (MFRC522::StatusCode)mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A,
    authBlock,
    &key,
    &(mfrc522.uid)
  );
  if (status == MFRC522::STATUS_OK) return true;

  // Legacy fallback: after a failed auth the card goes to HALT.
  // Use WUPA (not REQA) so halted cards respond too.
  mfrc522.PCD_StopCrypto1();
  byte atqa[2];
  byte atqaSize = sizeof(atqa);
  MFRC522::StatusCode wakeResult = mfrc522.PICC_WakeupA(atqa, &atqaSize);
  if (wakeResult != MFRC522::STATUS_OK && wakeResult != MFRC522::STATUS_COLLISION) {
    return false;
  }
  if (!mfrc522.PICC_ReadCardSerial()) {
    return false;
  }

  mfrc522.PCD_StopCrypto1();

  status = (MFRC522::StatusCode)mfrc522.PCD_Authenticate(
    MFRC522::PICC_CMD_MF_AUTH_KEY_A,
    authBlock,
    &ekey,
    &(mfrc522.uid)
  );
  return status == MFRC522::STATUS_OK;
}

bool readCardRaw(uint8_t out[48], String &errorOut) {
  selectRfidBus();
  if (!authenticateBlock(4)) {
    errorOut = "!AUTH";
    return false;
  }

  byte buffer[18];
  uint8_t offset = 0;
  for (byte block = 4; block <= 6; block++) {
    byte size = sizeof(buffer);
    MFRC522::StatusCode status = (MFRC522::StatusCode)mfrc522.MIFARE_Read(block, buffer, &size);
    if (status != MFRC522::STATUS_OK) {
      errorOut = "!READ" + String(block);
      return false;
    }
    memcpy(out + offset, buffer, 16);
    offset += 16;
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  errorOut = "";
  return true;
}

bool decryptLegacyProfile(const uint8_t in[48], uint8_t out[48]) {
  mbedtls_aes_context ctx;
  mbedtls_aes_init(&ctx);
  if (mbedtls_aes_setkey_dec(&ctx, kLegacyDataKey, 128) != 0) {
    mbedtls_aes_free(&ctx);
    return false;
  }

  for (uint8_t i = 0; i < 3; i++) {
    if (mbedtls_aes_crypt_ecb(&ctx, MBEDTLS_AES_DECRYPT, in + (i * 16), out + (i * 16)) != 0) {
      mbedtls_aes_free(&ctx);
      return false;
    }
  }

  mbedtls_aes_free(&ctx);
  return true;
}

bool extractProfileCodes(const uint8_t payload[48], String &typeCode, String &colorHex) {
  if (memcmp(payload, "AB124", 5) != 0) return false;

  typeCode = "";
  colorHex = "";
  for (uint8_t i = 11; i < 17; i++) typeCode += (char)payload[i];
  for (uint8_t i = 17; i < 24; i++) colorHex += (char)payload[i];
  return true;
}

String buildSpoolData() {
  String header = "AB124";
  String vendorId = "0276";
  String profile = "A2";
  String filamentId = "1" + String(getSelectableTypeOption(selectedType).code);
  String color = "#" + String(kColors[selectedColor].hex);
  String filamentLen = String(kWeightOptions[0].code);
  String serialNum = "123456";
  String reserve = "000000";
  String tail = "00000000";
  return header + vendorId + profile + filamentId + color + filamentLen + serialNum + reserve + tail;
}

bool readCardData(String &spoolDataOut) {
  selectRfidBus();
  if (!authenticateBlock(4)) {
    spoolDataOut = "!AUTH";
    return false;
  }

  spoolDataOut = "";
  byte buffer[18];

  for (byte block = 4; block <= 6; block++) {
    byte size = sizeof(buffer);
    MFRC522::StatusCode status = (MFRC522::StatusCode)mfrc522.MIFARE_Read(block, buffer, &size);
    if (status != MFRC522::STATUS_OK) {
      spoolDataOut = "!READ" + String(block);
      return false;
    }
    for (byte i = 0; i < 16; i++) spoolDataOut += (char)buffer[i];
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  return true;
}

bool writeCurrentSelectionToCard() {
  selectRfidBus();
  if (!authenticateBlock(4)) return false;

  String spoolData = buildSpoolData();
  byte blockData[17];
  byte encData[16];
  byte blockId = 4;

  // Keep ESP compatibility: write encrypted blocks with AES(keytype=1).
  for (int i = 0; i < 48; i += 16) {
    memset(blockData, 0, sizeof(blockData));
    spoolData.substring(i, i + 16).getBytes(blockData, 17);
    aes.encrypt(1, blockData, encData);
    MFRC522::StatusCode status = (MFRC522::StatusCode)mfrc522.MIFARE_Write(blockId, encData, 16);
    if (status != MFRC522::STATUS_OK) return false;
    blockId++;
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  return true;
}

String typeNameFromCode(const String &code6) {
  if (code6.length() < 5) return "";
  String upperCode = code6;
  upperCode.toUpperCase();
  String code5 = (upperCode.length() >= 6) ? upperCode.substring(upperCode.length() - 5) : upperCode;

  for (uint8_t i = 0; i < kTypeDbCount; i++) {
    if (code5 == kTypeDb[i].code) return kTypeDb[i].name;
  }

  for (uint8_t i = 0; i < kTypeReadMapCount; i++) {
    if (upperCode == kTypeReadMap[i].code || code5 == kTypeReadMap[i].code) {
      return kTypeReadMap[i].name;
    }
  }

  return "";
}

String brandNameFromCode(const String &code6) {
  if (code6.length() < 5) return "";
  String upperCode = code6;
  upperCode.toUpperCase();
  String code5 = (upperCode.length() >= 6) ? upperCode.substring(upperCode.length() - 5) : upperCode;

  for (uint8_t i = 0; i < kTypeReadMapCount; i++) {
    if (upperCode == kTypeReadMap[i].code || code5 == kTypeReadMap[i].code) {
      return kTypeReadMap[i].brand;
    }
  }

  for (uint8_t i = 0; i < kTypeDbCount; i++) {
    if (code5 == kTypeDb[i].code) return "Generic";
  }
  return "";
}

int8_t typeIndexFromCode(const String &code6) {
  if (code6.length() < 5) return -1;
  String upperCode = code6;
  upperCode.toUpperCase();
  String code5 = (upperCode.length() >= 6) ? upperCode.substring(upperCode.length() - 5) : upperCode;
  for (uint8_t i = 0; i < kTypeDbCount; i++) {
    if (code5 == kTypeDb[i].code) return (int8_t)i;
  }
  return -1;
}

String colorNameFromHex(const String &hex7) {
  if (hex7.length() < 7) return "UNKNOWN";
  String hex = hex7.substring(1, 7);
  hex.toUpperCase();
  for (uint8_t i = 0; i < kColorCount; i++) {
    String c = kColors[i].hex;
    c.toUpperCase();
    if (hex == c) return kColors[i].name;
  }
  return "CUSTOM";
}

int8_t colorIndexFromHex(const String &hex7) {
  if (hex7.length() < 7) return -1;
  String hex = hex7.substring(1, 7);
  hex.toUpperCase();
  for (uint8_t i = 0; i < kColorCount; i++) {
    String c = kColors[i].hex;
    c.toUpperCase();
    if (hex == c) return (int8_t)i;
  }
  return -1;
}

void applyTagToUi(const String &typeCode, const String &colorHex) {
  int8_t typeIdx = typeIndexFromCode(typeCode);
  int8_t colorIdx = colorIndexFromHex(colorHex);
  String resolvedTypeName = typeNameFromCode(typeCode);
  tagBrandText = brandNameFromCode(typeCode);
  tagWeightText = "1 kg";

  // Store tag data in separate vars — does NOT affect selectedType/selectedColor.
  if (resolvedTypeName.length() > 0) {
    tagTypeText = resolvedTypeName;
  } else if (typeIdx >= 0) {
    tagTypeText = kTypeDb[typeIdx].name;
  } else {
    tagTypeText = typeCode;
  }

  if (colorIdx >= 0) {
    tagColorText = kColors[colorIdx].name;
  } else {
    tagColorText = "#" + colorHex.substring(1, 7);
  }

  uint16_t rgb565;
  if (parseTagHexToRgb565(colorHex, rgb565)) {
    tagRingColor = rgb565;
  } else if (colorIdx >= 0) {
    tagRingColor = kColors[colorIdx].rgb565;
  } else {
    tagRingColor = COLOR_WHITE;
  }
}

String getUidHex() {
  String uid;
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(mfrc522.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  return uid;
}

// Called when no tag is nearby: short press cycles the active selection.
void onShortPressNoTag() {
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

// Called when no tag is nearby: long press toggles the active field.
void onLongPressNoTag() {
  activeField = (activeField == FIELD_TYPE) ? FIELD_COLOR : FIELD_TYPE;
  updateSelectHint();
}

// Wake the halted card with WUPA and write the current selection.
void writeToTagNow() {
  selectRfidBus();
  mfrc522.PCD_StopCrypto1();
  byte atqa[2];
  byte atqaSize = sizeof(atqa);
  MFRC522::StatusCode ws = mfrc522.PICC_WakeupA(atqa, &atqaSize);
  selectDisplayBus();
  drawTagFocusRing();
  clearCenteredTextLine("hold tag for writing", UI_STATUS_Y, 1, 2, 1);
  if (ws != MFRC522::STATUS_OK && ws != MFRC522::STATUS_COLLISION) {
    lastTagDetectMs = 0;
    drawCenteredText("Tag removed", UI_STATUS_Y, 1, COLOR_MUTED);
    beep(TONE_ERROR);
    return;
  }
  selectRfidBus();
  if (!mfrc522.PICC_ReadCardSerial()) {
    lastTagDetectMs = 0;
    selectDisplayBus();
    drawCenteredText("Tag removed", UI_STATUS_Y, 1, COLOR_MUTED);
    beep(TONE_ERROR);
    return;
  }
  createDerivedKeyFromUid();
  if (writeCurrentSelectionToCard()) {
    // Show updated profile values after a successful write.
    tagBrandText = "Generic";
    tagTypeText = uiTypeText;
    tagWeightText = "1 kg";
    tagColorText = uiColorText;
    tagRingColor = kColors[selectedColor].rgb565;

    selectDisplayBus();
    tft->fillScreen(COLOR_BLACK);
    drawTagFocusRing();
    uint8_t textSize = 3;
    if (tagTypeText.length() <= 4) textSize = 4;
    drawFullyCenteredText(tagTypeText, textSize, COLOR_WHITE);
    clearCenteredTextLine("Written!", UI_STATUS_Y, 1, 2, 1);
    drawCenteredText("Written!", UI_STATUS_Y, 1, COLOR_WHITE);
    beep(TONE_OK);
  } else {
    selectDisplayBus();
    drawCenteredText("Write failed", UI_STATUS_Y, 1, COLOR_MUTED);
    beep(TONE_ERROR);
  }
}

void handleButton() {
  const unsigned long now = millis();
  bool down = (digitalRead(BTN_PIN) == LOW);

  // Immediate long-press handling while the button is still held.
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
      // Writing is automatic (tag presence timer); button only changes settings.
      if (!tagNearby) {
        unsigned long heldMs = now - btnDownMs;
        if (!btnLongHandled && heldMs >= SHORT_PRESS_MIN_MS) onShortPressNoTag();
      }
      btnLongHandled = false;
    }
  }
}

void clearTagPresence() {
  tagNearby = false;
  tagWriteDone = false;
  tagProfileReady = false;
  lastTagDetectMs = 0;
  tagNearbySinceMs = 0;
  lastUidSeen = "";
  resetCountdownUi();
  updateSelectHint();
  markUiDirty();
}

void refreshTagPresence() {
  if (!tagNearby || !rfidOnline) return;

  const unsigned long now = millis();
  if (now - lastTagPresenceCheckMs < TAG_PRESENCE_CHECK_MS) return;
  lastTagPresenceCheckMs = now;

  selectRfidBus();
  mfrc522.PCD_StopCrypto1();

  byte atqa[2];
  byte atqaSize = sizeof(atqa);
  MFRC522::StatusCode ws = mfrc522.PICC_WakeupA(atqa, &atqaSize);
  if (ws != MFRC522::STATUS_OK && ws != MFRC522::STATUS_COLLISION) {
    clearTagPresence();
    return;
  }

  if (!mfrc522.PICC_ReadCardSerial()) {
    clearTagPresence();
    return;
  }

  String uid = getUidHex();
  if (uid == lastUidSeen || lastUidSeen.length() == 0) {
    lastTagDetectMs = now;
  } else {
    // Different tag entered field; let pollCard process it as a new card.
    lastTagDetectMs = now;
    lastUidSeen = uid;
    lastUidSeenMs = 0;
  }
}

void pollCard() {
  const unsigned long now = millis();

  if (!rfidOnline && (now - lastRfidInitMs) >= RFID_REINIT_MS) {
    lastRfidInitMs = now;
    initRfid();
  }
  if (!rfidOnline) return;

  if (now - lastTagPollMs < TAG_POLL_MS) return;
  lastTagPollMs = now;

  selectRfidBus();

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) {
    updateStatus("Tag seen, UID fail");
    beep(TONE_ERROR);
    return;
  }

  MFRC522::PICC_Type piccType = mfrc522.PICC_GetType(mfrc522.uid.sak);
  if (piccType != MFRC522::PICC_TYPE_MIFARE_MINI &&
      piccType != MFRC522::PICC_TYPE_MIFARE_1K &&
      piccType != MFRC522::PICC_TYPE_MIFARE_4K) {
    updateStatus("Type not classic");
    beep(TONE_ERROR);
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
    return;
  }

  String uid = getUidHex();

  // Every time we see this card, extend the "nearby" window.
  lastTagDetectMs = now;

  // Skip re-reading profile data during cooldown.
  if (uid == lastUidSeen && (now - lastUidSeenMs) < REPEAT_UID_COOLDOWN_MS) {
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
    return;
  }
  lastUidSeen = uid;
  lastUidSeenMs = now;
  tagProfileReady = false;
  tagNearbySinceMs = 0;
  resetCountdownUi();

  createDerivedKeyFromUid();
  beep(TONE_DETECT);

  uint8_t raw[48];
  String readErr;
  if (readCardRaw(raw, readErr)) {
    String typeCode;
    String colorHex;
    bool ok = extractProfileCodes(raw, typeCode, colorHex);

    if (!ok) {
      uint8_t plain[48];
      if (decryptLegacyProfile(raw, plain)) {
        ok = extractProfileCodes(plain, typeCode, colorHex);
      }
    }

    if (ok) {
      applyTagToUi(typeCode, colorHex);
      tagProfileReady = true;
      tagNearby = true;
      tagWriteDone = false;
      tagNearbySinceMs = now;
      resetCountdownUi();
      // updateStatus("Tag detected");
      updateStatus("");
      markUiDirty();
      beep(TONE_OK);
    } else {
      // Tag is valid and readable, but has no recognized CFS payload yet.
      // Treat it as blank and start the write timer flow.
      tagBrandText = "";
      tagTypeText = "BLANK";
      tagWeightText = "";
      tagColorText = "";
      // use black ring for blank tags to make the colorless UI more distinct from valid tags with black color.
      tagRingColor = kColors[2].rgb565;
      tagProfileReady = true;
      tagNearby = true;
      tagWriteDone = false;
      tagNearbySinceMs = now;
      resetCountdownUi();
      updateStatus("Blank tag detected");
      markUiDirty();
      beep(TONE_DETECT);
    }
  } else {
    tagProfileReady = false;
    tagNearbySinceMs = 0;
    if (readErr == "!AUTH") updateStatus("Auth failed");
    else if (readErr.startsWith("!READ")) updateStatus("Read block fail");
    else updateStatus("Tag seen, read fail");
    beep(TONE_ERROR);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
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

  initButtonInput();

  updateStatus("Booting...");
  renderUiIfNeeded();

  lastRfidInitMs = millis();
  initRfid();

  beep(TONE_BOOT);
  if (rfidOnline) updateSelectHint();
}

void loop() {
  const unsigned long now = millis();

  updateButtonDiagnostics();
  refreshTagPresence();

  // Keep tagNearby in sync with the last-seen timestamp.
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

  // Use fresh time after RFID polling to avoid underflow when pollCard()
  // updates tagNearbySinceMs later than the loop's initial timestamp.
  const unsigned long nowAfterPoll = millis();

  // Auto-write: after TAG_AUTO_WRITE_DELAY_MS of presence, fill arc for
  // TAG_AUTO_WRITE_DURATION_MS, then write settings to the card.
  if (tagNearby && tagProfileReady && !tagWriteDone) {
    if (tagNearbySinceMs == 0) tagNearbySinceMs = nowAfterPoll;
    unsigned long elapsed = nowAfterPoll - tagNearbySinceMs;
    const unsigned long writeAt = TAG_AUTO_WRITE_DELAY_MS + TAG_AUTO_WRITE_DURATION_MS;

    if (elapsed >= writeAt) {
      writeToTagNow();
      tagWriteDone = true;
    } else if (elapsed >= TAG_AUTO_WRITE_DELAY_MS) {
      // Arc phase: draw directly to avoid flicker from renderUiIfNeeded.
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
      return;  // skip renderUiIfNeeded during arc phase
    }
  }

  renderUiIfNeeded();
}
#endif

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
