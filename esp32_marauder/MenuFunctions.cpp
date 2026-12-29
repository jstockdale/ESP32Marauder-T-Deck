#include "MenuFunctions.h"
#include "TouchDrvGT911.hpp"
#ifdef T_DECK
extern TouchDrvGT911 touch;
#endif
#include "lang_var.h"
//#include "icons.h"
#include "configs.h"
#include "TouchDrvGT911.hpp"
#include <WiFi.h>
#ifdef T_DECK
#include <Wire.h>
extern bool tdeck_touch_available;
void setTDeckBrightness(int percent);
#endif


#ifdef HAS_SCREEN

extern const unsigned char menu_icons[][66];
PROGMEM lv_obj_t * slider_label;
PROGMEM lv_obj_t * ta1;
PROGMEM lv_obj_t * ta2;
PROGMEM lv_obj_t * save_name;
#ifdef T_DECK
// Keep physical T-Deck keyboard input aligned with LVGL text-field focus.
static lv_obj_t * tdeck_focused_textarea = NULL;
static uint32_t tdeck_last_keyboard_poll = 0;
static bool tdeck_text_entry_active = false;
static uint8_t tdeck_last_navigation_key = 0;
static uint8_t tdeck_keyboard_release_samples = 0;
static lv_obj_t *credentialStatus = nullptr;
static const uint8_t TDECK_KEYBOARD_I2C_ADDRESS = 0x55;

static void deckLVStatusBar() {
  lv_obj_t *bar = lv_obj_create(lv_scr_act(), nullptr);
  lv_obj_set_size(bar, 320, 16);
  lv_obj_set_pos(bar, 0, 0);
  lv_obj_set_style_local_bg_color(bar, LV_OBJ_PART_MAIN, LV_STATE_DEFAULT,
                                  LV_COLOR_MAKE(8, 14, 9));
  lv_obj_set_style_local_border_width(bar, LV_OBJ_PART_MAIN, LV_STATE_DEFAULT, 0);
  lv_obj_t *label = lv_label_create(bar, nullptr);
  const String status = String("MARAUDER  CH:") + String(wifi_scan_obj.set_channel) +
                        (WiFi.status() == WL_CONNECTED ? "  WIFI:ON" : "  WIFI:OFF") +
                        (sd_obj.supported ? "  SD:ON" : "  SD:OFF");
  lv_label_set_text(label, status.c_str());
  lv_obj_set_style_local_text_color(label, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT,
                                    LV_COLOR_MAKE(199, 220, 143));
  lv_obj_set_pos(label, 5, 1);
}
#endif

MenuFunctions::MenuFunctions()
{
}

// LVGL Stuff
/* Interrupt driven periodic handler */

#ifdef HAS_ST7789
  uint8_t MenuFunctions::updateTouch(int16_t *x, int16_t *y, uint16_t threshold) {
    #ifdef T_DECK
      if (!tdeck_touch_available) return 0;
    #endif
    if (!display_obj.headless_mode) {
      int16_t t_x[5] = {0,0,0,0,0}, t_y[5] = {0,0,0,0,0};
      uint8_t result = touch.isPressed() ? touch.getPoint(t_x, t_y, 5) : 0;
      if(result > 0) {
        for(int i = 0; i < result; i++) {
          x[i] = t_x[i];
          y[i] = t_y[i];
        }

      }
      return result;
    } else {
      return !display_obj.headless_mode;
    }
  }

  void MenuFunctions::lv_tick_handler()
  {
    lv_tick_inc(LVGL_TICK_PERIOD);
  }
  
  /* Display flushing */
  void my_disp_flush(lv_disp_drv_t *disp, const lv_area_t *area, lv_color_t *color_p)
  {
    extern Display display_obj;
    uint16_t c;
  
    display_obj.tft.startWrite();
    display_obj.tft.setAddrWindow(area->x1, area->y1, (area->x2 - area->x1 + 1), (area->y2 - area->y1 + 1));
    for (int y = area->y1; y <= area->y2; y++) {
      for (int x = area->x1; x <= area->x2; x++) {
        c = color_p->full;
        display_obj.tft.writeColor(c, 1);
        color_p++;
      }
    }
    display_obj.tft.endWrite();
    lv_disp_flush_ready(disp);
  }
  
  
  bool my_touchpad_read(lv_indev_drv_t * indev_driver, lv_indev_data_t * data)
  {
    extern Display display_obj;
    
    int16_t touchX[5] = {0,0,0,0,0}, touchY[5] = {0,0,0,0,0};
    int16_t tmpX[5] = {0,0,0,0,0}, tmpY[5] = {0,0,0,0,0};
  
    #ifdef T_DECK
      if (!tdeck_touch_available) {
        data->state = LV_INDEV_STATE_REL;
        return false;
      }
    #endif
    bool touched = touch.isPressed();
    int16_t points = touch.getPoint(touchX, touchY, touch.getSupportTouchPoint());

//    #ifdef T_DECK
//      // throw away touches
//      for (int i = 0; i < THROW_AWAY_TOUCH_COUNT; i++) {
//        touch.getPoint(tmpX, tmpY, touch.getSupportTouchPoint());
//      }
//    #endif
  
    if(!touched || points == 0)
    {
      data->state = LV_INDEV_STATE_REL;
      return false;
    }
  
    if (touchX[0] < 0 || touchY[0] < 0 ||
        touchX[0] >= display_obj.tft.width() || touchY[0] >= display_obj.tft.height())
    {
      data->state = LV_INDEV_STATE_REL;
      Serial.println("Y or y outside of expected parameters..");
      Serial.print("y:");
      Serial.print(touchX[0]);
      Serial.print(" x:");
      Serial.print(touchY[0]);
    }
    else
    {
  
      data->state = touched ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL; 
       
      data->point.x = touchX[0];
      data->point.y = touchY[0];
  
    }
  
    return false;
  }
  
  void MenuFunctions::initLVGL() {
    tick.attach_ms(LVGL_TICK_PERIOD, lv_tick_handler);
    
    lv_init();
  
    lv_disp_buf_init(&disp_buf, buf, NULL, LV_HOR_RES_MAX * 10);
  
    lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = 320;
    disp_drv.ver_res = 240;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.buffer = &disp_buf;
    lv_disp_drv_register(&disp_drv);
  
    lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);             
    indev_drv.type = LV_INDEV_TYPE_POINTER;    
    indev_drv.read_cb = my_touchpad_read;      
    lv_indev_drv_register(&indev_drv);         
  }
  
  
  void MenuFunctions::deinitLVGL() {
    Serial.println(F("Deinit LVGL"));
    //lv_deinit();
  }
  
  
  // Event handler for settings drop down menus
  void setting_dropdown_cb(lv_obj_t * obj, lv_event_t event) {

  }

  // GFX Function to build a list showing all Stations scanned
  void MenuFunctions::addStationGFX(){
    extern LinkedList<Station>* stations;
    extern LinkedList<AccessPoint>* access_points;
    extern WiFiScan wifi_scan_obj;
  
    lv_obj_t * list1 = lv_list_create(lv_scr_act(), NULL);
    lv_obj_set_size(list1, 320, 224);
    lv_obj_set_width(list1, LV_HOR_RES);
    lv_obj_set_pos(list1, 0, 16);
    #ifdef T_DECK
      deckLVStatusBar();
    #endif
  
    lv_obj_t * list_btn;
  
    lv_obj_t * label;
  
    list_btn = lv_list_add_btn(list1, LV_SYMBOL_CLOSE, text09);
    lv_obj_set_event_cb(list_btn, station_list_cb);

    char addr[] = "00:00:00:00:00:00";
    for (int x = 0; x < access_points->size(); x++) {
      AccessPoint cur_ap = access_points->get(x);

      // Add non clickable button for AP
      String full_label = "AP: " + cur_ap.essid;
      char buf[full_label.length() + 1] = {};
      full_label.toCharArray(buf, full_label.length() + 1);
      list_btn = lv_list_add_btn(list1, NULL, buf);
      lv_btn_set_checkable(list_btn, false);
      
      int cur_ap_sta_len = access_points->get(x).stations->size();
      for (int y = 0; y < cur_ap_sta_len; y++) {
        Station cur_sta = stations->get(cur_ap.stations->get(y));
        // Convert uint8_t MAC to char array
        wifi_scan_obj.getMAC(addr, cur_sta.mac, 0);
        
        list_btn = lv_list_add_btn(list1, LV_SYMBOL_WIFI, addr);
        lv_btn_set_checkable(list_btn, true);
        lv_obj_set_event_cb(list_btn, station_list_cb);
    
        if (cur_sta.selected)
          lv_btn_toggle(list_btn);
      }
    }
  }

  // Function to work with list of Stations
  void station_list_cb(lv_obj_t * btn, lv_event_t event) {
    extern LinkedList<Station>* stations;
    extern MenuFunctions menu_function_obj;
    extern WiFiScan wifi_scan_obj;
  
    String btn_text = lv_list_get_btn_text(btn);
    String display_string = "";
    char addr[] = "00:00:00:00:00:00";
    
    if (event == LV_EVENT_CLICKED) {
      if (btn_text != text09) {
      }
      else {
        Serial.println("Exiting...");
        lv_obj_del_async(lv_obj_get_parent(lv_obj_get_parent(btn)));
  
        for (int i = 0; i < stations->size(); i++) {
          if (stations->get(i).selected) {
            wifi_scan_obj.getMAC(addr, stations->get(i).mac, 0);
            Serial.print("Selected: ");
            Serial.println(addr);
          }
        }
  
        printf("LV_EVENT_CANCEL\n");
        menu_function_obj.deinitLVGL();
        wifi_scan_obj.StartScan(WIFI_SCAN_OFF);
        display_obj.exit_draw = true; // set everything back to normal
      }
    }
    
    if (event == LV_EVENT_VALUE_CHANGED) {     
      if (lv_btn_get_state(btn) == LV_BTN_STATE_CHECKED_RELEASED) {
        for (int i = 0; i < stations->size(); i++) {
          wifi_scan_obj.getMAC(addr, stations->get(i).mac, 0); 
          if (strcmp(addr, btn_text.c_str()) == 0) {
            Serial.print("Adding Station: ");
            Serial.println(addr);
            Station sta = stations->get(i);
            sta.selected = true;
            stations->set(i, sta);
          }
        }
      }
      else {
        for (int i = 0; i < stations->size(); i++) {
          wifi_scan_obj.getMAC(addr, stations->get(i).mac, 0); 
          if (strcmp(addr, btn_text.c_str()) == 0) {
            Serial.print("Removing Station: ");
            Serial.println(addr);
            Station sta = stations->get(i);
            sta.selected = false;
            stations->set(i, sta);
          }
        }
      }
    }
  }

  // GFX Function to build a list showing all EP HTML Files
  void MenuFunctions::selectEPHTMLGFX() {
    extern EvilPortal evil_portal_obj;
  
    lv_obj_t * list1 = lv_list_create(lv_scr_act(), NULL);
    lv_obj_set_size(list1, 320, 224);
    lv_obj_set_width(list1, LV_HOR_RES);
    lv_obj_set_pos(list1, 0, 16);
    #ifdef T_DECK
      deckLVStatusBar();
    #endif
  
    lv_obj_t * list_btn;
  
    lv_obj_t * label;
  
    list_btn = lv_list_add_btn(list1, LV_SYMBOL_CLOSE, text09);
    lv_obj_set_event_cb(list_btn, html_list_cb);
  
    for (int i = 1; i < evil_portal_obj.html_files->size(); i++) {
      char buf[evil_portal_obj.html_files->get(i).length() + 1] = {};
      evil_portal_obj.html_files->get(i).toCharArray(buf, evil_portal_obj.html_files->get(i).length() + 1);
      
      list_btn = lv_list_add_btn(list1, LV_SYMBOL_FILE, buf);
      lv_btn_set_checkable(list_btn, true);
      lv_obj_set_event_cb(list_btn, html_list_cb);
  
      if (i == evil_portal_obj.selected_html_index)
        lv_btn_toggle(list_btn);
    }
  }

  void html_list_cb(lv_obj_t * btn, lv_event_t event) {
    extern EvilPortal evil_portal_obj;
    extern MenuFunctions menu_function_obj;
  
    String btn_text = lv_list_get_btn_text(btn);
    String display_string = "";
    
    if (event == LV_EVENT_CLICKED) {
      if (btn_text != text09) {
      }
      else {
        Serial.println("Exiting...");
        lv_obj_del_async(lv_obj_get_parent(lv_obj_get_parent(btn)));
  
        for (int i = 1; i < evil_portal_obj.html_files->size(); i++) {
          if (i == evil_portal_obj.selected_html_index) {
            Serial.println("Selected: " + (String)evil_portal_obj.html_files->get(i));
          }
        }
  
        printf("LV_EVENT_CANCEL\n");
        menu_function_obj.deinitLVGL();
        wifi_scan_obj.StartScan(WIFI_SCAN_OFF);
        display_obj.exit_draw = true; // set everything back to normal
      }
    }
    
    if (event == LV_EVENT_VALUE_CHANGED) {      
      if (lv_btn_get_state(btn) == LV_BTN_STATE_CHECKED_RELEASED) {
        for (int i = 1; i < evil_portal_obj.html_files->size(); i++) {
          if (evil_portal_obj.html_files->get(i) == btn_text) {
            Serial.println("Setting HTML: " + (String)evil_portal_obj.html_files->get(i));
            evil_portal_obj.selected_html_index = i;
            evil_portal_obj.target_html_name = (String)evil_portal_obj.html_files->get(i);
          }
        }

        // Deselect buttons that were previously selected
        lv_obj_t * list = lv_obj_get_parent(btn);

        lv_obj_t * next_btn = lv_obj_get_child(list, NULL);
        while (next_btn != NULL) {
          if (next_btn != btn) {
            lv_btn_set_state(next_btn, LV_BTN_STATE_RELEASED);
          }
          next_btn = lv_obj_get_child(list, next_btn);
        }
      }
    }
  }
  
  // GFX Function to build a list showing all APs scanned
  void MenuFunctions::addAPGFX(String type){
    extern WiFiScan wifi_scan_obj;
    extern LinkedList<AccessPoint>* access_points;
    extern LinkedList<AirTag>* airtags;
  
    lv_obj_t * list1 = lv_list_create(lv_scr_act(), NULL);
    lv_obj_set_size(list1, 320, 224);
    lv_obj_set_width(list1, LV_HOR_RES);
    lv_obj_set_pos(list1, 0, 16);
    #ifdef T_DECK
      deckLVStatusBar();
    #endif
  
    lv_obj_t * list_btn;
  
    lv_obj_t * label;
  
    list_btn = lv_list_add_btn(list1, LV_SYMBOL_CLOSE, text09);
    lv_obj_set_event_cb(list_btn, ap_list_cb);
  
    if (type == "AP") {
      for (int i = 0; i < access_points->size(); i++) {
        char buf[access_points->get(i).essid.length() + 1] = {};
        access_points->get(i).essid.toCharArray(buf, access_points->get(i).essid.length() + 1);
        
        list_btn = lv_list_add_btn(list1, LV_SYMBOL_WIFI, buf);
        lv_btn_set_checkable(list_btn, true);
        lv_obj_set_event_cb(list_btn, ap_list_cb);
    
        if (access_points->get(i).selected)
          lv_btn_toggle(list_btn);
      }
    }
    else if (type == "Airtag") {
      for (int i = 0; i < airtags->size(); i++) {
        char buf[airtags->get(i).mac.length() + 1] = {};
        airtags->get(i).mac.toCharArray(buf, airtags->get(i).mac.length() + 1);
        
        list_btn = lv_list_add_btn(list1, LV_SYMBOL_BLUETOOTH, buf);
        lv_btn_set_checkable(list_btn, true);
        lv_obj_set_event_cb(list_btn, at_list_cb);
    
        //if (airtags->get(i).selected)
        //  lv_btn_toggle(list_btn);
      }
    }
  }
  
  void at_list_cb(lv_obj_t * btn, lv_event_t event) {
    extern MenuFunctions menu_function_obj;
    extern WiFiScan wifi_scan_obj;
    extern LinkedList<AirTag>* airtags;
    extern Display display_obj;
  
    String btn_text = lv_list_get_btn_text(btn);
    String display_string = "";
    
    // Button is clicked
    if (event == LV_EVENT_CLICKED) {
      if (btn_text != text09) {
      }
      // It's the back button
      else {
        Serial.println("Exiting...");
        lv_obj_del_async(lv_obj_get_parent(lv_obj_get_parent(btn)));
  
        for (int i = 0; i < airtags->size(); i++) {
          if (airtags->get(i).selected) {
            Serial.println("Selected: " + (String)airtags->get(i).mac);
          }
        }
  
        printf("LV_EVENT_CANCEL\n");
        menu_function_obj.deinitLVGL();
        wifi_scan_obj.StartScan(WIFI_SCAN_OFF);
        display_obj.exit_draw = true; // set everything back to normal
      }
    }
    
    if (event == LV_EVENT_VALUE_CHANGED) {      
      if (lv_btn_get_state(btn) == LV_BTN_STATE_CHECKED_RELEASED) {
        bool do_that_thang = false;
        for (int i = 0; i < airtags->size(); i++) {
          if (airtags->get(i).mac == btn_text) {
            Serial.println("Selecting Airtag: " + (String)airtags->get(i).mac);
            AirTag at = airtags->get(i);
            at.selected = true;
            airtags->set(i, at);
            do_that_thang = true;
          }
          else {
            AirTag at = airtags->get(i);
            at.selected = false;
            airtags->set(i, at);
          }
        }
        // Start spoofing airtag
        if (do_that_thang) {
          menu_function_obj.deinitLVGL();
          lv_obj_del_async(lv_obj_get_parent(lv_obj_get_parent(btn)));
          wifi_scan_obj.StartScan(WIFI_SCAN_OFF);
          display_obj.clearScreen();
          menu_function_obj.orientDisplay();
          display_obj.clearScreen();
          menu_function_obj.drawStatusBar();
          wifi_scan_obj.StartScan(BT_SPOOF_AIRTAG, TFT_WHITE);
        }
      }
      else {
        for (int i = 0; i < airtags->size(); i++) {
          if (airtags->get(i).mac == btn_text) {
            Serial.println("Deselecting Airtag: " + (String)airtags->get(i).mac);
            AirTag at = airtags->get(i);
            at.selected = false;
            airtags->set(i, at);
          }
        }
      }
    }
  }
  
  void ap_list_cb(lv_obj_t * btn, lv_event_t event) {
    extern LinkedList<AccessPoint>* access_points;
    extern MenuFunctions menu_function_obj;
    extern WiFiScan wifi_scan_obj;
  
    String btn_text = lv_list_get_btn_text(btn);
    String display_string = "";
    
    if (event == LV_EVENT_CLICKED) {
      if (btn_text != text09) {
      }
      else {
        Serial.println("Exiting...");
        lv_obj_del_async(lv_obj_get_parent(lv_obj_get_parent(btn)));
  
        for (int i = 0; i < access_points->size(); i++) {
          if (access_points->get(i).selected) {
            Serial.println("Selected: " + (String)access_points->get(i).essid);
          }
        }
  
        printf("LV_EVENT_CANCEL\n");
        menu_function_obj.deinitLVGL();
        wifi_scan_obj.StartScan(WIFI_SCAN_OFF);
        display_obj.exit_draw = true; // set everything back to normal
      }
    }
    
    if (event == LV_EVENT_VALUE_CHANGED) {      
      if (lv_btn_get_state(btn) == LV_BTN_STATE_CHECKED_RELEASED) {
        for (int i = 0; i < access_points->size(); i++) {
          if (access_points->get(i).essid == btn_text) {
            Serial.println("Adding AP: " + (String)access_points->get(i).essid);
            AccessPoint ap = access_points->get(i);
            ap.selected = true;
            access_points->set(i, ap);
          }
        }
      }
      else {
        for (int i = 0; i < access_points->size(); i++) {
          if (access_points->get(i).essid == btn_text) {
            Serial.println("Removing AP: " + (String)access_points->get(i).essid);
            AccessPoint ap = access_points->get(i);
            ap.selected = false;
            access_points->set(i, ap);
          }
        }
      }
    }
  }
  
  void MenuFunctions::addSSIDGFX(){
    extern LinkedList<ssid>* ssids;
    
    String display_string = "";
    #ifdef T_DECK
      lv_obj_clean(lv_scr_act());
      deckLVStatusBar();
    #endif
    // Create a keyboard and apply the styles
    kb = lv_keyboard_create(lv_scr_act(), NULL);
    lv_obj_set_size(kb, LV_HOR_RES, LV_VER_RES / 2);
    #ifdef T_DECK
      lv_obj_set_pos(kb, 0, 120);
    #endif
    lv_obj_set_event_cb(kb, add_ssid_keyboard_event_cb);
  
    // Create one text area
    // Store all SSIDs
    ta1 = lv_textarea_create(lv_scr_act(), NULL);
    lv_textarea_set_one_line(ta1, false);
    lv_obj_set_width(ta1, LV_HOR_RES - 12);
    lv_obj_set_height(ta1, (LV_VER_RES / 2) - 35);
    lv_obj_set_pos(ta1, 6, 19);
    lv_textarea_set_cursor_hidden(ta1, true);
    #ifndef T_DECK
      lv_obj_align(ta1, NULL, LV_ALIGN_IN_TOP_MID, NULL, NULL);
    #endif
    lv_textarea_set_placeholder_text(ta1, text_table1[0]);
  
    // Create second text area
    // Add SSIDs
    ta2 = lv_textarea_create(lv_scr_act(), ta1);
    lv_textarea_set_cursor_hidden(ta2, false);
    lv_textarea_set_one_line(ta2, true);
    lv_obj_set_event_cb(ta2, ta_event_cb);
    #ifdef T_DECK
      lv_obj_set_pos(ta2, 6, 91);
      lv_obj_set_size(ta2, LV_HOR_RES - 12, 26);
    #else
      lv_obj_align(ta2, NULL, LV_ALIGN_IN_TOP_MID, NULL, (LV_VER_RES / 2) - 35);
    #endif
    lv_textarea_set_text(ta2, "");
    lv_textarea_set_placeholder_text(ta2, text_table1[1]);
  
    // After generating text areas, add text to first text box
    for (int i = 0; i < ssids->size(); i++)
      display_string.concat((String)ssids->get(i).essid + "\n");
      
    lv_textarea_set_text(ta1, display_string.c_str());
  
    // Focus it on one of the text areas to start
    lv_keyboard_set_textarea(kb, ta2);
#ifdef T_DECK
    tdeck_focused_textarea = ta2;
    tdeck_text_entry_active = true;
#endif
    lv_keyboard_set_cursor_manage(kb, true);
    
  }

  #ifdef T_DECK
  void MenuFunctions::addWiFiCredentialsGFX(const String &ssid) {
    lv_obj_clean(lv_scr_act());
    deckLVStatusBar();
    kb = lv_keyboard_create(lv_scr_act(), NULL);
    lv_obj_set_size(kb, 320, 128);
    lv_obj_align(kb, NULL, LV_ALIGN_IN_BOTTOM_MID, 0, 0);
    lv_obj_set_event_cb(kb, wifi_credentials_keyboard_event_cb);
    credentialStatus = lv_label_create(lv_scr_act(), nullptr);
    lv_label_set_text(credentialStatus, "WI-FI SETUP  |  Enter saves");
    lv_obj_set_pos(credentialStatus, 6, 19);
    const String previousSsid = settings_obj.loadSetting<String>("WiFiSSID");

    ta1 = lv_textarea_create(lv_scr_act(), NULL);
    lv_obj_set_size(ta1, LV_HOR_RES - 12, 30);
    lv_obj_set_pos(ta1, 6, 38);
    lv_textarea_set_one_line(ta1, true);
    lv_obj_set_event_cb(ta1, ta_event_cb);
    lv_textarea_set_placeholder_text(ta1, "Wi-Fi network name (SSID)");
    lv_textarea_set_max_length(ta1, 32);
    lv_textarea_set_text(ta1, ssid.length() ? ssid.c_str() : previousSsid.c_str());

    ta2 = lv_textarea_create(lv_scr_act(), ta1);
    lv_obj_set_size(ta2, LV_HOR_RES - 12, 30);
    lv_obj_set_pos(ta2, 6, 75);
    lv_textarea_set_one_line(ta2, true);
    lv_obj_set_event_cb(ta2, ta_event_cb);
    lv_textarea_set_pwd_mode(ta2, true);
    lv_textarea_set_placeholder_text(ta2, "Wi-Fi password");
    lv_textarea_set_max_length(ta2, 63);
    lv_textarea_set_text(ta2, "");
    if (!ssid.length() || ssid == previousSsid)
      lv_textarea_set_text(ta2, settings_obj.loadSetting<String>("WiFiPassword").c_str());

    tdeck_focused_textarea = ssid.length() ? ta2 : ta1;
    lv_keyboard_set_textarea(kb, tdeck_focused_textarea);
    tdeck_text_entry_active = true;
  }

  void wifi_credentials_keyboard_event_cb(lv_obj_t * keyboard, lv_event_t event) {
    extern MenuFunctions menu_function_obj;
    extern Display display_obj;
    lv_keyboard_def_event_cb(keyboard, event);
    if (event == LV_EVENT_APPLY) {
      if (tdeck_focused_textarea == ta1) {
        lv_keyboard_set_textarea(kb, ta2);
        tdeck_focused_textarea = ta2;
        return;
      }
      const String ssid_text = lv_textarea_get_text(ta1);
      const String password_text = lv_textarea_get_text(ta2);
      if (settings_obj.saveWiFiCredentials(ssid_text, password_text)) {
        Serial.println(F("Wi-Fi credentials saved"));
      } else {
        lv_label_set_text(credentialStatus, "Could not save. Check the network name.");
        return;
      }
      tdeck_text_entry_active = false;
      tdeck_focused_textarea = NULL;
      menu_function_obj.deinitLVGL();
      menu_function_obj.resumeWizardAfterWiFi();
      display_obj.exit_draw = true;
    } else if (event == LV_EVENT_CANCEL) {
      tdeck_text_entry_active = false;
      tdeck_focused_textarea = NULL;
      menu_function_obj.deinitLVGL();
      display_obj.exit_draw = true;
    }
  }
  
  #endif

  // Keyboard callback dedicated to joining wifi
  void add_ssid_keyboard_event_cb(lv_obj_t * keyboard, lv_event_t event){
    extern Display display_obj;
    extern MenuFunctions menu_function_obj;
    extern WiFiScan wifi_scan_obj;
    extern LinkedList<ssid>* ssids;
    
    lv_keyboard_def_event_cb(kb, event);
  
    // User has applied text box
    if(event == LV_EVENT_APPLY){
      String display_string = "";
      printf("LV_EVENT_APPLY\n");
  
      // Get text from SSID text box
      String ta2_text = lv_textarea_get_text(ta2);
      Serial.println(ta2_text);
  
      // Add text box text to list of SSIDs
      wifi_scan_obj.addSSID(ta2_text);
  
      // Update large text box with ssid
      for (int i = 0; i < ssids->size(); i++)
        display_string.concat((String)ssids->get(i).essid + "\n");
      lv_textarea_set_text(ta1, display_string.c_str());
  
      lv_textarea_set_text(ta2, "");
    }else if(event == LV_EVENT_CANCEL){
      printf("LV_EVENT_CANCEL\n");
#ifdef T_DECK
      tdeck_text_entry_active = false;
#endif
      menu_function_obj.deinitLVGL();
      display_obj.exit_draw = true; // set everything back to normal
    }
  }
  
  
  void ta_event_cb(lv_obj_t * ta, lv_event_t event)
  {
    if(event == LV_EVENT_CLICKED) {
      if(kb != NULL) {
        lv_keyboard_set_textarea(kb, ta);
#ifdef T_DECK
        tdeck_focused_textarea = ta;
#endif
      }
    }
  
  }

