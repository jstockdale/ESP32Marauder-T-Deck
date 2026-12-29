#include "SDInterface.h"
#include <esp_app_format.h>
#include <esp_ota_ops.h>
#include <sdkconfig.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>


bool SDInterface::initSD() {
  #ifdef HAS_SD
    String display_string = "";

    #ifdef KIT
      pinMode(SD_DET, INPUT);
      if (digitalRead(SD_DET) == LOW) {
        Serial.println(F("SD Card Detect Pin Detected"));
      }
      else {
        Serial.println(F("SD Card Detect Pin Not Detected"));
        this->supported = false;
        return false;
      }
    #endif

    pinMode(SD_CS, OUTPUT);

    delay(10);
    #if defined(MARAUDER_M5STICKC)
      /* Set up SPI SD Card using external pin header
      StickCPlus Header - SPI SD Card Reader
                  3v3   -   3v3
                  GND   -   GND
                   G0   -   CLK
              G36/G25   -   MISO
                  G26   -   MOSI
                        -   CS (jumper to SD Card GND Pin)
      */
      enum { SPI_SCK = 0, SPI_MISO = 36, SPI_MOSI = 26 };
      this->spiExt = new SPIClass();
      this->spiExt->begin(SPI_SCK, SPI_MISO, SPI_MOSI, SD_CS);
      if (!SD.begin(SD_CS, *(this->spiExt))) {
    #else
      #if defined(T_DECK)
        // T-Deck shares this SPI bus with the display: SCK=40, MISO=38,
        // MOSI=41, SD CS=39. Initialize it explicitly before mounting.
        SPI.begin(TFT_SCLK, TFT_MISO, TFT_MOSI, SD_CS);
        Serial.printf("SD: mount attempt CS=%d SCK=%d MISO=%d MOSI=%d at 4 MHz\n",
                      SD_CS, TFT_SCLK, TFT_MISO, TFT_MOSI);
        bool mounted = SD.begin(SD_CS, SPI, 4000000);
        if (!mounted) {
          // Some cards and socket/adapter combinations do not reliably start
          // at the higher default clock. Retry once at a conservative rate.
          SD.end();
          delay(50);
          SPI.begin(TFT_SCLK, TFT_MISO, TFT_MOSI, SD_CS);
          Serial.println(F("SD: retrying mount at 1 MHz"));
          mounted = SD.begin(SD_CS, SPI, 1000000);
        }
        if (!mounted) {
      #else
        if (!SD.begin(SD_CS)) {
      #endif
    #endif
      Serial.println(F("Failed to mount SD Card"));
      this->supported = false;
      return false;
    }
    else {
      this->supported = true;
      this->cardType = SD.cardType();
      if (this->cardType == CARD_NONE) {
        Serial.println(F("SD: mount returned success but no card was detected"));
        SD.end();
        this->supported = false;
        return false;
      }
      //if (cardType == CARD_MMC)
      //  Serial.println(F("SD: MMC Mounted"));
      //else if(cardType == CARD_SD)
      //    Serial.println(F("SD: SDSC Mounted"));
      //else if(cardType == CARD_SDHC)
      //    Serial.println(F("SD: SDHC Mounted"));
      //else
      //    Serial.println(F("SD: UNKNOWN Card Mounted"));

      this->cardSizeMB = SD.cardSize() / (1024 * 1024);
      Serial.printf("SD: mounted type=%u size=%llu MB\n",
                    static_cast<unsigned int>(this->cardType),
                    static_cast<unsigned long long>(this->cardSizeMB));
      if (this->cardSizeMB == 0) {
        Serial.println(F("SD: card reports zero capacity; disabling SD support"));
        SD.end();
        this->supported = false;
        return false;
      }

      if (this->supported) {
        this->card_sz = String(static_cast<uint32_t>(this->cardSizeMB));
      }

      if (!SD.exists("/SCRIPTS")) {
        Serial.println("/SCRIPTS does not exist. Creating...");

        SD.mkdir("/SCRIPTS");
        Serial.println("/SCRIPTS created");
      }

      this->sd_files = new LinkedList<String>();

      this->sd_files->add("Back");
    
      return true;
  }

  #else
    Serial.println("SD support disabled, skipping init");
    return false;
  #endif
}

File SDInterface::getFile(String path) {
  if (this->supported) {
    File file = SD.open(path, FILE_READ);

    //if (file)
    return file;
  }
}

bool SDInterface::removeFile(String file_path) {
  if (SD.remove(file_path))
    return true;
  else
    return false;
}

void SDInterface::listDirToLinkedList(LinkedList<String>* file_names, String str_dir, String ext) {
  if (this->supported) {
    File dir = SD.open(str_dir);
    while (true)
    {
      File entry = dir.openNextFile();
      if (!entry)
      {
        break;
      }

      if (entry.isDirectory())
        continue;

      String file_name = entry.name();
      if (ext != "") {
        if (file_name.endsWith(ext)) {
          file_names->add(file_name);
        }
      }
      else
        file_names->add(file_name);
    }
  }
}

void SDInterface::listDir(String str_dir){
  if (this->supported) {
    File dir = SD.open(str_dir);
    while (true)
    {
      File entry = dir.openNextFile();
      if (! entry)
      {
        break;
      }
      //for (uint8_t i = 0; i < numTabs; i++)
      //{
      //  Serial.print('\t');
      //}
      Serial.print(entry.name());
      Serial.print("\t");
      Serial.println(entry.size());
      entry.close();
    }
  }
}

namespace {
constexpr char updatePath[] = "/update.bin";

void updateMessage(const String &message, bool error = false) {
  Serial.println(message);
  #ifdef HAS_SCREEN
    #ifdef T_DECK
      static int row = 0;
      if (row == 0 || row >= 8) {
        row = 0;
        display_obj.tft.fillRect(0, STATUS_BAR_WIDTH, 320, 224, 0x0862);
        display_obj.buildBanner("FIRMWARE UPDATE", 0);
      }
      display_obj.tft.setCursor(8, 43 + row * 18);
      display_obj.tft.setTextWrap(true);
      display_obj.tft.setTextColor(error ? TFT_RED : TFT_WHITE, 0x0862);
      display_obj.tft.println(message);
      ++row;
    #else
      display_obj.tft.setTextColor(error ? TFT_RED : TFT_WHITE, TFT_BLACK);
      display_obj.tft.println(message);
    #endif
  #endif
}

bool isNativeAppImage(File &file) {
  esp_image_header_t header;
  uint32_t appMagic;
  constexpr uint32_t appMagicOffset = sizeof(header) + sizeof(esp_image_segment_header_t);
  return file.read(reinterpret_cast<uint8_t *>(&header), sizeof(header)) == sizeof(header)
      && header.magic == ESP_IMAGE_HEADER_MAGIC
      && header.segment_count > 0
      && header.segment_count <= ESP_IMAGE_MAX_SEGMENTS
      && header.chip_id == CONFIG_IDF_FIRMWARE_CHIP_ID
      && file.seek(appMagicOffset)
      && file.read(reinterpret_cast<uint8_t *>(&appMagic), sizeof(appMagic)) == sizeof(appMagic)
      && appMagic == ESP_APP_DESC_MAGIC_WORD
      && file.seek(0);
}

bool beginNativeImageUpdate(size_t imageSize) {
  const esp_partition_t *running = esp_ota_get_running_partition();
  const esp_partition_t *target = esp_ota_get_next_update_partition(nullptr);
  if (!running || !target || target->address == running->address || imageSize == 0 || imageSize > target->size) {
    updateMessage(F("No compatible OTA app slot or image size."), true);
    return false;
  }
  if (!Update.begin(imageSize, U_FLASH)) {
    updateMessage(F("Could not open the OTA app slot."), true);
    updateMessage(Update.errorString(), true);
    return false;
  }
  return true;
}
}

void SDInterface::runUpdate() {
  #ifdef HAS_SCREEN
    display_obj.tft.setTextWrap(true);
    display_obj.tft.setFreeFont(NULL);
    display_obj.tft.setCursor(4, TFT_HEIGHT / 3);
    display_obj.tft.setTextSize(1);
  #endif

  if (!this->supported) {
    updateMessage(F("SD card unavailable. Insert and restart."), true);
    return;
  }

  File updateBin = SD.open(updatePath, FILE_READ);
  if (!updateBin || updateBin.isDirectory()) {
    updateMessage(F("Put the board's app .bin at /update.bin"), true);
    updateMessage(F("Use the root of the SD card."));
    return;
  }

  const size_t updateSize = updateBin.size();
  if (!isNativeAppImage(updateBin)) {
    updateMessage(F("Invalid app image for this ESP chip."), true);
    updateMessage(F("Use the board's standalone app .bin."));
    return;
  }

  const esp_partition_t *running = esp_ota_get_running_partition();
  const esp_partition_t *target = esp_ota_get_next_update_partition(nullptr);
  if (!running || !target || target->address == running->address) {
    updateMessage(F("No separate OTA app slot is available."), true);
    return;
  }
  if (updateSize > target->size) {
    updateMessage(F("App image exceeds OTA slot size."), true);
    return;
  }

  updateMessage(F("Installing /update.bin. Keep power on."));
  const bool installed = this->performUpdate(updateBin, updateSize);
  updateBin.close();
  if (!installed) return;

  updateMessage(F("Update complete. Restarting..."));
  delay(1000);
  ESP.restart();
}

bool SDInterface::performUpdate(File &updateSource, size_t updateSize) {
  if (!beginNativeImageUpdate(updateSize)) return false;

  uint8_t block[1024];
  size_t written = 0;
  while (written < updateSize) {
    const size_t remaining = updateSize - written;
    const size_t count = remaining < sizeof(block) ? remaining : sizeof(block);
    if (updateSource.read(block, count) != count) {
      Update.abort();
      updateMessage(F("SD read incomplete. Update aborted."), true);
      return false;
    }

    const size_t stored = Update.write(block, count);
    if (stored != count || Update.hasError()) {
      const String reason = Update.errorString();
      if (Update.isRunning()) Update.abort();
      updateMessage(F("Flash write incomplete. Update aborted."), true);
      updateMessage(reason, true);
      return false;
    }
    written += stored;
    yield();
  }

  if (!Update.isFinished() || !Update.end(false)) {
    const String reason = Update.errorString();
    if (Update.isRunning()) Update.abort();
    updateMessage(F("Could not verify and activate the app."), true);
    updateMessage(reason, true);
    return false;
  }
  return true;
}

void SDInterface::runRepoUpdate() {
  if (WiFi.status() != WL_CONNECTED) {
    updateMessage(F("Connect Wi-Fi before checking GitHub."), true);
    return;
  }
  updateMessage(F("Checking your GitHub fork..."));
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  const char *api = "https://api.github.com/repos/nschober/ESP32Marauder-T-Deck/releases/latest";
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.addHeader("Accept", "application/vnd.github+json");
  http.addHeader("User-Agent", "ESP32Marauder-T-Deck");
  if (!http.begin(client, api)) {
    updateMessage(F("Could not start GitHub request."), true);
    return;
  }
  const int code = http.GET();
  if (code != HTTP_CODE_OK) {
    updateMessage(code == HTTP_CODE_NOT_FOUND
      ? F("Your fork has no published release yet.") : F("GitHub release check failed."), true);
    http.end();
    return;
  }
  String json = http.getString();
  http.end();
  const int assetName = json.indexOf("T-Deck-Plus-Menu-WiFi.bin");
  if (assetName < 0) {
    updateMessage(F("Latest fork release has no T-Deck Plus image."), true);
    return;
  }
  const int urlKey = json.indexOf("browser_download_url", assetName);
  const int colon = urlKey < 0 ? -1 : json.indexOf(':', urlKey);
  const int quote1 = colon < 0 ? -1 : json.indexOf('"', colon + 1);
  const int quote2 = quote1 < 0 ? -1 : json.indexOf('"', quote1 + 1);
  if (quote1 < 0 || quote2 < 0) {
    updateMessage(F("Release download URL is invalid."), true);
    return;
  }
  String url = json.substring(quote1 + 1, quote2);
  const int expectedSize = json.indexOf("size", assetName);
  const int sizeColon = expectedSize < 0 ? -1 : json.indexOf(':', expectedSize);
  const int imageSize = sizeColon < 0 ? -1 : json.substring(sizeColon + 1).toInt();
  if (imageSize <= 0) {
    updateMessage(F("Release image size is invalid."), true);
    return;
  }
  updateMessage(F("Downloading T-Deck Plus firmware..."));
  WiFiClientSecure downloadClient;
  downloadClient.setInsecure();
  HTTPClient download;
  download.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  download.addHeader("User-Agent", "ESP32Marauder-T-Deck");
  if (!download.begin(downloadClient, url)) {
    updateMessage(F("Could not start firmware download."), true);
    return;
  }
  const int downloadCode = download.GET();
  if (downloadCode != HTTP_CODE_OK || download.getSize() != imageSize) {
    updateMessage(F("Firmware download failed or size mismatched."), true);
    download.end();
    return;
  }
  if (!beginNativeImageUpdate(imageSize)) {
    download.end();
    return;
  }
  WiFiClient *stream = download.getStreamPtr();
  uint8_t block[1024];
  size_t written = 0;
  while (written < static_cast<size_t>(imageSize)) {
    const size_t want = min(sizeof(block), static_cast<size_t>(imageSize) - written);
    const int available = stream->available();
    if (available <= 0) {
      if (!download.connected()) break;
      delay(5);
      continue;
    }
    const size_t amount = min(want, static_cast<size_t>(available));
    const int got = stream->readBytes(block, amount);
    if (got != static_cast<int>(amount) || Update.write(block, amount) != amount) break;
    written += amount;
    yield();
  }
  download.end();
  if (written != static_cast<size_t>(imageSize) || !Update.isFinished() || !Update.end(false)) {
    if (Update.isRunning()) Update.abort();
    updateMessage(F("Download or OTA verification failed."), true);
    return;
  }
  updateMessage(F("GitHub update installed. Restarting..."));
  delay(1000);
  ESP.restart();
}

bool SDInterface::checkDetectPin() {
  #ifdef KIT
    if (digitalRead(SD_DET) == LOW)
      return true;
    else
      return false;
  #endif

  return false;
}

void SDInterface::main() {
  if (!this->supported) {
    if (checkDetectPin()) {
      delay(100);
      this->initSD();
    }
  }
}
