#include "settings.h"

#ifdef T_DECK
#include <Preferences.h>
#endif

namespace {
const size_t SETTINGS_JSON_CAPACITY = 4096;
const char *SETTINGS_PATH = "/settings.json";
const char *SETTINGS_TEMP_PATH = "/settings.json.tmp";
const char *SETTINGS_BACKUP_PATH = "/settings.json.bak";

#ifdef T_DECK
const char *SETTINGS_NVS_NAMESPACE = "marauder_cfg";
const char *SETTINGS_NVS_KEY = "settings";
bool settingsUseNvs = false;
#endif

bool parseSettings(const String &jsonString, DynamicJsonDocument &json) {
  if (jsonString.length() == 0) return false;
  return !deserializeJson(json, jsonString);
}

bool writeSettingsFile(const String &jsonString) {
#ifdef T_DECK
  if (settingsUseNvs) {
    Preferences preferences;
    if (!preferences.begin(SETTINGS_NVS_NAMESPACE)) return false;
    const bool stored = preferences.putString(SETTINGS_NVS_KEY, jsonString) == jsonString.length();
    preferences.end();
    return stored;
  }
#endif
  SPIFFS.remove(SETTINGS_TEMP_PATH);
  File file = SPIFFS.open(SETTINGS_TEMP_PATH, FILE_WRITE);
  if (!file) return false;
  const size_t expected = jsonString.length();
  const size_t written = file.print(jsonString);
  file.flush();
  file.close();
  if (written != expected) {
    SPIFFS.remove(SETTINGS_TEMP_PATH);
    return false;
  }

  // Keep the previous file until the new file is fully written. Restore it if
  // the final rename fails, so an interrupted update does not lose settings.
  SPIFFS.remove(SETTINGS_BACKUP_PATH);
  const bool hadCurrent = SPIFFS.exists(SETTINGS_PATH);
  if (hadCurrent && !SPIFFS.rename(SETTINGS_PATH, SETTINGS_BACKUP_PATH)) {
    SPIFFS.remove(SETTINGS_TEMP_PATH);
    return false;
  }
  if (!SPIFFS.rename(SETTINGS_TEMP_PATH, SETTINGS_PATH)) {
    if (hadCurrent) SPIFFS.rename(SETTINGS_BACKUP_PATH, SETTINGS_PATH);
    SPIFFS.remove(SETTINGS_TEMP_PATH);
    return false;
  }
  SPIFFS.remove(SETTINGS_BACKUP_PATH);
  return true;
}

template <typename T>
bool ensureSetting(JsonArray settings, const char *name, const char *type,
                   T value, int minimum, int maximum) {
  for (JsonVariant item : settings) {
    if (item["name"].as<String>() == name) return false;
  }
  JsonObject item = settings.createNestedObject();
  item["name"] = name;
  item["type"] = type;
  item["value"] = value;
  item["range"]["min"] = minimum;
  item["range"]["max"] = maximum;
  return true;
}

bool ensureStringSetting(JsonArray settings, const char *name, const char *value) {
  for (JsonVariant item : settings) {
    if (item["name"].as<String>() == name) return false;
  }
  JsonObject item = settings.createNestedObject();
  item["name"] = name;
  item["type"] = "String";
  item["value"] = value;
  return true;
}
}

String Settings::getSettingsString() {
  return this->json_settings_string;
}