#endif
//// END LV_ARDUINO STUFF

void MenuFunctions::buttonNotSelected(uint8_t b, int8_t x) {
#ifdef T_DECK
  if (current_menu != &mainMenu) return;
#endif
  if (x == -1)
    x = b;
  display_obj.tft.setFreeFont(MENU_FONT);
  display_obj.key[b].drawButton(false, current_menu->list->get(x).name);
  display_obj.tft.drawXBitmap(1,
                            KEY_Y + b * (KEY_H + KEY_SPACING_Y) - (ICON_H / 2),
                            menu_icons[current_menu->list->get(x).icon],
                            ICON_W,
                            ICON_H,
                            TFT_BLACK,
                            current_menu->list->get(x).color);
  display_obj.tft.setFreeFont(NULL);
}

void MenuFunctions::buttonSelected(uint8_t b, int8_t x) {
#ifdef T_DECK
  if (current_menu != &mainMenu) {
    this->displayCurrentMenu(this->menu_start_index);
    return;
  }
#endif
  if (x == -1)
    x = b;
  display_obj.tft.setFreeFont(MENU_FONT);
  display_obj.key[b].drawButton(true, current_menu->list->get(x).name);
  display_obj.tft.drawXBitmap(1,
                            KEY_Y + b * (KEY_H + KEY_SPACING_Y) - (ICON_H / 2) + 1,
                            menu_icons[current_menu->list->get(x).icon],
                            ICON_W - 2,
                            ICON_H - 2,
                            current_menu->list->get(x).color,
                            TFT_BLACK);
  display_obj.tft.setFreeFont(NULL);
}

