# Marauder for LilyGO T-Deck Plus

T-Deck Plus build of ESP32 Marauder. Current release: **v1.2.4**.

## Download and install

Download [Marauder T-Deck Plus v1.2.4](https://github.com/nschober/ESP32Marauder-T-Deck/releases/download/v1.2.4/Marauder-T-Deck-Plus-v1.2.4.bin). Copy the `.bin` file to the SD card’s `downloads` folder and install it with the launcher.

## Controls

- Trackball: move through menu items; press to open the selected item.
- Touch: tap a menu row to open it; swipe up or down to move selection.
- Keyboard: W/S move, D/Enter opens, and A/Backspace returns.
- The `SAT` badge at the upper left opens GPS status and GPS tools.

The main menu groups tools under Wi-Fi, Bluetooth, Files, GPS, Device, and Settings. Settings includes saved Wi-Fi credentials, brightness, text size, tooltips, and List, Icons, or Scroll menu layouts. Restart and headless mode ask for confirmation. Files includes SD browsing and capture save/load actions.

## Hardware and build

The firmware targets the ESP32-S3 T-Deck Plus with its ST7789 display, GT911 touch controller, keyboard, trackball, SD slot, and MIA-M10Q GNSS receiver. The Marauder logo is embedded in the startup splash and does not depend on SD or SPIFFS.

Build with Arduino CLI and Espressif ESP32 core 2.0.14:

```sh
arduino-cli compile \
  --fqbn esp32:esp32:esp32s3:PartitionScheme=huge_app,FlashSize=16M \
  --libraries libraries \
  --build-property compiler.cpp.extra_flags='-DT_DECK -DLILYGO_T_DECK -DCORE_DEBUG_LEVEL=3' \
  esp32_marauder
```

The v1.2.4 T-Deck Plus target compiles successfully. Test hardware-dependent functions on the target device after installation.

## Guides

- [Using Marauder on T-Deck Plus](docs/TEACHING_GUIDE.md)
- [Installing and updating firmware](docs/INSTALL_GUIDE.md)
