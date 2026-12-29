/* FLASH SETTINGS
Board: LOLIN D32
Flash Frequency: 80MHz
Partition Scheme: Minimal SPIFFS
https://www.online-utility.org/image/convert/to/XBM
*/

#include "Setup210_LilyGo_T_Deck.h"
#include "configs.h"
#include "TouchDrvGT911.hpp"

TouchDrvGT911 touch;
#ifdef T_DECK
  bool tdeck_touch_available = false;
  static int tdeck_brightness = 100;

  void setTDeckBacklight(int percent) {
    digitalWrite(TFT_BL, LOW);
    delay(3);
    if (percent == 0) return;

    const int level = (constrain(percent, 1, 100) * 16 + 99) / 100;
    digitalWrite(TFT_BL, HIGH);
    delayMicroseconds(30);
    for (int step = level; step < 16; ++step) {
      digitalWrite(TFT_BL, LOW);
      digitalWrite(TFT_BL, HIGH);
    }
  }

  void setTDeckBrightness(int percent) {
    tdeck_brightness = constrain(percent, 20, 100);
    setTDeckBacklight(tdeck_brightness);
  }
#endif


#ifndef HAS_SCREEN
  #define MenuFunctions_h
  #define Display_h
#endif

#include <TFT_eSPI.h>
#include <WiFi.h>
#include "EvilPortal.h"
#include <Wire.h>
#include "esp_wifi.h"
#include "esp_wifi_types.h"
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include <Arduino.h>

#ifdef HAS_GPS
  #include "GpsInterface.h"
#endif

#include "Assets.h"
#include "WiFiScan.h"
#ifdef HAS_SD
  #include "SDInterface.h"
#endif
#include "Buffer.h"

#ifdef MARAUDER_FLIPPER
  #include "flipperLED.h"
#elif defined(XIAO_ESP32_S3)
  #include "xiaoLED.h"
#elif defined(MARAUDER_M5STICKC)
  #include "stickcLED.h"
#elif defined(HAS_NEOPIXEL_LED)
  #include "LedInterface.h"
#endif

#include "settings.h"
#include "CommandLine.h"
//#include "lang_var.h"

#ifdef HAS_BATTERY
  #include "BatteryInterface.h"
#endif

#ifdef HAS_SCREEN
  #include "Display.h"
  #include "MenuFunctions.h"
#endif

#ifdef HAS_BUTTONS
  #include "Switches.h"
  #ifdef T_DECK
    #include "Trackball.h"
    // Setup for Trackball
//    void IRAM_ATTR ISR_up();
//    void IRAM_ATTR ISR_down();
//    void IRAM_ATTR ISR_left();
//    void IRAM_ATTR ISR_right();

    bool trackball_interrupted = false;
    int trackball_up_count = 0;
    int trackball_down_count = 0;
    int trackball_left_count = 0;
    int trackball_right_count = 0;
    void IRAM_ATTR ISR_up()   { trackball_interrupted = true; trackball_up_count = 1;   }
    void IRAM_ATTR ISR_down() { trackball_interrupted = true; trackball_down_count = 1; }
    void IRAM_ATTR ISR_left() { trackball_interrupted = true; trackball_left_count = 1; }
    void IRAM_ATTR ISR_right(){ trackball_interrupted = true; trackball_right_count = 1;}
    
    void ISR_rst(){
      trackball_up_count = 0;
      trackball_down_count = 0;
      trackball_left_count = 0;
      trackball_right_count = 0;
      trackball_interrupted = false;
    };
    
    Trackball trackball_obj;
  #endif
  #ifndef T_DECK
    #ifdef HAS_U
      Switches u_btn = Switches(U_BTN, 1000, U_PULL);
    #endif
    #ifdef HAS_D
      Switches d_btn = Switches(D_BTN, 1000, D_PULL);
    #endif
    #ifdef HAS_L
      Switches l_btn = Switches(L_BTN, 1000, L_PULL);
    #endif
    #ifdef HAS_R
      Switches r_btn = Switches(R_BTN, 1000, R_PULL);
    #endif
  #endif
  #ifdef HAS_C
    Switches c_btn = Switches(C_BTN, 1000, C_PULL);
  #endif
#endif

WiFiScan wifi_scan_obj;
EvilPortal evil_portal_obj;
Buffer buffer_obj;
Settings settings_obj;
CommandLine cli_obj;