// Function to check menu input
void MenuFunctions::main(uint32_t currentTime)
{
  #ifdef T_DECK
  extern Trackball trackball_obj;
  bool tdeck_keyboard_up = false;
  bool tdeck_keyboard_down = false;
  bool tdeck_keyboard_select = false;
  bool tdeck_keyboard_back = false;
  bool tdeck_keyboard_left = false;
  bool tdeck_keyboard_right = false;

  // The T-Deck keyboard controller is an I2C character device at 0x55. Its
  // character mode also reports Enter (CR) and Backspace (BS).
  if ((uint32_t)(currentTime - tdeck_last_keyboard_poll) >= 10) {
    tdeck_last_keyboard_poll = currentTime;
    if (Wire.requestFrom(TDECK_KEYBOARD_I2C_ADDRESS, (uint8_t)1) == 1 && Wire.available()) {
      const uint8_t key = Wire.read();
      if (key == 0) {
        if (++tdeck_keyboard_release_samples >= 10) {
          tdeck_last_navigation_key = 0;
          tdeck_keyboard_release_samples = 0;
        }
      } else if (tdeck_text_entry_active && tdeck_focused_textarea != NULL) {
        tdeck_last_navigation_key = 0;
        tdeck_keyboard_release_samples = 0;
        if (key == 0x08 || key == 0x7F) {
          lv_textarea_del_char(tdeck_focused_textarea);
        } else if (key == 0x0D || key == 0x0A) {
          lv_event_send(kb, LV_EVENT_APPLY, NULL);
        } else if (key >= 32 && key <= 126) {
          lv_textarea_add_char(tdeck_focused_textarea, key);
        }
      } else {
        tdeck_keyboard_release_samples = 0;
        if (key != tdeck_last_navigation_key) {
          if (key == 'w' || key == 'W') tdeck_keyboard_up = true;
          else if (key == 's' || key == 'S') tdeck_keyboard_down = true;
          else if (key == 'j' || key == 'J') tdeck_keyboard_left = true;
          else if (key == 'l' || key == 'L') tdeck_keyboard_right = true;
          else if (key == 'd' || key == 'D' || key == 0x0D || key == 0x0A) tdeck_keyboard_select = true;
          else if (key == 'a' || key == 'A' || key == 0x08 || key == 0x7F) tdeck_keyboard_back = true;
        }
        tdeck_last_navigation_key = key;
      }
    } else if (++tdeck_keyboard_release_samples >= 10) {
      tdeck_last_navigation_key = 0;
      tdeck_keyboard_release_samples = 0;
    }
  }

  if (tdeck_keyboard_back && firstRunWizardActive && current_menu == &wifiSetupMenu) {
    handleFirstRunWizard(false, 0, 0, false, false, true, false, false);
    return;
  }
  if (tdeck_keyboard_back && current_menu != NULL && current_menu->parentMenu != NULL &&
      (wifi_scan_obj.currentScanMode == WIFI_SCAN_OFF ||
       wifi_scan_obj.currentScanMode == OTA_UPDATE ||
       wifi_scan_obj.currentScanMode == SHOW_INFO ||
       wifi_scan_obj.currentScanMode == ESP_UPDATE)) {
    this->changeMenu(current_menu->parentMenu);
  }
  #endif
  // Some function exited and we need to go back to normal
  if (display_obj.exit_draw) {
#ifdef T_DECK
    tdeck_text_entry_active = false;
    tdeck_focused_textarea = NULL;
#endif
    wifi_scan_obj.currentScanMode = WIFI_SCAN_OFF;
    display_obj.exit_draw = false;
    this->orientDisplay();
  }
  if ((wifi_scan_obj.currentScanMode == WIFI_SCAN_OFF) ||
      (wifi_scan_obj.currentScanMode == OTA_UPDATE) ||
      (wifi_scan_obj.currentScanMode == ESP_UPDATE) ||
      (wifi_scan_obj.currentScanMode == SHOW_INFO) ||
      (wifi_scan_obj.currentScanMode == WIFI_SCAN_GPS_DATA) ||
      (wifi_scan_obj.currentScanMode == WIFI_SCAN_GPS_NMEA)) {
    if (wifi_scan_obj.orient_display) {
      this->orientDisplay();
      wifi_scan_obj.orient_display = false;
    }
    /*#ifdef HAS_ST7789
      if ((wifi_scan_obj.currentScanMode != LV_JOIN_WIFI) &&
          (wifi_scan_obj.currentScanMode != LV_ADD_SSID))
        display_obj.updateBanner(current_menu->name);
    #endif*/
  }

  if (currentTime != 0) {
    if (currentTime - initTime >= BANNER_TIME) {
      this->initTime = millis();
      if ((wifi_scan_obj.currentScanMode != LV_JOIN_WIFI) &&
          (wifi_scan_obj.currentScanMode != LV_ADD_SSID))
        this->updateStatusBar();
    }
  }


#ifdef T_DECK
  // The LVGL pointer driver owns the GT911 while an LVGL form is shown.
  if (wifi_scan_obj.currentScanMode == LV_JOIN_WIFI ||
      wifi_scan_obj.currentScanMode == LV_ADD_SSID) return;
#endif

  boolean pressed = false;
  // This is code from bodmer's keypad example
  int16_t t_x[5] = {0,0,0,0,0}, t_y[5] = {0,0,0,0,0}; // To store the touch coordinates
  int16_t points = 0;
  
  // Get the display buffer out of the way
  if ((wifi_scan_obj.currentScanMode != WIFI_SCAN_OFF ) &&
      (wifi_scan_obj.currentScanMode != WIFI_ATTACK_BEACON_SPAM) &&
      (wifi_scan_obj.currentScanMode != WIFI_ATTACK_AP_SPAM) &&
      (wifi_scan_obj.currentScanMode != WIFI_ATTACK_AUTH) &&
      (wifi_scan_obj.currentScanMode != WIFI_ATTACK_DEAUTH) &&
      (wifi_scan_obj.currentScanMode != WIFI_ATTACK_DEAUTH_MANUAL) &&
      (wifi_scan_obj.currentScanMode != WIFI_ATTACK_DEAUTH_TARGETED) &&
      (wifi_scan_obj.currentScanMode != WIFI_ATTACK_MIMIC) &&
      (wifi_scan_obj.currentScanMode != WIFI_ATTACK_RICK_ROLL))
    display_obj.displayBuffer();


  // Pressed will be set true is there is a valid touch on the screen
  int pre_getTouch = millis();

  // getTouch causes a 10ms delay which makes beacon spam less effective
  #ifdef HAS_ST7789
    if (!this->disable_touch)
        points = this->updateTouch(t_x, t_y);
        pressed = points && points > 0;
  #endif


  // This is if there are scans/attacks going on
  #ifdef HAS_ST7789
    if ((wifi_scan_obj.currentScanMode != WIFI_SCAN_OFF) &&
        (pressed) &&
        (wifi_scan_obj.currentScanMode != OTA_UPDATE) &&
        (wifi_scan_obj.currentScanMode != ESP_UPDATE) &&
        (wifi_scan_obj.currentScanMode != SHOW_INFO) &&
        (wifi_scan_obj.currentScanMode != WIFI_SCAN_GPS_DATA) &&
        (wifi_scan_obj.currentScanMode != WIFI_SCAN_GPS_NMEA))
    {
      // Stop the current scan
      if ((wifi_scan_obj.currentScanMode == WIFI_SCAN_PROBE) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_STATION_WAR_DRIVE) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_RAW_CAPTURE) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_STATION) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_AP) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_WAR_DRIVE) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_EVIL_PORTAL) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_SIG_STREN) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_TARGET_AP) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_TARGET_AP_FULL) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_PWN) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_ESPRESSIF) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_ALL) ||
          (wifi_scan_obj.currentScanMode == WIFI_SCAN_DEAUTH) ||
          (wifi_scan_obj.currentScanMode == WIFI_ATTACK_BEACON_SPAM) ||
          (wifi_scan_obj.currentScanMode == WIFI_ATTACK_AP_SPAM) ||
          (wifi_scan_obj.currentScanMode == WIFI_ATTACK_AUTH) ||
          (wifi_scan_obj.currentScanMode == WIFI_ATTACK_DEAUTH) ||
          (wifi_scan_obj.currentScanMode == WIFI_ATTACK_DEAUTH_MANUAL) ||
          (wifi_scan_obj.currentScanMode == WIFI_ATTACK_DEAUTH_TARGETED) ||
          (wifi_scan_obj.currentScanMode == WIFI_ATTACK_MIMIC) ||
          (wifi_scan_obj.currentScanMode == WIFI_ATTACK_RICK_ROLL) ||
          (wifi_scan_obj.currentScanMode == WIFI_ATTACK_BEACON_LIST) ||
          (wifi_scan_obj.currentScanMode == BT_SCAN_ALL) ||
          (wifi_scan_obj.currentScanMode == BT_SCAN_AIRTAG) ||
          (wifi_scan_obj.currentScanMode == BT_SCAN_FLIPPER) ||
          (wifi_scan_obj.currentScanMode == BT_ATTACK_SOUR_APPLE) ||
          (wifi_scan_obj.currentScanMode == BT_ATTACK_SWIFTPAIR_SPAM) ||
          (wifi_scan_obj.currentScanMode == BT_ATTACK_SPAM_ALL) ||
          (wifi_scan_obj.currentScanMode == BT_ATTACK_SAMSUNG_SPAM) ||
          (wifi_scan_obj.currentScanMode == BT_ATTACK_GOOGLE_SPAM) ||
          (wifi_scan_obj.currentScanMode == BT_ATTACK_FLIPPER_SPAM) ||
          (wifi_scan_obj.currentScanMode == BT_SPOOF_AIRTAG) ||
          (wifi_scan_obj.currentScanMode == BT_SCAN_WAR_DRIVE) ||
          (wifi_scan_obj.currentScanMode == BT_SCAN_WAR_DRIVE_CONT) ||
          (wifi_scan_obj.currentScanMode == BT_SCAN_SKIMMERS))
      {
        wifi_scan_obj.StartScan(WIFI_SCAN_OFF);
  
        // If we don't do this, the text and button coordinates will be off
        display_obj.tft.init();
  
        // Take us back to the menu
        changeMenu(current_menu);
      }
  
      x = -1;
      y = -1;
  
      return;
    }
  #endif

  #ifdef HAS_BUTTONS

    bool c_btn_press = c_btn.justPressed();
    #ifdef T_DECK
      const int mode = wifi_scan_obj.currentScanMode;
      if (tdeck_text_entry_active) return;
      if (mode == WIFI_SCAN_GPS_DATA || mode == WIFI_SCAN_GPS_NMEA) {
        const bool backTouch = pressed && t_x[0] >= 216 && t_x[0] < 320 &&
                               t_y[0] >= 16 && t_y[0] < 52;
        if (backTouch || tdeck_keyboard_back || c_btn_press) {
          wifi_scan_obj.StartScan(WIFI_SCAN_OFF);
          touchRearmLocked = true;
          touchReleaseFrames = 0;
          changeMenu(&gpsInfoMenu);
        }
        return;
      }
      if (mode == WIFI_SCAN_OFF || mode == OTA_UPDATE || mode == SHOW_INFO ||
          mode == ESP_UPDATE) {
        if (firstRunWizardActive && current_menu == &wifiSetupMenu) {
          handleFirstRunWizard(pressed, t_x[0], t_y[0], tdeck_keyboard_up,
                               tdeck_keyboard_down, tdeck_keyboard_left,
                               tdeck_keyboard_right, c_btn_press || tdeck_keyboard_select);
          return;
        }
        handleDeckMenu(pressed, t_x[0], t_y[0], tdeck_keyboard_up, tdeck_keyboard_down,
                       tdeck_keyboard_left, tdeck_keyboard_right, c_btn_press || tdeck_keyboard_select);
        return;
      }
    #endif

    #ifndef HAS_ST7789
    
      if ((c_btn_press) &&
          (wifi_scan_obj.currentScanMode != WIFI_SCAN_OFF) &&
          (wifi_scan_obj.currentScanMode != OTA_UPDATE) &&
          (wifi_scan_obj.currentScanMode != ESP_UPDATE) &&
          (wifi_scan_obj.currentScanMode != SHOW_INFO) &&
          (wifi_scan_obj.currentScanMode != WIFI_SCAN_GPS_DATA) &&
          (wifi_scan_obj.currentScanMode != WIFI_SCAN_GPS_NMEA))
      {
        // Stop the current scan
        if ((wifi_scan_obj.currentScanMode == WIFI_SCAN_PROBE) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_STATION_WAR_DRIVE) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_RAW_CAPTURE) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_STATION) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_AP) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_WAR_DRIVE) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_EVIL_PORTAL) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_SIG_STREN) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_TARGET_AP) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_TARGET_AP_FULL) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_PWN) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_ESPRESSIF) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_ALL) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_DEAUTH) ||
            (wifi_scan_obj.currentScanMode == WIFI_ATTACK_BEACON_SPAM) ||
            (wifi_scan_obj.currentScanMode == WIFI_ATTACK_AP_SPAM) ||
            (wifi_scan_obj.currentScanMode == WIFI_ATTACK_AUTH) ||
            (wifi_scan_obj.currentScanMode == WIFI_ATTACK_DEAUTH) ||
            (wifi_scan_obj.currentScanMode == WIFI_ATTACK_DEAUTH_MANUAL) ||
            (wifi_scan_obj.currentScanMode == WIFI_ATTACK_DEAUTH_TARGETED) ||
            (wifi_scan_obj.currentScanMode == WIFI_ATTACK_MIMIC) ||
            (wifi_scan_obj.currentScanMode == WIFI_ATTACK_RICK_ROLL) ||
            (wifi_scan_obj.currentScanMode == WIFI_ATTACK_BEACON_LIST) ||
            (wifi_scan_obj.currentScanMode == BT_SCAN_ALL) ||
            (wifi_scan_obj.currentScanMode == BT_SCAN_AIRTAG) ||
            (wifi_scan_obj.currentScanMode == BT_SCAN_FLIPPER) ||
            (wifi_scan_obj.currentScanMode == BT_ATTACK_SOUR_APPLE) ||
            (wifi_scan_obj.currentScanMode == BT_ATTACK_SWIFTPAIR_SPAM) ||
            (wifi_scan_obj.currentScanMode == BT_ATTACK_SPAM_ALL) ||
            (wifi_scan_obj.currentScanMode == BT_ATTACK_SAMSUNG_SPAM) ||
            (wifi_scan_obj.currentScanMode == BT_ATTACK_GOOGLE_SPAM) ||
            (wifi_scan_obj.currentScanMode == BT_ATTACK_FLIPPER_SPAM) ||
            (wifi_scan_obj.currentScanMode == BT_SPOOF_AIRTAG) ||
            (wifi_scan_obj.currentScanMode == BT_SCAN_WAR_DRIVE) ||
            (wifi_scan_obj.currentScanMode == BT_SCAN_WAR_DRIVE_CONT) ||
            (wifi_scan_obj.currentScanMode == BT_SCAN_SKIMMERS) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_EAPOL) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_ACTIVE_EAPOL) ||
            (wifi_scan_obj.currentScanMode == WIFI_SCAN_ACTIVE_LIST_EAPOL) ||
            (wifi_scan_obj.currentScanMode == WIFI_PACKET_MONITOR))
        {
          wifi_scan_obj.StartScan(WIFI_SCAN_OFF);
    
          // If we don't do this, the text and button coordinates will be off
          display_obj.tft.init();
    
          // Take us back to the menu
          changeMenu(current_menu);
        }
    
        x = -1;
        y = -1;
    
        return;
      }
    #endif

  #endif


  // Check if any key coordinate boxes contain the touch coordinates
  // This is for when on a menu
  #if defined(HAS_ST7789) && !defined(T_DECK)
    if ((wifi_scan_obj.currentScanMode != WIFI_ATTACK_BEACON_SPAM) &&
        (wifi_scan_obj.currentScanMode != WIFI_ATTACK_AP_SPAM) &&
        (wifi_scan_obj.currentScanMode != WIFI_ATTACK_AUTH) &&
        (wifi_scan_obj.currentScanMode != WIFI_ATTACK_DEAUTH) &&
        (wifi_scan_obj.currentScanMode != WIFI_ATTACK_DEAUTH_MANUAL) &&
        (wifi_scan_obj.currentScanMode != WIFI_ATTACK_DEAUTH_TARGETED) &&
        (wifi_scan_obj.currentScanMode != WIFI_ATTACK_MIMIC) &&
        (wifi_scan_obj.currentScanMode != WIFI_ATTACK_RICK_ROLL))
    {
      // Need this to set all keys to false
      for (uint8_t b = 0; b < BUTTON_ARRAY_LEN; b++) {
        bool found = false;
        if (pressed) // && display_obj.key[b].contains(t_x[0], t_y[0]))
        {
          for (int16_t i = 0; i < points; i++) {
            if(display_obj.key[b].contains(t_x[i], t_y[i])) {
              found = true;
            }
          }
        }
        display_obj.key[b].press(found);
      }
  
      // Check if any key has changed state
      for (uint8_t b = 0; b < current_menu->list->size(); b++) {
        display_obj.tft.setFreeFont(MENU_FONT);
        if (display_obj.key[b].justPressed()) {
          display_obj.key[b].drawButton(true, current_menu->list->get(b).name);
          if (current_menu->list->get(b).name != text09)
            display_obj.tft.drawXBitmap(0,
                                        KEY_Y + b * (KEY_H + KEY_SPACING_Y) - (ICON_H / 2) + 1,
                                        menu_icons[current_menu->list->get(b).icon],
                                        ICON_W - 2,
                                        ICON_H - 2,
                                        current_menu->list->get(b).color,
                                        TFT_BLACK);
        }
  
        // If button was just release, execute the button's function
        if ((display_obj.key[b].justReleased()) && (!pressed))
        {
          display_obj.key[b].drawButton(false, current_menu->list->get(b).name);
          current_menu->list->get(b).callable();
        }
        // This
        else if ((display_obj.key[b].justReleased()) && (pressed)) {
          display_obj.key[b].drawButton(false, current_menu->list->get(b).name);
          if (current_menu->list->get(b).name != text09)
            display_obj.tft.drawXBitmap(0,
                                        KEY_Y + b * (KEY_H + KEY_SPACING_Y) - (ICON_H / 2),
                                        menu_icons[current_menu->list->get(b).icon],
                                        ICON_W,
                                        ICON_H,
                                        TFT_BLACK,
                                        current_menu->list->get(b).color);
        }
        delay(10);
        display_obj.tft.setFreeFont(NULL);
      }
    }
    x = -1;
    y = -1;
  #endif

  #ifdef HAS_BUTTONS
    #if !(defined(MARAUDER_V6) || defined(MARAUDER_V6_1))
      #ifndef MARAUDER_M5STICKC
      bool u_btn_pressed = false;
      #ifdef T_DECK
        u_btn_pressed = trackball_obj.menuPress(TRACKBALL_UP) || tdeck_keyboard_up;
      #else
        u_btn_pressed = u_btn.justPressed();
      #endif
        if (u_btn_pressed){
          if ((wifi_scan_obj.currentScanMode == WIFI_SCAN_OFF) ||
              (wifi_scan_obj.currentScanMode == OTA_UPDATE)) {
            if (current_menu == &mainMenu) {
              current_menu->selected = current_menu->selected < 2
                  ? current_menu->selected + 4 : current_menu->selected - 2;
              this->displayCurrentMenu();
            } else if (current_menu->selected > 0) {
              current_menu->selected--;
              // Page up
              if (current_menu->selected < this->menu_start_index) {
                this->buildButtons(current_menu, current_menu->selected);
                this->displayCurrentMenu(current_menu->selected);
              }
              this->buttonSelected(current_menu->selected - this->menu_start_index, current_menu->selected);
              if (!current_menu->list->get(current_menu->selected + 1).selected)
                this->buttonNotSelected(current_menu->selected + 1 - this->menu_start_index, current_menu->selected + 1);
            }
            // Loop to end
            else {
              current_menu->selected = current_menu->list->size() - 1;
              if (current_menu->selected >= BUTTON_SCREEN_LIMIT) {
                this->buildButtons(current_menu, current_menu->selected + 1 - BUTTON_SCREEN_LIMIT);
                this->displayCurrentMenu(current_menu->selected + 1 - BUTTON_SCREEN_LIMIT);
              }
              this->buttonSelected(current_menu->selected, current_menu->selected);
              if (!current_menu->list->get(0).selected)
                this->buttonNotSelected(0, this->menu_start_index);
            }
          }
          else if ((wifi_scan_obj.currentScanMode == WIFI_PACKET_MONITOR) ||
                  (wifi_scan_obj.currentScanMode == WIFI_SCAN_EAPOL)) {
            if (wifi_scan_obj.set_channel < 14)
              wifi_scan_obj.changeChannel(wifi_scan_obj.set_channel + 1);
            else
              wifi_scan_obj.changeChannel(1);
          }
        }
      #endif
      bool d_btn_pressed = false;
      #ifdef T_DECK
        d_btn_pressed = trackball_obj.menuPress(TRACKBALL_DOWN) || tdeck_keyboard_down;
      #else
        d_btn_pressed = d_btn.justPressed();
      #endif
      if (d_btn_pressed){
        if ((wifi_scan_obj.currentScanMode == WIFI_SCAN_OFF) ||
            (wifi_scan_obj.currentScanMode == OTA_UPDATE)) {
          if (current_menu == &mainMenu) {
            current_menu->selected = (current_menu->selected + 2) % current_menu->list->size();
            this->displayCurrentMenu();
          } else if (current_menu->selected < current_menu->list->size() - 1) {
            current_menu->selected++;
            this->buttonSelected(current_menu->selected - this->menu_start_index, current_menu->selected);
            if (!current_menu->list->get(current_menu->selected - 1).selected)
              this->buttonNotSelected(current_menu->selected - 1 - this->menu_start_index, current_menu->selected - 1);
            // Page down
            if (current_menu->selected - this->menu_start_index >= BUTTON_SCREEN_LIMIT) {
              this->buildButtons(current_menu, current_menu->selected + 1 - BUTTON_SCREEN_LIMIT);
              this->displayCurrentMenu(current_menu->selected + 1 - BUTTON_SCREEN_LIMIT);
            }
          }
          // Loop to beginning
          else {
            if (current_menu->selected >= BUTTON_SCREEN_LIMIT) {
              this->buildButtons(current_menu);
              this->displayCurrentMenu();
            }
            current_menu->selected = 0;
            this->buttonSelected(current_menu->selected);
            if (!current_menu->list->get(current_menu->list->size() - 1).selected)
              this->buttonNotSelected(current_menu->list->size() - 1);
          }
        }
        else if ((wifi_scan_obj.currentScanMode == WIFI_PACKET_MONITOR) ||
                (wifi_scan_obj.currentScanMode == WIFI_SCAN_EAPOL)) {
          if (wifi_scan_obj.set_channel > 1)
            wifi_scan_obj.changeChannel(wifi_scan_obj.set_channel - 1);
          else
            wifi_scan_obj.changeChannel(14);
        }
      }
      #ifndef T_DECK
      if(c_btn_press){
        current_menu->list->get(current_menu->selected).callable();
      }
      #endif
    #endif
  #endif
}

