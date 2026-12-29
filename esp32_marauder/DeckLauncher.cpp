#include "MenuFunctions.h"

#ifdef T_DECK
void setTDeckBrightness(int percent);

namespace {
struct EntryBounds {
  int x, y, width, height;
};

EntryBounds entryBounds(int layout, int slot) {
  if (layout == 1) return {8 + (slot % 2) * 155, 47 + (slot / 2) * 51, 149, 47};
  return {8, 47 + slot * 30, 304, 27};
}

constexpr uint16_t background = 0x10A3;  // cool slate
constexpr uint16_t panel = 0x2124;
constexpr uint16_t accent = 0x5DDF;      // clear blue
constexpr uint16_t panelEdge = 0x4A69;
constexpr uint16_t selectedPanel = 0x31A7;
const char *const layoutNames[] = {"List", "Icons", "Scroll"};
}

uint8_t MenuFunctions::visibleRows() const {
  return layout == Layout::Icons ? 6 : 5;
}

void MenuFunctions::drawFirstRunWizard() {
  auto &tft = display_obj.tft;
  static const char *const titles[] = {
    "Wi-Fi", "Brightness", "Text size", "Menu layout", "Tool options", "Finish"
  };
  static const char *const descriptions[] = {
    "Choose a network to save, enter one manually, or continue without Wi-Fi.",
    "Tap Change or press C to set the backlight level.",
    "Choose the menu text size that is easiest to read.",
    "Choose how menu items appear. You can change this later.",
    "Tap a switch to change it. All options remain in Settings.",
    "Setup is ready. Finish to save and open the main menu."
  };
  static const char *const toolKeys[] = {
    "ForcePMKID", "ForceProbe", "SavePCAP", "EnableLED", "ChannelHop", "Tooltips"
  };
  static const char *const toolLabels[] = {
    "Force PMKID", "Force probe", "Save PCAP", "Enable LED", "Channel hop", "Tooltips"
  };
  const uint8_t step = min(firstRunWizardStep, static_cast<uint8_t>(5));
  constexpr uint16_t page = 0xE71C;
  constexpr uint16_t card = TFT_WHITE;
  constexpr uint16_t ink = 0x18E3;
  constexpr uint16_t blue = 0x249F;

  tft.setFreeFont(nullptr);
  tft.setTextWrap(false);
  tft.setTextSize(1);
  tft.fillScreen(page);
  drawStatusBar();
  tft.fillRect(0, 16, 320, 32, ink);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(TFT_WHITE, ink);
  tft.drawString("SETUP", 12, 32, 2);
  tft.setTextDatum(MR_DATUM);
  tft.drawString(String(step + 1) + " / 6", 308, 32, 2);
  tft.setTextDatum(TL_DATUM);
  for (uint8_t i = 0; i < 6; ++i)
    tft.fillRect(10 + i * 51, 54, 45, 4, i <= step ? blue : 0xAD55);

  tft.setTextColor(ink, page);
  tft.drawString(titles[step], 12, 67, 4);
  String description = descriptions[step];
  int lineY = 103;
  while (description.length() && lineY <= 119) {
    int split = description.length();
    while (split > 1 && tft.textWidth(description.substring(0, split), 1) > 296) {
      const int space = description.lastIndexOf(' ', split - 1);
      if (space <= 0) break;
      split = space;
    }
    tft.drawString(description.substring(0, split), 12, lineY, 1);
    description = split < description.length() ? description.substring(split + 1) : String();
    lineY += 14;
  }

  tft.fillRect(8, 131, 304, 73, card);
  tft.drawRect(8, 131, 304, 73, 0xB596);
  if (step == 0) {
    String ssid = settings_obj.loadSetting<String>("WiFiSSID");
    if (!ssid.length()) ssid = "No saved network";
    while (ssid.length() && tft.textWidth(ssid, 2) > 280) ssid.remove(ssid.length() - 1);
    tft.setTextColor(ink, card);
    tft.drawString(ssid, 16, 140, 2);
    tft.fillRect(16, 168, 138, 29, blue);
    tft.fillRect(166, 168, 138, 29, 0x31A7);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, blue);
    tft.drawString("SCAN WI-FI", 85, 182, 2);
    tft.setTextColor(TFT_WHITE, 0x31A7);
    tft.drawString("ENTER MANUALLY", 235, 182, 1);
    tft.setTextDatum(TL_DATUM);
  } else if (step == 4) {
    // Two columns give every switch a touch target at least 23 pixels high.
    for (uint8_t i = 0; i < 6; ++i) {
      const int x = 13 + (i % 2) * 149;
      const int y = 134 + (i / 2) * 23;
      const bool focused = i == firstRunWizardTool;
      const bool enabled = settings_obj.loadSetting<bool>(toolKeys[i]);
      const uint16_t fill = focused ? 0xC63B : card;
      tft.fillRect(x, y, 145, 22, fill);
      tft.setTextColor(ink, fill);
      tft.drawString(toolLabels[i], x + 4, y + 7, 1);
      tft.setTextDatum(TR_DATUM);
      tft.setTextColor(enabled ? blue : 0x7BEF, fill);
      tft.drawString(enabled ? "ON" : "OFF", x + 141, y + 7, 1);
      tft.setTextDatum(TL_DATUM);
    }
  } else {
    String value;
    if (step == 1) value = String(settings_obj.loadSetting<int>("Brightness")) + "% brightness";
    else if (step == 2) value = settings_obj.loadSetting<int>("TextScale") == 2 ? "Large text" : "Compact text";
    else if (step == 3) value = String(layoutNames[constrain(settings_obj.loadSetting<int>("MenuLayout"), 0, 2)]) + " layout";
    else value = "Ready to open Marauder";
    tft.setTextColor(ink, card);
    tft.drawString(value, 17, 145, 2);
    tft.setTextColor(blue, card);
    tft.drawString(step == 5 ? "Tap here to finish" : "Tap here or press C to change", 17, 178, 1);
  }

  tft.fillRect(0, 212, 320, 28, ink);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(step ? TFT_WHITE : 0x7BEF, ink);
  tft.drawString("BACK", 12, 226, 1);
  tft.setTextColor(TFT_WHITE, ink);
  tft.drawString(step == 4 ? "TOGGLE" : (step == 5 ? "FINISH" : (step == 0 ? "SCAN" : "CHANGE")), 115, 226, 1);
  tft.setTextDatum(MR_DATUM);
  tft.setTextColor(0x5DBF, ink);
  tft.drawString(step == 5 ? "FINISH" : "NEXT", 308, 226, 1);
  tft.setTextDatum(TL_DATUM);
}

