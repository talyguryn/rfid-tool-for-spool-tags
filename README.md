![RFID reader/writer tool](assets/demo.png)

# RFID spool tags reader/writer

Simple RFID reader/writer for filament spools, built with an ESP32 and a GC9A01 display. It can read/write tags, display spool information. Tested with Creality CFS tags.

Inspired by [DnG-Crafts/K2-RFID](https://github.com/DnG-Crafts/K2-RFID).

Watch demo: [youtu.be/qNP1M9mhlKc](https://youtu.be/qNP1M9mhlKc)

## Usage

Power on the device by type-c cable.

Set the spool information (type and color) using the button and the UI. Short press to cycle through options, long press to confirm selection and move to the next field.

After confirming the color, the device will be in "ready to write" state.

Now you can place a tag on the reader area. It will read the tag and display the information.

For writing new data you have to keep the tag on the reader area for a few seconds. Once the progress bar is complete it will write the new information to the tag.

## Limitations

Currently supports reading/writing and tested for Creality CFS tags.

Works with MIFARE Classic tags (not NTAG216).

Spool brand is set to "Generic" and size is set to 1 kg to simplify the UI.

## Hardware

- **Microcontroller**: ESP32
- **Display**: GC9A01 (240x240)
- **RFID Reader**: RC522
- **Sound feedback**: Buzzer
- **Input**: 1 button for user interaction

## 3d-printed enclosure

### 26 may 2026 — Initial version

First rough version. Requires manual placing of the components inside the enclosure and soldering wires to the PCB. No mounting holes for the PCB.

https://www.printables.com/model/1735024-rfid-readerwriter-tool-for-spool-tags

## Wiring

- **ESP32** <-> **GC9A01**
  - 3.3V <-> VCC
  - GND <-> GND
  - GPIO18 <-> SCL (CLK)
  - GPIO23 <-> SDA (MOSI / DIN)
  - GPIO15 <-> CS
  - GPIO2 <-> DC
  - GPIO4 <-> RST

- **ESP32** <-> **RC522**
  - 3.3V <-> VCC
  - GND <-> GND
  - GPIO5 <-> SDA / SS
  - GPIO18 <-> SCK
  - GPIO23 <-> MOSI
  - GPIO19 <-> MISO
  - GPIO21 <-> RST
  - IRQ <-> NC (not connected)

- **Buzzer**
  - GPIO27 <-> SIG / IN
  - GND <-> GND

- **Button**
  - GPIO33 <-> one side of button
  - GND <-> other side of button

Notes:

- Display and RC522 share the same SPI bus lines (GPIO18/GPIO23, and GPIO19 for RC522 MISO) but use separate CS pins.
- Firmware uses `INPUT_PULLUP` for the button, so the button is active-low (pressed = GPIO26 connected to GND).
- Use 3.3V logic for RC522 and ESP32 GPIOs.

## Firmware

The firmware is built with [PlatformIO](https://platformio.org/) plugin for Visual Studio Code.

## Contributing

Report issues, suggestions and feedback are welcome! Please open an issue or a pull request.

## CFS tag protocol (technical reference)

> This section was written by AI after burning thousands of hours of research and reverse engineering. It is not an official documentation from Creality.

This section documents the format currently used by this firmware and validated in practical tests with Creality CFS-compatible tags.

Important:

- The protocol below is reverse-engineered and may differ across printer/CFS firmware versions.
- If a printer does not recognize a tag, first verify authentication mode and sector payload encryption mode.

### Why recognition started working

In successful tests, the key factors were:

1. Sector 1 access was authenticated with a UID-derived Key A.
2. The 48-byte payload in blocks 4, 5, 6 was written encrypted (AES-128 ECB), not plaintext.
3. Payload field lengths and offsets were strict and fixed.

If payload is plaintext when the target expects encrypted blocks, CFS may ignore the spool even when card I/O is otherwise correct.

### Card type and memory layout

- Card family: MIFARE Classic 1K
- Sector used for spool data: Sector 1
- Data blocks: block 4, block 5, block 6 (3 x 16 bytes = 48 bytes total)
- Trailer block: block 7

Only Sector 1 is required for this implementation.

### Sector 1 authentication and trailer

This firmware uses a fallback authentication sequence for reading:

1. Key A: FFFFFFFFFFFF
2. Key A: UID-derived key
3. Key A: 000000000000
4. Key B: FFFFFFFFFFFF
5. Key B: UID-derived key
6. Key B: 000000000000

For writing CFS payload, the current trailer configuration is:

- Key A: UID-derived (first 6 bytes)
- Access bytes: FF 07 80 69
- Key B: FFFFFFFFFFFF

### UID-derived Key A algorithm

1. Take first 4 UID bytes.
2. Repeat them to build a 16-byte buffer.
3. Encrypt the buffer with AES keytype 0 (internal u_key schedule in src/AES/AES.cpp).
4. Use first 6 output bytes as Key A for Sector 1.

### Payload encryption

- Cipher: AES-128 ECB
- Plaintext length: 48 bytes (ASCII)
- Encryption unit: per 16-byte block
- Key: legacy data key in src/app_state.cpp

Legacy data key bytes:

- Decimal: 72,64,67,70,107,82,110,122,64,75,65,116,66,74,112,50
- Hex: 48 40 43 46 6B 52 6E 7A 40 4B 41 74 42 4A 70 32

### Payload ASCII format (48 bytes)

The firmware currently builds this fixed-width payload:

56D241200A2 + material(6) + color(7) + length(4) + serial(6) + reserve(14)

Field map:

| Byte offsets | Length | Field                    | Example            |
| ------------ | -----: | ------------------------ | ------------------ |
| 0..2         |      3 | batch                    | 56D                |
| 3..7         |      5 | date (YYMDD-like)        | 24120              |
| 8..10        |      3 | supplier                 | 0A2                |
| 11..16       |      6 | material code            | 100003             |
| 17..23       |      7 | color                    | #FEFF01 or 0FEFF01 |
| 24..27       |      4 | spool length/weight code | 0330               |
| 28..33       |      6 | serial number            | 219722             |
| 34..47       |     14 | reserved                 | 00000000000000     |

Total = 48 bytes exactly.

### Material code conventions

Selectable materials in this firmware are mapped from generic 5-digit codes to a 6-digit payload code by prefixing 1.

| Material | Generic code | Payload code |
| -------- | -----------: | -----------: |
| PLA      |        00001 |       100001 |
| PLA-Silk |        00002 |       100002 |
| PETG     |        00003 |       100003 |
| ABS      |        00004 |       100004 |
| TPU      |        00005 |       100005 |
| PLA-CF   |        00006 |       100006 |
| ASA      |        00007 |       100007 |

The project also contains a larger read alias table with vendor codes (Creality, eSUN, Polymaker) in src/app_constants.cpp.

### Known vendor examples (read aliases)

| Vendor    |  Code | Name                |
| --------- | ----: | ------------------- |
| Creality  | 01001 | Hyper PLA           |
| Creality  | 06002 | Hyper PETG          |
| Creality  | 10001 | HP-TPU              |
| Creality  | 19001 | HP-ASA              |
| eSUN      | E1001 | PLA+                |
| Polymaker | P1001 | Panchroma PLA Satin |

### Color reference (current UI list)

The payload color field is 7 characters long. In the observed ecosystem there are two common encodings:

- `#RRGGBB` is the format currently written by this firmware.
- `0RRGGBB` is the format shown in some community notes and examples.

The reader/writer code in this repository accepts both forms when parsing existing tags.

| Color name | RGB    |
| ---------- | ------ |
| Yellow     | FEFF01 |
| White      | FFFFFF |
| Black      | 000000 |
| Red        | EE301A |
| Green      | 52D048 |
| Blue       | 1200F6 |
| Orange     | F38E24 |
| Gray       | 9C9E9C |
| Purple     | B700F3 |
| Cyan       | 00FEBE |
| Gold       | FFDB64 |
| Silver     | C0C0C0 |
| Copper     | F08216 |

### Spool length/weight codes

| Weight label | Code |
| ------------ | ---: |
| 1kg          | 0330 |
| 750g         | 0247 |
| 600g         | 0198 |
| 500g         | 0165 |
| 250g         | 0082 |

### Serial number generation

This firmware generates a 6-digit numeric serial from UID:

1. serial = 0
2. For each UID byte: serial = serial \* 257 + uidByte
3. serial = serial % 1000000
4. Zero-pad to 6 digits

### Recommended write algorithm for other platforms

1. Read UID.
2. Build UID-derived Key A.
3. Authenticate Sector 1 trailer block (block 7).
4. Build 48-byte ASCII payload with fixed field lengths.
5. Split into three 16-byte chunks.
6. AES-ECB encrypt each chunk with the data key.
7. Write encrypted chunks to blocks 4, 5, 6.
8. Write trailer block 7 (Key A derived, access FF 07 80 69, Key B FFFFFFFFFFFF).
9. Read blocks 4, 5, 6 back.
10. Decrypt and compare against original ASCII payload.

### Diagnostic strategy when CFS does not recognize a tag

1. Verify auth path used by reader (default key vs UID-derived).
2. Verify raw block data is encrypted (not readable ASCII in block dump).
3. Verify decrypted payload length is exactly 48 bytes.
4. Verify material code and supplier values are accepted by target printer/CFS firmware.
5. Keep one known-good original tag and compare decrypted payload field by field.

### Color prefix note

The community note that says `Color (7): 00000FF` with `Prefix is 0, not #` is describing a different raw representation of the same 7-byte field, not necessarily a contradiction.

In practice:

- If you are matching the examples from that note, use `0RRGGBB`.
- If you are using this repository as-is, `#RRGGBB` is also valid and has been tested successfully in this setup.
- The important part is that the field remains exactly 7 characters and the rest of the payload layout stays unchanged.

### Source of truth in this repository

- Read/write/auth flow: src/firmware_rfid.cpp
- Payload key: src/app_state.cpp
- AES internals and key schedules: src/AES/AES.cpp
- Material/color/weight tables: src/app_constants.cpp

### Links

- Creality RFID Format explained — https://www.reddit.com/r/Creality_k2/comments/1hsaqvj/creality_rfid_format_explained/
- Just made my own RFID Tags using "RFID for CFS" on playstore — https://www.reddit.com/r/Creality/comments/1hprp0o/just_made_my_own_rfid_tags_using_rfid_for_cfs_on/
- Introducing Proxmark3 for CFS - Create Creality compatible RFID tags with a Proxmark3 — https://www.reddit.com/r/Creality_k2/comments/1hunqzo/introducing_proxmark3_for_cfs_create_creality/?share_id=9XuGXHh-xIv4K1VYxI5Bn
- PROXMARK3 for CFS — https://deusrex2k.github.io/proxmark4cfs.html
- Filament Colors Library — https://filamentcolors.xyz/library/