#if BATTERY_ANALOG_ON == 1
byte battery_analog_array[10];
byte battery_count = 0;
byte battery_analog_last = 101;
#define BATTERY_CHECK 50
uint16_t battery_analog = 0;
void MenuFunctions::battery(bool initial)
{
  if (BATTERY_ANALOG_ON) {
    uint8_t n = 0;
    byte battery_analog_sample[10];
    byte deviation;
    //if (battery_count == BATTERY_CHECK - 5)  digitalWrite(BATTERY_PIN, HIGH);
    //else if (battery_count == 5) digitalWrite(BATTERY_PIN, LOW);
    if (battery_count == 0) {
      battery_analog = 0;
      for (n = 9; n > 0; n--)battery_analog_array[n] = battery_analog_array[n - 1];
      for (n = 0; n < 10; n++) {
        battery_analog_sample[n] = map((analogRead(ANALOG_PIN) * 5), 2400, 4200, 0, 100);
        if (battery_analog_sample[n] > 100) battery_analog_sample[n] = 100;
        else if (battery_analog_sample[n] < 0) battery_analog_sample[n] = 0;
        battery_analog += battery_analog_sample[n];
      }
      battery_analog = battery_analog / 10;
      for (n = 0; n < 10; n++) {
        deviation = abs(battery_analog - battery_analog_sample[n]);
        if (deviation >= 10) battery_analog_sample[n] = battery_analog;
      }
      battery_analog = 0;
      for (n = 0; n < 10; n++) battery_analog += battery_analog_sample[n];
      battery_analog = battery_analog / 10;
      battery_analog_array[0] = battery_analog;
      if (battery_analog_array[9] > 0 ) {
        battery_analog = 0;
        for (n = 0; n < 10; n++) battery_analog += battery_analog_array[n];
        battery_analog = battery_analog / 10;
      }
      battery_count ++;
    }
    else if (battery_count < BATTERY_CHECK) battery_count++;
    else if (battery_count >= BATTERY_CHECK) battery_count = 0;

    if (battery_analog_last != battery_analog) {
      battery_analog_last = battery_analog;
      MenuFunctions::battery2();
    }
  }
}
void MenuFunctions::battery2(bool initial)
{
  uint16_t the_color;
  if ( digitalRead(CHARGING_PIN) == 1) the_color = TFT_BLUE;
  else if (battery_analog < 20) the_color = TFT_RED;
  else if (battery_analog < 40)  the_color = TFT_YELLOW;
  else the_color = TFT_GREEN;

  display_obj.tft.setTextColor(the_color, STATUSBAR_COLOR);
  display_obj.tft.fillRect(186, 0, 50, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
  display_obj.tft.drawXBitmap(186,
                              0,
                              menu_icons[STATUS_BAT],
                              16,
                              16,
                              STATUSBAR_COLOR,
                              the_color);
  display_obj.tft.drawString((String) battery_analog + "%", 204, 0, 2);
}
#else
void MenuFunctions::battery(bool initial)
{
  #ifdef HAS_BATTERY
  uint16_t the_color;
  //Serial.println("Drawing battery: " + String(battery_obj.battery_level));
  if (battery_obj.battery_level > 100) the_color = TFT_BLUE;
  else if (battery_obj.battery_level < 20) the_color = TFT_RED;
  else if (battery_obj.battery_level < 40)  the_color = TFT_YELLOW;
  else the_color = TFT_GREEN;

  display_obj.tft.setTextColor(the_color, STATUSBAR_COLOR);
  display_obj.tft.fillRect(267, 0, 50, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
  display_obj.tft.drawXBitmap(267,
                              0,
                              menu_icons[STATUS_BAT],
                              16,
                              16,
                              STATUSBAR_COLOR,
                              the_color);
  if(battery_obj.battery_level > 100) {
    display_obj.tft.drawString("CHG", 283, 0, 2);
  }
  else {
    display_obj.tft.drawString( String(battery_obj.battery_level) + "%", 283, 0, 2);
  }
  #endif
}
void MenuFunctions::battery2(bool initial)
{
  MenuFunctions::battery(initial);
}
#endif

void MenuFunctions::updateStatusBar()
{
  display_obj.tft.setTextSize(1);

  bool status_changed = false;
  
  #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
    display_obj.tft.setFreeFont(NULL);
  #endif
  
  uint16_t the_color; 

  if (this->old_gps_sat_count != gps_obj.getNumSats()) {
    this->old_gps_sat_count = gps_obj.getNumSats();
    display_obj.tft.fillRect(0, 0, 240, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
    status_changed = true;
  }

  // GPS Stuff
  #ifdef HAS_GPS
    if (gps_obj.getGpsModuleStatus()) {
      if (gps_obj.getFixStatus())
        the_color = TFT_GREEN;
      else
        the_color = TFT_RED;
        
      #ifdef HAS_ST7789
        display_obj.tft.drawXBitmap(4,
                                    0,
                                    menu_icons[STATUS_GPS],
                                    16,
                                    16,
                                    STATUSBAR_COLOR,
                                    the_color);
        display_obj.tft.setTextColor(TFT_WHITE, STATUSBAR_COLOR);

        display_obj.tft.drawString(gps_obj.getNumSatsString(), 22, 0, 2);
      #elif defined(HAS_SCREEN)
        display_obj.tft.setTextColor(the_color, STATUSBAR_COLOR);
        display_obj.tft.drawString("GPS", 0, 0, 1);
      #endif
    }
  #endif

  display_obj.tft.setTextColor(TFT_WHITE, STATUSBAR_COLOR);

  // WiFi Channel Stuff
  if ((wifi_scan_obj.set_channel != wifi_scan_obj.old_channel) || (status_changed)) {
    wifi_scan_obj.old_channel = wifi_scan_obj.set_channel;
    #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
      display_obj.tft.fillRect(43, 0, TFT_WIDTH * 0.21, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
    #else
      display_obj.tft.fillRect(60, 0, TFT_WIDTH * 0.21, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
    #endif
    #ifdef HAS_ST7789
      display_obj.tft.drawString("CH: " + (String)wifi_scan_obj.set_channel, 60, 0, 2);
    #endif

    #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
      display_obj.tft.drawString("CH: " + (String)wifi_scan_obj.set_channel, TFT_WIDTH/4, 0, 1);
    #endif
  }

  // RAM Stuff
  wifi_scan_obj.freeRAM();
  if ((wifi_scan_obj.free_ram != wifi_scan_obj.old_free_ram) || (status_changed)) {
    wifi_scan_obj.old_free_ram = wifi_scan_obj.free_ram;
    display_obj.tft.fillRect(124, 0, 60, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
    #ifdef HAS_ST7789
      display_obj.tft.drawString((String)wifi_scan_obj.free_ram + "B", 124, 0, 2);
    #endif

    #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
      display_obj.tft.drawString((String)wifi_scan_obj.free_ram + "B", TFT_WIDTH/1.75, 0, 1);
    #endif
  }

  // Draw battery info
  MenuFunctions::battery(false);
  //display_obj.tft.fillRect(190, 0, SCREEN_WIDTH, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
  
  #ifdef HAS_ST7789
    #ifdef HAS_BUTTONS
      if (this->disable_touch) {
        display_obj.tft.setCursor(0, 1);
        display_obj.tft.drawXBitmap(190,
                                    0,
                                    menu_icons[DISABLE_TOUCH],
                                    16,
                                    16,
                                    STATUSBAR_COLOR,
                                    TFT_RED);
      } else {
        display_obj.tft.fillRect(190, 0, 16, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
      }
    #endif
  #endif


  // Draw SD info
  #ifdef HAS_SD
    if (sd_obj.supported)
      the_color = TFT_GREEN;
    else
      the_color = TFT_RED;

    #ifdef HAS_SCREEN
      display_obj.tft.drawXBitmap(224,
                                  0,
                                  menu_icons[STATUS_SD],
                                  16,
                                  16,
                                  STATUSBAR_COLOR,
                                  the_color);
    #endif
  #endif

  #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
    display_obj.tft.setTextColor(the_color, STATUSBAR_COLOR);
    display_obj.tft.drawString("SD", TFT_WIDTH - 12, 0, 1);
  #endif
}

void MenuFunctions::drawStatusBar()
{
  display_obj.tft.setTextSize(1);
  #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
    display_obj.tft.setFreeFont(NULL);
  #endif
  display_obj.tft.fillRect(0, 0, 320, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
  display_obj.tft.setTextColor(TFT_WHITE, STATUSBAR_COLOR);

  uint16_t the_color;

  // GPS Stuff
  #ifdef HAS_GPS
    if (gps_obj.getGpsModuleStatus()) {
      if (gps_obj.getFixStatus())
        the_color = TFT_GREEN;
      else
        the_color = TFT_RED;
        
      #ifdef HAS_ST7789
        display_obj.tft.drawXBitmap(4,
                                    0,
                                    menu_icons[STATUS_GPS],
                                    16,
                                    16,
                                    STATUSBAR_COLOR,
                                    the_color);
        display_obj.tft.setTextColor(TFT_WHITE, STATUSBAR_COLOR);

        display_obj.tft.drawString(gps_obj.getNumSatsString(), 22, 0, 2);
      #endif
    }
  #endif

  display_obj.tft.setTextColor(TFT_WHITE, STATUSBAR_COLOR);


  // WiFi Channel Stuff
  wifi_scan_obj.old_channel = wifi_scan_obj.set_channel;
  #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
    display_obj.tft.fillRect(43, 0, TFT_WIDTH * 0.21, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
  #else
    display_obj.tft.fillRect(60, 0, TFT_WIDTH * 0.21, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
  #endif
  #ifdef HAS_ST7789
    display_obj.tft.drawString("CH: " + (String)wifi_scan_obj.set_channel, 60, 0, 2);
  #endif

  #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
    display_obj.tft.drawString("CH: " + (String)wifi_scan_obj.set_channel, TFT_WIDTH/4, 0, 1);
  #endif

  // RAM Stuff
  wifi_scan_obj.freeRAM();
  wifi_scan_obj.old_free_ram = wifi_scan_obj.free_ram;
  display_obj.tft.fillRect(124, 0, 60, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
  #ifdef HAS_ST7789
    display_obj.tft.drawString((String)wifi_scan_obj.free_ram + "B", 124, 0, 2);
  #endif

  #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
    display_obj.tft.drawString((String)wifi_scan_obj.free_ram + "B", TFT_WIDTH/1.75, 0, 1);
  #endif


  //MenuFunctions::battery2(true);
  display_obj.tft.fillRect(190, 0, SCREEN_WIDTH, STATUS_BAR_WIDTH, STATUSBAR_COLOR);

  #ifdef HAS_ST7789
    #ifdef HAS_BUTTONS
      if (this->disable_touch) {
        display_obj.tft.setCursor(0, 1);
        display_obj.tft.drawXBitmap(190,
                                    0,
                                    menu_icons[DISABLE_TOUCH],
                                    16,
                                    16,
                                    STATUSBAR_COLOR,
                                    TFT_RED);
      } else {
        display_obj.tft.fillRect(190, 0, 16, STATUS_BAR_WIDTH, STATUSBAR_COLOR);
      }
    #endif
  #endif

  // Draw SD info
  #ifdef HAS_SD
    if (sd_obj.supported)
      the_color = TFT_GREEN;
    else
      the_color = TFT_RED;
  

    #ifdef HAS_ST7789
      display_obj.tft.drawXBitmap(224,
                                  0,
                                  menu_icons[STATUS_SD],
                                  16,
                                  16,
                                  STATUSBAR_COLOR,
                                  the_color);
    #endif
  #endif

  #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
    display_obj.tft.setTextColor(the_color, STATUSBAR_COLOR);
    display_obj.tft.drawString("SD", TFT_WIDTH - 12, 0, 1);
  #endif
}

void MenuFunctions::orientDisplay()
{
  display_obj.tft.init();

  display_obj.tft.setRotation(1); // Portrait

  display_obj.tft.setCursor(0, 0);

  #ifdef HAS_ILI9341
    #ifdef TFT_SHIELD
      uint16_t calData[5] = { 275, 3494, 361, 3528, 4 }; // tft.setRotation(0); // Portrait with TFT Shield
    #else if defined(TFT_DIY)
      uint16_t calData[5] = { 339, 3470, 237, 3438, 2 }; // tft.setRotation(0); // Portrait with DIY TFT
    #endif

    display_obj.tft.setTouch(calData);
  #endif

  changeMenu(current_menu);
}

void MenuFunctions::runBoolSetting(String key) {
  display_obj.tftDrawRedOnOffButton();
}

String MenuFunctions::callSetting(String key) {
  specSettingMenu.name = key;
  
  String setting_type = settings_obj.getSettingType(key);

  if (setting_type == "bool") {
    return "bool";
  }
  return setting_type;
}

void MenuFunctions::displaySetting(String key, Menu* menu, int index) {
  specSettingMenu.name = key;

  bool setting_value = settings_obj.loadSetting<bool>(key);

  // Make a local copy of menu node
  MenuNode node = menu->list->get(index);

  display_obj.tft.setTextWrap(false);
  display_obj.tft.setFreeFont(NULL);
  display_obj.tft.setCursor(0, 100);
  display_obj.tft.setTextSize(1);

  // Set local copy value
  if (!setting_value) {
    display_obj.tft.setTextColor(TFT_RED);
    display_obj.tft.println(F(text_table1[4]));
    node.selected = false;
  }
  else {
    display_obj.tft.setTextColor(TFT_GREEN);
    display_obj.tft.println(F(text_table1[5]));
    node.selected = true;
  }

  // Put local copy back into menu
  menu->list->set(index, node);
    
}

#ifdef T_DECK
void MenuFunctions::resumeWizardAfterWiFi() {
  if (firstRunWizardActive) {
    firstRunWizardStep = 1;
    current_menu = &wifiSetupMenu;
  }
}

void MenuFunctions::openSettingChoice(const String &key) {
  settingChoiceMenu.name = key == "Brightness" ? "Backlight brightness" :
                           key == "TextScale" ? "Text size" : key;
  settingChoiceMenu.parentMenu = &settingsMenu;
  settingChoiceMenu.selected = 0;
  settingChoiceMenu.list->clear();
  addNodes(&settingChoiceMenu, "Back", TFT_LIGHTGREY, nullptr, 0,
           [this]() { changeMenu(&settingsMenu); });
  if (key == "Brightness") {
    for (int level = 20; level <= 100; level += 20) {
      addNodes(&settingChoiceMenu, String(level) + "%", TFT_CYAN, nullptr, DEVICE,
               [this, level]() {
        if (settings_obj.saveSetting<int>("Brightness", level)) setTDeckBrightness(level);
        changeMenu(&settingsMenu);
      });
      if (settings_obj.loadSetting<int>("Brightness") == level)
        settingChoiceMenu.selected = level / 20;
    }
  } else if (key == "TextScale") {
    addNodes(&settingChoiceMenu, "Compact", TFT_CYAN, nullptr, DEVICE, [this]() {
      settings_obj.saveSetting<int>("TextScale", 1);
      changeMenu(&settingsMenu);
    });
    addNodes(&settingChoiceMenu, "Large", TFT_CYAN, nullptr, DEVICE, [this]() {
      settings_obj.saveSetting<int>("TextScale", 2);
      changeMenu(&settingsMenu);
    });
    settingChoiceMenu.selected = settings_obj.loadSetting<int>("TextScale") == 2 ? 2 : 1;
  } else {
    addNodes(&settingChoiceMenu, "Off", TFT_CYAN, nullptr, DEVICE, [this, key]() {
      settings_obj.saveSetting<bool>(key, false);
      changeMenu(&settingsMenu);
    });
    addNodes(&settingChoiceMenu, "On", TFT_CYAN, nullptr, DEVICE, [this, key]() {
      settings_obj.saveSetting<bool>(key, true);
      changeMenu(&settingsMenu);
    });
    settingChoiceMenu.selected = settings_obj.loadSetting<bool>(key) ? 2 : 1;
  }
  changeMenu(&settingChoiceMenu);
}

void MenuFunctions::openDiagnosticReport(const String &title, Menu *parent) {
  diagnosticReportMenu.name = title;
  diagnosticReportMenu.parentMenu = parent;
  diagnosticReportMenu.selected = 0;
  diagnosticReportMenu.list->clear();
  addNodes(&diagnosticReportMenu, text09, TFT_LIGHTGREY, nullptr, 0,
           [this]() { changeMenu(diagnosticReportMenu.parentMenu); });
}

void MenuFunctions::addDiagnosticLine(const String &label) {
  addNodes(&diagnosticReportMenu, label, TFT_CYAN, nullptr, 0, []() {});
}

void MenuFunctions::refreshSDBrowser() {
  if (!sdBrowserMenu.list) return;
  sdBrowserMenu.list->clear();
  sdBrowserMenu.parentMenu = &filesMenu;
  addNodes(&sdBrowserMenu, text09, TFT_LIGHTGREY, nullptr, 0, [this]() {
    changeMenu(sdBrowserMenu.parentMenu);
  });

  if (!sd_obj.supported && !sd_obj.initSD()) {
    addNodes(&sdBrowserMenu, "SD card unavailable; tap to retry", TFT_ORANGE, nullptr, SD_UPDATE,
             [this]() { refreshSDBrowser(); changeMenu(&sdBrowserMenu); });
    return;
  }

  File directory = SD.open(sdBrowserPath.c_str());
  if (!directory || !directory.isDirectory()) {
    if (directory) directory.close();
    if (sd_obj.supported) {
      SD.end();
      sd_obj.supported = false;
      if (sd_obj.initSD()) directory = SD.open(sdBrowserPath.c_str());
    }
  }
  if (!directory || !directory.isDirectory()) {
    if (directory) directory.close();
    addNodes(&sdBrowserMenu, "Cannot open this folder", TFT_ORANGE, nullptr, 0, []() {});
    return;
  }

  if (sdBrowserPath != "/") {
    addNodes(&sdBrowserMenu, "..  Parent folder", TFT_CYAN, nullptr, SD_UPDATE, [this]() {
      const int slash = sdBrowserPath.lastIndexOf('/');
      sdBrowserPath = (slash <= 0) ? "/" : sdBrowserPath.substring(0, slash);
      refreshSDBrowser();
      changeMenu(&sdBrowserMenu);
    });
  }

  File entry = directory.openNextFile();
  uint8_t added = 0;
  while (entry && added < 48) {
    String name = String(entry.name());
    const bool isDirectory = entry.isDirectory();
    const uint32_t bytes = entry.size();
    entry.close();
    if (name.startsWith("/")) {
      const int slash = name.lastIndexOf('/');
      name = name.substring(slash + 1);
    }
    if (name.length()) {
      String childPath = sdBrowserPath;
      if (childPath != "/") childPath += "/";
      childPath += name;
      String label = isDirectory ? String("[DIR] ") + name : name + "  " + String(bytes) + " B";
      addNodes(&sdBrowserMenu, label, isDirectory ? TFT_CYAN : TFT_WHITE, nullptr, SD_UPDATE,
               [this, childPath, name, isDirectory, bytes]() {
        if (isDirectory) {
          sdBrowserPath = childPath;
          refreshSDBrowser();
          changeMenu(&sdBrowserMenu);
          return;
        }
        openDiagnosticReport(name, &sdBrowserMenu);
        addDiagnosticLine("Path: " + childPath);
        addDiagnosticLine("Size: " + String(bytes) + " bytes");
        addDiagnosticLine("File is stored on the SD card");
        changeMenu(&diagnosticReportMenu);
      });
      ++added;
    }
    entry = directory.openNextFile();
  }
  directory.close();
  if (added == 0) addNodes(&sdBrowserMenu, "Folder is empty", TFT_LIGHTGREY, nullptr, 0, []() {});
}

void MenuFunctions::showChannelSummary() {
  extern LinkedList<AccessPoint>* access_points;
  if (wifi_scan_obj.currentScanMode != WIFI_SCAN_OFF) return;

  openDiagnosticReport("Observed APs per channel", &wifiMenu);
  unsigned counts[15] = {};
  unsigned total = 0;
  if (access_points != nullptr) {
    for (int i = 0; i < access_points->size(); ++i) {
      const auto record = access_points->get(i);
      if (record.channel >= 1 && record.channel <= 14) {
        ++counts[record.channel];
        ++total;
      }
    }
  }
  if (!total) {
    addDiagnosticLine("Run Scan APs first");
  } else {
    addDiagnosticLine("Recorded APs: " + String(total));
    for (int channel = 1; channel <= 14; ++channel) {
      addDiagnosticLine("CH " + String(channel) + ": " + String(counts[channel]));
    }
  }
  changeMenu(&diagnosticReportMenu);
}

void MenuFunctions::findWiFiNetworks() {
  if (wifi_scan_obj.currentScanMode != WIFI_SCAN_OFF) return;

  networkSetupMenu.selected = 0;
  networkSetupMenu.list->clear();
  addNodes(&networkSetupMenu, text09, TFT_LIGHTGREY, nullptr, 0,
           [this]() { changeMenu(networkSetupMenu.parentMenu ? networkSetupMenu.parentMenu : &settingsMenu); });
  display_obj.updateBanner("Scanning for Wi-Fi...");
  const wifi_mode_t previousMode = WiFi.getMode();
  const int found = WiFi.scanNetworks(false, false, true, 180);

  String seen[24];
  int shown = 0;
  for (int i = 0; i < found && shown < 24; ++i) {
    const String ssid = WiFi.SSID(i);
    if (!ssid.length()) continue;
    bool duplicate = false;
    for (int j = 0; j < shown; ++j) {
      if (ssid == seen[j]) {
        duplicate = true;
        break;
      }
    }
    if (duplicate) continue;
    seen[shown++] = ssid;
    const String label = ssid + "  " + String(WiFi.RSSI(i)) + " dBm";
    addNodes(&networkSetupMenu, label, TFT_CYAN, nullptr, JOIN_WIFI, [this, ssid]() {
      wifi_scan_obj.currentScanMode = LV_JOIN_WIFI;
      addWiFiCredentialsGFX(ssid);
    });
  }
  WiFi.scanDelete();
  if (WiFi.getMode() != previousMode) WiFi.mode(previousMode);
  if (!shown) {
    addNodes(&networkSetupMenu, found < 0 ? "Scan failed" : "No networks found",
             TFT_LIGHTGREY, nullptr, 0, []() {});
  }
  addNodes(&networkSetupMenu, "Enter network manually", TFT_CYAN, nullptr, JOIN_WIFI, [this]() {
    wifi_scan_obj.currentScanMode = LV_JOIN_WIFI;
    addWiFiCredentialsGFX();
  });
  addNodes(&networkSetupMenu, "Scan again", TFT_CYAN, nullptr, WIFI,
           [this]() { findWiFiNetworks(); });
  changeMenu(&networkSetupMenu);
}

void MenuFunctions::showWiFiLinkDetails() {
  openDiagnosticReport("Wi-Fi link details", &wifiMenu);
  if (WiFi.status() == WL_CONNECTED) {
    addDiagnosticLine("SSID: " + WiFi.SSID());
    addDiagnosticLine("IP: " + WiFi.localIP().toString());
    addDiagnosticLine("Gateway: " + WiFi.gatewayIP().toString());
    addDiagnosticLine("CH " + String(WiFi.channel()) + " / " + String(WiFi.RSSI()) + " dBm");
  } else {
    addDiagnosticLine("Station disconnected");
    addDiagnosticLine("Settings: Connect saved Wi-Fi");
  }
  changeMenu(&diagnosticReportMenu);
}
#ifdef HAS_BT
void MenuFunctions::showPassiveBleSurvey() {
  if (wifi_scan_obj.currentScanMode != WIFI_SCAN_OFF) return;
  openDiagnosticReport("BLE survey", &bluetoothMenu);
  if (NimBLEDevice::getInitialized()) {
    addDiagnosticLine("Bluetooth is busy. Stop the current tool.");
    changeMenu(&diagnosticReportMenu);
    return;
  }

  display_obj.updateBanner("Listening for BLE...");
  NimBLEDevice::init("");
  if (!NimBLEDevice::getInitialized()) {
    addDiagnosticLine("Could not initialize Bluetooth");
    changeMenu(&diagnosticReportMenu);
    return;
  }
  NimBLEScan *scan = NimBLEDevice::getScan();
  scan->setActiveScan(false);
  scan->setAdvertisedDeviceCallbacks(nullptr, false);
  scan->setMaxResults(32);
  scan->clearResults();
  auto results = scan->start(3, false);
  const int count = results.getCount();
  int strongest = -127;
  for (int i = 0; i < count; ++i)
    strongest = max(strongest, results.getDevice(i).getRSSI());
  scan->clearResults();
  NimBLEDevice::deinit(false);

  addDiagnosticLine("Observed addresses: " + String(count));
  if (count) addDiagnosticLine("Strongest: " + String(strongest) + " dBm");
  if (count == 32) addDiagnosticLine("Result limit reached");
  changeMenu(&diagnosticReportMenu);
}
#endif
#endif

// Function to build the menus
void MenuFunctions::RunSetup()
{
  extern LinkedList<AccessPoint>* access_points;
  extern LinkedList<Station>* stations;
  extern LinkedList<AirTag>* airtags;

  this->disable_touch = false;
  
  #ifdef HAS_ST7789
    this->initLVGL();
  #endif
   
  // root menu stuff
  mainMenu.list = new LinkedList<MenuNode>(); // Get list in first menu ready

  // Main menu stuff
  wifiMenu.list = new LinkedList<MenuNode>(); // Get list in second menu ready
  bluetoothMenu.list = new LinkedList<MenuNode>(); // Get list in third menu ready
  deviceMenu.list = new LinkedList<MenuNode>();
#ifdef T_DECK
  filesMenu.list = new LinkedList<MenuNode>();
  sdBrowserMenu.list = new LinkedList<MenuNode>();
  powerMenu.list = new LinkedList<MenuNode>();
  rebootConfirmMenu.list = new LinkedList<MenuNode>();
  settingChoiceMenu.list = new LinkedList<MenuNode>();
#endif
  #ifdef HAS_GPS
#ifdef T_DECK
    // The T-Deck Plus has an onboard receiver even when startup UART probing
    // has not seen a sentence yet. Allocate this menu before adding its rows.
    gpsInfoMenu.list = new LinkedList<MenuNode>();
#else
    if (gps_obj.getGpsModuleStatus()) {
      gpsInfoMenu.list = new LinkedList<MenuNode>();
    }
#endif
  #endif

  // Device menu stuff
  failedUpdateMenu.list = new LinkedList<MenuNode>();
  whichUpdateMenu.list = new LinkedList<MenuNode>();
  confirmMenu.list = new LinkedList<MenuNode>();
  headlessConfirmMenu.list = new LinkedList<MenuNode>();
  updateMenu.list = new LinkedList<MenuNode>();
  settingsMenu.list = new LinkedList<MenuNode>();
  specSettingMenu.list = new LinkedList<MenuNode>();
  infoMenu.list = new LinkedList<MenuNode>();
  languageMenu.list = new LinkedList<MenuNode>();

  // WiFi menu stuff
  wifiSnifferMenu.list = new LinkedList<MenuNode>();
  wifiAttackMenu.list = new LinkedList<MenuNode>();
  #ifdef HAS_GPS
    wardrivingMenu.list = new LinkedList<MenuNode>();
  #endif
  wifiGeneralMenu.list = new LinkedList<MenuNode>();
  wifiAPMenu.list = new LinkedList<MenuNode>();
  #ifdef HAS_BT
    airtagMenu.list = new LinkedList<MenuNode>();
  #endif
  #ifndef HAS_ST7789
    wifiStationMenu.list = new LinkedList<MenuNode>();
  #endif

  // WiFi HTML menu stuff
  htmlMenu.list = new LinkedList<MenuNode>();
  #if (!defined(HAS_ST7789) && defined(HAS_BUTTONS))
    miniKbMenu.list = new LinkedList<MenuNode>();
  #endif
  #ifndef HAS_ST7789
    #ifdef HAS_BUTTONS
      #ifdef HAS_SD
        sdDeleteMenu.list = new LinkedList<MenuNode>();
      #endif
    #endif
  #endif

  // Bluetooth menu stuff
  bluetoothSnifferMenu.list = new LinkedList<MenuNode>();
  bluetoothAttackMenu.list = new LinkedList<MenuNode>();

  // Settings stuff
  generateSSIDsMenu.list = new LinkedList<MenuNode>();
  clearSSIDsMenu.list = new LinkedList<MenuNode>();
  clearAPsMenu.list = new LinkedList<MenuNode>();
  saveFileMenu.list = new LinkedList<MenuNode>();

  saveSSIDsMenu.list = new LinkedList<MenuNode>();
  loadSSIDsMenu.list = new LinkedList<MenuNode>();
  saveAPsMenu.list = new LinkedList<MenuNode>();
  loadAPsMenu.list = new LinkedList<MenuNode>();

  // Work menu names
  mainMenu.name = text_table1[6];
#ifdef T_DECK
  mainMenu.name = "Main menu";
  const int storedLayout = settings_obj.loadSetting<int>("MenuLayout");
  if (settings_obj.getSettingType("MenuLayout") == "int" && storedLayout >= 0 && storedLayout <= 2)
    layout = static_cast<Layout>(storedLayout);
#endif
  wifiMenu.name = text_table1[7];
  deviceMenu.name = text_table1[9];
  failedUpdateMenu.name = text_table1[11];
  whichUpdateMenu.name = text_table1[12];
  confirmMenu.name = text_table1[13];
  headlessConfirmMenu.name = "Enable headless mode?";
#ifdef T_DECK
  filesMenu.name = "Files";
  sdBrowserMenu.name = "SD card";
  powerMenu.name = "Power";
  rebootConfirmMenu.name = "Restart device?";
#endif
  updateMenu.name = text_table1[15];
  languageMenu.name = text_table1[16]; 
  infoMenu.name = text_table1[17];
  settingsMenu.name = text_table1[18];
  bluetoothMenu.name = text_table1[19];
  wifiSnifferMenu.name = text_table1[20];
  wifiAttackMenu.name = text_table1[21];
  wifiGeneralMenu.name = text_table1[22];
  saveFileMenu.name = "Save/Load Files";
  saveSSIDsMenu.name = "Save SSIDs";
  loadSSIDsMenu.name = "Load SSIDs";
  saveAPsMenu.name = "Save APs";
  loadAPsMenu.name = "Load APs";
  bluetoothSnifferMenu.name = text_table1[23];
  bluetoothAttackMenu.name = "Bluetooth Attacks";
  generateSSIDsMenu.name = text_table1[27];
  clearSSIDsMenu.name = text_table1[28];
  clearAPsMenu.name = text_table1[29];
  wifiAPMenu.name = "Access Points";
  #ifdef HAS_BT
    airtagMenu.name = "Select Airtag";
  #endif
  #ifndef HAS_ST7789
    wifiStationMenu.name = "Select Stations";
  #endif
  #ifdef HAS_GPS
    gpsInfoMenu.name = "GPS Data";
    wardrivingMenu.name = "Wardriving";
  #endif  
  htmlMenu.name = "EP HTML List";
  #if (!defined(HAS_ST7789) && defined(HAS_BUTTONS))
    miniKbMenu.name = "Mini Keyboard";
  #endif
  #ifdef HAS_SD
    #ifndef HAS_ST7789
      sdDeleteMenu.name = "Delete SD Files";
    #endif
  #endif

  // Build Main Menu
  mainMenu.parentMenu = NULL;
#ifdef T_DECK
  this->addNodes(&mainMenu, "Wi-Fi", TFT_GREEN, NULL, WIFI, [this]() {
    this->changeMenu(&wifiMenu);
  });
  this->addNodes(&mainMenu, "Bluetooth", TFT_CYAN, NULL, BLUETOOTH, [this]() {
    this->changeMenu(&bluetoothMenu);
  });
  this->addNodes(&mainMenu, "Files", TFT_BLUE, NULL, SD_UPDATE, [this]() {
    this->changeMenu(&filesMenu);
  });
#ifdef HAS_GPS
  this->addNodes(&mainMenu, "GPS", TFT_ORANGE, NULL, GPS_MENU, [this]() {
    this->changeMenu(&gpsInfoMenu);
  });
#endif
  this->addNodes(&mainMenu, "Device", TFT_WHITE, NULL, DEVICE, [this]() {
    this->changeMenu(&deviceMenu);
  });
  this->addNodes(&mainMenu, "Settings", TFT_YELLOW, NULL, KEYBOARD_ICO, [this]() {
    this->changeMenu(&settingsMenu);
  });
  powerMenu.parentMenu = &deviceMenu;
  this->addNodes(&powerMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    changeMenu(powerMenu.parentMenu);
  });
  this->addNodes(&powerMenu, text_table1[63], TFT_PURPLE, NULL, HEADLESS, [this]() {
    headlessConfirmMenu.parentMenu = &powerMenu;
    changeMenu(&headlessConfirmMenu);
  });
  this->addNodes(&powerMenu, text_table1[30], TFT_LIGHTGREY, NULL, REBOOT, [this]() {
    rebootConfirmMenu.parentMenu = &powerMenu;
    changeMenu(&rebootConfirmMenu);
  });
  rebootConfirmMenu.parentMenu = &powerMenu;
  this->addNodes(&rebootConfirmMenu, "Cancel", TFT_LIGHTGREY, NULL, 0, [this]() {
    changeMenu(rebootConfirmMenu.parentMenu);
  });
  this->addNodes(&rebootConfirmMenu, "Restart now", TFT_RED, NULL, REBOOT, []() {
    ESP.restart();
  });
#else
  this->addNodes(&mainMenu, text_table1[7], TFT_GREEN, NULL, WIFI, [this]() {
    this->changeMenu(&wifiMenu);
  });
  this->addNodes(&mainMenu, text_table1[19], TFT_CYAN, NULL, BLUETOOTH, [this]() {
    this->changeMenu(&bluetoothMenu);
  });
  this->addNodes(&mainMenu, text_table1[9], TFT_BLUE, NULL, DEVICE, [this]() {
    this->changeMenu(&deviceMenu);
  });
  this->addNodes(&mainMenu, "Settings", TFT_YELLOW, NULL, KEYBOARD_ICO, [this]() {
    this->changeMenu(&settingsMenu);
  });
    this->addNodes(&mainMenu, text_table1[63], TFT_PURPLE, NULL, HEADLESS, [this]() {
      changeMenu(&headlessConfirmMenu);
    });
#ifdef T_DECK
  headlessConfirmMenu.parentMenu = &powerMenu;
#else
  headlessConfirmMenu.parentMenu = &mainMenu;
#endif
  this->addNodes(&headlessConfirmMenu, "Cancel", TFT_LIGHTGREY, NULL, 0, [this]() {
    changeMenu(headlessConfirmMenu.parentMenu);
  });
  this->addNodes(&headlessConfirmMenu, "Enable headless mode", TFT_ORANGE, NULL, HEADLESS, []() {
      #ifdef HAS_SCREEN
        #ifdef MARAUDER_MINI
          digitalWrite(TFT_BL, HIGH);
        #endif
    
        #ifndef MARAUDER_MINI
          digitalWrite(TFT_BL, LOW);
        #endif
      #endif
      display_obj.headless_mode = true;
      display_obj.exit_draw = true;
  });
  this->addNodes(&mainMenu, text_table1[30], TFT_LIGHTGREY, NULL, REBOOT, []() {
    ESP.restart();
  });
#endif

  // Build WiFi Menu
  wifiMenu.parentMenu = &mainMenu; // Main Menu is second menu parent
  this->addNodes(&wifiMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(wifiMenu.parentMenu);
  });
  this->addNodes(&wifiMenu, text_table1[31], TFT_YELLOW, NULL, SNIFFERS, [this]() {
    this->changeMenu(&wifiSnifferMenu);
  });
  this->addNodes(&wifiMenu, "Wardriving", TFT_GREEN, NULL, BEACON_SNIFF, [this]() {
    this->changeMenu(&wardrivingMenu);
  });
  this->addNodes(&wifiMenu, text_table1[32], TFT_RED, NULL, ATTACKS, [this]() {
    this->changeMenu(&wifiAttackMenu);
  });
  this->addNodes(&wifiMenu, text_table1[33], TFT_PURPLE, NULL, GENERAL_APPS, [this]() {
    this->changeMenu(&wifiGeneralMenu);
  });

#ifdef T_DECK
  diagnosticReportMenu.list = new LinkedList<MenuNode>();
  this->addNodes(&wifiMenu, "Channel summary", TFT_CYAN, nullptr, WIFI,
                 [this]() { showChannelSummary(); });
  this->addNodes(&wifiMenu, "Wi-Fi link details", TFT_CYAN, nullptr, WIFI,
                 [this]() { showWiFiLinkDetails(); });
#endif

  // Build WiFi sniffer Menu
  wifiSnifferMenu.parentMenu = &wifiMenu; // Main Menu is second menu parent
  this->addNodes(&wifiSnifferMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(wifiSnifferMenu.parentMenu);
  });
  this->addNodes(&wifiSnifferMenu, text_table1[42], TFT_CYAN, NULL, PROBE_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_SCAN_PROBE, TFT_CYAN);
  });
  this->addNodes(&wifiSnifferMenu, text_table1[43], TFT_MAGENTA, NULL, BEACON_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_SCAN_AP, TFT_MAGENTA);
  });
  this->addNodes(&wifiSnifferMenu, text_table1[44], TFT_RED, NULL, DEAUTH_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_SCAN_DEAUTH, TFT_RED);
  });
  #ifdef HAS_ST7789
    this->addNodes(&wifiSnifferMenu, text_table1[46], TFT_VIOLET, NULL, EAPOL, [this]() {
      wifi_scan_obj.StartScan(WIFI_SCAN_EAPOL, TFT_VIOLET);
    });
    this->addNodes(&wifiSnifferMenu, text_table1[45], TFT_BLUE, NULL, PACKET_MONITOR, [this]() {
      wifi_scan_obj.StartScan(WIFI_PACKET_MONITOR, TFT_BLUE);
    });
  #else
    this->addNodes(&wifiSnifferMenu, text_table1[46], TFT_VIOLET, NULL, EAPOL, [this]() {
      display_obj.clearScreen();
      this->drawStatusBar();
      wifi_scan_obj.StartScan(WIFI_SCAN_EAPOL, TFT_VIOLET);
    });
    this->addNodes(&wifiSnifferMenu, text_table1[45], TFT_BLUE, NULL, PACKET_MONITOR, [this]() {
      display_obj.clearScreen();
      this->drawStatusBar();
      wifi_scan_obj.StartScan(WIFI_PACKET_MONITOR, TFT_BLUE);
    });
  #endif
  //#ifndef HAS_ST7789
  this->addNodes(&wifiSnifferMenu, text_table1[47], TFT_RED, NULL, PWNAGOTCHI, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_SCAN_PWN, TFT_RED);
  });
  //#endif
  this->addNodes(&wifiSnifferMenu, text_table1[49], TFT_MAGENTA, NULL, BEACON_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_SCAN_TARGET_AP, TFT_MAGENTA);
  });
  this->addNodes(&wifiSnifferMenu, text_table1[58], TFT_WHITE, NULL, PACKET_MONITOR, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_SCAN_RAW_CAPTURE, TFT_WHITE);
  });
  this->addNodes(&wifiSnifferMenu, text_table1[59], TFT_ORANGE, NULL, PACKET_MONITOR, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_SCAN_STATION, TFT_WHITE);
  });
  #ifdef HAS_ST7789
    this->addNodes(&wifiSnifferMenu, "Signal Monitor", TFT_CYAN, NULL, PACKET_MONITOR, [this]() {
      display_obj.clearScreen();
      this->drawStatusBar();
      wifi_scan_obj.StartScan(WIFI_SCAN_SIG_STREN, TFT_CYAN);
    });
  #endif

  // Build Wardriving menu
  wardrivingMenu.parentMenu = &wifiMenu; // Main Menu is second menu parent
  this->addNodes(&wardrivingMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(wardrivingMenu.parentMenu);
  });
  #ifdef HAS_GPS
    if (gps_obj.getGpsModuleStatus()) {
      this->addNodes(&wardrivingMenu, "Wardrive", TFT_GREEN, NULL, BEACON_SNIFF, [this]() {
        display_obj.clearScreen();
        this->drawStatusBar();
        wifi_scan_obj.StartScan(WIFI_SCAN_WAR_DRIVE, TFT_GREEN);
      });
    }
  #endif
  #ifdef HAS_GPS
    if (gps_obj.getGpsModuleStatus()) {
      this->addNodes(&wardrivingMenu, "Station Wardrive", TFT_ORANGE, NULL, PROBE_SNIFF, [this]() {
        display_obj.clearScreen();
        this->drawStatusBar();
        wifi_scan_obj.StartScan(WIFI_SCAN_STATION_WAR_DRIVE, TFT_ORANGE);
      });
    }
  #endif

  // Build WiFi attack menu
  wifiAttackMenu.parentMenu = &wifiMenu; // Main Menu is second menu parent
  this->addNodes(&wifiAttackMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(wifiAttackMenu.parentMenu);
  });
  this->addNodes(&wifiAttackMenu, text_table1[50], TFT_RED, NULL, BEACON_LIST, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_ATTACK_BEACON_LIST, TFT_RED);
  });
  this->addNodes(&wifiAttackMenu, text_table1[51], TFT_ORANGE, NULL, BEACON_SPAM, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_ATTACK_BEACON_SPAM, TFT_ORANGE);
  });
  this->addNodes(&wifiAttackMenu, text_table1[52], TFT_YELLOW, NULL, RICK_ROLL, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_ATTACK_RICK_ROLL, TFT_YELLOW);
  });
  this->addNodes(&wifiAttackMenu, text_table1[53], TFT_RED, NULL, PROBE_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_ATTACK_AUTH, TFT_RED);
  });
  this->addNodes(&wifiAttackMenu, "Evil Portal", TFT_ORANGE, NULL, BEACON_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_SCAN_EVIL_PORTAL, TFT_ORANGE);
  });
  this->addNodes(&wifiAttackMenu, text_table1[54], TFT_RED, NULL, DEAUTH_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_ATTACK_DEAUTH, TFT_RED);
  });
  this->addNodes(&wifiAttackMenu, text_table1[57], TFT_MAGENTA, NULL, BEACON_LIST, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_ATTACK_AP_SPAM, TFT_MAGENTA);
  });
  this->addNodes(&wifiAttackMenu, text_table1[62], TFT_RED, NULL, DEAUTH_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(WIFI_ATTACK_DEAUTH_TARGETED, TFT_ORANGE);
  });

  // Build WiFi General menu
  wifiGeneralMenu.parentMenu = &wifiMenu;
  this->addNodes(&wifiGeneralMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(wifiGeneralMenu.parentMenu);
  });
  this->addNodes(&wifiGeneralMenu, text_table1[27], TFT_SKYBLUE, NULL, GENERATE, [this]() {
    this->changeMenu(&generateSSIDsMenu);
    wifi_scan_obj.RunGenerateSSIDs();
  });
