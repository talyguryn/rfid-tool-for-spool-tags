#include "app_constants.h"

// This file defines the constants and lookup tables for the application, including plastic types, colors, and weights. It also provides utility functions to map codes to human-readable names and to convert color codes to RGB565 format.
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

// This is a mapping of type codes to their corresponding brand, material type, and name. It is used to resolve the type information when reading from RFID tags. The `kTypeReadMap` array contains entries for various types of filaments, including generic types and specific brands like Creality, eSUN, and Polymaker. Each entry consists of a code, brand, material type, and a human-readable name.
const TypeReadAlias kTypeReadMap[] = {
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
  {"00035", "Generic", "PLA", "PLA-LW"},
  {"E1001", "eSUN", "PLA", "PLA+"},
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
  {"P1001", "Polymaker", "PLA", "Panchroma PLA Satin"},
  {"P1002", "Polymaker", "PLA", "PolySonic PLA Pro"},
  {"P1003", "Polymaker", "PLA", "Panchroma PLA Matte"}
};

// List of selectable types for the user to choose from in the app. This is a subset of kTypeDb, and the index is used to map to the full kTypeDb.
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
  {"Gold",   "FFDB64", 0xFECC},
  {"Silver", "C0C0C0", 0xC618},
  {"Copper", "F08216", 0xEC03}
};

// List of selectable weights for the user to choose from in the app. Each weight option has a name, a code, and a weight in grams. The code is used to write to RFID tags, and the weight is used for display purposes.
const WeightOption kWeightOptions[] = {
  {"1kg", "0330", 1000},
  {"750g", "0247", 750},
  {"600g", "0198", 600},
  {"500g", "0165", 500},
  {"250g", "0082", 250}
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

String typeNameFromCode(const String &code6) {
  if (code6.length() < 5) return "";
  String upperCode = code6;
  upperCode.toUpperCase();
  String code5 = (upperCode.length() >= 6) ? upperCode.substring(upperCode.length() - 5) : upperCode;

  auto trimGenericPrefix = [](const char *name) {
    String resolved = name;
    if (resolved.startsWith("Generic ")) return resolved.substring(8);
    return resolved;
  };

  for (uint8_t i = 0; i < kTypeDbCount; i++) {
    if (code5 == kTypeDb[i].code) return kTypeDb[i].name;
  }

  for (uint8_t i = 0; i < kTypeReadMapCount; i++) {
    if (upperCode == kTypeReadMap[i].code || code5 == kTypeReadMap[i].code) {
      return trimGenericPrefix(kTypeReadMap[i].name);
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
