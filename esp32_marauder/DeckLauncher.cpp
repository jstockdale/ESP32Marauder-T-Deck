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

constexpr uint16_t background = 0x0862;
constexpr uint16_t panel = 0x18E4;
constexpr uint16_t accent = 0xC629;
constexpr uint16_t panelEdge = 0x32A6;
constexpr uint16_t selectedPanel = 0x2940;
const char *const layoutNames[] = {"List", "Icons", "Scroll"};
}

uint8_t MenuFunctions::visibleRows() const {
  return layout == Layout::Icons ? 6 : 5;
}

void MenuFunctions::drawFirstRunWizard() {
  auto &tft = display_obj.tft;
  static const char *const titles[] = {
    "HOME WI-FI", "BRIGHTNESS", "TEXT SIZE", "MENU LAYOUT", "TOOL OPTIONS", "READY"
  };
  static const char *const descriptions[] = {
    "Save a network for updates and online features. This does not create a hotspot.",
    "Set a comfortable screen brightness. You can change it later in Settings.",
    "Choose the text size used by the menus.",
    "Choose how Marauder menus are arranged on this screen.",
    "Review the existing tool behavior switches. Each switch can be skipped.",
    "Setup is complete. All of these choices remain available in Settings."
  };
  static const char *const toolKeys[] = {
    "ForcePMKID", "ForceProbe", "SavePCAP", "EnableLED", "ChannelHop", "Tooltips"
  };
  static const char *const toolLabels[] = {
    "Force PMKID", "Force probe", "Save PCAP", "Enable LED", "Channel hop", "Tooltips"
  };
  const uint8_t step = min(firstRunWizardStep, static_cast<uint8_t>(5));

  tft.setFreeFont(nullptr);
  tft.setTextWrap(false);
  tft.setTextSize(1);
  if (!firstRunWizardDrawn) {
    tft.fillScreen(0x10A3);
    drawStatusBar();
    tft.fillRect(0, 16, 320, 28, 0x39A7);
    tft.drawFastHLine(0, 44, 320, TFT_YELLOW);
    tft.setTextColor(TFT_WHITE, 0x39A7);
    tft.setTextDatum(ML_DATUM);
    tft.drawString("FIRST-RUN SETUP", 8, 29, 2);
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(TFT_YELLOW, 0x39A7);
    tft.drawString("1 / 6", 312, 29, 2);
    firstRunWizardDrawn = true;
  }

  tft.fillRect(0, 48, 320, 164, 0x10A3);
  tft.setTextDatum(TR_DATUM);
  tft.setTextColor(TFT_YELLOW, 0x39A7);
  tft.fillRect(268, 16, 52, 27, 0x39A7);
  tft.drawString(String(step + 1) + " / 6", 312, 29, 2);

  for (uint8_t i = 0; i < 6; ++i)
    tft.fillRect(8 + i * 51, 49, 46, 3, i <= step ? TFT_YELLOW : 0x39A7);

  tft.fillRoundRect(8, 58, 304, 145, 5, 0x2124);
  tft.drawRoundRect(8, 58, 304, 145, 5, 0xC629);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_YELLOW, 0x2124);
  tft.drawString(titles[step], 18, 71, 2);
  tft.setTextColor(TFT_WHITE, 0x2124);

  String explanation = descriptions[step];
  int lineY = 96;
  while (step != 4 && explanation.length() && lineY < 134) {
    int split = explanation.length();
    while (split > 1 && tft.textWidth(explanation.substring(0, split), 1) > 282) {
      int space = explanation.lastIndexOf(' ', split - 1);
      if (space <= 0) break;
      split = space;
    }
    tft.drawString(explanation.substring(0, split), 18, lineY, 1);
    explanation = split < explanation.length() ? explanation.substring(split + 1) : String();
    lineY += 13;
  }

  String value;
  switch (step) {
    case 0: {
      const String ssid = settings_obj.loadSetting<String>("WiFiSSID");
      value = ssid.length() ? "Saved network: " + ssid : "No network saved";
      break;
    }
    case 1:
      value = "Brightness: " + String(settings_obj.loadSetting<int>("Brightness")) + "%";
      break;
    case 2:
      value = settings_obj.loadSetting<int>("TextScale") == 2 ? "Text size: Large" : "Text size: Compact";
      break;
    case 3: {
      static const char *const names[] = {"List", "Icons", "Scroll"};
      const int selectedLayout = constrain(settings_obj.loadSetting<int>("MenuLayout"), 0, 2);
      value = String("Layout: ") + names[selectedLayout];
      break;
    }
    case 4:
      for (uint8_t i = 0; i < 6; ++i) {
        const int y = 112 + i * 12;
        const bool focused = i == firstRunWizardTool;
        const bool enabled = settings_obj.loadSetting<bool>(toolKeys[i]);
        tft.setTextColor(focused ? TFT_YELLOW : TFT_WHITE, 0x2124);
        tft.drawString(String(focused ? "> " : "  ") + toolLabels[i], 18, y, 1);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(enabled ? "ON" : "OFF", 300, y, 1);
        tft.setTextDatum(TL_DATUM);
      }
      tft.setTextColor(TFT_LIGHTGREY, 0x2124);
      tft.drawString("Up/Down selects  C or tap toggles", 18, 188, 1);
      break;
    default:
      value = "Press C or tap Finish to return home.";
      break;
  }

  if (step != 4) {
    tft.setTextColor(TFT_GREEN, 0x2124);
    tft.drawString(value, 18, 150, 2);
    tft.fillRoundRect(18, 170, 284, 24, 4, 0x2940);
    tft.drawRoundRect(18, 170, 284, 24, 4, TFT_YELLOW);
    tft.setTextColor(TFT_WHITE, 0x2940);
    tft.setTextDatum(MC_DATUM);
    const char *actionLabel = step == 0 ? "SCAN / CHOOSE NETWORK" :
                              (step == 5 ? "FINISH SETUP" : "C / TAP TO CHANGE");
    tft.drawString(actionLabel, 160, 182, 1);
    tft.setTextDatum(TL_DATUM);
  }

  tft.fillRect(0, 212, 320, 28, 0x18E4);
  tft.drawFastHLine(0, 212, 320, 0x32A6);
  tft.setTextColor(TFT_WHITE, 0x18E4);
  tft.drawString(step == 0 ? "A  EXIT" : "A  BACK", 8, 224, 1);
  tft.setTextColor(TFT_YELLOW, 0x18E4);
  tft.drawString("SKIP", 125, 224, 1);
  tft.drawString(step == 5 ? "FINISH >" : "NEXT >", 250, 224, 1);
}