#ifndef T_DECK
  this->addNodes(&wifiGeneralMenu, "Save/Load Files", TFT_CYAN, NULL, SD_UPDATE, [this]() {
    this->changeMenu(&saveFileMenu);
  });
#endif
  #ifdef HAS_ST7789
    this->addNodes(&wifiGeneralMenu, text_table1[1], TFT_NAVY, NULL, KEYBOARD_ICO, [this](){
      display_obj.clearScreen(); 
      wifi_scan_obj.StartScan(LV_ADD_SSID, TFT_YELLOW); 
      addSSIDGFX();
    });
  #endif
  #if (!defined(HAS_ST7789) && defined(HAS_BUTTONS))
    this->addNodes(&wifiGeneralMenu, text_table1[1], TFT_NAVY, NULL, KEYBOARD_ICO, [this](){
      this->changeMenu(&miniKbMenu);
      this->miniKeyboard(&miniKbMenu);
    });
  #endif
  this->addNodes(&wifiGeneralMenu, text_table1[28], TFT_SILVER, NULL, CLEAR_ICO, [this]() {
    this->changeMenu(&clearSSIDsMenu);
    wifi_scan_obj.RunClearSSIDs();
  });
  this->addNodes(&wifiGeneralMenu, text_table1[29], TFT_DARKGREY, NULL, CLEAR_ICO, [this]() {
    this->changeMenu(&clearAPsMenu);
    wifi_scan_obj.RunClearAPs();
  });
  this->addNodes(&wifiGeneralMenu, text_table1[60], TFT_BLUE, NULL, CLEAR_ICO, [this]() {
    this->changeMenu(&clearAPsMenu);
    wifi_scan_obj.RunClearStations();
  });
  #ifdef HAS_ST7789
    // Select APs on OG
    this->addNodes(&wifiGeneralMenu, text_table1[56], TFT_NAVY, NULL, KEYBOARD_ICO, [this](){
      display_obj.clearScreen(); 
      wifi_scan_obj.currentScanMode = LV_ADD_SSID; 
      wifi_scan_obj.StartScan(LV_ADD_SSID, TFT_RED);  
      addAPGFX();
    });
    // Select Stations on OG
    this->addNodes(&wifiGeneralMenu, text_table1[61], TFT_LIGHTGREY, NULL, KEYBOARD_ICO, [this](){
      display_obj.clearScreen(); 
      wifi_scan_obj.currentScanMode = LV_ADD_SSID; 
      wifi_scan_obj.StartScan(LV_ADD_SSID, TFT_RED);  
      addStationGFX();
    });
    // Select Evil Portal Files on OG
    this->addNodes(&wifiGeneralMenu, "Select EP HTML File", TFT_CYAN, NULL, KEYBOARD_ICO, [this](){
      display_obj.clearScreen(); 
      wifi_scan_obj.currentScanMode = LV_ADD_SSID; 
      wifi_scan_obj.StartScan(LV_ADD_SSID, TFT_RED);  
      selectEPHTMLGFX();
    });
  #else // Mini EP HTML select
    this->addNodes(&wifiGeneralMenu, "Select EP HTML File", TFT_CYAN, NULL, KEYBOARD_ICO, [this](){
      this->changeMenu(&htmlMenu);
      #if (defined(HAS_BUTTONS) && defined(HAS_SD)) 
        #if !(defined(MARAUDER_V6) || defined(MARAUDER_V6_1))
          while(true) {
              #ifdef T_DECK
                d_btn_pressed = trackball_obj.menuPress(TRACKBALL_DOWN);
              #else
                d_btn_pressed = d_btn.justPressed();
              #endif
                if (d_btn_pressed) {
              if (evil_portal_obj.selected_html_index > 0)
                evil_portal_obj.selected_html_index--;
              else
                evil_portal_obj.selected_html_index = evil_portal_obj.html_files->size() - 1;

              this->htmlMenu.list->set(0, MenuNode{evil_portal_obj.html_files->get(evil_portal_obj.selected_html_index), false, TFT_CYAN, 0, NULL, true, NULL});
              this->buildButtons(&htmlMenu);
              this->displayCurrentMenu();
            }
            #ifndef MARAUDER_M5STICKC
              #ifdef T_DECK
                u_btn_pressed = trackball_obj.menuPress(TRACKBALL_UP);
              #else
                u_btn_pressed = u_btn.justPressed();
              #endif
                if (u_btn_pressed) {
                  if (evil_portal_obj.selected_html_index < evil_portal_obj.html_files->size() - 1)
                    evil_portal_obj.selected_html_index++;
                  else
                    evil_portal_obj.selected_html_index = 0;
  
                  this->htmlMenu.list->set(0, MenuNode{evil_portal_obj.html_files->get(evil_portal_obj.selected_html_index), false, TFT_CYAN, 0, NULL, true, NULL});
                  this->buildButtons(&htmlMenu, 0, evil_portal_obj.html_files->get(evil_portal_obj.selected_html_index));
                  this->displayCurrentMenu();
                }
            #endif
            if (c_btn.justPressed()) {
              if (evil_portal_obj.html_files->get(evil_portal_obj.selected_html_index) != "Back") {
                evil_portal_obj.target_html_name = evil_portal_obj.html_files->get(evil_portal_obj.selected_html_index);
                Serial.println("Set Evil Portal HTML as " + evil_portal_obj.target_html_name);
                evil_portal_obj.using_serial_html = false;
              }
              this->changeMenu(htmlMenu.parentMenu);
              break;
            }
          }
        #endif
      #endif
    });

    #if (!defined(HAS_ST7789) && defined(HAS_BUTTONS))
      miniKbMenu.parentMenu = &wifiGeneralMenu;
      this->addNodes(&miniKbMenu, "a", TFT_CYAN, NULL, 0, [this]() {
        this->changeMenu(miniKbMenu.parentMenu);
      });
    #endif

    htmlMenu.parentMenu = &wifiGeneralMenu;
    this->addNodes(&htmlMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
      this->changeMenu(htmlMenu.parentMenu);
    });

    // Select APs on Mini
    this->addNodes(&wifiGeneralMenu, text_table1[56], TFT_NAVY, NULL, KEYBOARD_ICO, [this](){
      wifiAPMenu.list->clear();
        this->addNodes(&wifiAPMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
        this->changeMenu(wifiAPMenu.parentMenu);
      });
      int menu_limit;
      if (access_points->size() <= BUTTON_ARRAY_LEN)
        menu_limit = access_points->size();
      else
        menu_limit = BUTTON_ARRAY_LEN;
      for (int i = 0; i < menu_limit - 1; i++) {
        this->addNodes(&wifiAPMenu, access_points->get(i).essid, TFT_CYAN, NULL, KEYBOARD_ICO, [this, i](){
        AccessPoint new_ap = access_points->get(i);
        new_ap.selected = !access_points->get(i).selected;

        // Change selection status of menu node
        MenuNode new_node = current_menu->list->get(i + 1);
        new_node.selected = !current_menu->list->get(i + 1).selected;
        current_menu->list->set(i + 1, new_node);

        // Change selection status of button key
        //if (new_ap.selected) {
        //  this->buttonSelected(i + 1);
        //} else {
        //  this->buttonNotSelected(i + 1);
        //}
        access_points->set(i, new_ap);
        }, access_points->get(i).selected);
      }
      this->changeMenu(&wifiAPMenu);
    });

    wifiAPMenu.parentMenu = &wifiGeneralMenu;
    this->addNodes(&wifiAPMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
      this->changeMenu(wifiAPMenu.parentMenu);
    });


    // Select Stations on Mini v1
    /*
    this->addNodes(&wifiGeneralMenu, "Select Stations", TFT_CYAN, NULL, KEYBOARD_ICO, [this](){
      wifiStationMenu.list->clear();
        this->addNodes(&wifiStationMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
        this->changeMenu(wifiStationMenu.parentMenu);
      });
      int menu_limit;

      // Find out how many buttons we will need
      if (stations->size() <= BUTTON_ARRAY_LEN)
        menu_limit = stations->size();
      else
        menu_limit = BUTTON_ARRAY_LEN;

      // Load buttons with stations
      for (int i = 0; i < stations->size(); i++) {

        // Check if there is even space left
        if (current_menu->list->size() >= menu_limit)
          break;
          
        int cur_ap_sta = i;

        this->addNodes(&wifiStationMenu, wifi_scan_obj.macToString(stations->get(cur_ap_sta)), TFT_CYAN, NULL, KEYBOARD_ICO, [this, i, cur_ap_sta](){
        Station new_sta = stations->get(cur_ap_sta);
        new_sta.selected = !stations->get(cur_ap_sta).selected;

        // Change selection status of menu node
        MenuNode new_node = current_menu->list->get(i + 1);
        new_node.selected = !current_menu->list->get(i + 1).selected;
        current_menu->list->set(i + 1, new_node);

        // Change selection status of button key
        //if (new_sta.selected) {
        //  this->buttonSelected(i + 1);
        //} else {
        //  this->buttonNotSelected(i + 1);
        //}

        stations->set(cur_ap_sta, new_sta);
        }, stations->get(cur_ap_sta).selected);
      }
      this->changeMenu(&wifiStationMenu);
    });
    */

    // Select Stations on Mini v2
    this->addNodes(&wifiGeneralMenu, "Select Stations", TFT_CYAN, NULL, KEYBOARD_ICO, [this](){
      wifiAPMenu.list->clear();
        this->addNodes(&wifiAPMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
        this->changeMenu(wifiAPMenu.parentMenu);
      });

      int menu_limit;

      if (access_points->size() <= BUTTON_ARRAY_LEN)
        menu_limit = access_points->size();
      else
        menu_limit = BUTTON_ARRAY_LEN;

      for (int i = 0; i < menu_limit - 1; i++) {
        wifiStationMenu.list->clear();
        this->addNodes(&wifiAPMenu, access_points->get(i).essid, TFT_CYAN, NULL, KEYBOARD_ICO, [this, i](){

          wifiStationMenu.list->clear();

          // Add back button to the APs
          this->addNodes(&wifiStationMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
            this->changeMenu(wifiStationMenu.parentMenu);
          });

          // Add the AP's stations to the specific AP menu
          for (int x = 0; x < access_points->get(i).stations->size(); x++) {
            int cur_ap_sta = access_points->get(i).stations->get(x);

            this->addNodes(&wifiStationMenu, macToString(stations->get(cur_ap_sta)), TFT_CYAN, NULL, KEYBOARD_ICO, [this, i, cur_ap_sta, x](){
            Station new_sta = stations->get(cur_ap_sta);
            new_sta.selected = !stations->get(cur_ap_sta).selected;

            // Change selection status of menu node
            MenuNode new_node = current_menu->list->get(x + 1);
            new_node.selected = !current_menu->list->get(x + 1).selected;
            current_menu->list->set(x + 1, new_node);

            // Change selection status of button key
            //if (new_sta.selected) {
            //  this->buttonSelected(i + 1);
            //} else {
            //  this->buttonNotSelected(i + 1);
            //}

            stations->set(cur_ap_sta, new_sta);
            }, stations->get(cur_ap_sta).selected);
          }

          // Final change menu to the menu of Stations
          this->changeMenu(&wifiStationMenu);
          
        }, false);
      }
      this->changeMenu(&wifiAPMenu);
    });

    wifiStationMenu.parentMenu = &wifiAPMenu;
    this->addNodes(&wifiStationMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
      this->changeMenu(wifiStationMenu.parentMenu);
    });
  #endif

  // Build generate ssids menu
  generateSSIDsMenu.parentMenu = &wifiGeneralMenu;
  this->addNodes(&generateSSIDsMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(generateSSIDsMenu.parentMenu);
  });

  // Build clear ssids menu
  clearSSIDsMenu.parentMenu = &wifiGeneralMenu;
  this->addNodes(&clearSSIDsMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(clearSSIDsMenu.parentMenu);
  });
  clearAPsMenu.parentMenu = &wifiGeneralMenu;
  this->addNodes(&clearAPsMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(clearAPsMenu.parentMenu);
  });

  saveSSIDsMenu.parentMenu = &saveFileMenu;
  this->addNodes(&saveSSIDsMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(saveSSIDsMenu.parentMenu);
  });

  loadSSIDsMenu.parentMenu = &saveFileMenu;
  this->addNodes(&loadSSIDsMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(loadSSIDsMenu.parentMenu);
  });

  saveAPsMenu.parentMenu = &saveFileMenu;
  this->addNodes(&saveAPsMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(saveAPsMenu.parentMenu);
  });

  loadAPsMenu.parentMenu = &saveFileMenu;
  this->addNodes(&loadAPsMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(loadAPsMenu.parentMenu);
  });

  // Save Files Menu
