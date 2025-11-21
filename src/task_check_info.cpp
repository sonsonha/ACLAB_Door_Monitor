#include "task_check_info.h"

void Delete_info_File()
{
  if (LittleFS.exists("/info.dat"))
  {
    LittleFS.remove("/info.dat");
  }
  ESP.restart();
}

void Load_info_File()
{
  if (!LittleFS.exists("/info.dat")) return;           // <— guard

  File file = LittleFS.open("/info.dat", "r");
  if (!file) return;

  DynamicJsonDocument doc(4096);
  if (deserializeJson(doc, file)) {
    Serial.println(F("deserializeJson() failed"));
    file.close();
    return;
  }
  WIFI_SSID      = strdup(doc["WIFI_SSID"]     | "");
  WIFI_PASS      = strdup(doc["WIFI_PASS"]     | "");
  CORE_IOT_TOKEN = strdup(doc["CORE_IOT_TOKEN"]| "");
  CORE_IOT_SERVER= strdup(doc["CORE_IOT_SERVER"]| "");
  CORE_IOT_PORT  = strdup(doc["CORE_IOT_PORT"] | "");
  file.close();
}

void Save_info_File(String wifi_ssid, String wifi_pass,
                    String CORE_IOT_TOKEN, String CORE_IOT_SERVER, String CORE_IOT_PORT)
{
  DynamicJsonDocument doc(4096);
  doc["WIFI_SSID"]      = wifi_ssid;
  doc["WIFI_PASS"]      = wifi_pass;
  doc["CORE_IOT_TOKEN"] = CORE_IOT_TOKEN;
  doc["CORE_IOT_SERVER"]= CORE_IOT_SERVER;
  doc["CORE_IOT_PORT"]  = CORE_IOT_PORT;

  File configFile = LittleFS.open("/info.dat", "w");   // creates if missing
  if (configFile) {
    serializeJson(doc, configFile);
    configFile.close();
  } else {
    Serial.println("Unable to save the configuration.");  // <-- use double quotes
  }
  ESP.restart();
}

bool check_info_File(bool check)
{
  if (!check) {
    if (!LittleFS.begin(true))
    {
      Serial.println("Lỗi khởi động LittleFS!");
      return false;
    }
    Load_info_File();          // LittleFS already mounted in setup()
  }

  if (WIFI_SSID.isEmpty() && WIFI_PASS.isEmpty()) {
    if (!check) startAP();     // start AP once for provisioning
    return false;
  }
  return true;
}
