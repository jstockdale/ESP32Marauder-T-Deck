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
    "Wi-Fi access", "Screen brightness", "Text size", "Menu layout", "Tool options", "Ready"
  };
  static const char *const descriptions[] = {
    "Save a network for updates and online features. You can skip this step.",
    "Set a comfortable backlight level. You can change it later in Settings.",
    "Choose compact or large menu text.",
    "Choose List, Icons or Scroll navigation.",
    "Review the existing tool switches. Select a row to change it.",
    "Setup is complete. Your choices remain available in Settings."
  };
  static const char *const toolKeys[] = {
    "ForcePMKID", "ForceProbe", "SavePCAP", "EnableLED", "ChannelHop", "Tooltips"
  };
  static const char *const toolLabels[] = {
    "Force PMKID", "Force probe", "Save PCAP", "Enable LED", "Channel hop", "Tooltips"
  };
  const uint8_t step = min(firstRunWizardStep, static_cast<uint8_t>(5));
  const uint16_t ink = 0xFFFF;

  tft.setFreeFont(nullptr);
  tft.setTextWrap(false);
  tft.setTextSize(1);
  tft.fillScreen(background);
  drawStatusBar();
  tft.fillRect(0, 16, 320, 28, panel);
  tft.drawFastHLine(0, 43, 320, panelEdge);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(ink, panel);
  tft.drawString("DEVICE SETUP", 12, 30, 2);
  tft.setTextDatum(TR_DATUM);
  tft.setTextColor(accent, panel);
  tft.drawString(String(step + 1) + " / 6", 308, 30, 2);
  tft.setTextDatum(TL_DATUM);

  // Simple progress marks make the wizard distinct from ordinary menus.
  for (uint8_t i = 0; i < 6; ++i)
    tft.fillRect(12 + i * 49, 50, 42, 3, i <= step ? accent : panelEdge);
  tft.fillRect(8, 61, 304, 137, panel);
  tft.drawRect(8, 61, 304, 137, panelEdge);
  tft.setTextColor(ink, panel);
  tft.drawString(titles[step], 18, 74, 2);
  tft.setTextColor(0xBDF7, panel);
  String explanation = descriptions[step];
  int lineY = 98;
  while (explanation.length() && lineY <= 128) {
    int split = explanation.length();
    while (split > 1 && tft.textWidth(explanation.substring(0, split), 1) > 278) {
      int space = explanation.lastIndexOf(' ', split - 1);
      if (space <= 0) break;
      split = space;
    }
    tft.drawString(explanation.substring(0, split), 18, lineY, 1);
    explanation = split < explanation.length() ? explanation.substring(split + 1) : String();
    lineY += 14;
  }

  String value;
  switch (step) {
    case 0: {
      const String ssid = settings_obj.loadSetting<String>("WiFiSSID");
      value = ssid.length() ? "Saved: " + ssid : "No network saved";
      break;
    }
    case 1: value = "Brightness: " + String(settings_obj.loadSetting<int>("Brightness")) + "%"; break;
    case 2: value = settings_obj.loadSetting<int>("TextScale") == 2 ? "Text size: Large" : "Text size: Compact"; break;
    case 3: {
      const int selectedLayout = constrain(settings_obj.loadSetting<int>("MenuLayout"), 0, 2);
      value = String("Layout: ") + layoutNames[selectedLayout];
      break;
    }
    case 4:
      for (uint8_t i = 0; i < 6; ++i) {
        const int y = 104 + i * 13;
        const bool focused = i == firstRunWizardTool;
        const bool enabled = settings_obj.loadSetting<bool>(toolKeys[i]);
        tft.fillRect(17, y - 2, 286, 12, focused ? selectedPanel : panel);
        tft.setTextColor(focused ? ink : 0xBDF7, focused ? selectedPanel : panel);
        tft.drawString(String(focused ? "> " : "  ") + toolLabels[i], 22, y + 4, 1);
        tft.setTextDatum(TR_DATUM);
        tft.drawString(enabled ? "ON" : "OFF", 298, y + 4, 1);
        tft.setTextDatum(TL_DATUM);
      }
      break;
    default: value = "Press C or Next to return to the home menu."; break;
  }
  if (step != 4) {
    tft.setTextColor(accent, panel);
    tft.drawString(value, 18, 151, 2);
    tft.setTextColor(0xBDF7, panel);
    tft.drawString(step == 0 ? "C opens nearby network search" : "C changes this setting", 18, 177, 1);
  }

  tft.fillRect(0, 211, 320, 29, 0x18E3);
  tft.drawFastHLine(0, 211, 320, panelEdge);
  tft.setTextDatum(ML_DATUM);
  tft.setTextColor(ink, 0x18E3);
  tft.drawString(step == 0 ? "A  EXIT" : "A  BACK", 12, 226, 1);
  tft.setTextColor(0xBDF7, 0x18E3);
  tft.drawString("B  SKIP", 115, 226, 1);
  tft.setTextColor(accent, 0x18E3);
  tft.setTextDatum(MR_DATUM);
  tft.drawString(step == 5 ? "C  FINISH" : "C  NEXT", 308, 226, 1);
  tft.setTextDatum(TL_DATUM);
}

