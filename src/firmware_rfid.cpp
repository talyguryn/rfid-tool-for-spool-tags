#include "firmware_rfid.h"

#include <SPI.h>

#include <mbedtls/aes.h>

static void createDerivedKeyFromUid();
static bool authenticateBlock(byte block);
static bool readCardRaw(uint8_t out[48], String &errorOut);
static bool decryptLegacyProfile(const uint8_t in[48], uint8_t out[48]);
static bool extractProfileCodes(const uint8_t payload[48], String &typeCode, String &colorHex);
static bool isDigitOrUpperLetter(uint8_t c);
static bool isLikelyCrealityPayload(const uint8_t payload[48]);
static bool normalizeColorCode(const uint8_t payload[48], uint8_t start, String &colorHex);
static bool recoverCardAfterAuthFailure();
static bool writeSectorOneTrailer();
static String getCfsWriteMaterialCode();
static String getNumericSerialFromUid();
static String buildSpoolData();
static bool writeCurrentSelectionToCard();
static void applyTagToUi(const String &typeCode, const String &colorHex);
static String getUidHex();
static void printHexLine(const uint8_t *data, uint8_t len);
static void debugDumpReadPayload(const String &uid, const uint8_t raw[48]);

static const char *gLastAuthPath = "none";

void writeToTagNow();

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

static void createDerivedKeyFromUid() {
  byte uidBuf[16];
  byte outBuf[16];
  byte x = 0;
  for (byte i = 0; i < 16; i++) {
    if (x >= 4) x = 0;
    uidBuf[i] = mfrc522.uid.uidByte[x++];
  }
  aes.encrypt(0, uidBuf, outBuf);
  for (byte i = 0; i < 6; i++) ekey.keyByte[i] = outBuf[i];
}

static bool authenticateBlock(byte block) {
  (void)block;
  const byte authBlock = 7;

  MFRC522::MIFARE_Key zeroKey;
  for (byte i = 0; i < 6; i++) zeroKey.keyByte[i] = 0x00;

  struct AuthAttempt {
    byte command;
    MFRC522::MIFARE_Key *candidate;
  };

  AuthAttempt attempts[] = {
    {MFRC522::PICC_CMD_MF_AUTH_KEY_A, &key},
    {MFRC522::PICC_CMD_MF_AUTH_KEY_A, &ekey},
    {MFRC522::PICC_CMD_MF_AUTH_KEY_A, &zeroKey},
    {MFRC522::PICC_CMD_MF_AUTH_KEY_B, &key},
    {MFRC522::PICC_CMD_MF_AUTH_KEY_B, &ekey},
    {MFRC522::PICC_CMD_MF_AUTH_KEY_B, &zeroKey}
  };
  const char *attemptLabels[] = {
    "A:FFFFFFFFFFFF",
    "A:UID_DERIVED",
    "A:000000000000",
    "B:FFFFFFFFFFFF",
    "B:UID_DERIVED",
    "B:000000000000"
  };

  for (uint8_t i = 0; i < (sizeof(attempts) / sizeof(attempts[0])); i++) {
    MFRC522::StatusCode status = (MFRC522::StatusCode)mfrc522.PCD_Authenticate(
      attempts[i].command,
      authBlock,
      attempts[i].candidate,
      &(mfrc522.uid)
    );
    if (status == MFRC522::STATUS_OK) {
      gLastAuthPath = attemptLabels[i];
      return true;
    }
    if (!recoverCardAfterAuthFailure()) return false;
  }

  return false;
}