void MenuFunctions::handleFirstRunWizard(bool touchPressed, int16_t x, int16_t y,
                                         bool up, bool down, bool left, bool right, bool open) {
  static const char *const toolKeys[] = {
    "ForcePMKID", "ForceProbe", "SavePCAP", "EnableLED", "ChannelHop", "Tooltips"
  };
  auto finishWizard = [this]() {
    settings_obj.saveSetting<bool>("WiFiSetupComplete", true);
    firstRunWizardActive = false;
    changeMenu(&mainMenu);
  };
  auto advanceWizard = [this, finishWizard]() {
    if (firstRunWizardStep >= 5) finishWizard();
    else {
      ++firstRunWizardStep;
      drawFirstRunWizard();
    }
  };
  auto backWizard = [this, finishWizard]() {
    if (firstRunWizardStep == 0) finishWizard();
    else {
      --firstRunWizardStep;
      drawFirstRunWizard();
    }
  };
  auto configure = [this, finishWizard]() {
    switch (firstRunWizardStep) {
      case 0:
        networkSetupMenu.parentMenu = &wifiSetupMenu;
        findWiFiNetworks();
        break;
      case 1: {
        int brightness = settings_obj.loadSetting<int>("Brightness");
        brightness = brightness >= 100 ? 20 : brightness + 20;
        if (settings_obj.saveSetting<int>("Brightness", brightness)) setTDeckBrightness(brightness);
        drawFirstRunWizard();
        break;
      }
      case 2: {
        const int scale = settings_obj.loadSetting<int>("TextScale") == 1 ? 2 : 1;
        settings_obj.saveSetting<int>("TextScale", scale);
        drawFirstRunWizard();
        break;
      }
      case 3: {
        const int nextLayout = (settings_obj.loadSetting<int>("MenuLayout") + 1) % 3;
        settings_obj.saveSetting<int>("MenuLayout", nextLayout);
        layout = static_cast<Layout>(nextLayout);
        drawFirstRunWizard();
        break;
      }
      case 4: {
        const String key = toolKeys[firstRunWizardTool];
        settings_obj.saveSetting<bool>(key, !settings_obj.loadSetting<bool>(key));
        drawFirstRunWizard();
        break;
      }
      default:
        finishWizard();
        break;
    }
  };

  if (touchPressed) {
    if (!touchDown) {
      touchEntry = -1;
      if (y >= 212) {
        if (x < 96) touchEntry = -2;
        else if (x < 220) touchEntry = -3;
        else touchEntry = -4;
      } else if (firstRunWizardStep == 4 && y >= 108 && y < 184) {
        firstRunWizardTool = constrain((y - 112) / 12, 0, 5);
        touchEntry = -6;
      } else if (y >= 160 && y < 205) {
        touchEntry = -5;
      }
    }
    touchReleaseFrames = 0;
    touchDown = true;
    return;
  }
  if (touchDown) {
    // GT911 can momentarily drop a held contact during redraws. Require a
    // stable release before firing Next/Skip so one tap cannot traverse pages.
    if (++touchReleaseFrames < 6) return;
    touchReleaseFrames = 0;
    touchDown = false;
    const int entry = touchEntry;
    touchEntry = -1;
    if (entry == -2) backWizard();
    else if (entry == -3) advanceWizard();
    else if (entry == -4) finishWizard();
    else if (entry == -5 || entry == -6) configure();
    return;
  }

  if (left || trackball_obj.menuPress(TRACKBALL_LEFT)) backWizard();
  else if (right || trackball_obj.menuPress(TRACKBALL_RIGHT)) advanceWizard();
  else if ((up || trackball_obj.menuPress(TRACKBALL_UP)) && firstRunWizardStep == 4)
    firstRunWizardTool = (firstRunWizardTool + 5) % 6, drawFirstRunWizard();
  else if ((down || trackball_obj.menuPress(TRACKBALL_DOWN)) && firstRunWizardStep == 4)
    firstRunWizardTool = (firstRunWizardTool + 1) % 6, drawFirstRunWizard();
  else if (open) configure();
}

