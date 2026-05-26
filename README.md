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

Fisrt rough version. Requires manual placing of the components inside the enclosure and soldering wires to the PCB. No mounting holes for the PCB.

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
  - GPIO26 <-> one side of button
  - GND <-> other side of button

Notes:

- Display and RC522 share the same SPI bus lines (GPIO18/GPIO23, and GPIO19 for RC522 MISO) but use separate CS pins.
- Firmware uses `INPUT_PULLUP` for the button, so the button is active-low (pressed = GPIO26 connected to GND).
- Use 3.3V logic for RC522 and ESP32 GPIOs.

## Firmware

The firmware is built with [PlatformIO](https://platformio.org/) plugin for Visual Studio Code.

## Contributing

Report issues, suggestions and feedback are welcome! Please open an issue or a pull request.