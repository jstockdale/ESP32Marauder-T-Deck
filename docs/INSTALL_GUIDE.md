# T-Deck Plus install guide

## Install from the SD card

1. Download the T-Deck Plus firmware `.bin` linked in the repository [README](../README.md).
2. Copy the file to the SD card's `downloads` folder. Keep the `.bin` extension and use a complete copy of the file.
3. Insert the card in the T-Deck Plus and open its launcher.
4. In the launcher, select the firmware file from `downloads` and start the install/update.
5. Let the launcher finish and restart the device when prompted. Do not remove power or the SD card while the update is running.

The firmware is selected and installed by the device launcher; copying the file to the card by itself does not install it.

## Update from the running firmware

Copy the standalone T-Deck Plus app binary to the root of the SD card as `update.bin`. With the card inserted at boot, open **Device → Update Firmware → Install /update.bin** and confirm. The updater needs an inactive OTA app slot. Launcher installation remains available for builds or partition layouts that cannot use the on-device updater.

## First boot

After the launcher finishes, allow the device to restart. The firmware should open its on-device interface if the installation and board configuration are correct. Check that the display responds and that trackball, keyboard, and touch inputs work. Hardware-specific functions such as GNSS depend on the connected module and build configuration.

If the interface does not appear or input is unresponsive, restart once. If the launcher is still available, use it to select a known-good T-Deck Plus firmware file and reinstall. If the launcher itself cannot be reached, follow the T-Deck Plus or launcher project's USB recovery instructions; this repository does not define a verified USB recovery sequence.

## Build from source

The repository build script uses Arduino CLI and Espressif ESP32 core `2.0.14` with the T-Deck Plus board configuration:

```sh
git submodule update --init --recursive
tools/build_tdeck_plus.sh
```

The script compiles the firmware into `.build/tdeck-plus/`. It builds the firmware but does not copy it to the SD card or install it on the device. Copy the generated firmware `.bin` to the SD card's `downloads` folder, then install it from the launcher as above.

For build prerequisites and the current downloadable binary, see the repository [README](../README.md). Compiling successfully does not verify physical display, keyboard, trackball, touch, SD-card, battery, or GNSS operation; test those functions on the target hardware.