void MenuFunctions::handleFirstRunWizard(bool touchPressed, int16_t x, int16_t y,
                                         bool up, bool down, bool left, bool right, bool open) {
  // Trackball switches can bounce and GT911 can briefly lose a held contact.
  // Accept one page change, then require a quiet release and a short settling
  // interval before accepting another navigation event.
  auto allowPageNavigation = [this]() {
    const uint32_t now = millis();
    if (this->lastWizardNavigationMs != 0 && now - this->lastWizardNavigationMs < 400) return false;
    this->lastWizardNavigationMs = now;
    return true;
  };
  if (this->touchRearmLocked) {
    if (touchPressed) this->touchReleaseFrames = 0;
    else if (++this->touchReleaseFrames >= 12) {
      this->touchRearmLocked = false;
      this->touchReleaseFrames = 0;
    }
    return;
  }

  static const char *const toolKeys[] = {
    "ForcePMKID", "ForceProbe", "SavePCAP", "EnableLED", "ChannelHop", "Tooltips"
  };
  auto finishWizard = [this]() {
    settings_obj.saveSetting<bool>("WiFiSetupComplete", true);
    firstRunWizardActive = false;
    changeMenu(&mainMenu);
  };
  auto advanceWizard = [this, finishWizard, &allowPageNavigation]() {
    if (!allowPageNavigation()) return;
    if (firstRunWizardStep >= 5) finishWizard();
    else {
      ++firstRunWizardStep;
      drawFirstRunWizard();
    }
  };
  auto backWizard = [this, finishWizard, &allowPageNavigation]() {
    if (!allowPageNavigation()) return;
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
      } else if (firstRunWizardStep == 4 && y >= 100 && y < 182) {
        firstRunWizardTool = constrain((y - 102) / 13, 0, 5);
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
    if (entry >= -4 && entry <= -2) {
      this->touchRearmLocked = true;
      this->touchReleaseFrames = 0;
    }
    if (entry == -2) backWizard();
    else if (entry == -3) advanceWizard();
    else if (entry == -4) advanceWizard();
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
  tft.drawString(menu->parentMenu ? "<" : "M", 12, 30, 2);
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
    if (tiles && node.callable) {
      tft.setTextDatum(TR_DATUM);
      tft.setTextColor(0x9CF3, fill);
      tft.drawString("OPEN", bounds.x + bounds.width - 6, bounds.y + bounds.height / 2, 1);
      tft.setTextDatum(TL_DATUM);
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
      if (y < STATUS_BAR_WIDTH && x < 56 && gpsInfoMenu.list) {
        // The SAT badge in the top notification bar opens the GPS status/tools.
        touchEntry = -6;
      } else
      #endif
      if (x >= 0 && x < 43 && y >= 16 && y < 44 && menu->parentMenu) touchEntry = -2;
      else if (y >= 215 && x < 88 && menu->parentMenu) touchEntry = -2;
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