#ifdef HAS_GPS
  GpsInterface gps_obj;
#endif

#ifdef HAS_BATTERY
  BatteryInterface battery_obj;
#endif

#ifdef HAS_SCREEN
  Display display_obj;
  MenuFunctions menu_function_obj;
  #ifdef T_DECK
  static void showTDeckBootStatus(const String &message) {
    // Keep all logo artwork clear; reserve only the final text row for progress.
    display_obj.tft.fillRect(0, 222, 320, 18, TFT_BLACK);
    display_obj.tft.setTextColor(TFT_WHITE, TFT_BLACK);
    display_obj.tft.drawCentreString(message, 160, 225, 1);
  }
  #define BOOT_STATUS(message) showTDeckBootStatus(message)
  #else
  #define BOOT_STATUS(message) display_obj.tft.println(message)
  #endif
#endif

#ifdef HAS_SD
  SDInterface sd_obj;
#endif

#ifdef MARAUDER_M5STICKC
  AXP192 axp192_obj;
#endif

#ifdef MARAUDER_FLIPPER
  flipperLED flipper_led;
#elif defined(XIAO_ESP32_S3)
  xiaoLED xiao_led;
#elif defined(MARAUDER_M5STICKC)
  stickcLED stickc_led;
#else
  LedInterface led_obj;
#endif

const String PROGMEM version_number = MARAUDER_VERSION;

#ifdef HAS_NEOPIXEL_LED
  Adafruit_NeoPixel strip = Adafruit_NeoPixel(Pixels, PIN, NEO_GRB + NEO_KHZ800);
#endif

uint32_t currentTime  = 0;


void backlightOn() {
  #ifdef HAS_SCREEN
    #ifdef MARAUDER_MINI
      digitalWrite(TFT_BL, LOW);
    #endif
  
    #ifdef T_DECK
      setTDeckBacklight(tdeck_brightness);
    #elif !defined(MARAUDER_MINI)
      digitalWrite(TFT_BL, HIGH);
    #endif
  #endif
}

void backlightOff() {
  #ifdef HAS_SCREEN
    #ifdef MARAUDER_MINI
      digitalWrite(TFT_BL, HIGH);
    #endif
  
    #ifndef MARAUDER_MINI
      digitalWrite(TFT_BL, LOW);
    #endif
  #endif
}