void MenuFunctions::handleFirstRunWizard(bool touchPressed, int16_t x, int16_t y,
                                         bool up, bool down, bool left, bool right, bool open) {
  static const char *const toolKeys[] = {
    "ForcePMKID", "ForceProbe", "SavePCAP", "EnableLED", "ChannelHop", "Tooltips"
  };
  auto finish = [this]() {
    if (!settings_obj.saveSetting<bool>("WiFiSetupComplete", true)) return;
    firstRunWizardActive = false;
    changeMenu(&mainMenu);
  };
  auto movePage = [this, &finish](int delta) {
    const uint32_t now = millis();
    if (lastWizardNavigationMs && now - lastWizardNavigationMs < 350) return;
    lastWizardNavigationMs = now;
    if (delta > 0 && firstRunWizardStep >= 5) { finish(); return; }
    const int target = constrain(static_cast<int>(firstRunWizardStep) + delta, 0, 5);
    if (target != firstRunWizardStep) {
      firstRunWizardStep = target;
      drawFirstRunWizard();
    }
  };
  auto edit = [this, &finish](int action) {
    if (firstRunWizardStep == 0) {
      if (action == 1) {
        wifi_scan_obj.currentScanMode = LV_JOIN_WIFI;
        addWiFiCredentialsGFX();
      } else {
        networkSetupMenu.parentMenu = &wifiSetupMenu;
        findWiFiNetworks();
      }
    } else if (firstRunWizardStep == 1) {
      int brightness = settings_obj.loadSetting<int>("Brightness");
      brightness = brightness >= 100 ? 20 : brightness + 20;
      if (settings_obj.saveSetting<int>("Brightness", brightness)) setTDeckBrightness(brightness);
      drawFirstRunWizard();
    } else if (firstRunWizardStep == 2) {
      const int scale = settings_obj.loadSetting<int>("TextScale") == 2 ? 1 : 2;
      settings_obj.saveSetting<int>("TextScale", scale);
      drawFirstRunWizard();
    } else if (firstRunWizardStep == 3) {
      const int next = (settings_obj.loadSetting<int>("MenuLayout") + 1) % 3;
      if (settings_obj.saveSetting<int>("MenuLayout", next)) layout = static_cast<Layout>(next);
      drawFirstRunWizard();
    } else if (firstRunWizardStep == 4) {
      const String key = toolKeys[firstRunWizardTool];
      settings_obj.saveSetting<bool>(key, !settings_obj.loadSetting<bool>(key));
      drawFirstRunWizard();
    } else finish();
  };

  if (touchRearmLocked) {
    if (touchPressed) touchReleaseFrames = 0;
    else if (++touchReleaseFrames >= 3) {
      touchRearmLocked = false;
      touchReleaseFrames = 0;
    }
    return;
  }
  if (touchPressed) {
    if (!touchDown) {
      touchDown = true;
      touchStartY = y;
      touchEntry = -1;
      if (y >= 212) touchEntry = x < 100 ? -2 : (x < 220 ? -3 : -4);
      else if (firstRunWizardStep == 0 && y >= 166 && y < 204)
        touchEntry = x < 160 ? -5 : -7;
      else if (firstRunWizardStep == 4 && y >= 134 && y < 203 && x >= 13 && x < 307)
        touchEntry = 10 + constrain(((y - 134) / 23) * 2 + (x >= 162 ? 1 : 0), 0, 5);
      else if (y >= 131 && y < 204) touchEntry = -5;
    } else if (touchStartY >= 0 && abs(y - touchStartY) > 25) touchEntry = -1;
    touchReleaseFrames = 0;
    return;
  }
  if (touchDown) {
    if (++touchReleaseFrames < 3) return;
    touchDown = false;
    touchReleaseFrames = 0;
    touchStartY = -1;
    const int action = touchEntry;
    touchEntry = -1;
    if (action != -1) {
      touchRearmLocked = true;
      if (action == -2) movePage(-1);
      else if (action == -4) movePage(1);
      else if (action >= 10 && action < 16) {
        firstRunWizardTool = action - 10;
        edit(0);
      } else if (action == -7) edit(1);
      else edit(0);
    }
    return;
  }
  if (left || trackball_obj.menuPress(TRACKBALL_LEFT)) movePage(-1);
  else if (right || trackball_obj.menuPress(TRACKBALL_RIGHT)) movePage(1);
  else if (firstRunWizardStep == 4 && (up || trackball_obj.menuPress(TRACKBALL_UP))) {
    firstRunWizardTool = (firstRunWizardTool + 5) % 6;
    drawFirstRunWizard();
  } else if (firstRunWizardStep == 4 && (down || trackball_obj.menuPress(TRACKBALL_DOWN))) {
    firstRunWizardTool = (firstRunWizardTool + 1) % 6;
    drawFirstRunWizard();
  } else if (open) edit(0);
}