void MenuFunctions::drawDeckMenu() {
  if (!current_menu || !current_menu->list) return;
  auto &tft = display_obj.tft;
  auto *menu = current_menu;
  const int count = menu->list->size();
  const int rows = visibleRows();
  const int view = static_cast<int>(layout);
  const bool setupWizard = menu == &wifiSetupMenu;
  menu->selected = constrain(static_cast<int>(menu->selected), 0, max(0, count - 1));
  const int selected = menu->selected;
  menu_start_index = layout == Layout::Scroll
      ? constrain(selected - rows / 2, 0, max(0, count - rows))
      : (selected / rows) * rows;

  tft.setFreeFont(nullptr);
  tft.setTextWrap(false);
  tft.setTextSize(1);
  tft.setTextDatum(TL_DATUM);
  tft.fillRect(0, STATUS_BAR_WIDTH, 320, 240 - STATUS_BAR_WIDTH,
               setupWizard ? 0x10A3 : background);
  drawStatusBar();
  tft.fillRect(0, 16, 320, 27, setupWizard ? 0x39A7 : panel);
  tft.fillRect(0, 42, 320, 2, setupWizard ? TFT_YELLOW : accent);
  tft.fillRoundRect(5, 20, 34, 20, 3, menu->parentMenu ? panelEdge : accent);
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(menu->parentMenu ? TFT_WHITE : background,
                   menu->parentMenu ? panelEdge : accent);
  tft.drawString(menu->parentMenu ? "<" : "M", 22, 30, 2);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(TFT_WHITE, setupWizard ? 0x39A7 : panel);
  String title = setupWizard ? "FIRST RUN WIZARD" : (menu == &mainMenu ? "MARAUDER" : menu->name);
  while (title.length() && tft.textWidth(title, 2) > 202) title.remove(title.length() - 1);
  tft.drawString(title, 46, 29, 2);
  if (count) {
    tft.setTextDatum(TR_DATUM);
    tft.setTextColor(accent, panel);
    tft.drawString(String(selected + 1) + "/" + String(count), 312, 21, 2);
    tft.setTextDatum(TL_DATUM);
  }

  if (layout == Layout::Icons) {
    const bool home = menu == &mainMenu;
    const char *const captions[] = {"WI-FI", "BT", "DEVICE", "SETTINGS", "HEADLESS", "REBOOT"};
    Menu *const preview[] = {&wifiMenu, &bluetoothMenu, &deviceMenu, &settingsMenu, nullptr, nullptr};
    for (int slot = 0; slot < rows && menu_start_index + slot < count; ++slot) {
      const int index = menu_start_index + slot;
      const int y = 47 + slot * 25;
      const bool focused = index == selected;
      const uint16_t fill = focused ? selectedPanel : panel;
      tft.fillRoundRect(7, y, 101, 23, 3, fill);
      tft.drawRoundRect(7, y, 101, 23, 3, focused ? accent : panelEdge);
      const auto node = menu->list->get(index);
      if (node.icon < 36 && node.icon != 0)
        tft.drawXBitmap(14, y + 1, menu_icons[node.icon], 22, 22, focused ? accent : TFT_WHITE);
      else {
        tft.setTextColor(focused ? accent : TFT_LIGHTGREY, fill);
        tft.drawString(String(index + 1), 18, y + 8, 1);
      }
      tft.setTextColor(focused ? accent : TFT_WHITE, fill);
      tft.setTextDatum(ML_DATUM);
      String railLabel = home ? String(captions[index]) : node.name;
      while (railLabel.length() && tft.textWidth(railLabel, 1) > 64)
        railLabel.remove(railLabel.length() - 1);
      tft.drawString(railLabel, 40, y + 12, 1);
    }

    const uint16_t infoPanel = setupWizard ? 0x2124 : panel;
    tft.fillRoundRect(114, 47, 199, 151, 4, infoPanel);
    tft.drawRoundRect(114, 47, 199, 151, 4, setupWizard ? TFT_YELLOW : panelEdge);
    tft.fillRect(115, 73, 197, 2, setupWizard ? TFT_YELLOW : accent);
    tft.setTextColor(TFT_WHITE, infoPanel);
    tft.setTextDatum(ML_DATUM);
    String panelTitle = setupWizard ? "SETUP GUIDE" : (home ? String(captions[min(selected, 5)]) : menu->name);
    while (panelTitle.length() && tft.textWidth(panelTitle, 2) > 156)
      panelTitle.remove(panelTitle.length() - 1);
    tft.drawString(panelTitle, 122, 60, 2);
    tft.setTextColor(setupWizard ? TFT_YELLOW : accent, infoPanel);
    tft.drawString(setupWizard ? "STEP" : "///", 284, 60, 2);

    if (setupWizard) {
      const char *const explanations[] = {
        "Search nearby Wi-Fi networks, then choose one to save.",
        "Enter a network name and password with the keyboard.",
        "Open brightness, text size, layout and tool options.",
        "Finish now. You can revisit settings from the main menu."
      };
      const char *const lines[][3] = {
        {"Scan nearby networks", "Choose a network", "Save credentials"},
        {"Enter SSID and password", "Credentials stay on device", "Press Enter to save"},
        {"Display and menu options", "Tool behavior switches", "Change any time"},
        {"Finish first-run setup", "Open Settings later", "No restart required"}
      };
      const int step = min(selected, 3);
      tft.setTextColor(TFT_YELLOW, infoPanel);
      tft.drawString("STEP " + String(step + 1) + " OF 4", 124, 84, 1);
      tft.setTextColor(TFT_WHITE, infoPanel);
      for (int line = 0; line < 3; ++line)
        tft.drawString(lines[step][line], 124, 102 + line * 17, 1);
      tft.setTextColor(TFT_LIGHTGREY, infoPanel);
      String detail = explanations[step];
      if (tft.textWidth(detail, 1) > 176) {
        const int split = detail.indexOf(' ', detail.length() / 2);
        String first = detail.substring(0, split);
        tft.drawString(first, 124, 157, 1);
        tft.drawString(detail.substring(split + 1), 124, 169, 1);
      } else {
        tft.drawString(detail, 124, 157, 1);
      }
    } else if (home && selected < 4 && preview[selected] && preview[selected]->list) {
      const int previewCount = preview[selected]->list->size();
      int shown = 0;
      for (int index = 1; index < previewCount && shown < 4; ++index) {
        String label = preview[selected]->list->get(index).name;
        while (label.length() && tft.textWidth(label, 2) > 170) label.remove(label.length() - 1);
        tft.setTextColor(shown == 0 ? accent : TFT_WHITE, panel);
        tft.drawString(label, 124, 88 + shown * 20, 2);
        ++shown;
      }
      if (!shown) {
        tft.setTextColor(TFT_LIGHTGREY, panel);
        tft.drawString("Open menu", 124, 97, 2);
      }
    } else if (home) {
      tft.setTextColor(TFT_LIGHTGREY, panel);
      tft.drawString(selected == 4 ? "Turn display off" : "Restart device", 124, 98, 2);
      tft.drawString("Select to continue", 124, 122, 1);
    } else {
      tft.setTextColor(accent, panel);
      tft.drawString("SELECTED TOOL", 124, 88, 1);
      String label = menu->list->get(selected).name;
      while (label.length() && tft.textWidth(label, 2) > 176)
        label.remove(label.length() - 1);
      tft.setTextColor(TFT_WHITE, panel);
      tft.drawString(label, 124, 111, 2);
      tft.setTextColor(TFT_LIGHTGREY, panel);
      tft.drawString(String(selected + 1) + " OF " + String(count), 124, 138, 1);
    }
    tft.fillRoundRect(205, 169, 99, 22, 3, home && selected == 5 ? accent : selectedPanel);
    tft.drawRoundRect(205, 169, 99, 22, 3, accent);
    tft.setTextColor(home && selected == 5 ? background : TFT_WHITE,
                     home && selected == 5 ? accent : selectedPanel);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(home && selected == 5 ? "RESTART" : "OPEN", 254, 180, 2);
    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_LIGHTGREY, background);
    tft.drawString("C / TAP: OPEN", 9, 204, 1);
    tft.fillRect(0, 215, 320, 25, panel);
    tft.drawFastHLine(0, 215, 320, panelEdge);
    tft.setTextColor(menu->parentMenu ? TFT_WHITE : TFT_DARKGREY, panel);
    tft.drawString("< BACK", 8, 224, 1);
    tft.setTextColor(menu->parentMenu ? TFT_WHITE : TFT_DARKGREY, panel);
    if (menu->parentMenu) {
      tft.drawString("PREV ITEM", 92, 224, 1);
      tft.drawString("NEXT ITEM >", 242, 224, 1);
    }
    tft.setTextColor(accent, panel);
    tft.drawString(String(menu_start_index / rows + 1) + "/" +
                   String(max(1, (count + rows - 1) / rows)), 206, 224, 1);
    return;
  }

  const bool large = settings_obj.loadSetting<int>("TextScale") == 2;
  const int font = large && layout != Layout::Icons ? 4 : 2;
  for (int slot = 0; slot < rows && menu_start_index + slot < count; ++slot) {
    const int index = menu_start_index + slot;
    const auto node = menu->list->get(index);
    const auto bounds = entryBounds(view, slot);
    const bool focused = index == selected;
    const uint16_t fill = focused ? selectedPanel : panel;
    tft.fillRoundRect(bounds.x, bounds.y, bounds.width, bounds.height, 4, fill);
    tft.drawRoundRect(bounds.x, bounds.y, bounds.width, bounds.height, 4,
                      focused ? accent : panelEdge);
    tft.setTextColor(TFT_WHITE, fill);
    String label = node.name;
    if (menu == &settingsMenu) {
      if (label == "Menu layout") label += String("  ") + layoutNames[view];
      else if (label == "Backlight brightness") label += "  " + String(settings_obj.loadSetting<int>("Brightness")) + "%";
      else if (label == "Text scale") label += large ? "  Large" : "  Compact";
      else if (label == "Wi-Fi credentials") label += settings_obj.loadSetting<String>("WiFiSSID").length() == 0 ? "  Not set" : "  Saved";
      else if (settings_obj.getSettingType(label) == "bool") label += settings_obj.loadSetting<bool>(label) ? "  On" : "  Off";
    }
    const bool tiles = layout == Layout::Icons;
    const int x = tiles ? bounds.x + 35 : bounds.x + 10;
    const int y = tiles ? bounds.y + 13 : bounds.y + bounds.height / 2;
    if (tiles && node.icon < 36 && node.icon != 0) {
      tft.drawXBitmap(bounds.x + 7, bounds.y + 11, menu_icons[node.icon], 22, 22,
                      focused ? accent : TFT_WHITE);
    } else if (tiles) {
      tft.drawRoundRect(bounds.x + 7, bounds.y + 11, 24, 21, 3, accent);
      tft.setTextDatum(MC_DATUM);
      tft.drawString(String(index + 1), bounds.x + 19, bounds.y + 21, 1);
    }
    if (!tiles) {
      tft.fillRect(bounds.x, bounds.y + 4, 3, bounds.height - 8, accent);
    }
    const int available = bounds.width - (tiles ? 43 : 40);
    if (tft.textWidth(label, font) > available) {
      while (label.length() && tft.textWidth(label + "...", font) > available)
        label.remove(label.length() - 1);
      label += "...";
    }
    tft.setTextDatum(ML_DATUM);
    tft.drawString(label, x, y, font);
    if (tiles && menu == &mainMenu) {
      const char *const captions[] = {"NETWORK", "RADIO", "HARDWARE", "DISPLAY", "SCREEN OFF", "RESTART"};
      tft.setTextColor(focused ? accent : TFT_LIGHTGREY, fill);
      tft.drawString(captions[index], x, bounds.y + 31, 1);
    }
  }

  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(TFT_LIGHTGREY, background);
  if (settings_obj.loadSetting<bool>("Tooltips") && count) {
    const String item = menu->list->get(selected).name;
    String hint = item;
    if (item == "Menu layout") hint = "Choose List, Icons or Scroll";
    if (item == "Channel summary") hint = "Observed APs by channel";
    if (item == "Wi-Fi link details") hint = "IP, channel and signal";
    while (hint.length() && tft.textWidth(hint, 1) > 304) hint.remove(hint.length() - 1);
    tft.drawString(hint, 8, 204, 1);
  }
  tft.fillRect(0, 215, 320, 25, panel);
  tft.drawFastHLine(0, 215, 320, panelEdge);
  tft.setTextColor(menu->parentMenu ? TFT_WHITE : TFT_DARKGREY, panel);
  tft.drawString("< BACK", 8, 224, 1);
  tft.setTextColor(menu->parentMenu ? TFT_WHITE : TFT_DARKGREY, panel);
  if (menu->parentMenu) {
    tft.drawString("PREV ITEM", 92, 224, 1);
    tft.drawString("NEXT ITEM >", 242, 224, 1);
  }
  tft.setTextColor(accent, panel);
  tft.drawString(String(menu_start_index / rows + 1) + "/" +
                 String(max(1, (count + rows - 1) / rows)), 206, 224, 1);
}

