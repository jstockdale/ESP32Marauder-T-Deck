<!---[![License: MIT](https://img.shields.io/github/license/mashape/apistatus.svg)](https://github.com/justcallmekoko/ESP32Marauder/blob/master/LICENSE)--->
<!---[![Gitter](https://badges.gitter.im/justcallmekoko/ESP32Marauder.png)](https://gitter.im/justcallmekoko/ESP32Marauder)--->
<!---[![Build Status](https://travis-ci.com/justcallmekoko/ESP32Marauder.svg?branch=master)](https://travis-ci.com/justcallmekoko/ESP32Marauder)--->
<!---Shields/Badges https://shields.io/--->

# ESP32 Marauder
<p align="center"><img alt="Marauder logo" src="https://github.com/justcallmekoko/ESP32Marauder/blob/master/pictures/marauder3L.jpg?raw=true" width="300"></p>
<p align="center">
  <b>A suite of WiFi/Bluetooth offensive and defensive tools for the ESP32</b>
  <br><br>
  <b>ESP32Marauder by @justcallmekoko</b>
  <br>
  <b>T-Deck port by @jstockdale</b>
  <br><br>
  <a href="https://github.com/jstockdale/ESP32Marauder/blob/master/LICENSE"><img alt="License" src="https://img.shields.io/github/license/mashape/apistatus.svg"></a>
  <br>
  <a href="https://twitter.com/intent/follow?screen_name=stockdiesel"><img src="https://img.shields.io/twitter/follow/stockdiesel?style=social&logo=twitter" alt="Twitter"></a>
  <a href="https://www.instagram.com/jstockdale"><img src="https://img.shields.io/badge/Follow%20Me-Instagram-orange" alt="Instagram"/></a>
  <br>
</p>

## Getting Started

This fork ports ESP32 Marauder to the LilyGO T-Deck Plus. See the [ESP32 Marauder wiki](https://github.com/justcallmekoko/ESP32Marauder/wiki) for an overview of the project.

# T-Deck Plus Edition

The build targets the T-Deck Plus hardware profile, including its GT911 touchscreen and onboard GNSS. The checklist shows implemented firmware features; it does not claim that every peripheral has been physically tested on every board revision.

```text
[X] Boots and provides the serial CLI
[X] ST7789 320x240 display and GT911 touchscreen support
[X] Physical keyboard input for Add SSID and menu navigation
[X] Serial console line editing, ANSI arrow-key cursor movement, and command history
[X] GNSS probe for MIA-M10Q at 38400 baud and L76K at 9600 baud
[X] Trackball navigation
[X] Battery and SD-card support
[X] Arduino CLI build for the T-Deck Plus
```

Use [M5Launcher](https://github.com/bmorcelli/M5Stick-Launcher) to install and switch firmware from the SD card. The serial console’s arrow-key editing expects a terminal that handles ANSI escape sequences.

This is an alpha build. Compilation has been verified; touchscreen, keyboard, SD, radio, battery, and GNSS behavior still depends on the device and has not all been tested on hardware. Use at your own risk.

T-Deck Plus firmware image: [esp32_marauder_v1_1_0_tdeck_plus.bin](Release%20Bins/esp32_marauder_v1_1_0_tdeck_plus.bin)

## Build the T-Deck Plus Firmware

Install Arduino CLI with Espressif ESP32 core `2.0.14`, then initialize the pinned library submodules and build:

```sh
git submodule update --init --recursive
tools/build_tdeck_plus.sh
```

The image and intermediate files are written to `.build/tdeck-plus/`. The build script includes the linker option needed by this fork’s raw-frame support.

## SD Card

The firmware image is a `.bin` file for a launcher. Copy it to the SD card’s `downloads` folder, then select it from the launcher. SPI SD card compatibility can vary; the parent T-Deck port reports good results with 32 GB SanDisk Ultra Max Endurance and SanDisk Ultra cards.