bool Settings::begin() {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  // Do not auto-format on a mount error: that could erase saved credentials.
  const bool spiffsMounted = SPIFFS.begin(false);
#ifdef T_DECK
  settingsUseNvs = !spiffsMounted;
  if (settingsUseNvs) {
    // The launcher can use a FAT partition table with no SPIFFS partition.
    Preferences preferences;
    if (!preferences.begin(SETTINGS_NVS_NAMESPACE)) {
      Serial.println(F("Could not open NVS settings"));
      return false;
    }
    const bool hasSettings = preferences.isKey(SETTINGS_NVS_KEY);
    const String nvsJson = hasSettings ? preferences.getString(SETTINGS_NVS_KEY) : String();
    preferences.end();
    if (hasSettings && !parseSettings(nvsJson, json)) {
      Serial.println(F("NVS settings JSON is invalid; keeping it for recovery"));
      return false;
    }
    if (!hasSettings) json.createNestedArray("Settings");
  } else
#endif
  if (!spiffsMounted) {
    Serial.println(F("Settings SPIFFS mount failed"));
    return false;
  } else {
    if (!SPIFFS.exists(SETTINGS_PATH)) return this->createDefaultSettings(SPIFFS);

    File settingsFile = SPIFFS.open(SETTINGS_PATH, FILE_READ);
    if (!settingsFile) {
      Serial.println(F("Could not open settings file"));
      return false;
    }
    const DeserializationError error = deserializeJson(json, settingsFile);
    settingsFile.close();
    if (error) {
      Serial.println(F("Settings JSON is invalid; keeping it for recovery"));
      return false;
    }
  }

  if (!json["Settings"].is<JsonArray>()) {
    Serial.println(F("Settings JSON is missing its settings array; keeping it for recovery"));
    return false;
  }

  JsonArray settings = json["Settings"].as<JsonArray>();
  bool changed = false;
  changed |= ensureSetting(settings, "ForcePMKID", "bool", true, 0, 1);
  changed |= ensureSetting(settings, "ForceProbe", "bool", true, 0, 1);
  changed |= ensureSetting(settings, "SavePCAP", "bool", true, 0, 1);
  changed |= ensureSetting(settings, "EnableLED", "bool", true, 0, 1);
  changed |= ensureSetting(settings, "ChannelHop", "bool", true, 0, 1);
  changed |= ensureSetting(settings, "Tooltips", "bool", true, 0, 1);
  changed |= ensureStringSetting(settings, "WiFiSSID", "");
  changed |= ensureStringSetting(settings, "WiFiPassword", "");
  changed |= ensureSetting(settings, "WiFiSetupComplete", "bool", false, 0, 1);
  changed |= ensureSetting(settings, "Brightness", "int", 100, 20, 100);
  changed |= ensureSetting(settings, "TextScale", "int", 1, 1, 2);
  changed |= ensureSetting(settings, "MenuLayout", "int", 0, 0, 2);
  changed |= ensureSetting(settings, "MenuLayoutListDefaulted", "bool", false, 0, 1);

  String jsonString;
  if (serializeJson(json, jsonString) == 0) return false;
  if (changed && !writeSettingsFile(jsonString)) {
    Serial.println(F("Could not migrate settings file"));
    return false;
  }
  this->json_settings_string = jsonString;
  return true;
}

template <typename T>
T Settings::loadSetting(String key) { return T(); }

template <>
int Settings::loadSetting<int>(String key) {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(this->json_settings_string, json)) return 0;
  for (JsonVariant item : json["Settings"].as<JsonArray>())
    if (item["name"].as<String>() == key) return item["value"].as<int>();
  return 0;
}

template <>
String Settings::loadSetting<String>(String key) {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(this->json_settings_string, json)) return "";
  for (JsonVariant item : json["Settings"].as<JsonArray>())
    if (item["name"].as<String>() == key) return item["value"].as<String>();
  return "";
}

template <>
bool Settings::loadSetting<bool>(String key) {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(this->json_settings_string, json)) return false;
  for (JsonVariant item : json["Settings"].as<JsonArray>())
    if (item["name"].as<String>() == key) return item["value"].as<bool>();
  return false;
}

template <>
uint8_t Settings::loadSetting<uint8_t>(String key) {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(this->json_settings_string, json)) return 0;
  for (JsonVariant item : json["Settings"].as<JsonArray>())
    if (item["name"].as<String>() == key) return item["value"].as<uint8_t>();
  return 0;
}

template <typename T>
bool Settings::saveSetting(String key, T value) {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(this->json_settings_string, json) || !json["Settings"].is<JsonArray>()) return false;

  for (JsonVariant item : json["Settings"].as<JsonArray>()) {
    if (item["name"].as<String>() != key) continue;
    item["value"] = value;
    String nextJson;
    if (serializeJson(json, nextJson) == 0 || !writeSettingsFile(nextJson)) return false;
    this->json_settings_string = nextJson;
    return true;
  }
  return false;
}

template bool Settings::saveSetting<bool>(String, bool);
template bool Settings::saveSetting<int>(String, int);
template bool Settings::saveSetting<uint8_t>(String, uint8_t);
template bool Settings::saveSetting<String>(String, String);

