# T-Deck Plus teaching guide

This guide introduces the on-device interface for the T-Deck Plus. It describes the compact 320 × 240 home screen and the existing Marauder tool menus behind it. Tool availability can vary with the features enabled in the installed firmware.

## Read the screen

The home screen opens six destinations. In **Settings → Menu layout**, choose **List** for pages of rows, **Icons** for a two-column grid, or **Scroll** for a list that follows the selection.

| Wi-Fi | Bluetooth |
| --- | --- |
| Device | Settings |
| Headless | Reboot |

The status area remains visible during menu navigation and shows notifications and device status available to the firmware. The home screen also displays a short control hint. On a tool screen, read the title, prompt, and status text before choosing an action; some tools ask you to select a target or confirm an operation.


## Controls

- **Trackball:** move the current selection.
- **D or Enter:** open the selected item or confirm an input, where supported.
- **A:** return to the parent menu, where supported.
- **Touchscreen:** tap a menu item to open it; use the visible back item to return.
- **Physical keyboard:** enter text in fields. Backspace edits text; Enter submits or confirms where supported.

Controls can vary between menu screens and tools. On-screen prompts take precedence when a tool has its own input flow.

## Home destinations

### Wi-Fi

Opens the existing Wi-Fi menus, including sniffers, attack tools, and general applications. Some tools gather access points or stations and then ask you to select from the results. Follow each tool's prompts and use these functions only with networks and devices you are authorized to test.

**Channel summary** counts the AP records by channel. Run **Scan APs**, stop the scan, then open **Wi-Fi → Channel summary**. The count describes the observations in the current AP list. It does not measure airtime or interference.

**Wi-Fi link details** shows the active station connection's network name, IP, gateway, channel and RSSI. To connect first, use **Settings → Connect saved Wi-Fi**.

### Bluetooth

Opens the Bluetooth menus. **BLE survey** listens for three seconds and reports the observed address count and strongest RSSI. It stores no device identifiers after closing. Entries depend on the firmware features enabled for the build.

### Device

Contains device-level functions such as firmware update, language, device information, and supported SD-card or GNSS tools. The available entries depend on the build and connected hardware.

### Settings

Settings cover saved Wi-Fi credentials, display backlight brightness, text scale, and the tooltip switch. Brightness steps through 20–100%; text scale switches between compact and large. These preferences persist across restarts.

Choose **Settings → Find Wi-Fi networks** to browse visible networks and select one. Enter its password and press Enter to save. For hidden networks, open **Settings → Wi-Fi credentials** and type the network name manually. Enter the network name and press Enter to move to the password field; enter the password and press Enter again to save. **Connect saved Wi-Fi** starts a connection with the saved pair. The firmware saves the password in internal flash using NVS on the default T-Deck Plus partition layout, or SPIFFS when that filesystem is available. Serial settings output redacts the password. Storage is unencrypted.

**Tooltips:** **Settings → Tooltips** turns short field notes on or off. When enabled, category and settings screens show a hint panel at the bottom. The control legend remains visible when hints are off.

**Volume:** unavailable. This firmware build has no supported audio-output path, so no setting can change speaker volume.


### Headless

Leaves the normal on-screen interface and enables headless mode. Use an available configured interface, such as the serial CLI, for interaction. Restart the device to return to the display interface.

### Reboot

Restarts the T-Deck Plus immediately.

## Common workflows

### Open a tool

1. From the home screen, move the selection to Wi-Fi or Bluetooth.
2. Press D or Enter, or tap the destination.
3. Open a tool category and follow its on-screen prompts.
4. Use A or the visible back item to return to the parent menu when the tool permits it.

### Enter text

1. Open the tool or setting that requests text.
2. Type with the physical keyboard.
3. Use Backspace to correct the entry.
4. Press Enter when the screen asks you to submit or confirm.

### Change a display setting

1. Open Settings from the home grid.
2. Select brightness or text scale.
3. Adjust the value using the controls shown on-screen.
4. Check the updated display before leaving the setting.

## Device checks

Confirm keyboard, trackball, touch, and hardware indicators on the physical T-Deck Plus.