#ifdef T_DECK
  filesMenu.parentMenu = &mainMenu;
  this->addNodes(&filesMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    changeMenu(filesMenu.parentMenu);
  });
  this->addNodes(&filesMenu, "Browse SD card", TFT_CYAN, NULL, SD_UPDATE, [this]() {
    sdBrowserPath = "/";
    refreshSDBrowser();
    changeMenu(&sdBrowserMenu);
  });
  this->addNodes(&filesMenu, "Save/Load captures", TFT_BLUE, NULL, SD_UPDATE, [this]() {
    changeMenu(&saveFileMenu);
  });
  saveFileMenu.parentMenu = &filesMenu;
#else
  saveFileMenu.parentMenu = &wifiGeneralMenu;
#endif
  this->addNodes(&saveFileMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(saveFileMenu.parentMenu);
  });
  this->addNodes(&saveFileMenu, "Save SSIDs", TFT_CYAN, NULL, SD_UPDATE, [this]() {
    this->changeMenu(&saveSSIDsMenu);
    wifi_scan_obj.RunSaveSSIDList(true);
  });
  this->addNodes(&saveFileMenu, "Load SSIDs", TFT_SKYBLUE, NULL, SD_UPDATE, [this]() {
    this->changeMenu(&loadSSIDsMenu);
    wifi_scan_obj.RunLoadSSIDList();
  });
  this->addNodes(&saveFileMenu, "Save APs", TFT_NAVY, NULL, SD_UPDATE, [this]() {
    this->changeMenu(&saveAPsMenu);
    wifi_scan_obj.RunSaveAPList();
  });
  this->addNodes(&saveFileMenu, "Load APs", TFT_BLUE, NULL, SD_UPDATE, [this]() {
    this->changeMenu(&loadAPsMenu);
    wifi_scan_obj.RunLoadAPList();
  });

  // Build Bluetooth Menu
  bluetoothMenu.parentMenu = &mainMenu; // Second Menu is third menu parent
  this->addNodes(&bluetoothMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(bluetoothMenu.parentMenu);
  });