void setup()
{
  #ifdef MARAUDER_M5STICKC
    axp192_obj.begin();
  #endif
  
  #ifdef HAS_SCREEN
    pinMode(TFT_BL, OUTPUT);
  #endif
  
  backlightOff();
#if BATTERY_ANALOG_ON == 1
  pinMode(BOARD_BAT_ADC, OUTPUT);
#endif
  
  // Preset SPI CS pins to avoid bus conflicts
  #ifdef HAS_SCREEN
    pinMode(TFT_CS, OUTPUT);
    digitalWrite(TFT_CS, HIGH);
  #endif
  
  #ifdef HAS_SD
    pinMode(SD_CS, OUTPUT);

    delay(10);
  
    digitalWrite(SD_CS, HIGH);

    delay(10);
  #endif

  Serial.begin(115200);
  Serial.printf("ESP reset reason: %d\n", static_cast<int>(esp_reset_reason()));

  Serial.println("ESP-IDF version is: " + String(esp_get_idf_version()));

  #ifdef T_DECK
    // Enable the board peripheral rail before initializing the LCD and touch controller.
    pinMode(BOARD_POWERON, OUTPUT);
    digitalWrite(BOARD_POWERON, HIGH);
    pinMode(RADIO_CS_PIN, OUTPUT);
    digitalWrite(RADIO_CS_PIN, HIGH);
    delay(20);
  #endif

  #ifdef HAS_SCREEN
    display_obj.RunSetup();
    display_obj.tft.setTextColor(TFT_WHITE, TFT_BLACK);
  #endif

  #ifdef T_DECK
    display_obj.tft.fillScreen(TFT_BLACK);
    display_obj.drawTDeckSplashLogo();
    showTDeckBootStatus("Starting T-Deck Plus...");
    backlightOn();
    Serial.println(F("T-Deck LCD initialized"));
  #else
    backlightOff();
  #endif

  // Draw the title screen
  /*
  #ifdef HAS_SCREEN
    #ifndef MARAUDER_MINI
      display_obj.drawJpeg("/marauder3L.jpg", 0 , 0);     // 240 x 320 image
    #else
      display_obj.drawJpeg("/marauder3L.jpg", 0, 0);
    #endif
  #endif
  */

  #ifdef T_DECK
    pinMode(BOARD_TOUCH_INT, INPUT);

    Wire.begin(BOARD_I2C_SDA, BOARD_I2C_SCL);


    touch.setPins(-1, BOARD_TOUCH_INT);
    tdeck_touch_available = touch.begin(Wire, GT911_SLAVE_ADDRESS_L)
                            || touch.begin(Wire, GT911_SLAVE_ADDRESS_H);
    if (tdeck_touch_available) {
      touch.setMaxCoordinates(320, 240);
      touch.setSwapXY(true);
      touch.setMirrorXY(false, true);
      Serial.println(F("GT911 touchscreen initialized"));
    } else {
      Serial.println(F("GT911 unavailable. Continuing with keyboard and trackball"));
    }

    // Setup trackball interrupt handlers
    Serial.println("Configuring trackball interrupts");
    pinMode(U_BTN, INPUT_PULLUP);
    attachInterrupt(U_BTN, ISR_up, FALLING);
    pinMode(D_BTN, INPUT_PULLUP);
    attachInterrupt(D_BTN, ISR_down, FALLING);
    pinMode(L_BTN, INPUT_PULLUP);
    attachInterrupt(L_BTN, ISR_right, FALLING);
    pinMode(R_BTN, INPUT_PULLUP);
    attachInterrupt(R_BTN, ISR_left, FALLING);
  #endif
  
  #ifdef HAS_SCREEN
    Serial.println("WIDTH, HEIGHT: " + String(TFT_WIDTH) + ", " + String(TFT_HEIGHT));
    #ifndef T_DECK
      display_obj.tft.drawCentreString("ESP32 Marauder", 320/2, 240 * 0.33, 1);
      display_obj.tft.drawCentreString("JustCallMeKoko", 320/2, 240 * 0.5, 1);
      display_obj.tft.drawCentreString(display_obj.version_number, 320/2, 240 * 0.66, 1);
    #endif
  #endif


  backlightOn(); // Need this

  #ifdef HAS_SCREEN
    //delay(2000);

    // The launcher and firmware share the T-Deck center button.
    #if defined(HAS_BUTTONS) && !defined(T_DECK)
      if (c_btn.justPressed()) {
        display_obj.headless_mode = true;

        backlightOff();

        Serial.println("Headless Mode enabled");
      }
    #endif

    //display_obj.clearScreen();
  
    display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
  
    //display_obj.tft.println(text_table0[0]);
  
    //delay(2000);
  
    BOOT_STATUS("Marauder " + display_obj.version_number);
  
    BOOT_STATUS(text_table0[1]);
  #endif

  settings_obj.begin();

  #ifdef T_DECK
    const int savedBrightness = settings_obj.loadSetting<int>("Brightness");
    const int usableBrightness = constrain(savedBrightness, 20, 100);
    if (usableBrightness != savedBrightness)
      settings_obj.saveSetting<int>("Brightness", usableBrightness);
    if (!display_obj.headless_mode)
      setTDeckBrightness(usableBrightness);
  #endif

  #ifdef HAS_SCREEN
    display_obj.tft.setTextColor(TFT_GREEN, TFT_BLACK);
    display_obj.tft.drawCentreString("Initializing...", 320/2, 240 * 0.80, 1);
    display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
  #endif

  wifi_scan_obj.RunSetup();
  #ifdef HAS_SCREEN
    BOOT_STATUS(F(text_table0[2]));
  #endif

  buffer_obj = Buffer();
  #if defined(HAS_SD)
    // Do some SD stuff
    if(sd_obj.initSD()) {
      #ifdef HAS_SCREEN
        display_obj.tft.setTextColor(TFT_GREEN, TFT_BLACK);
        BOOT_STATUS(F(text_table0[3]));
        display_obj.tft.drawXBitmap(320/2 - 36,
                      240*.85,
                      menu_icons[STATUS_SD],
                      16,
                      16,
                      TFT_BLACK,
                      TFT_GREEN);
        //display_obj.tft.drawString("BAT", 0, 0, 1);
        display_obj.tft.drawCentreString("SD", 320/2 - 36, 240 * 0.90, 1);
        display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
      #endif
    } else {
      Serial.println(F("SD Card NOT Supported"));
      #ifdef HAS_SCREEN
        display_obj.tft.setTextColor(TFT_RED, TFT_BLACK);
        BOOT_STATUS(F(text_table0[4]));
        display_obj.tft.drawXBitmap(320/2 - 36,
                      240*.85,
                      menu_icons[STATUS_SD],
                      16,
                      16,
                      TFT_BLACK,
                      TFT_RED);
        //display_obj.tft.drawString("BAT", 0, 0, 1);
        display_obj.tft.drawCentreString("SD", 320/2 - 36, 240 * 0.90, 1);
        display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
      #endif
    }
  #endif

  Serial.println(F("Initializing..."));
  evil_portal_obj.setup();

  Serial.println(F("Initializing Battery"));
  #ifdef HAS_BATTERY
    battery_obj.RunSetup();
  #endif
  
  #ifdef HAS_SCREEN
    BOOT_STATUS(F(text_table0[5]));
  #endif

//  #ifdef HAS_SCREEN
//    display_obj.tft.println(F(text_table0[6]));
//  #endif

  #ifdef HAS_BATTERY
    battery_obj.battery_level = battery_obj.getBatteryLevel();
    display_obj.tft.setTextColor(TFT_GREEN, TFT_BLACK);
    BOOT_STATUS("Battery level: " + String(battery_obj.battery_level));
    display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
  #endif

  //Serial.println(F("Battery Done"));
  display_obj.tft.setTextColor(TFT_GREEN, TFT_BLACK);
  display_obj.tft.drawXBitmap(320/2 - 4,
                      240*.85,
                      menu_icons[STATUS_BAT],
                      16,
                      16,
                      TFT_BLACK,
                      TFT_GREEN);
  //display_obj.tft.drawString("BAT", 0, 0, 1);
  display_obj.tft.drawCentreString("BAT", 320/2 - 4, 240 * 0.90, 1);
  display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);

  // Do some LED stuff
  #ifdef T_DECK
    Serial.println(F("LED NOOP for T-Deck"));
  #elif MARAUDER_FLIPPER
    flipper_led.RunSetup();
  #elif defined(XIAO_ESP32_S3)
    xiao_led.RunSetup();
  #elif defined(MARAUDER_M5STICKC)
    stickc_led.RunSetup();
  #else
    led_obj.RunSetup();
  #endif
