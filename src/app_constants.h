#pragma once

#include <Arduino.h>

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

#define RFID_SS_PIN 5
#define RFID_RST_PIN 21
#define RFID_SCK_PIN 18
#define RFID_MISO_PIN 19
#define RFID_MOSI_PIN 23
#define BUZZER_PIN 27
#define BTN_PIN 33

#define TFT_CS_PIN 15
#define TFT_DC_PIN 2
#define TFT_RST_PIN 4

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

extern const PlasticOption kTypeDb[];
extern const TypeReadAlias kTypeReadMap[];
extern const uint8_t kSelectableTypeDbIdx[];
extern const ColorOption kColors[];
extern const WeightOption kWeightOptions[];
extern const uint8_t kTypeDbCount;
extern const uint8_t kTypeCount;
extern const uint8_t kColorCount;
extern const uint8_t kTypeReadMapCount;

const PlasticOption &getSelectableTypeOption(uint8_t selectableIdx);
int8_t hexCharToNibble(char c);
bool parseTagHexToRgb565(const String &hex7, uint16_t &rgb565Out);
String typeNameFromCode(const String &code6);
String brandNameFromCode(const String &code6);
int8_t typeIndexFromCode(const String &code6);
String colorNameFromHex(const String &hex7);
int8_t colorIndexFromHex(const String &hex7);