void MenuFunctions::drawDeckMenu() {
  if (!current_menu || !current_menu->list) return;
  auto &tft = display_obj.tft;
  auto *menu = current_menu;
  const int count = menu->list->size();
  const int rows = visibleRows();
  const int view = static_cast<int>(layout);
  menu->selected = constrain(static_cast<int>(menu->selected), 0, max(0, count - 1));
  const int selected = menu->selected;
  menu_start_index = layout == Layout::Scroll
      ? constrain(selected - rows / 2, 0, max(0, count - rows))
      : (selected / rows) * rows;

  tft.setFreeFont(nullptr);
  tft.setTextWrap(false);
  tft.setTextSize(1);
  tft.fillScreen(background);
  drawStatusBar();
  tft.fillRect(0, 16, 320, 28, panel);
  tft.drawFastHLine(0, 43, 320, panelEdge);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(0xBDF7, panel);
  tft.drawString("M", 12, 30, 2);
  tft.setTextColor(0xFFFF, panel);
  String title = menu == &mainMenu ? "MARAUDER" : menu->name;
  while (title.length() && tft.textWidth(title, 2) > 226) title.remove(title.length() - 1);
  tft.drawString(title, 34, 30, 2);
  tft.setTextDatum(TR_DATUM);
  tft.setTextColor(accent, panel);
  if (count) tft.drawString(String(selected + 1) + "/" + String(count), 308, 30, 1);
  tft.setTextDatum(TL_DATUM);

  const bool tiles = layout == Layout::Icons;
  for (int slot = 0; slot < rows && menu_start_index + slot < count; ++slot) {
    const int index = menu_start_index + slot;
    const auto node = menu->list->get(index);
    const auto bounds = entryBounds(view, slot);
    const bool focused = index == selected;
    const uint16_t fill = focused ? selectedPanel : panel;
    tft.fillRect(bounds.x, bounds.y, bounds.width, bounds.height, fill);
    tft.drawRect(bounds.x, bounds.y, bounds.width, bounds.height, focused ? accent : panelEdge);
    if (focused) tft.fillRect(bounds.x, bounds.y, 3, bounds.height, accent);

    if (tiles && node.icon < 36 && node.icon != 0)
      tft.drawXBitmap(bounds.x + 8, bounds.y + 11, menu_icons[node.icon], 22, 22,
                      focused ? accent : 0xBDF7);
    String label = node.name;
    if (menu == &settingsMenu) {
      if (label == "Menu layout") label += String("  ") + layoutNames[view];
      else if (label == "Backlight brightness") label += "  " + String(settings_obj.loadSetting<int>("Brightness")) + "%";
      else if (label == "Text scale") label += settings_obj.loadSetting<int>("TextScale") == 2 ? "  Large" : "  Compact";
      else if (label == "Wi-Fi credentials") label += settings_obj.loadSetting<String>("WiFiSSID").length() ? "  Saved" : "  Not set";
      else if (settings_obj.getSettingType(label) == "bool") label += settings_obj.loadSetting<bool>(label) ? "  On" : "  Off";
    }
    const int textX = tiles ? bounds.x + 37 : bounds.x + 10;
    const int textY = tiles ? bounds.y + bounds.height / 2 : bounds.y + bounds.height / 2;
    const int font = settings_obj.loadSetting<int>("TextScale") == 2 && !tiles ? 4 : 2;
    const int available = bounds.width - (tiles ? 42 : 18);
    while (label.length() && tft.textWidth(label, font) > available) label.remove(label.length() - 1);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(focused ? 0xFFFF : 0xD6BA, fill);
    tft.drawString(label, textX, textY, font);
    if (tiles && menu == &mainMenu) {
      Menu *folders[] = {&wifiMenu, &bluetoothMenu, &filesMenu, &gpsInfoMenu, &deviceMenu, &settingsMenu};
      if (index < 6 && folders[index]->list) {
        const int items = max(0, folders[index]->list->size() - 1);
        tft.setTextDatum(TL_DATUM);
        tft.setTextColor(0x9CF3, fill);
        tft.drawString(String(items) + " items", bounds.x + 37, bounds.y + 34, 1);
      }
    }
  }

  // A small contextual hint keeps the screen readable and avoids a second pane.
  tft.fillRect(8, 204, 304, 7, background);
  if (settings_obj.loadSetting<bool>("Tooltips") && count) {
    tft.setTextColor(0x9CF3, background);
    String hint = menu->list->get(selected).name;
    while (hint.length() && tft.textWidth(hint, 1) > 300) hint.remove(hint.length() - 1);
    tft.drawString(hint, 10, 207, 1);
  }
  tft.fillRect(0, 215, 320, 25, 0x18E3);
  tft.drawFastHLine(0, 215, 320, panelEdge);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(menu->parentMenu ? 0xFFFF : 0x7392, 0x18E3);
  tft.drawString(menu->parentMenu ? "A  BACK" : "A", 10, 228, 1);
  tft.setTextColor(0xBDF7, 0x18E3);
  tft.drawString("UP/DOWN MOVE", 91, 228, 1);
  tft.setTextColor(accent, 0x18E3);
  tft.drawString("C  OPEN", 222, 228, 1);
  tft.setTextDatum(TL_DATUM);
}