static bool readCardRaw(uint8_t out[48], String &errorOut) {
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

static bool decryptLegacyProfile(const uint8_t in[48], uint8_t out[48]) {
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

static bool isDigitOrUpperLetter(uint8_t c) {
  if (c >= '0' && c <= '9') return true;
  if (c >= 'A' && c <= 'Z') return true;
  return false;
}

static bool normalizeColorCode(const uint8_t payload[48], uint8_t start, String &colorHex) {
  colorHex = "";
  char prefix = (char)payload[start];
  if (prefix != '#' && prefix != '0') return false;

  colorHex += '#';
  for (uint8_t i = 1; i < 7; i++) {
    uint8_t c = payload[start + i];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) {
      return false;
    }
    if (c >= 'a' && c <= 'f') c = (uint8_t)(c - 'a' + 'A');
    colorHex += (char)c;
  }

  return true;
}

static bool isLikelyCrealityPayload(const uint8_t payload[48]) {
  for (uint8_t i = 0; i < 3; i++) {
    if (!isDigitOrUpperLetter(payload[i])) return false;
  }

  for (uint8_t i = 3; i < 8; i++) {
    if (!(payload[i] >= '0' && payload[i] <= '9')) return false;
  }

  for (uint8_t i = 8; i < 11; i++) {
    if (!isDigitOrUpperLetter(payload[i])) return false;
  }

  for (uint8_t i = 11; i < 17; i++) {
    if (!isDigitOrUpperLetter(payload[i])) return false;
  }

  if (payload[17] != '#' && payload[17] != '0') return false;

  for (uint8_t i = 18; i < 23; i++) {
    uint8_t c = payload[i];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f'))) {
      return false;
    }
  }

  for (uint8_t i = 24; i < 28; i++) {
    if (!(payload[i] >= '0' && payload[i] <= '9')) return false;
  }

  for (uint8_t i = 28; i < 34; i++) {
    if (!(payload[i] >= '0' && payload[i] <= '9')) return false;
  }

  return true;
}

static bool extractProfileCodes(const uint8_t payload[48], String &typeCode, String &colorHex) {
  // Legacy in-project payload: AB124 + vendor + profile + type(6) + color(7)
  if (memcmp(payload, "AB124", 5) == 0) {
    typeCode = "";
    for (uint8_t i = 11; i < 17; i++) typeCode += (char)payload[i];
    return normalizeColorCode(payload, 17, colorHex);
  }

  // Creality-style payload: batch(3)+date(5)+supplier(3)+material(6)+color(7)+...
  if (!isLikelyCrealityPayload(payload)) return false;

  typeCode = "";
  for (uint8_t i = 11; i < 17; i++) typeCode += (char)payload[i];
  return normalizeColorCode(payload, 17, colorHex);
}

static bool recoverCardAfterAuthFailure() {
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
  return true;
}

static bool writeSectorOneTrailer() {
  byte trailerBlock[16] = {
    ekey.keyByte[0], ekey.keyByte[1], ekey.keyByte[2], ekey.keyByte[3], ekey.keyByte[4], ekey.keyByte[5],
    0xFF, 0x07, 0x80, 0x69,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
  };

  MFRC522::StatusCode status = (MFRC522::StatusCode)mfrc522.MIFARE_Write(7, trailerBlock, 16);
  return status == MFRC522::STATUS_OK;
}

