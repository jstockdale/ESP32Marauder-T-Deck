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
This is a fork of JustCallMeKoko's ESP32Marauder, ported specifically to the LilyGo T-Deck Plus.

Check out the project [wiki](https://github.com/justcallmekoko/ESP32Marauder/wiki) for a full overview of the ESP32 Marauder

# T-Deck Edition
This is an early work in progress. It's mostly stable. Some features aren't fully working. A quick summary of the current progress is below.
```
[X] Boots
[X] Serial and CLI both work
[X] ST7789 Screen works
[X] GT911 Touch library
[X] L76K GPS works
   If it stops working / hangs during initialization, reset your device.
[X] Battery level works
[X] SD Card works
[X] Trackball works
[X] Headless menu option turns off screen (long press trackball/center button to resume)
[X] Improved serial console (non-blocking command entry with ANSI arrow-key editing and history)
[X] Moved Evil Portal files to /portals directory on SD card
[X] Added ChannelHop Setting so you can enable or disable channel hopping
--
[X] Keyboard - physical keys type into the Add SSID field; Backspace deletes, Enter applies, W/S move through menus, D/Enter select, and A/Backspace go back
[X] Serial Console - ANSI arrow keys move the line cursor and browse recent command history; Backspace/Delete edit the current line
```
I recommend using the excellent [M5Launcher](https://github.com/bmorcelli/M5Stick-Launcher) from @bmorcelli to load this and other firmware from the sd card. This makes development easier and also allows you to quick switch between different useful firmwares (eg. Meshtastic, Marauder, and more!)

Please direct any feedback to the Issues page. This is alpha, pre-release software. And comes with no warranty of fitness or guarantees of any time. Use at your own risk. Thanks! :-)

T-Deck Plus firmware image: [esp32_marauder_v1_1_0_tdeck_plus.bin](Release%20Bins/esp32_marauder_v1_1_0_tdeck_plus.bin)

## Build the T-Deck Plus Firmware

The Plus target enables the built-in GT911 touch controller and GNSS on GPIO43/44. It detects the GNSS at 38400 baud (MIA-M10Q) or 9600 baud (L76K), since both receiver variants have shipped on T-Deck Plus. The build uses Arduino CLI with Espressif's `esp32:esp32` core 2.0.14 and the libraries checked into this repository. Initialize the pinned library submodules once, then compile:

```sh
git submodule update --init --recursive
tools/build_tdeck_plus.sh
```

The generated firmware and build files are written to `.build/tdeck-plus/`. The build script keeps the linker's multiple-definition option because this fork supplies its own `ieee80211_raw_frame_sanity_check` implementation for ESP32 raw-frame support.

Backspace and Enter use the T-Deck keyboard controller's `0x08` and `0x0D` key-mode events. Older controller firmware may not emit these control events; W/S/A/D menu navigation remains available in character mode.

Note on SD Cards: Lots of SD cards that support SPI should work. But many seem to have issues. I have personally had good luck with 32GB SanDisk Ultra Max Endurance and others have reported success with 32GB SanDisk Ultra units as well. Special thanks to GreyFox for helping figure this out!