//
//  #ifdef HAS_SCREEN
//    display_obj.tft.println(F(text_table0[7]));
//
//    //delay(500);
//  #endif

  #ifdef HAS_GPS
    Serial.println(F("Initializing GPS"));
    BOOT_STATUS("Initializing GPS");
    gps_obj.begin();
    
    #ifdef HAS_SCREEN
      if (gps_obj.getGpsModuleStatus()) {
        display_obj.tft.setTextColor(TFT_GREEN, TFT_BLACK);
        display_obj.tft.drawXBitmap(320/2 + 28,
                    240*.85,
                    menu_icons[STATUS_GPS],
                    16,
                    16,
                    TFT_BLACK,
                    TFT_GREEN);
        //display_obj.tft.drawString("GPS", 0, 0, 1);
        display_obj.tft.drawCentreString("GPS", 320/2 + 28, 240 * 0.90, 1);
        BOOT_STATUS("GPS Module connected");
        display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
      }
      else {
        display_obj.tft.setTextColor(TFT_RED, TFT_BLACK);
        display_obj.tft.drawXBitmap(320/2 + 28,
                    240*.85,
                    menu_icons[STATUS_GPS],
                    16,
                    16,
                    TFT_BLACK,
                    TFT_RED);
        //display_obj.tft.drawString("GPS", 0, 0, 1);
        display_obj.tft.drawCentreString("GPS", 320/2 + 28, 240 * 0.90, 1);
        BOOT_STATUS("GPS Module failed to connect");
        display_obj.tft.setTextColor(TFT_CYAN, TFT_BLACK);
      }
    #endif
  #endif

  #ifdef HAS_SCREEN
    BOOT_STATUS(F(text_table0[8]));
  
    display_obj.tft.setTextColor(TFT_WHITE, TFT_BLACK);
  
    delay(1000);
  #endif

  #ifdef HAS_SCREEN
    menu_function_obj.RunSetup();
  #endif
  
  Serial.println(F("CLI Ready"));
  cli_obj.RunSetup();