static void applyTagToUi(const String &typeCode, const String &colorHex) {
  int8_t typeIdx = typeIndexFromCode(typeCode);
  int8_t colorIdx = colorIndexFromHex(colorHex);
  String resolvedTypeName = typeNameFromCode(typeCode);
  tagBrandText = brandNameFromCode(typeCode);
  tagWeightText = "1 kg";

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

static String getUidHex() {
  String uid;
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(mfrc522.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  return uid;
}

static void printHexLine(const uint8_t *data, uint8_t len) {
  for (uint8_t i = 0; i < len; i++) {
    if (data[i] < 0x10) Serial.print('0');
    Serial.print(data[i], HEX);
    if (i + 1 < len) Serial.print(' ');
  }
  Serial.println();
}

static void debugDumpReadPayload(const String &uid, const uint8_t raw[48]) {
  Serial.println();
  Serial.println("[RFID DEBUG] ===== READ SNAPSHOT =====");
  Serial.print("[RFID DEBUG] UID: ");
  Serial.println(uid);
  Serial.print("[RFID DEBUG] AUTH: ");
  Serial.println(gLastAuthPath);

  Serial.println("[RFID DEBUG] RAW S01B04:");
  printHexLine(raw + 0, 16);
  Serial.println("[RFID DEBUG] RAW S01B05:");
  printHexLine(raw + 16, 16);
  Serial.println("[RFID DEBUG] RAW S01B06:");
  printHexLine(raw + 32, 16);

  uint8_t plain[48];
  if (decryptLegacyProfile(raw, plain)) {
    Serial.println("[RFID DEBUG] DEC S01B04:");
    printHexLine(plain + 0, 16);
    Serial.println("[RFID DEBUG] DEC S01B05:");
    printHexLine(plain + 16, 16);
    Serial.println("[RFID DEBUG] DEC S01B06:");
    printHexLine(plain + 32, 16);

    String plainText;
    for (uint8_t i = 0; i < 48; i++) plainText += (char)plain[i];
    Serial.print("[RFID DEBUG] DEC ASCII: ");
    Serial.println(plainText);
  } else {
    Serial.println("[RFID DEBUG] DEC FAIL");
  }

  String rawText;
  for (uint8_t i = 0; i < 48; i++) rawText += (char)raw[i];
  Serial.print("[RFID DEBUG] RAW ASCII: ");
  Serial.println(rawText);
  Serial.println("[RFID DEBUG] =========================");
}

static String getCfsWriteMaterialCode() {
  return "1" + String(getSelectableTypeOption(selectedType).code);
}

static String getNumericSerialFromUid() {
  uint32_t serialValue = 0;
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    serialValue = (serialValue * 257UL) + mfrc522.uid.uidByte[i];
  }
  serialValue %= 1000000UL;

  char serialBuf[7];
  snprintf(serialBuf, sizeof(serialBuf), "%06lu", (unsigned long)serialValue);
  return String(serialBuf);
}

static String buildSpoolData() {
  String batch = "56D";
  String date = "24120";
  String supplier = "0A2";
  String material = getCfsWriteMaterialCode();
  String color = "#" + String(kColors[selectedColor].hex);
  String filamentLen = String(kWeightOptions[0].code);
  String serialNum = getNumericSerialFromUid();
  String reserve = "00000000000000";
  return batch + date + supplier + material + color + filamentLen + serialNum + reserve;
}

static bool writeCurrentSelectionToCard() {
  selectRfidBus();
  if (!authenticateBlock(4)) return false;

  String spoolData = buildSpoolData();
  if (spoolData.length() != 48) return false;

  Serial.println();
  Serial.println("[RFID DEBUG] ===== WRITE SNAPSHOT =====");
  Serial.print("[RFID DEBUG] UID: ");
  Serial.println(getUidHex());
  Serial.print("[RFID DEBUG] AUTH: ");
  Serial.println(gLastAuthPath);
  Serial.print("[RFID DEBUG] PAYLOAD ASCII: ");
  Serial.println(spoolData);

  byte blockData[17];
  byte encData[16];
  byte blockId = 4;

  for (int i = 0; i < 48; i += 16) {
    memset(blockData, 0, sizeof(blockData));
    spoolData.substring(i, i + 16).getBytes(blockData, 17);
    aes.encrypt(1, blockData, encData);
    MFRC522::StatusCode status = (MFRC522::StatusCode)mfrc522.MIFARE_Write(blockId, encData, 16);
    if (status != MFRC522::STATUS_OK) return false;
    blockId++;
  }

  if (!writeSectorOneTrailer()) return false;

  uint8_t verifyRaw[48];
  String verifyErr;
  if (!readCardRaw(verifyRaw, verifyErr)) return false;

  uint8_t verifyPlain[48];
  if (!decryptLegacyProfile(verifyRaw, verifyPlain)) return false;

  for (uint8_t i = 0; i < 48; i++) {
    if ((char)verifyPlain[i] != spoolData[i]) return false;
  }

  Serial.println("[RFID DEBUG] WRITE VERIFY: OK");
  Serial.println("[RFID DEBUG] =========================");

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  return true;
}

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
    String writtenTypeCode = getCfsWriteMaterialCode();
    tagBrandText = brandNameFromCode(writtenTypeCode);
    tagTypeText = typeNameFromCode(writtenTypeCode);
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
  lastTagDetectMs = now;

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
    debugDumpReadPayload(uid, raw);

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
      updateStatus("");
      markUiDirty();
      beep(TONE_OK);
    } else {
      tagBrandText = "";
      tagTypeText = "BLANK";
      tagWeightText = "";
      tagColorText = "";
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