void MenuFunctions::handleDeckMenu(bool pressed, int16_t x, int16_t y,
                                   bool up, bool down, bool left, bool right, bool open) {
  if (!current_menu || !current_menu->list || !current_menu->list->size() ||
      display_obj.headless_mode) return;
  auto *menu = current_menu;
  const int count = menu->list->size();
  if (pressed) {
    if (!touchDown) {
      touchEntry = -1;
      touchStartY = y;
      if (menu == &mainMenu && layout == Layout::Icons && x >= 7 && x < 109 &&
          y >= 47 && y < 197) touchEntry = min(count - 1, menu_start_index + (y - 47) / 25);
      else if (menu == &mainMenu && layout == Layout::Icons && x >= 114 &&
               y >= 47 && y < 198) touchEntry = -5;
      else if (x >= 0 && x < 43 && y >= 16 && y < 44 && menu->parentMenu) touchEntry = -2;
      else if (y >= 215 && x < 88 && menu->parentMenu) touchEntry = -2;
      else if (menu->parentMenu && y >= 215 && x >= 88 && x < 176) touchEntry = -3;
      else if (menu->parentMenu && y >= 215 && x >= 242) touchEntry = -4;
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
    if (entry == -2 && menu->parentMenu) {
      changeMenu(menu->parentMenu);
      return;
    }
    if (entry == -5) {
      const auto action = menu->list->get(menu->selected).callable;
      if (action) action();
      return;
    }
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
  if (next != menu->selected) {
    menu->selected = next;
    drawDeckMenu();
  }
  if (open) {
    const auto action = menu->list->get(menu->selected).callable;
    if (action) action();
  }
}

#endif