//  display_obj.tft.setTextColor(TFT_GREEN, TFT_BLACK);
//  display_obj.tft.drawCentreString("MESS WITH THE BEST", 320/2, 240 * 0.90, 1);
//  display_obj.tft.drawCentreString("DIE LIKE THE REST", 320/2, 240 * 0.95, 1);
//  display_obj.tft.setTextColor(TFT_WHITE, TFT_BLACK);
}


void loop()
{
  //Serial.println(F("Starting loop..."));
  currentTime = millis();
  bool mini = false;

  #ifdef HAS_SCREEN
//    display_obj.tft.setTextColor(TFT_GREEN, TFT_BLACK);
//    display_obj.tft.drawString(String(currentTime), 272, TFT_HEIGHT * 0.05, 1);
    //display_obj.tft.drawString(String(battery_obj.battery_level), 272, TFT_HEIGHT * 0.1, 1);
    //display_obj.tft.drawString(String(battery_obj.battery_value), 272, TFT_HEIGHT * 0.15, 1);
  #endif

  #ifdef SCREEN_BUFFER
    mini = true;
  #endif

  #ifdef HAS_ST7789
    #ifdef HAS_BUTTONS
      if (c_btn.isHeld()) {
        if (display_obj.headless_mode) {
          backlightOn();
          display_obj.headless_mode = false;
          while (!c_btn.justReleased()) {
            delay(1);
          }
        } else {
          if (menu_function_obj.disable_touch) {
            menu_function_obj.disable_touch = false;
          }
          else {
            menu_function_obj.disable_touch = true;
          }
          menu_function_obj.updateStatusBar();
          while (!c_btn.justReleased()) {
            delay(1);
          }
        menu_function_obj.updateStatusBar();
        }
      }
    #endif
  #endif

  // Update all of our objects
  /*#ifdef HAS_SCREEN
    bool do_draw = display_obj.draw_tft;
  #else
    bool do_draw = false;
  #endif*/
  //Serial.println(F("Next marker :D"));
  //if ((!do_draw) && (wifi_scan_obj.currentScanMode != ESP_UPDATE))
  //{
  cli_obj.main(currentTime);
  #ifdef HAS_SCREEN
    display_obj.main(wifi_scan_obj.currentScanMode);
  #endif
  wifi_scan_obj.main(currentTime);
  //evil_portal_obj.main(wifi_scan_obj.currentScanMode);

  #ifdef HAS_GPS
    gps_obj.main();
  #endif
  //Serial.println(F("Third marker :-)"));
  // Detect SD card
  #if defined(HAS_SD)
    sd_obj.main();
  #endif
  //Serial.println(F("may the Fourth Marker be with you"));
  // Save buffer to SD and/or serial
  buffer_obj.save();

  #ifdef HAS_BATTERY
    //Serial.println(F("Battery"));
    battery_obj.main(currentTime);
    //temp_obj.main(currentTime);
  #endif
  settings_obj.main(currentTime);
  if (((wifi_scan_obj.currentScanMode != WIFI_PACKET_MONITOR) && (wifi_scan_obj.currentScanMode != WIFI_SCAN_EAPOL)) ||
      (mini)) {
    #ifdef HAS_SCREEN
      menu_function_obj.main(currentTime);
    #endif
    //cli_obj.main(currentTime);
  }
  //Serial.println(F("LED"));
  #ifdef T_DECK
  #elif MARAUDER_FLIPPER
    flipper_led.main();
  #elif defined(XIAO_ESP32_S3)
    xiao_led.main();
  #elif defined(MARAUDER_M5STICKC)
    stickc_led.main();
  #else
    led_obj.main(currentTime);
  #endif

  //if (wifi_scan_obj.currentScanMode == OTA_UPDATE)
  //  web_obj.main();
  #ifdef HAS_SCREEN
    delay(1);
  #else
    delay(50);
  #endif
  //}
  /*else if (wifi_scan_obj.currentScanMode == ESP_UPDATE) {
    #ifdef HAS_SCREEN
      display_obj.main(wifi_scan_obj.currentScanMode);
      menu_function_obj.main(currentTime);
    #endif

    #ifdef MARAUDER_FLIPPER
      flipper_led.main();
    #elif defined(XIAO_ESP32_S3)
      xiao_led.main();
    #else
      led_obj.main(currentTime);
    #endif
    
    //cli_obj.main(currentTime);
    delay(1);
  }*/
}
