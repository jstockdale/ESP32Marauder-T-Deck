# ESP32 Marauder for LilyGO T-Deck Plus

## Download

[Download the T-Deck Plus firmware (.bin)](https://raw.githubusercontent.com/nschober/ESP32Marauder-T-Deck/t-deck/Release%20Bins/esp32_marauder_v1_1_0_tdeck_plus.bin)

Copy the file to the SD card’s `downloads` folder, then select it in your launcher.

## What’s included

- ST7789 display and GT911 touchscreen support
- T-Deck keyboard input and trackball menu navigation
- Serial CLI with line editing, arrow-key cursor movement, and command history
- GNSS detection for MIA-M10Q at 38400 baud and L76K at 9600 baud

## Guides

- [Using the T-Deck Plus](docs/TEACHING_GUIDE.md)
- [Installing and updating firmware](docs/INSTALL_GUIDE.md)

The working tree adds **Settings → Menu layout** (List, Icons or Scroll) and **Settings → Find Wi-Fi networks** for choosing a network and saving its credentials.

## Build

Use Arduino CLI with Espressif ESP32 core `2.0.14`:

```sh
git submodule update --init --recursive
tools/build_tdeck_plus.sh
```

The build output goes to `.build/tdeck-plus/`.

The firmware compiled successfully. Device peripherals still need testing on the T-Deck Plus hardware.