#if defined(T_DECK) && defined(HAS_BT)
  this->addNodes(&bluetoothMenu, "BLE survey", TFT_CYAN, nullptr, BLUETOOTH,
                 [this]() { showPassiveBleSurvey(); });
#endif

  this->addNodes(&bluetoothMenu, text_table1[31], TFT_YELLOW, NULL, SNIFFERS, [this]() {
    this->changeMenu(&bluetoothSnifferMenu);
  });
  this->addNodes(&bluetoothMenu, "Bluetooth Attacks", TFT_RED, NULL, ATTACKS, [this]() {
    this->changeMenu(&bluetoothAttackMenu);
  });

  // Build bluetooth sniffer Menu
  bluetoothSnifferMenu.parentMenu = &bluetoothMenu; // Second Menu is third menu parent
  this->addNodes(&bluetoothSnifferMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(bluetoothSnifferMenu.parentMenu);
  });
  this->addNodes(&bluetoothSnifferMenu, text_table1[34], TFT_GREEN, NULL, BLUETOOTH_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_SCAN_ALL, TFT_GREEN);
  });
  this->addNodes(&bluetoothSnifferMenu, "Flipper Sniff", TFT_ORANGE, NULL, FLIPPER, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_SCAN_FLIPPER, TFT_ORANGE);
  });
  this->addNodes(&bluetoothSnifferMenu, "Airtag Sniff", TFT_WHITE, NULL, BLUETOOTH_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_SCAN_AIRTAG, TFT_WHITE);
  });
  #ifdef HAS_GPS
    if (gps_obj.getGpsModuleStatus()) {
      this->addNodes(&bluetoothSnifferMenu, "BT Wardrive", TFT_CYAN, NULL, BLUETOOTH_SNIFF, [this]() {
        display_obj.clearScreen();
        this->drawStatusBar();
        wifi_scan_obj.StartScan(BT_SCAN_WAR_DRIVE, TFT_GREEN);
      });
      this->addNodes(&bluetoothSnifferMenu, "BT Wardrive Continuous", TFT_RED, NULL, REBOOT, [this]() {
        display_obj.clearScreen();
        this->drawStatusBar();
        wifi_scan_obj.StartScan(BT_SCAN_WAR_DRIVE_CONT, TFT_GREEN);
      });
    }
  #endif
  this->addNodes(&bluetoothSnifferMenu, text_table1[35], TFT_MAGENTA, NULL, CC_SKIMMERS, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_SCAN_SKIMMERS, TFT_MAGENTA);
  });

  // Bluetooth Attack menu
  bluetoothAttackMenu.parentMenu = &bluetoothMenu; // Second Menu is third menu parent
  this->addNodes(&bluetoothAttackMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(bluetoothAttackMenu.parentMenu);
  });
  this->addNodes(&bluetoothAttackMenu, "Sour Apple", TFT_GREEN, NULL, DEAUTH_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_ATTACK_SOUR_APPLE, TFT_GREEN);
  });
  this->addNodes(&bluetoothAttackMenu, "Swiftpair Spam", TFT_CYAN, NULL, KEYBOARD_ICO, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_ATTACK_SWIFTPAIR_SPAM, TFT_CYAN);
  });
  this->addNodes(&bluetoothAttackMenu, "Samsung BLE Spam", TFT_RED, NULL, GENERAL_APPS, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_ATTACK_SAMSUNG_SPAM, TFT_RED);
  });
  this->addNodes(&bluetoothAttackMenu, "Google BLE Spam", TFT_PURPLE, NULL, LANGUAGE, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_ATTACK_GOOGLE_SPAM, TFT_PURPLE);
  });
  this->addNodes(&bluetoothAttackMenu, "Flipper BLE Spam", TFT_ORANGE, NULL, FLIPPER, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_ATTACK_FLIPPER_SPAM, TFT_ORANGE);
  });
  this->addNodes(&bluetoothAttackMenu, "BLE Spam All", TFT_MAGENTA, NULL, DEAUTH_SNIFF, [this]() {
    display_obj.clearScreen();
    this->drawStatusBar();
    wifi_scan_obj.StartScan(BT_ATTACK_SPAM_ALL, TFT_MAGENTA);
  });

  #ifdef HAS_ST7789
    this->addNodes(&bluetoothAttackMenu, "Spoof Airtag", TFT_WHITE, NULL, ATTACKS, [this](){
      display_obj.clearScreen();
      wifi_scan_obj.currentScanMode = LV_ADD_SSID;
      wifi_scan_obj.StartScan(LV_ADD_SSID, TFT_WHITE);
      addAPGFX("Airtag");
    });
  #endif

  #ifndef HAS_ST7789
    #ifdef HAS_BT
    // Select Airtag on Mini
      this->addNodes(&bluetoothAttackMenu, "Spoof Airtag", TFT_WHITE, NULL, ATTACKS, [this](){
          // Clear nodes and add back button
          airtagMenu.list->clear();
          this->addNodes(&airtagMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
          this->changeMenu(airtagMenu.parentMenu);
        });

        // Add buttons for all airtags
        // Find out how big our menu is going to be
        int menu_limit;
        if (airtags->size() <= BUTTON_ARRAY_LEN)
          menu_limit = airtags->size();
        else
          menu_limit = BUTTON_ARRAY_LEN;

        // Create the menu nodes for all of the list items
        for (int i = 0; i < menu_limit; i++) {
          this->addNodes(&airtagMenu, airtags->get(i).mac, TFT_WHITE, NULL, BLUETOOTH, [this, i](){
            AirTag new_at = airtags->get(i);
            new_at.selected = true;

            airtags->set(i, new_at);

            // Set all other airtags to "Not Selected"
            for (int x = 0; x < airtags->size(); x++) {
              if (x != i) {
                AirTag new_atx = airtags->get(x);
                new_atx.selected = false;
                airtags->set(x, new_atx);
              }
            }

            // Start the spoof
            display_obj.clearScreen();
            this->drawStatusBar();
            wifi_scan_obj.StartScan(BT_SPOOF_AIRTAG, TFT_WHITE);

          });
        }
        this->changeMenu(&airtagMenu);
      });

      airtagMenu.parentMenu = &bluetoothAttackMenu;
      this->addNodes(&airtagMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
        this->changeMenu(airtagMenu.parentMenu);
      });
    #endif

  #endif

  // Device menu
  deviceMenu.parentMenu = &mainMenu;
  this->addNodes(&deviceMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(deviceMenu.parentMenu);
  });
  this->addNodes(&deviceMenu, text_table1[15], TFT_ORANGE, NULL, UPDATE, [this]() {
    wifi_scan_obj.currentScanMode = OTA_UPDATE;
    this->changeMenu(&whichUpdateMenu);
  });

  this->addNodes(&deviceMenu, text_table1[16], TFT_GREEN, NULL, LANGUAGE, [this]() {

    wifi_scan_obj.currentScanMode = SHOW_INFO;
    this->changeMenu(&languageMenu);   
  });
  this->addNodes(&deviceMenu, text_table1[17], TFT_WHITE, NULL, DEVICE_INFO, [this]() {
    wifi_scan_obj.currentScanMode = SHOW_INFO;
    this->changeMenu(&infoMenu);
    wifi_scan_obj.RunInfo();
  });
  this->addNodes(&deviceMenu, text08, TFT_BLUE, NULL, KEYBOARD_ICO, [this]() {
    this->changeMenu(&settingsMenu);
  });
#ifdef T_DECK
  this->addNodes(&deviceMenu, "Power options", TFT_ORANGE, NULL, DEVICE, [this]() {
    changeMenu(&powerMenu);
  });
#endif

  #ifdef HAS_SD
    if (sd_obj.supported) {
      this->addNodes(&deviceMenu, "Delete SD Files", TFT_CYAN, NULL, SD_UPDATE, [this]() {
        #ifndef HAS_ST7789
          #ifdef HAS_BUTTONS
            this->changeMenu(&sdDeleteMenu);
            #if !(defined(MARAUDER_V6) || defined(MARAUDER_V6_1) || defined(LILYGO_T_DECK))

              bool deleting = true;

              display_obj.tft.setTextWrap(false);
              display_obj.tft.setCursor(0, SCREEN_HEIGHT / 3);
              display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
              display_obj.tft.println("Loading...");

              while (deleting) {
                // Build list of files
                sd_obj.sd_files->clear();
                delete sd_obj.sd_files;

                sd_obj.sd_files = new LinkedList<String>();

                sd_obj.sd_files->add("Back");

                sd_obj.listDirToLinkedList(sd_obj.sd_files);

                int sd_file_index = 0;

                this->sdDeleteMenu.list->set(0, MenuNode{sd_obj.sd_files->get(sd_file_index), false, TFT_CYAN, 0, NULL, true, NULL});
                this->buildButtons(&sdDeleteMenu);
                this->displayCurrentMenu();

                // Start button loop
                while(true) {
                  #ifndef MARAUDER_M5STICKC
                    if (u_btn.justPressed()) {
                      if (sd_file_index > 0)
                        sd_file_index--;
                      else
                        sd_file_index = sd_obj.sd_files->size() - 1;

                      this->sdDeleteMenu.list->set(0, MenuNode{sd_obj.sd_files->get(sd_file_index), false, TFT_CYAN, 0, NULL, true, NULL});
                      this->buildButtons(&sdDeleteMenu);
                      this->displayCurrentMenu();
                    }
                  #endif
                  if (d_btn.justPressed()) {
                    if (sd_file_index < sd_obj.sd_files->size() - 1)
                      sd_file_index++;
                    else
                      sd_file_index = 0;

                    this->sdDeleteMenu.list->set(0, MenuNode{sd_obj.sd_files->get(sd_file_index), false, TFT_CYAN, 0, NULL, true, NULL});
                    this->buildButtons(&sdDeleteMenu, 0, sd_obj.sd_files->get(sd_file_index));
                    this->displayCurrentMenu();
                  }
                  if (c_btn.justPressed()) {
                    if (sd_obj.sd_files->get(sd_file_index) != "Back") {
                      if (sd_obj.removeFile("/" + sd_obj.sd_files->get(sd_file_index)))
                        Serial.println("Successfully Removed File: /" + sd_obj.sd_files->get(sd_file_index));
                        display_obj.tft.setTextWrap(false);
                        display_obj.tft.setCursor(0, SCREEN_HEIGHT / 3);
                        display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
                        display_obj.tft.println("Deleting /" + sd_obj.sd_files->get(sd_file_index) + "...");
                    }
                    else {
                      this->changeMenu(sdDeleteMenu.parentMenu);
                      deleting = false;
                    }
                    break;
                  }
                }
              }
            #endif
          #endif
        #endif
      });
    }
  #endif

  #ifdef HAS_SD
    #ifndef HAS_ST7789
      #ifdef HAS_BUTTONS
        sdDeleteMenu.parentMenu = &deviceMenu;
        this->addNodes(&sdDeleteMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
          this->changeMenu(sdDeleteMenu.parentMenu);
        });
      #endif
    #endif
  #endif

  // GPS Menu
  #ifdef HAS_GPS
    #if defined(T_DECK) && defined(LILYGO_T_DECK_PLUS)
    // Keep GPS tools visible even when startup probing failed (for example,
    // indoors before the receiver begins streaming NMEA).
    {
    #else
    if (gps_obj.getGpsModuleStatus()) {
    #endif
#ifndef T_DECK
      this->addNodes(&deviceMenu, "GPS Data", TFT_RED, NULL, GPS_MENU, [this]() {
        wifi_scan_obj.currentScanMode = WIFI_SCAN_GPS_DATA;
        this->changeMenu(&gpsInfoMenu);
        wifi_scan_obj.StartScan(WIFI_SCAN_GPS_DATA, TFT_CYAN);
      });

      this->addNodes(&deviceMenu, "NMEA Stream", TFT_ORANGE, NULL, GPS_MENU, [this]() {
        wifi_scan_obj.currentScanMode = WIFI_SCAN_GPS_NMEA;
        this->changeMenu(&gpsInfoMenu);
        wifi_scan_obj.StartScan(WIFI_SCAN_GPS_NMEA, TFT_ORANGE);
      });
#endif

      // GPS Info Menu
      gpsInfoMenu.parentMenu =
#ifdef T_DECK
        &mainMenu;
#else
        &deviceMenu;
#endif
      this->addNodes(&gpsInfoMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
        wifi_scan_obj.currentScanMode = WIFI_SCAN_OFF;
        wifi_scan_obj.StartScan(WIFI_SCAN_OFF);
        this->changeMenu(gpsInfoMenu.parentMenu);
      }); 
      this->addNodes(&gpsInfoMenu, "GPS receiver status", TFT_CYAN, NULL, GPS_MENU, [this]() {
        openDiagnosticReport("GPS receiver status", &gpsInfoMenu);
        addDiagnosticLine(gps_obj.hasRecentNmeaData() ? "Valid NMEA data received" : "No recent NMEA data; retrying UART");
        addDiagnosticLine("UART baud: " + String(gps_obj.getGpsBaud()));
        addDiagnosticLine(gps_obj.getFixStatus() ? "Position fix available" : "Waiting for position fix");
        addDiagnosticLine("UART1 RX 44  TX 43");
        changeMenu(&diagnosticReportMenu);
      });
#ifdef T_DECK
      this->addNodes(&gpsInfoMenu, "GPS Data", TFT_RED, NULL, GPS_MENU, [this]() {
        wifi_scan_obj.currentScanMode = WIFI_SCAN_GPS_DATA;
        changeMenu(&gpsInfoMenu);
        wifi_scan_obj.StartScan(WIFI_SCAN_GPS_DATA, TFT_CYAN);
      });
      this->addNodes(&gpsInfoMenu, "NMEA Stream", TFT_ORANGE, NULL, GPS_MENU, [this]() {
        wifi_scan_obj.currentScanMode = WIFI_SCAN_GPS_NMEA;
        changeMenu(&gpsInfoMenu);
        wifi_scan_obj.StartScan(WIFI_SCAN_GPS_NMEA, TFT_ORANGE);
      });
#endif
    }
  #endif

  // Settings menu
  // Device menu
  settingsMenu.parentMenu = &mainMenu;
  this->addNodes(&settingsMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    changeMenu(settingsMenu.parentMenu);
  });
  this->addNodes(&settingsMenu, "Wi-Fi credentials", TFT_CYAN, NULL, JOIN_WIFI, [this]() {
    #ifdef T_DECK
      wifi_scan_obj.currentScanMode = LV_JOIN_WIFI;
      this->addWiFiCredentialsGFX();
    #endif
  });
  this->addNodes(&settingsMenu, "Connect saved Wi-Fi", TFT_GREEN, NULL, JOIN_WIFI, []() {
    const String savedSsid = settings_obj.loadSetting<String>("WiFiSSID");
    const String savedPassword = settings_obj.loadSetting<String>("WiFiPassword");
    if (savedSsid.length() == 0) {
      Serial.println(F("No saved Wi-Fi network"));
      return;
    }
    WiFi.mode(WIFI_STA);
    WiFi.begin(savedSsid.c_str(), savedPassword.c_str());
    Serial.println(F("Connecting to saved Wi-Fi"));
  });
  this->addNodes(&settingsMenu, "Backlight brightness", TFT_YELLOW, NULL, DEVICE, [this]() {
    #ifdef T_DECK
    openSettingChoice("Brightness");
    #else
    int brightness = settings_obj.loadSetting<int>("Brightness");
    brightness = (brightness >= 100) ? 20 : brightness + 20;
    if (settings_obj.saveSetting<int>("Brightness", brightness)) {
      #ifdef T_DECK
        setTDeckBrightness(brightness);
      #endif
    }
    this->displayCurrentMenu(this->menu_start_index);
    #endif
  });
  this->addNodes(&settingsMenu, "Text scale", TFT_YELLOW, NULL, DEVICE, [this]() {
    #ifdef T_DECK
    openSettingChoice("TextScale");
    #else
    const int scale = settings_obj.loadSetting<int>("TextScale") == 1 ? 2 : 1;
    settings_obj.saveSetting<int>("TextScale", scale);
    this->buildButtons(current_menu, this->menu_start_index);
    this->displayCurrentMenu(this->menu_start_index);
    #endif
  });
  this->addNodes(&settingsMenu, "Tooltips", TFT_CYAN, NULL, DEVICE, [this]() {
    #ifdef T_DECK
    openSettingChoice("Tooltips");
    #else
    settings_obj.toggleSetting("Tooltips");
    this->buildButtons(current_menu, this->menu_start_index);
    this->displayCurrentMenu(this->menu_start_index);
    #endif
  });