bool Settings::saveWiFiCredentials(String ssid, String password) {
  if (ssid.length() == 0 || ssid.length() > 32 || password.length() > 63) return false;
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(this->json_settings_string, json) || !json["Settings"].is<JsonArray>()) return false;
  bool foundSsid = false;
  bool foundPassword = false;
  for (JsonVariant item : json["Settings"].as<JsonArray>()) {
    const String name = item["name"].as<String>();
    if (name == "WiFiSSID") {
      item["value"] = ssid;
      foundSsid = true;
    } else if (name == "WiFiPassword") {
      item["value"] = password;
      foundPassword = true;
    }
  }
  if (!foundSsid || !foundPassword) return false;
  String nextJson;
  if (serializeJson(json, nextJson) == 0 || !writeSettingsFile(nextJson)) return false;
  this->json_settings_string = nextJson;
  return true;
}

bool Settings::toggleSetting(String key) {
  const bool value = !this->loadSetting<bool>(key);
  this->saveSetting<bool>(key, value);
  return value;
}

String Settings::setting_index_to_name(int i) {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(this->json_settings_string, json)) return "";
  JsonArray settings = json["Settings"].as<JsonArray>();
  if (i < 0 || i >= static_cast<int>(settings.size())) return "";
  return settings[i]["name"].as<String>();
}

int Settings::getNumberSettings() {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(this->json_settings_string, json)) return 0;
  return json["Settings"].size();
}

String Settings::getSettingType(String key) {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(this->json_settings_string, json)) return "";
  for (JsonVariant item : json["Settings"].as<JsonArray>())
    if (item["name"].as<String>() == key) return item["type"].as<String>();
  return "";
}

void Settings::printJsonSettings(String json_string) {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  if (!parseSettings(json_string, json)) {
    Serial.println(F("Could not parse settings JSON"));
    return;
  }

  Serial.println(F("Settings\n----------------------------------------------"));
  for (JsonVariant item : json["Settings"].as<JsonArray>()) {
    Serial.print(F("Name: "));
    Serial.println(item["name"].as<String>());
    Serial.print(F("Type: "));
    Serial.println(item["type"].as<String>());
    Serial.print(F("Value: "));
    const String name = item["name"].as<String>();
    if (name == "WiFiPassword") Serial.println(F("[redacted]"));
    else Serial.println(item["value"].as<String>());
    Serial.println(F("----------------------------------------------"));
  }
}

bool Settings::createDefaultSettings(fs::FS &fs) {
  DynamicJsonDocument json(SETTINGS_JSON_CAPACITY);
  JsonArray settings = json.createNestedArray("Settings");
  ensureSetting(settings, "ForcePMKID", "bool", true, 0, 1);
  ensureSetting(settings, "ForceProbe", "bool", true, 0, 1);
  ensureSetting(settings, "SavePCAP", "bool", true, 0, 1);
  ensureSetting(settings, "EnableLED", "bool", true, 0, 1);
  ensureSetting(settings, "ChannelHop", "bool", true, 0, 1);
  ensureSetting(settings, "Tooltips", "bool", true, 0, 1);
  ensureStringSetting(settings, "WiFiSSID", "");
  ensureStringSetting(settings, "WiFiPassword", "");
  ensureSetting(settings, "WiFiSetupComplete", "bool", false, 0, 1);
  ensureSetting(settings, "Brightness", "int", 100, 20, 100);
  ensureSetting(settings, "TextScale", "int", 1, 1, 2);
  ensureSetting(settings, "MenuLayout", "int", 0, 0, 2);
  ensureSetting(settings, "MenuLayoutListDefaulted", "bool", false, 0, 1);

  String jsonString;
  if (serializeJson(json, jsonString) == 0) return false;
  if (&fs == &SPIFFS) {
    if (!writeSettingsFile(jsonString)) return false;
  } else {
    File file = fs.open(SETTINGS_PATH, FILE_WRITE);
    if (!file) return false;
    const size_t written = file.print(jsonString);
    file.close();
    if (written != jsonString.length()) return false;
  }
  this->json_settings_string = jsonString;
  return true;
}

void Settings::main(uint32_t currentTime) {
}