void MenuFunctions::handleDeckMenu(bool pressed, int16_t x, int16_t y,
                                   bool up, bool down, bool left, bool right, bool open) {
  if (!current_menu || !current_menu->list || !current_menu->list->size() ||
      display_obj.headless_mode) return;
  auto *menu = current_menu;
  const int count = menu->list->size();
  if (this->touchRearmLocked) {
    if (pressed) this->touchReleaseFrames = 0;
    else if (++this->touchReleaseFrames >= 12) {
      this->touchRearmLocked = false;
      this->touchReleaseFrames = 0;
    }
    return;
  }
  if (pressed) {
    if (!touchDown) {
      touchEntry = -1;
      touchStartY = y;
      #ifdef HAS_GPS
      if (y < 44 && x < 56 && gpsInfoMenu.list) {
        // The SAT badge in the top notification bar opens the GPS status/tools.
        touchEntry = -6;
      } else
      #endif
      if (y >= 215 && x < 88 && menu->parentMenu) touchEntry = -2;
      else
      for (int slot = 0; slot < visibleRows() && menu_start_index + slot < count; ++slot) {
        const auto bounds = entryBounds(static_cast<int>(layout), slot);
        if (x >= bounds.x && x < bounds.x + bounds.width &&
            y >= bounds.y && y < bounds.y + bounds.height) {
          touchEntry = menu_start_index + slot;
          break;
        }
      }
    } else if (touchStartY >= 0 && y >= 0 && abs(y - touchStartY) > 34) {
      touchEntry = y < touchStartY ? -4 : -3;
    }
    touchReleaseFrames = 0;
    touchDown = true;
    return;
  }
  if (touchDown) {
    // GT911 can briefly report no points during a held touch. Require two
    // consecutive released samples so a one-frame dropout cannot activate
    // the same tile twice or produce a spurious tap while dragging.
    if (++touchReleaseFrames < 6) return;
    touchReleaseFrames = 0;
    touchDown = false;
    touchStartY = -1;
    const int entry = touchEntry;
    touchEntry = -1;
    if (entry != -1) {
      this->touchRearmLocked = true;
      this->touchReleaseFrames = 0;
    }
    if (entry == -2 && menu->parentMenu) {
      changeMenu(menu->parentMenu);
      return;
    }
    #ifdef HAS_GPS
    if (entry == -6 && gpsInfoMenu.list) {
      changeMenu(&gpsInfoMenu);
      return;
    }
    #endif
    if (entry == -3 || entry == -4) {
      menu->selected = constrain(static_cast<int>(menu->selected) +
                                 (entry == -4 ? 1 : -1), 0, count - 1);
      drawDeckMenu();
      return;
    }
    if (entry >= 0 && entry < count) {
      menu->selected = entry;
      const auto action = menu->list->get(entry).callable;
      if (action) action();
      return;
    }
  }

  int next = menu->selected;
  const int step = 1;
  if (up || trackball_obj.menuPress(TRACKBALL_UP)) next = max(0, next - step);
  else if (down || trackball_obj.menuPress(TRACKBALL_DOWN)) next = min(count - 1, next + step);
  else if (menu->parentMenu && (left || trackball_obj.menuPress(TRACKBALL_LEFT))) {
    next = max(0, next - 1);
  } else if (menu->parentMenu && (right || trackball_obj.menuPress(TRACKBALL_RIGHT))) {
    next = min(count - 1, next + 1);
  }
  const uint32_t now = millis();
  if (next != menu->selected &&
      (this->lastMenuNavigationMs == 0 || now - this->lastMenuNavigationMs >= 180)) {
    this->lastMenuNavigationMs = now;
    menu->selected = next;
    drawDeckMenu();
  }
  if (open) {
    const auto action = menu->list->get(menu->selected).callable;
    if (action) action();
  }
}

#endif