#ifdef T_DECK
  layoutMenu.name = "Menu layout";
  layoutMenu.parentMenu = &settingsMenu;
  layoutMenu.list = new LinkedList<MenuNode>();
  addNodes(&layoutMenu, text09, TFT_LIGHTGREY, nullptr, 0, [this]() { changeMenu(&settingsMenu); });
  const char *const layoutLabels[] = {"List", "Icons", "Scroll"};
  for (int i = 0; i < 3; ++i) {
    addNodes(&layoutMenu, layoutLabels[i], TFT_CYAN, nullptr, 0, [this, i]() {
      if (!settings_obj.saveSetting<int>("MenuLayout", i))
        Serial.println(F("Could not save menu layout"));
      layout = static_cast<Layout>(i);
      changeMenu(&settingsMenu);
    });
  }
  addNodes(&settingsMenu, "Menu layout", TFT_CYAN, nullptr, 0, [this]() {
    layoutMenu.selected = static_cast<uint8_t>(layout) + 1;
    changeMenu(&layoutMenu);
  });
#endif
#ifdef T_DECK
  networkSetupMenu.name = "Wi-Fi networks";
  networkSetupMenu.parentMenu = &settingsMenu;
  networkSetupMenu.list = new LinkedList<MenuNode>();
  wifiSetupMenu.name = "Wi-Fi setup";
  wifiSetupMenu.parentMenu = &mainMenu;
  wifiSetupMenu.list = new LinkedList<MenuNode>();
  addNodes(&wifiSetupMenu, "Scan for Wi-Fi networks", TFT_CYAN, nullptr, WIFI, [this]() {
    networkSetupMenu.parentMenu = &wifiSetupMenu;
    findWiFiNetworks();
  });
  addNodes(&wifiSetupMenu, "Enter network manually", TFT_CYAN, nullptr, JOIN_WIFI, [this]() {
    changeMenu(&settingsMenu);
    addWiFiCredentialsGFX();
  });
  addNodes(&wifiSetupMenu, "More settings", TFT_YELLOW, nullptr, 0, [this]() {
    changeMenu(&settingsMenu);
  });
  addNodes(&wifiSetupMenu, "Skip Wi-Fi setup", TFT_LIGHTGREY, nullptr, 0, [this]() {
    settings_obj.saveSetting<bool>("WiFiSetupComplete", true);
    changeMenu(&mainMenu);
  });
  addNodes(&settingsMenu, "Find Wi-Fi networks", TFT_CYAN, nullptr, WIFI,
           [this]() { findWiFiNetworks(); });
#endif
  int settingsMenuIndex = settingsMenu.list->size();
  for (int i = 0; i < settings_obj.getNumberSettings(); i++) {
    const String settingName = settings_obj.setting_index_to_name(i);
    if (settingName != "Tooltips" && this->callSetting(settingName) == "bool") {
      const int menuIndex = settingsMenuIndex++;
      this->addNodes(&settingsMenu, settings_obj.setting_index_to_name(i), TFT_LIGHTGREY, NULL, 0, [this, i, menuIndex]() {
      #ifdef T_DECK
      openSettingChoice(settings_obj.setting_index_to_name(i));
      #else
      settings_obj.toggleSetting(settings_obj.setting_index_to_name(i));
      this->changeMenu(&specSettingMenu);
      this->displaySetting(settings_obj.setting_index_to_name(i), &settingsMenu, menuIndex);
      #endif
      }, settings_obj.loadSetting<bool>(settings_obj.setting_index_to_name(i)));
    }
  }

  // Specific setting menu
  specSettingMenu.parentMenu = &settingsMenu;
  addNodes(&specSettingMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    this->changeMenu(specSettingMenu.parentMenu);
  });
 
  // Select update
  whichUpdateMenu.parentMenu = &deviceMenu;
  this->addNodes(&whichUpdateMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    wifi_scan_obj.currentScanMode = WIFI_SCAN_OFF;
    this->changeMenu(whichUpdateMenu.parentMenu);
  });
  addNodes(&whichUpdateMenu, "Update from GitHub fork", TFT_CYAN, NULL, UPDATE, [this]() {
    wifi_scan_obj.currentScanMode = OTA_UPDATE;
    this->changeMenu(&failedUpdateMenu);
    sd_obj.runRepoUpdate();
  });
  #ifdef HAS_SD
    addNodes(&whichUpdateMenu, "Install /update.bin", TFT_MAGENTA, NULL, SD_UPDATE, [this]() {
      wifi_scan_obj.currentScanMode = OTA_UPDATE;
      this->changeMenu(&confirmMenu);
    });

    // Confirm SD update menu
    confirmMenu.parentMenu = &whichUpdateMenu;
    this->addNodes(&confirmMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
      this->changeMenu(confirmMenu.parentMenu);
    });
    this->addNodes(&confirmMenu, "Install now", TFT_ORANGE, NULL, UPDATE, [this]() {
      wifi_scan_obj.currentScanMode = OTA_UPDATE;
      this->changeMenu(&failedUpdateMenu);
      sd_obj.runUpdate();
    });
  #endif

  // Web Update
  updateMenu.parentMenu = &deviceMenu;

  // Failed update menu
  failedUpdateMenu.parentMenu = &whichUpdateMenu;
  this->addNodes(&failedUpdateMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    wifi_scan_obj.currentScanMode = WIFI_SCAN_OFF;
    this->changeMenu(failedUpdateMenu.parentMenu);
  });

  // Device info menu
  infoMenu.parentMenu = &deviceMenu;
  this->addNodes(&infoMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
    wifi_scan_obj.currentScanMode = WIFI_SCAN_OFF;
    this->changeMenu(infoMenu.parentMenu);
  });
  //language info menu
  languageMenu.parentMenu = &deviceMenu;
    this->addNodes(&languageMenu, text09, TFT_LIGHTGREY, NULL, 0, [this]() {
      wifi_scan_obj.currentScanMode = WIFI_SCAN_OFF;
      this->changeMenu(infoMenu.parentMenu);
    });
  // Set the current menu to the mainMenu
  this->changeMenu(&mainMenu);
#ifdef T_DECK
  if (!settings_obj.loadSetting<bool>("MenuLayoutListDefaulted")) {
    // Existing installs received Icons as the earlier default. Apply List
    // only to an unfinished first-run setup, then mark this migration so a
    // later explicit layout choice is never overwritten on reboot.
    bool migrationSaved = true;
    if (!settings_obj.loadSetting<bool>("WiFiSetupComplete"))
      migrationSaved = settings_obj.saveSetting<int>("MenuLayout", 0);
    if (migrationSaved)
      settings_obj.saveSetting<bool>("MenuLayoutListDefaulted", true);
    if (!settings_obj.loadSetting<bool>("WiFiSetupComplete"))
      layout = Layout::List;
  }
  if (!settings_obj.loadSetting<bool>("WiFiSetupComplete")) {
    firstRunWizardActive = true;
    firstRunWizardStep = 0;
    firstRunWizardDrawn = false;
    this->changeMenu(&wifiSetupMenu);
  }
#endif

  this->initTime = millis();
}

#if (!defined(HAS_ST7789) && defined(HAS_BUTTONS))
  void MenuFunctions::miniKeyboard(Menu * targetMenu) {
    // Prepare a char array and reset temp SSID string
    extern LinkedList<ssid>* ssids;

    bool pressed = true;

    wifi_scan_obj.current_mini_kb_ssid = "";

    if (c_btn.isHeld()) {
      while (!c_btn.justReleased())
        delay(1);
    }

    int str_len = wifi_scan_obj.alfa.length() + 1; 

    char char_array[str_len];

    wifi_scan_obj.alfa.toCharArray(char_array, str_len);

    // Button loop until hold center button
    #ifdef HAS_BUTTONS
      #if !(defined(MARAUDER_V6) || defined(MARAUDER_V6_1) || defined(LILYGO_T_DECK))
        while(true) {
          // Cycle char previous
          #ifdef HAS_L
            if (l_btn.justPressed()) {
              pressed = true;
              if (this->mini_kb_index > 0)
                this->mini_kb_index--;
              else
                this->mini_kb_index = str_len - 2;

              targetMenu->list->set(0, MenuNode{String(char_array[this->mini_kb_index]).c_str(), false, TFT_CYAN, 0, NULL, true, NULL});
              this->buildButtons(targetMenu);
              while (!l_btn.justReleased())
                delay(1);
            }
          #endif

          // Cycle char next
          #ifdef HAS_R
            if (r_btn.justPressed()) {
              pressed = true;
              if (this->mini_kb_index < str_len - 2)
                this->mini_kb_index++;
              else
                this->mini_kb_index = 0;

              targetMenu->list->set(0, MenuNode{String(char_array[this->mini_kb_index]).c_str(), false, TFT_CYAN, 0, NULL, true, NULL});
              this->buildButtons(targetMenu, 0, String(char_array[this->mini_kb_index]).c_str());
              while (!r_btn.justReleased())
                delay(1);
            }
          #endif

          //// 5-WAY SWITCH STUFF
          // Add character
          #if (defined(HAS_D) && defined(HAS_R))
            if (d_btn.justPressed()) {
              pressed = true;
              wifi_scan_obj.current_mini_kb_ssid.concat(String(char_array[this->mini_kb_index]).c_str());
              while (!d_btn.justReleased())
                delay(1);
            }
          #endif

          // Remove character
          #if (defined(HAS_U) && defined(HAS_L))
            if (u_btn.justPressed()) {
              pressed = true;
              wifi_scan_obj.current_mini_kb_ssid.remove(wifi_scan_obj.current_mini_kb_ssid.length() - 1);
              while (!u_btn.justReleased())
                delay(1);
            }
          #endif

          //// PARTIAL SWITCH STUFF
          // Advance char or add char
          #if (defined(HAS_D) && !defined(HAS_R))
            if (d_btn.justPressed()) {
              bool was_held = false;
              pressed = true;
              while(!d_btn.justReleased()) {
                d_btn.justPressed();

                // Add letter to string
                if (d_btn.isHeld()) {
                  wifi_scan_obj.current_mini_kb_ssid.concat(String(char_array[this->mini_kb_index]).c_str());
                  was_held = true;
                  break;
                }
              }
              if (!was_held) {
                if (this->mini_kb_index < str_len - 2)
                  this->mini_kb_index++;
                else
                  this->mini_kb_index = 0;

                targetMenu->list->set(0, MenuNode{String(char_array[this->mini_kb_index]).c_str(), false, TFT_CYAN, 0, NULL, true, NULL});
                this->buildButtons(targetMenu, 0, String(char_array[this->mini_kb_index]).c_str());
              }
            }
          #endif

          // Prev char or remove char
          #if (defined(HAS_U) && !defined(HAS_L))
            if (u_btn.justPressed()) {
              bool was_held = false;
              pressed = true;
              while(!u_btn.justReleased()) {
                u_btn.justPressed();

                // Remove letter from string
                if (u_btn.isHeld()) {
                  wifi_scan_obj.current_mini_kb_ssid.remove(wifi_scan_obj.current_mini_kb_ssid.length() - 1);
                  was_held = true;
                  break;
                }
              }
              if (!was_held) {
                if (this->mini_kb_index > 0)
                  this->mini_kb_index--;
                else
                  this->mini_kb_index = str_len - 2;

                targetMenu->list->set(0, MenuNode{String(char_array[this->mini_kb_index]).c_str(), false, TFT_CYAN, 0, NULL, true, NULL});
                this->buildButtons(targetMenu);
              }
            }
          #endif

          // Add SSID
          #ifdef HAS_C
            if (c_btn.justPressed()) {
              while (!c_btn.justReleased()) {
                c_btn.justPressed(); // Need to continue updating button hold status. My shitty library.

                // Exit
                if (c_btn.isHeld()) {
                  this->changeMenu(targetMenu->parentMenu);
                  return;
                }
                delay(1);
              }
              // If we have a string, add it to list of SSIDs
              if (wifi_scan_obj.current_mini_kb_ssid != "") {
                pressed = true;
                ssid s = {wifi_scan_obj.current_mini_kb_ssid, random(1, 12), {random(256), random(256), random(256), random(256), random(256), random(256)}, false};
                ssids->unshift(s);
                wifi_scan_obj.current_mini_kb_ssid = "";
              }
            }
          #endif

          // Display info on screen
          if (pressed) {
            this->displayCurrentMenu();
            display_obj.tft.setTextWrap(false);
            display_obj.tft.fillRect(0, SCREEN_HEIGHT / 3, SCREEN_WIDTH, STATUS_BAR_WIDTH, TFT_BLACK);
            display_obj.tft.fillRect(0, SCREEN_HEIGHT / 3 + TEXT_HEIGHT * 2, SCREEN_WIDTH, STATUS_BAR_WIDTH, TFT_BLACK);
            display_obj.tft.setCursor(0, SCREEN_HEIGHT / 3);
            display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
            display_obj.tft.println(wifi_scan_obj.current_mini_kb_ssid + "\n");
            display_obj.tft.setTextColor(TFT_GREEN, TFT_BLACK);

            display_obj.tft.println(ssids->get(0).essid);

            display_obj.tft.setTextColor(TFT_ORANGE, TFT_BLACK);
            display_obj.tft.println("U/D - Rem/Add Char");
            display_obj.tft.println("L/R - Prev/Nxt Char");
            display_obj.tft.println("C - Save");
            display_obj.tft.println("C(Hold) - Exit");
            pressed = false;
          }
        }
      #endif
    #endif
  }
#endif

// Function to change menu
void MenuFunctions::changeMenu(Menu * menu)
{
#ifndef T_DECK
  display_obj.initScrollValues();
  display_obj.setupScrollArea(TOP_FIXED_AREA, button_FIXED_AREA);
#endif
  current_menu = menu;

#ifdef T_DECK
  if (firstRunWizardActive && menu == &wifiSetupMenu) {
    drawFirstRunWizard();
    return;
  }
  touchEntry = -1;
  drawDeckMenu();
#else
  buildButtons(menu);
  displayCurrentMenu();
#endif
}

// Function to show all MenuNodes in a Menu
void MenuFunctions::showMenuList(Menu * menu, int layer)
{
  // Iterate through all of the menu nodes in the menu
  for (uint8_t i = 0; i < menu->list->size(); i++)
  {
    // Depending on layer, indent
    for (uint8_t x = 0; x < layer * 4; x++)
      Serial.print(" ");
    Serial.print("Node: ");
    Serial.println(menu->list->get(i).name);
  }
  Serial.println();
}


// Function to add MenuNodes to a menu
void MenuFunctions::addNodes(Menu * menu, String name, uint16_t color, Menu * child, int place, std::function<void()> callable, bool selected, String command)
{
  TFT_eSPI_Button new_button;
  menu->list->add(MenuNode{name, false, color, place, &new_button, selected, callable});
  //menu->list->add(MenuNode{name, false, color, place, selected, callable});
}

void MenuFunctions::buildButtons(Menu * menu, int starting_index, String button_name)
{
  if (menu->list != NULL)
  {
    this->menu_start_index = starting_index;
#ifdef T_DECK
    return;
#endif
    for (uint8_t i = 0; i < menu->list->size(); i++)
    {
      TFT_eSPI_Button new_button;
      char buf[menu->list->get(starting_index + i).name.length() + 1] = {};
      if (button_name != "")
        menu->list->get(starting_index + i).name.toCharArray(buf, menu->list->get(starting_index + i).name.length() + 1);
      else
        button_name.toCharArray(buf, button_name.length() + 1);
      display_obj.key[i].initButton(&display_obj.tft,
                                    KEY_X + 0 * (KEY_W + KEY_SPACING_X),
                                    KEY_Y + i * (KEY_H + KEY_SPACING_Y), // x, y, w, h, outline, fill, text
                                    KEY_W,
                                    KEY_H,
                                    TFT_BLACK, // Outline
                                    TFT_BLACK, // Fill
                                    menu->list->get(starting_index + i).color, // Text
                                    buf,
                                    KEY_TEXTSIZE);

      display_obj.key[i].setLabelDatum(BUTTON_PADDING - (KEY_W / 2), 2, ML_DATUM);
    }
  }
}

void MenuFunctions::displayCurrentMenu(uint8_t start_index)
{
#ifdef T_DECK
  drawDeckMenu();
  return;
#endif
  //Serial.println(F("Displaying current menu..."));
  display_obj.clearScreen();
  display_obj.updateBanner(current_menu->name);
  display_obj.tft.setTextColor(TFT_LIGHTGREY, TFT_DARKGREY);
  this->drawStatusBar();

  if (current_menu->list != NULL)
  {
    #ifdef HAS_ST7789
      display_obj.tft.setFreeFont(MENU_FONT);
    #endif

    #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
      display_obj.tft.setFreeFont(NULL);
      display_obj.tft.setTextSize(1);
    #endif
    for (uint8_t i = start_index; i < current_menu->list->size(); i++)
    {
      #ifdef HAS_ST7789
        if (!current_menu->list->get(i).selected)
          display_obj.key[i].drawButton(false, current_menu->list->get(i).name);
        else
          display_obj.key[i].drawButton(true, current_menu->list->get(i).name);
        
        if (current_menu->list->get(i).name != text09)
          display_obj.tft.drawXBitmap(0,
                                      KEY_Y + i * (KEY_H + KEY_SPACING_Y) - (ICON_H / 2),
                                      menu_icons[current_menu->list->get(i).icon],
                                      ICON_W,
                                      ICON_H,
                                      TFT_BLACK,
                                      current_menu->list->get(i).color);

      #endif

      #if defined(MARAUDER_MINI) || defined(MARAUDER_M5STICKC) || defined(MARAUDER_REV_FEATHER)
        if ((current_menu->selected == i) || (current_menu->list->get(i).selected))
          display_obj.key[i - start_index].drawButton(true, current_menu->list->get(i).name);
        else 
          display_obj.key[i - start_index].drawButton(false, current_menu->list->get(i).name);
      #endif
    }
    display_obj.tft.setFreeFont(NULL);
  }
}

#endif
